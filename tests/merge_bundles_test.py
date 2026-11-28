import json
import subprocess
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch

from tools.merge_bundles import merge


class BundleTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.output = self.root / 'combined.dusk'

    def bundle(self, filename, platform, metadata=b'{"id":"camera","version":"1"}', extra=None):
        path = self.root / filename
        with zipfile.ZipFile(path, 'w') as archive:
            archive.writestr('mod.json', metadata)
            extension = 'dll' if platform.startswith('windows') else 'so'
            archive.writestr(f'lib/{platform}/mod.{extension}', platform.encode())
            for name, data in (extra or {}).items():
                archive.writestr(name, data)
        return path

    def test_combines_platforms_and_embeds_verified_metadata(self):
        linux = self.bundle('linux.dusk', 'linux-x86_64')
        windows = self.bundle('windows.dusk', 'windows-amd64')

        def verify(command, check):
            self.assertTrue(check)
            self.assertEqual(command[1:4], ['modmeta', '--check', '--update-json'])
            self.assertEqual(len(command[5:]), 2)
            self.assertTrue(all(Path(module).is_file() for module in command[5:]))
            manifest = Path(command[4])
            data = json.loads(manifest.read_bytes())
            data['verified'] = True
            manifest.write_text(json.dumps(data))

        with patch('tools.merge_bundles.subprocess.run', side_effect=verify):
            platforms = merge([linux, windows], self.output, 'symgen')
            first = self.output.read_bytes()
            merge([linux, windows], self.output, 'symgen')
        self.assertEqual(first, self.output.read_bytes())
        self.assertEqual(platforms, {'linux-x86_64', 'windows-amd64'})
        with zipfile.ZipFile(self.output) as archive:
            self.assertEqual(archive.read('lib/linux-x86_64/mod.so'), b'linux-x86_64')
            self.assertEqual(archive.read('lib/windows-amd64/mod.dll'), b'windows-amd64')
            self.assertTrue(json.loads(archive.read('mod.json'))['verified'])

    def test_rejects_mismatched_versions(self):
        first = self.bundle('a.dusk', 'linux-x86_64')
        second = self.bundle('b.dusk', 'windows-amd64', b'{"id":"camera","version":"2"}')
        with self.assertRaisesRegex(ValueError, 'identical metadata'):
            merge([first, second], self.output, 'symgen')
        self.assertFalse(self.output.exists())

    def test_accepts_windows_line_endings_and_json_formatting(self):
        linux = self.bundle('linux.dusk', 'linux-x86_64',
                            b'{\n  "id": "camera", "version": "1"\n}\n')
        windows = self.bundle('windows.dusk', 'windows-amd64',
                              b'{\r\n  "version": "1",\r\n  "id": "camera"\r\n}\r\n')
        with patch('tools.merge_bundles.subprocess.run'):
            merge([linux, windows], self.output, 'symgen')
        with zipfile.ZipFile(self.output) as archive:
            self.assertEqual(json.loads(archive.read('mod.json')), {'id': 'camera', 'version': '1'})
            self.assertNotIn(b'\r', archive.read('mod.json'))

    def test_rejects_changed_shared_resources(self):
        linux = self.bundle('linux.dusk', 'linux-x86_64', extra={'res/icon.png': b'first'})
        windows = self.bundle('windows.dusk', 'windows-amd64', extra={'res/icon.png': b'second'})
        with self.assertRaisesRegex(ValueError, 'res/icon.png'):
            merge([linux, windows], self.output, 'symgen')

    def test_rejects_duplicate_platform(self):
        first = self.bundle('a.dusk', 'linux-x86_64')
        second = self.bundle('b.dusk', 'linux-x86_64')
        with self.assertRaisesRegex(ValueError, 'duplicate platform'):
            merge([first, second], self.output, 'symgen')

    def test_rejects_unsafe_entries(self):
        for name in ['../escape', '/absolute', 'lib/../escape', 'C:/escape', 'lib\\escape']:
            with self.subTest(name=name):
                source = self.bundle('unsafe.dusk', 'linux-x86_64', extra={name: b'bad'})
                with self.assertRaisesRegex(ValueError, 'Unsafe entry'):
                    merge([source], self.output, 'symgen')

    def test_requires_exactly_one_main_library(self):
        source = self.bundle('ambiguous.dusk', 'linux-x86_64',
                             extra={'lib/linux-x86_64/mod.dll': b'bad'})
        with self.assertRaisesRegex(ValueError, 'Expected one mod library'):
            merge([source], self.output, 'symgen')

    def test_verifier_failure_prevents_package_output(self):
        source = self.bundle('linux.dusk', 'linux-x86_64')
        with patch('tools.merge_bundles.subprocess.run',
                   side_effect=subprocess.CalledProcessError(1, 'symgen')):
            with self.assertRaises(subprocess.CalledProcessError):
                merge([source], self.output, 'symgen')
        self.assertFalse(self.output.exists())


if __name__ == '__main__':
    unittest.main()
