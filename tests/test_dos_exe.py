# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

import struct
import unittest

from tools import dos_exe


EDATA, END, START, HEADER = 0x400, 0x2345, 0x800, 0x100
LAYOUT = {'initialized_size': EDATA, 'bss_end': END, 'payload_file_offset': START,
          'stage2_file_offset': 0xc0, 'stage2_data_offset': HEADER - 0xc0}


def executable():
    data = bytearray(START + EDATA)
    for offset, value in ((dos_exe.STAGE1_LENGTH, EDATA), (HEADER + 4, EDATA),
                          (HEADER + 8, END), (HEADER + dos_exe.LOADER_END, END),
                          (START + dos_exe.STARTUP_END, END),
                          (START + dos_exe.STARTUP_EDATA, EDATA)):
        struct.pack_into('<I', data, offset, value)
    data[START + dos_exe.STARTUP_CALL] = 0xe8
    struct.pack_into('<i', data, START + dos_exe.STARTUP_CALL + 1, 0x100)
    return bytes(data)


class DosExeTest(unittest.TestCase):
    def test_grows_image_and_all_boundaries(self):
        result = dos_exe.grow_executable(executable(), LAYOUT,
                                         [(0x10, b'ab'), (0x3000, b'code')])
        self.assertEqual(len(result), START + 0x4000)
        for offset in (dos_exe.STAGE1_LENGTH, HEADER + 4, HEADER + 8,
                       HEADER + dos_exe.LOADER_END, START + dos_exe.STARTUP_END,
                       START + dos_exe.STARTUP_EDATA):
            self.assertEqual(struct.unpack_from('<I', result, offset)[0], 0x4000)
        self.assertEqual(result[START + 0x10:START + 0x12], b'ab')
        self.assertEqual(result[START + 0x3000:START + 0x3004], b'code')
        self.assertFalse(any(result[START + EDATA:START + 0x3000]))

    def test_rejects_unknown_boundaries(self):
        data = bytearray(executable())
        data[HEADER + dos_exe.LOADER_END] ^= 1
        with self.assertRaises(ValueError):
            dos_exe.grow_executable(bytes(data), LAYOUT, [])

    def test_lock_stub_covers_itself_and_continues(self):
        image = executable()[START:]
        writes = dos_exe.add_lock_stub(image, [(0x3000, bytes(5))], 0x3000)
        address, code = writes[1]
        self.assertEqual(address, 0x3005)
        self.assertIn(b'\xb9' + struct.pack('<I', 0x3000), code)
        self.assertIn(b'\xba' + struct.pack('<I', address + len(code) - 0x3000), code)
        after = dos_exe.STARTUP_CALL + 5
        self.assertEqual(address + len(code) + struct.unpack('<i', code[-4:])[0], after + 0x100)
        self.assertEqual(writes[2], (dos_exe.STARTUP_CALL + 1, struct.pack('<i', address - after)))


if __name__ == '__main__':
    unittest.main()
