import os
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import unittest

BINARY = Path(sys.argv.pop(1)).resolve() if len(sys.argv) > 1 else Path('./huffman').resolve()


class ArchiverTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.source = self.root / 'input file'
        self.packed = self.root / 'archive.bin'
        self.restored = self.root / 'restored'

    def run_cli(self, *args, ok=True):
        env = dict(os.environ, ASAN_OPTIONS='detect_leaks=' + str(int(sys.platform == 'linux')),
                   UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1')
        result = subprocess.run([str(BINARY), *map(str, args)], capture_output=True, env=env, timeout=30)
        self.assertNotIn(b'Sanitizer', result.stderr)
        self.assertNotIn(b'runtime error:', result.stderr)
        if ok:
            self.assertEqual(result.returncode, 0, result.stderr.decode(errors='replace'))
            self.assertEqual(result.stderr, b'')
        else:
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(result.stdout, b'')
            self.assertTrue(result.stderr)
        return result.stdout

    def test_round_trip_and_statistics(self):
        rng = random.Random(123)
        cases = [b'', b'\0', b'A' * 10001, bytes(range(256)) * 8,
                 'Привет, Хаффман!\n'.encode() * 200, b'A' * 100000 + b'BCDE', rng.randbytes(300000)]
        for data in cases:
            with self.subTest(size=len(data)):
                self.source.write_bytes(data)
                stats = list(map(int, self.run_cli('-a', '-f', self.source, '-o', self.packed).splitlines()))
                self.assertEqual(len(stats), 3)
                self.assertEqual(stats[0], len(data))
                self.assertEqual(stats[2], 6 + 9 * len(set(data)))
                self.assertEqual(sum(stats[1:]), self.packed.stat().st_size)
                decoded = list(map(int, self.run_cli('-d', '-f', self.packed, '-o', self.restored).splitlines()))
                self.assertEqual(decoded, [stats[1], stats[0], stats[2]])
                self.assertEqual(self.restored.read_bytes(), data)
                if data and len(set(data)) == 1:
                    self.assertEqual(stats[1], (len(data) + 7) // 8)

    def test_known_archive_and_long_flags(self):
        self.source.write_bytes(b'ABBA')
        self.run_cli('--archive', '--file', self.source, '--output', self.packed)
        expected = b'HUF1\0\2A' + (2).to_bytes(8, 'big') + b'B' + (2).to_bytes(8, 'big') + b'\x60'
        self.assertEqual(self.packed.read_bytes(), expected)
        self.run_cli('--dearchive', '--file', self.packed, '--output', self.restored)
        self.assertEqual(self.restored.read_bytes(), b'ABBA')

    def test_bad_arguments(self):
        for args in [[], ['-a'], ['-a', '-d'], ['-x'], ['file'], ['-f'],
                     ['-a', '-f', 'x'], ['-d', '-o', 'x'], ['-a', '-a'],
                     ['-a', '-f', 'x', '-f', 'y', '-o', 'z'],
                     ['-a', '-f', 'x', '-o', 'y', '-o', 'z'], ['-a', '-f', '', '-o', 'y']]:
            with self.subTest(args=args):
                self.run_cli(*args, ok=False)
        for flag in ['-h', '--help']:
            self.assertIn(b'Usage:', self.run_cli(flag))

    def test_bad_archives_preserve_output(self):
        self.source.write_bytes(b'ABBA')
        self.run_cli('-a', '-f', self.source, '-o', self.packed)
        valid = self.packed.read_bytes()
        cases = [valid[:i] for i in range(len(valid))]
        cases += [b'garbage', b'HUF1\x01\x01', b'HUF1\0\0\0', valid + b'\0',
                  valid[:-1] + b'\x61', valid[:-1] + b'\0', b'HUF1\0\1A' + bytes(8),
                  b'HUF1\0\2A' + (1).to_bytes(8, 'big') + b'A' + (1).to_bytes(8, 'big'),
                  b'HUF1\0\2A' + (2**64 - 1).to_bytes(8, 'big') + b'B' + (1).to_bytes(8, 'big'),
                  b'HUF1\0\1A' + (100).to_bytes(8, 'big') + b'\0']
        for data in cases:
            with self.subTest(data=data):
                self.packed.write_bytes(data)
                self.restored.write_bytes(b'keep')
                self.run_cli('-d', '-f', self.packed, '-o', self.restored, ok=False)
                self.assertEqual(self.restored.read_bytes(), b'keep')

    def test_in_place_and_alias(self):
        data = b'one two three\0' * 100
        self.source.write_bytes(data)
        self.run_cli('-a', '-f', self.source, '-o', self.source)
        self.run_cli('-d', '-f', self.source, '-o', self.source)
        self.assertEqual(self.source.read_bytes(), data)
        alias = self.root / 'alias'
        alias.symlink_to(self.source)
        self.run_cli('-a', '-f', self.source, '-o', alias)
        self.run_cli('-d', '-f', alias, '-o', self.source)
        self.assertEqual(self.source.read_bytes(), data)

    def test_io_errors(self):
        self.run_cli('-a', '-f', self.source, '-o', self.packed, ok=False)
        self.source.write_bytes(b'abc')
        self.run_cli('-a', '-f', self.source, '-o', self.root, ok=False)
        self.run_cli('-a', '-f', self.root, '-o', self.packed, ok=False)
        if Path('/dev/full').exists():
            self.run_cli('-a', '-f', self.source, '-o', '/dev/full', ok=False)


if __name__ == '__main__':
    unittest.main()
