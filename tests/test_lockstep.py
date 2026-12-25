# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

import struct
import unittest

from tools import lockstep


def doubles(*values):
    return struct.pack(f'<{len(values)}d', *values)


class Rounding(unittest.TestCase):
    def check(self, original, hybrid):
        return lockstep.rounding(original, hybrid, 1e-9, 1e-12)

    def test_last_place_of_a_double(self):
        self.assertIsNotNone(self.check(doubles(1.0, 0.1 + 0.2), doubles(1.0, 0.3)))

    def test_unaligned_double(self):
        self.assertIsNotNone(self.check(b'abc' + doubles(0.1 + 0.2), b'abc' + doubles(0.3)))

    def test_different_double(self):
        self.assertIsNone(self.check(doubles(1.0), doubles(1.001)))

    def test_small_integers_are_not_rounding(self):
        # Read as a double these are tiny and nearly equal.
        self.assertIsNone(self.check(struct.pack('<4I', 0, 4, 0, 0), struct.pack('<4I', 0, 5, 0, 0)))

    def test_pointer_is_not_rounding(self):
        self.assertIsNone(self.check(struct.pack('<4I', 0, 0x3ffecbc, 0, 0),
                                     struct.pack('<4I', 0, 0x3ffec6c, 0, 0)))


class Known(unittest.TestCase):
    def test_range_must_fit(self):
        self.assertTrue(lockstep.known(0x159064, 4))
        self.assertFalse(lockstep.known(0x159064, 5))
        self.assertFalse(lockstep.known(0x158f48, 4))


if __name__ == '__main__':
    unittest.main()
