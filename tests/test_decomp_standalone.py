# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""The Linux decomp bootstrap must actually link and execute recovered C."""

from pathlib import Path
import os
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
HOST_SOURCES = [str(ROOT / line) for line in
                (ROOT / 'runtime/decomp_host_sources.txt').read_text().splitlines()
                if line and not line.startswith('#')]


class DecompStandaloneTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which('gcc'):
            return
        # Mirror the Nix build. Compile the recovered modules once with
        # native guest RAM, then link both probes against the same objects.
        directory = tempfile.TemporaryDirectory()
        cls.addClassCleanup(directory.cleanup)
        result = subprocess.run([
            'gcc', '-std=c11', '-O2', '-DEF_DECOMP_NATIVE=1',
            '-fno-strict-aliasing', '-fwrapv', '-ffunction-sections',
            '-fdata-sections', '-I' + str(ROOT / 'decomp/include'),
            '-c', *HOST_SOURCES,
        ], cwd=directory.name, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(result.stderr)
        cls.objects = [str(Path(directory.name) / (Path(src).stem + '.o'))
                       for src in HOST_SOURCES]

    def test_host_source_manifest_excludes_dos_call_trampolines(self):
        names = {Path(path).name for path in HOST_SOURCES}
        self.assertEqual(len(names), len(HOST_SOURCES))
        self.assertIn('widget_ids.c', names)
        self.assertNotIn('guest_callptr1.c', names)
        self.assertNotIn('guest_io.c', names)
        for path in HOST_SOURCES:
            self.assertTrue(Path(path).is_file(), path)

    @unittest.skipUnless(shutil.which('gcc'), 'requires GCC')
    def test_gcc_executable_runs_recovered_highscore_code(self):
        with tempfile.TemporaryDirectory() as directory:
            executable = Path(directory) / 'ef2000-decomp'
            build = subprocess.run([
                'gcc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                '-DEF_DECOMP_NATIVE=1', '-fno-strict-aliasing', '-fwrapv',
                '-ffunction-sections', '-fdata-sections',
                '-Wno-error=int-to-pointer-cast', '-Wno-error=parentheses',
                '-I' + str(ROOT / 'decomp/include'),
                '-I' + str(ROOT / 'runtime'),
                str(ROOT / 'decomp/standalone/main.c'),
                *self.objects,
                str(ROOT / 'runtime/decomp_image.c'),
                str(ROOT / 'runtime/decomp_startup.c'),
                str(ROOT / 'runtime/decomp_files.c'),
                str(ROOT / 'runtime/decomp_did.c'),
                '-lcrypto', '-Wl,--gc-sections',
                '-o', str(executable),
            ], capture_output=True, text=True)
            self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
            result = subprocess.run([str(executable), '--self-test'],
                                    capture_output=True, text=True, check=True)
            self.assertIn('Linux / GCC', result.stdout)
            self.assertIn('high-score comparison: passed', result.stdout)

            default = subprocess.run([str(executable)], capture_output=True,
                                     text=True)
            self.assertEqual(default.returncode, 2)
            self.assertIn('Usage: ef2000-decomp [OPTIONS] GAME_DIR', default.stderr)

            usage = subprocess.run([str(executable), '--help'],
                                   capture_output=True, text=True, check=True)
            self.assertIn('--dump-frames DIR', usage.stdout)
            self.assertIn('x32-tactcom-ail-finish', usage.stdout)

            probes = subprocess.run([str(executable), '--list-probes'],
                                    capture_output=True, text=True, check=True)
            self.assertEqual(probes.stdout.split()[0], 'startup')
            self.assertEqual(len(probes.stdout.split()), 21)

            invalid = subprocess.run([str(executable), '--data-dir', '/unused'],
                                     capture_output=True, text=True)
            self.assertEqual(invalid.returncode, 2)
            self.assertIn("--data-dir is not a directory: '/unused'", invalid.stderr)

            for arguments, message in [
                (['--frobnicate', directory], "unknown option '--frobnicate'"),
                (['--probe', 'nope', directory], "unknown probe (see --list-probes): 'nope'"),
                (['--probe-nope', directory], "unknown probe option"),
                ([directory, '--dump-frames'], '--dump-frames needs a directory'),
                (['--probe-main', '--probe-arena', directory], 'only one probe'),
                ([directory, directory], 'only one GAME_DIR'),
                (['--data-dir', directory], 'no game given'),
                (['--self-test', directory], '--self-test takes no other arguments'),
            ]:
                result = subprocess.run([str(executable), *arguments],
                                        capture_output=True, text=True)
                self.assertEqual(result.returncode, 2, arguments)
                self.assertIn(message, result.stderr)

            missing = subprocess.run([str(executable), directory],
                                     capture_output=True, text=True)
            self.assertEqual(missing.returncode, 1)
            self.assertIn('no _EF2000.EXE here', missing.stderr)

            bad_image = Path(directory) / '_EF2000.EXE'
            bad_image.write_bytes(b'not original game data')
            rejected = subprocess.run([str(executable), '--image', str(bad_image)],
                                      capture_output=True, text=True)
            self.assertEqual(rejected.returncode, 1)
            self.assertIn('unsupported executable SHA-256', rejected.stderr)
            self.assertIn('docs/executable.md', rejected.stderr)

            # A lowercase name in a game directory is found like on DOS.
            game = Path(directory) / 'game'
            game.mkdir()
            (game / '_ef2000.exe').write_bytes(b'not original game data')
            by_directory = subprocess.run([str(executable), str(game) + '/'],
                                          capture_output=True, text=True)
            self.assertEqual(by_directory.returncode, 1)
            self.assertIn(str(game) + '/_ef2000.exe: unsupported executable SHA-256',
                          by_directory.stderr)

            unsupported = subprocess.run([
                str(executable), '--image', str(bad_image), '--probe-arena',
            ], capture_output=True, text=True)
            self.assertEqual(unsupported.returncode, 1)

            # Opt-in only: proprietary game bytes are never a test fixture.
            # The loader itself checks the SHA-pinned German executable.
            original = os.environ.get('EF2000_EXE')
            if original:
                cold_x32 = subprocess.run([
                    str(executable), '--image', original, '--probe-x32',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Recovered pre-main 0xe20: far stub 0x00400100, cleanup 0x00000ad8',
                              cold_x32.stdout)
                self.assertIn('X-32 request free 15, timer free 8; first request '
                              '0x000002b0 selector 0x1234 length 0xb70',
                              cold_x32.stdout)
                self.assertIn('Stopped at unimplemented DOS/X-32 call 0x0009c220',
                              cold_x32.stdout)
                vector_only = subprocess.run([
                    str(executable), '--image', original, '--probe-x32-vectors',
                ], capture_output=True, text=True, check=True)
                self.assertIn('X-32 request free 7, timer free 8',
                              vector_only.stdout)
                self.assertIn('Virtual-only X-32 requests: 9 accepted; final request '
                              '0x00120cd4 selector 0x5678 length 0x2',
                              vector_only.stdout)
                self.assertIn('Stopped before DOS/X-32 trap registration 0x0009c8b4',
                              vector_only.stdout)
                trap_only = subprocess.run([
                    str(executable), '--image', original, '--probe-x32-traps',
                ], capture_output=True, text=True, check=True)
                self.assertIn('X-32 request free 7, timer free 8', trap_only.stdout)
                self.assertIn('Virtual-only X-32 requests: 9 accepted', trap_only.stdout)
                self.assertIn('Virtual-only X-32 traps: 8 descriptions; '
                              'first vector 3 handler 0x0009c908, '
                              'last vector 14 handler 0x0009c909', trap_only.stdout)
                self.assertIn('Synthetic saved trap context: callback 0x00000d68 '
                              'ESP 0x03fff000 SS 0x9abc DS 0x5678', trap_only.stdout)
                self.assertIn('initializer returned at 0x00000f43', trap_only.stdout)
                self.assertIn('no DOS interrupts or host traps installed',
                              trap_only.stdout)
                input_only = subprocess.run([
                    str(executable), '--image', original, '--probe-x32-input',
                ], capture_output=True, text=True, check=True)
                self.assertIn('X-32 request free 5, timer free 7', input_only.stdout)
                self.assertIn('Virtual-only X-32 requests: 11 accepted; final request '
                              '0x0041f833 selector 0x5678 length 0x118',
                              input_only.stdout)
                self.assertIn('Virtual-only X-32 traps: 8 descriptions',
                              input_only.stdout)
                self.assertIn('Recovered keyboard init: 2 LED command bytes, '
                              'request slots 6/5, data selector 0x5678',
                              input_only.stdout)
                self.assertIn('Timer slot 7 staged source 9; stopped at '
                              'DOS/X-32 timer service 0x00000324',
                              input_only.stdout)
                self.assertIn('no timer installed', input_only.stdout)
                timer_only = subprocess.run([
                    str(executable), '--image', original, '--probe-x32-timer',
                ], capture_output=True, text=True, check=True)
                self.assertIn('X-32 request free 5, timer free 7', timer_only.stdout)
                self.assertIn('Virtual-only X-32 requests: 11 accepted',
                              timer_only.stdout)
                self.assertIn('Virtual-only X-32 timer slot 7: source 9; '
                              'synthetic AX=2503h 0x2468, AX=2502h 0xabcd:12345678; '
                              '1 inert AX=2506h registration', timer_only.stdout)
                self.assertIn('Recovered cold input initializer returned at '
                              '0x000cd550; state 1, cleanup callback 0x000cd554',
                              timer_only.stdout)
                self.assertIn('no DOS timer installed', timer_only.stdout)
                tactcom_cold = subprocess.run([
                    str(executable), '--image', original, '--probe-x32-tactcom',
                ], capture_output=True, text=True, check=True)
                self.assertIn('X-32 request free 5, timer free 7',
                              tactcom_cold.stdout)
                self.assertIn('Virtual-only X-32 timer slot 7: source 9',
                              tactcom_cold.stdout)
                self.assertIn('Recovered cold input initializer returned to '
                              'TACTCOM 0x8b47c; state 1, cleanup callback 0x000cd554',
                              tactcom_cold.stdout)
                self.assertIn('TACTCOM post-input C reached first-time '
                              'timer/sound service 0x000e28e8',
                              tactcom_cold.stdout)
                self.assertIn('no DOS timer installed', tactcom_cold.stdout)
                timer_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-timer',
                ], capture_output=True, text=True, check=True)
                self.assertIn('X-32 request free 5, timer free 7',
                              timer_cold.stdout)
                self.assertIn('Recovered first-time timer initializer '
                              '0xe28e8 set guard 1; sound module initialized 0',
                              timer_cold.stdout)
                self.assertIn('Stopped at unimplemented sound service '
                              '0x00101c54 (no sound timer installed)',
                              timer_cold.stdout)
                ail_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Recovered first-time timer initializer '
                              '0xe28e8 set guard 1; sound module initialized 0',
                              ail_cold.stdout)
                self.assertIn('Recovered cold no-debug AIL setup: '
                              '16 inert memory-lock requests, 19 default settings; '
                              'trace/settings range flags 1/1',
                              ail_cold.stdout)
                self.assertIn('Stopped at interrupt-sensitive AIL '
                              'runtime initialization 0x00110fd4 '
                              '(no audio driver installed)',
                              ail_cold.stdout)
                irq_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail-irq',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Recovered cold no-debug AIL setup: '
                              '18 inert memory-lock requests, 19 default settings; '
                              'trace/settings range flags 1/1', irq_cold.stdout)
                self.assertIn('Recovered AIL IRQ table prefix: '
                              '18 inert memory-lock requests, '
                              'saved DS selector 0x5678; '
                              'virtual IRQ region entered 1', irq_cold.stdout)
                self.assertIn('Stopped at DOS/X-32 IRQ8 vector query '
                              '0x0011105b (no DOS IRQ or audio driver installed)',
                              irq_cold.stdout)
                vectors_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail-vectors',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Virtual-only DOS IRQ8 vectors: '
                              '2 reads, 1 inert installation; '
                              'saved protected abcd:12345678, '
                              'real-mode 0x00002468', vectors_cold.stdout)
                self.assertIn('Stopped before AIL timer setup '
                              '0x001110ab (no DOS IRQ or PIT installed)',
                              vectors_cold.stdout)
                callback_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail-callback',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Virtual-only DOS IRQ8 vectors: '
                              '2 reads, 1 inert installation; '
                              'saved protected abcd:12345678, '
                              'real-mode 0x00002468', callback_cold.stdout)
                self.assertIn('Recovered AIL timer callback: '
                              'slot 15 value 0x0000d68d, '
                              'PIT reload 0x00000000, 3 inert port writes; '
                              'virtual IRQ region exited 1', callback_cold.stdout)
                self.assertIn('Stopped at sound module lock 0x000d6df0 '
                              '(no DOS IRQ, PIT or audio driver installed)',
                              callback_cold.stdout)
                module_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail-module',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Recovered AIL sound module: '
                              '4 inert code/data lock requests; '
                              'cleanup 0x000d6da0 registered (1 entry)',
                              module_cold.stdout)
                self.assertIn('Stopped before AIL timer-slot allocation '
                              '0x00111365 (no DOS IRQ, PIT or audio driver '
                              'installed)', module_cold.stdout)
                slot_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail-slot',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Recovered AIL sound module: '
                              '4 inert code/data lock requests; '
                              'cleanup 0x000d6da0 registered (1 entry)',
                              slot_cold.stdout)
                self.assertIn('Recovered AIL timer slot: '
                              'offset 0, callback 0x000e28c4, state 1',
                              slot_cold.stdout)
                self.assertIn('Stopped before AIL timer interval programming '
                              '0x001114f7 (no DOS IRQ, PIT or audio driver '
                              'installed)', slot_cold.stdout)
                rate_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail-rate',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Recovered AIL timer rate: '
                              'period 20000, PIT reload 0x00005d3a, '
                              '6 inert cumulative port writes; '
                              'timer handler 0x000e28e0', rate_cold.stdout)
                self.assertIn('Stopped before AIL timer start '
                              '0x0011141f (no DOS IRQ, PIT or audio driver '
                              'installed)', rate_cold.stdout)
                start_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail-start',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Recovered AIL timer slot: '
                              'offset 0, callback 0x000e28c4, state 2',
                              start_cold.stdout)
                self.assertIn('Recovered AIL timer rate: '
                              'period 20000, PIT reload 0x00005d3a, '
                              '6 inert cumulative port writes; '
                              'timer handler 0x000e28e0', start_cold.stdout)
                self.assertIn('Recovered AIL timer start: '
                              'slot 0 running (state 2); '
                              'returned to TACTCOM 0x0008b4c9 '
                              '(no DOS IRQ, PIT or audio driver installed)',
                              start_cold.stdout)
                finish_cold = subprocess.run([
                    str(executable), '--image', original,
                    '--probe-x32-tactcom-ail-finish',
                ], capture_output=True, text=True, check=True)
                self.assertIn('Recovered AIL timer slot: '
                              'offset 0, callback 0x000e28c4, state 2',
                              finish_cold.stdout)
                self.assertIn('Recovered AIL timer rate: '
                              'period 20000, PIT reload 0x00005d3a, '
                              '6 inert cumulative port writes; '
                              'timer handler 0x000e28e0', finish_cold.stdout)
                self.assertIn('Recovered cold TACTCOM tail: '
                              'timer slot 0 running (state 2); '
                              'mode-zero probe and table/word selection '
                              'returned at 0x0008b52d '
                              '(no DOS IRQ, PIT or audio driver installed)',
                              finish_cold.stdout)
                real = subprocess.run([
                    str(executable), '--image', original, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('arena 0x004df000 (3000000 bytes)', real.stdout)
                self.assertIn('TACTCOM\n\nfound 57,618K bytes of memory',
                              real.stdout)
                self.assertIn('TACTCOM first resource payload size:', real.stdout)
                self.assertRegex(real.stdout,
                                 r'stopped at unimplemented call 0x(?:000eb25a|0009ccb8)')
                if 'stopped at unimplemented call 0x000eb25a' in real.stdout:
                    self.assertIn('Datenset nicht gefunden.', real.stderr)
                    self.assertIn('Prüfen Sie', real.stderr)
                check_file = Path(directory) / 'check.cd'
                check_file.write_bytes(b'RA\x00\x00\x07\x00\x00\x00')
                present = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('TACTCOM first resource payload size: 7 bytes',
                              present.stdout)
                self.assertIn('stopped at unimplemented call 0x000ea50c',
                              present.stdout)
                self.assertIn('views\\views2.dat', present.stdout)
                self.assertFalse((Path(directory) / 'TACTCOM.$$$').exists())
                (Path(directory) / 'EF2000.CFG').write_bytes(b'CONTROL=1\r\n')
                configured = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True)
                self.assertEqual(configured.returncode, 0,
                                 configured.stdout + '\n' + configured.stderr)
                self.assertIn('stopped at unimplemented call 0x000ea50c',
                              configured.stdout)
                # The original full settings sequence exercises all the
                # recovered type-3 and type-5 callbacks in order.
                (Path(directory) / 'EF2000.CFG').write_bytes(
                    b'DETAIL=2\r\nREZ=0\r\nCONTROL=1\r\nMUSIC=1,127\r\n'
                    b'STICK=15\r\nJOYSTICK=4000,63,63,63,63,0,126,0,126,63,0\r\n'
                    b'SOUNDFX=1,127\r\nSPEECH=1\r\nVRHELMET=0\r\nJOY_FACTOR=0\r\n')
                mixed = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('stopped at unimplemented call 0x000ea50c',
                              mixed.stdout)
                (Path(directory) / 'EF2000.CFG').write_bytes(
                    b'MUSIC=1,127\r\nSOUNDFX=1,127\r\n')
                sound_only = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('stopped at unimplemented call 0x000ea50c',
                              sound_only.stdout)
                (Path(directory) / 'EF2000.CFG').write_bytes(
                    b';ignored\r\n \t\r\n\r\n')
                blank = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('stopped at unimplemented call 0x000ea50c',
                              blank.stdout)

                # An invented plain resource verifies the recovered rewind,
                # stream line/token reader, '#' record, camera selector,
                # text, scalar, enum, vector, look-at, clamp and HUD options against the
                # original image's embedded labels and float constants.
                views = Path(directory) / 'views' / 'views2.dat'
                views.parent.mkdir(parents=True)
                views.write_bytes(
                    b'# synthetic\r\nMODE REL_CAM\r\n'
                    b'Name "Overhead View"\r\nKey V1\r\nLocation INSIDE\r\n'
                    b'PosDamping 12.5\r\nAngDamping 80.125\r\n'
                    b'MinAlt 2.25\r\nRollLock BANKING_HORIZON\r\n'
                    b'OffSet 1.25 -2.5 0\r\nRandomOffset 3 0.5 -1.125\r\n'
                    b'InitialOffSet -1 2.5 3.125\r\n'
                    b'LookAtObj SOURCE\r\nLookAt 1.25 -2.5 0.5\r\n'
                    b'Dist 0.25 1.5 10 2\r\n'
                    b'XClamp 1.5 -2.25\r\nYClamp 0.5 3.25\r\n'
                    b'HUDCenter -17.9\r\nHUDHeight 240.9\r\n'
                    b'Insts FrontInternalCock\r\nCockpit ON\r\nEND\r\n')
                plain = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('stopped at unimplemented call 0x000ea50c',
                              plain.stdout)
                # The next original caller loads \views\seq2.dat, resolves
                # camera names against views2.dat, then calls Aid.c's
                # ReadAidData(), which opens a distinct aid2.dat resource.
                seq = views.parent / 'seq2.dat'
                seq.write_bytes(
                    b'# synthetic_list\r\n'
                    b'Name primary\r\nName secondary\r\nON\r\n'
                    b'synthetic 1.5 2.25\r\nEND\r\n')
                continued = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('stopped at unimplemented call 0x000ea50c',
                              continued.stdout)
                aid = views.parent / 'aid2.dat'
                aid.write_bytes(
                    b'AID_HEADER\n' +
                    b''.join(f'row{i} {i + 130}\n'.encode() for i in range(27)) +
                    b'AID_SECOND_HEADER\n' +
                    b''.join(f'row{i} {i + 240}\n'.encode() for i in range(8)))
                aid_continued = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('stopped at unimplemented call 0x0000120e',
                              aid_continued.stdout)
                # The complete synthetic Aid.c layout contains seven
                # ordinary grids and two special grids; original code/data
                # supply the relationship literals and 27 special labels.
                aid_full = (
                    b'AID_HEADER\n' +
                    b''.join(f'row{i} {i + 130}\n'.encode() for i in range(27)) +
                    b'AID_SECOND_HEADER\n' +
                    b''.join(f'row{i} {i + 240}\n'.encode() for i in range(8)) +
                    b'FIRST_ASSOC_HEADER\nSECOND_ASSOC_HEADER\n' +
                    b''.join(
                        f'Group {i}\nOption 1\nRelation PARENT NONE\n'
                        f'FixedPoint {i} ~\nWeight 1\nName OBJ{i}\nEND\n'.encode()
                        for i in range(1, 8)
                    ) +
                    b'Special CRUISING\nSpecialGroup 1\nOption 1\n'
                    b'Relation CHILD TARGET\nFixedPoint 0.5 1\n'
                    b'Weight 2\nName SPECIAL_A\nEND DOGFIGHTING\n'
                    b'SpecialGroup 2\nOption 1\nRelation THREAT NONE\n'
                    b'FixedPoint -1.5 ~\nWeight 3\nName SPECIAL_B\nEND\n'
                )
                aid.write_bytes(aid_full)
                aid_complete = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('stopped at unimplemented call 0x00000628',
                              aid_complete.stdout)
                # Effects and speech share a digital driver. Music has
                # its own device, and the timer runs even without audio.
                for effects, speech, music, boundary in [
                    (1, 1, 1, '0x00106514'),
                    (1, 0, 0, '0x00106514'),
                    (0, 1, 0, '0x00106514'),
                    (0, 0, 1, '0x00097f90'),
                    (0, 0, 0, '0x000c3430'),
                ]:
                    options = (f'SOUNDFX={effects},127\r\nSPEECH={speech}\r\n'
                               f'MUSIC={music},127\r\n')
                    (Path(directory) / 'EF2000.CFG').write_bytes(options.encode('ascii'))
                    startup = subprocess.run([
                        str(executable), '--image', original,
                        '--data-dir', directory, '--probe-startup',
                        '--original-config',
                    ], capture_output=True, text=True, check=True)
                    self.assertIn('game main stopped at ' + boundary, startup.stdout)
                # By default the startup probe reads EF2000.CFG with all
                # sound switched off, without touching the file itself.
                sound_on = b'SOUNDFX=1,127\r\nSPEECH=1\r\nMUSIC=1,127\r\n'
                (Path(directory) / 'EF2000.CFG').write_bytes(sound_on)
                startup = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory,
                ], capture_output=True, text=True, check=True)
                self.assertIn('MUSIC, SOUNDFX and SPEECH off', startup.stdout)
                self.assertIn('game main stopped at 0x000c3430', startup.stdout)
                self.assertEqual((Path(directory) / 'EF2000.CFG').read_bytes(), sound_on)
                # With audio off, missing manifests are optional. Once a
                # manifest exists, its names and packed records must fit.
                shapes = Path(directory) / '3'
                shapes.mkdir()
                (shapes / 'short.3').write_bytes(b'RA\0\0')
                (shapes / 'plain.3').write_bytes(b'plain')
                manifest = Path(directory) / 'clump_3.txt'
                for contents, boundary in [
                    (b'missing\r\n', '0x000ea50c'),
                    (b'short\r\n', '0x000ea1a0'),
                    (b'x' * 78 + b'\r\n', '0x000ea270'),
                    (b'plain\r\r', '0x000ea270'),
                    (b'missing\n', '0x000c3430'),  # original counts CRs
                    (b'plain\r', '0x000c3430'),
                ]:
                    manifest.write_bytes(contents)
                    startup = subprocess.run([
                        str(executable), '--image', original,
                        '--data-dir', directory, '--probe-startup',
                    ], capture_output=True, text=True, check=True)
                    self.assertIn('game main stopped at ' + boundary, startup.stdout)
                self.assertIn('Clump clump_3.txt: 1 entries', startup.stderr)
                # The shipped file ends with the second group's last
                # object. The first group still requires the next key.
                for end, expected in [(b'END DOGFIGHTING', '0x00001a58'),
                                      (b'END\n', '0x00000628')]:
                    aid.write_bytes(aid_full.rsplit(end, 1)[0])
                    eof = subprocess.run([
                        str(executable), '--image', original,
                        '--data-dir', directory, '--probe-main',
                    ], capture_output=True, text=True, check=True)
                    self.assertIn('stopped at unimplemented call ' + expected,
                                  eof.stdout)
                views.write_bytes(b'JR\0\0\x08\0\0\0')
                packed = subprocess.run([
                    str(executable), '--image', original,
                    '--data-dir', directory, '--probe-main',
                ], capture_output=True, text=True, check=True)
                self.assertIn('stopped at unimplemented call 0x0009cd53',
                              packed.stdout)

    @unittest.skipUnless(shutil.which('gcc'), 'requires GCC')
    def test_guest_memory_and_x32_envelope(self):
        with tempfile.TemporaryDirectory() as directory:
            executable = Path(directory) / 'decomp-image-test'
            subprocess.run([
                'gcc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                '-DEF_DECOMP_NATIVE=1', '-fno-strict-aliasing', '-fwrapv',
                '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                '-I' + str(ROOT / 'decomp/include'),
                '-I' + str(ROOT / 'runtime'),
                str(ROOT / 'tests/decomp_image_test.c'),
                str(ROOT / 'decomp/src/glyph_draw.c'),
                str(ROOT / 'decomp/src/scanf.c'),
                str(ROOT / 'runtime/decomp_image.c'), '-lcrypto',
                '-o', str(executable),
            ], check=True, capture_output=True)
            subprocess.run([str(executable)], capture_output=True, check=True)

    @unittest.skipUnless(shutil.which('gcc'), 'requires GCC')
    def test_first_recovered_game_startup_stage(self):
        with tempfile.TemporaryDirectory() as directory:
            executable = Path(directory) / 'decomp-startup-test'
            build = subprocess.run([
                'gcc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                '-DEF_DECOMP_NATIVE=1', '-fno-strict-aliasing', '-fwrapv',
                '-ffunction-sections', '-fdata-sections',
                '-Wno-error=int-to-pointer-cast', '-Wno-error=parentheses',
                '-I' + str(ROOT / 'decomp/include'),
                '-I' + str(ROOT / 'runtime'),
                str(ROOT / 'tests/decomp_startup_test.c'),
                *self.objects,
                str(ROOT / 'runtime/decomp_image.c'),
                str(ROOT / 'runtime/decomp_startup.c'),
                str(ROOT / 'runtime/decomp_files.c'),
                str(ROOT / 'runtime/decomp_did.c'),
                '-lcrypto', '-Wl,--gc-sections', '-o', str(executable),
            ], capture_output=True, text=True)
            self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
            result = subprocess.run([str(executable)], capture_output=True)
            self.assertEqual(result.returncode, 0,
                             result.stdout.decode(errors='replace') +
                             result.stderr.decode(errors='replace'))
            self.assertIn(b'Memory: 60,415K', result.stdout)


if __name__ == '__main__':
    unittest.main()
