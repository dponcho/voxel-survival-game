"""Verify the distribution wrapper and run it on Windows without any game process."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools/qa'))
import hd620_package as package


class PackageTests(unittest.TestCase):
    def test_changed_or_added_files_are_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            player = Path(tmp)/'original.zip'
            with zipfile.ZipFile(player, 'w') as z:
                for name in ('Cairn.exe', 'Cairn.pck', 'LICENSES/NOTICE.txt'):
                    z.writestr(name, name.encode())
            folder = Path(tmp)/'output'
            package.extract(player, folder/'Player')
            for name in package.WRAPPERS:
                (folder/name).write_bytes(package.wrapper(name))
            self.assertEqual(package.compare(folder, player)['files'], 5)
            for name in ('extra.txt', package.LAUNCHER, 'Player/Cairn.pck', 'Player/LICENSES/NOTICE.txt'):
                path = folder/name
                original = path.read_bytes() if path.is_file() else None
                path.write_bytes(b'different')
                with self.assertRaisesRegex(RuntimeError, 'contents changed'):
                    package.compare(folder, player)
                if original is None:
                    path.unlink()
                else:
                    path.write_bytes(original)

    def test_launcher_keeps_rendering_and_single_prepared_workload(self):
        script = package.wrapper(package.LAUNCHER)
        self.assertNotIn(b'\n', script.replace(b'\r\n', b''))
        self.assertEqual(script.count(b'"Player\\Cairn.exe" -- '), 1)
        self.assertIn(b'-- --full-height-check --workers=1 --directional-preparation "--m1-report-root=', script)
        for flag in (b'--headless', b'--operation-route', b'--benchmark-mode', b'--shipping'):
            self.assertNotIn(flag, script)


@unittest.skipUnless(sys.platform == 'win32', 'Requires Windows cmd.exe and PowerShell')
class WindowsLauncherTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.tmp.cleanup)
        cls.stub = Path(cls.tmp.name)/'stub.exe'
        csc = Path(os.environ['SystemRoot'])/'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
        source = package.ROOT/'tests/fixtures/hd620_launcher_stub.cs'
        subprocess.run([csc, '/nologo', '/target:winexe', '/out:'+str(cls.stub), source],
                       check=True, timeout=45)

    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix='Cairn test & (1)! café ')
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        (self.root/'Player').mkdir()
        shutil.copyfile(self.stub, self.root/'Player/Cairn.exe')
        (self.root/'Player/Cairn.pck').touch()
        (self.root/package.LAUNCHER).write_bytes(package.wrapper(package.LAUNCHER))
        self.archive = self.root/'Cairn-Report.zip'

    def invoke(self, expected):
        p = subprocess.run([os.environ['COMSPEC'], '/d', '/c', package.LAUNCHER],
                           cwd=self.root, input=b'\r\n', capture_output=True, timeout=45)
        if expected in (0, 1):
            received = (self.root/'received.txt').read_text(encoding='utf-8-sig').splitlines()
            working = (self.root/'working-directory.txt').read_text(encoding='utf-8-sig')
            print('Windows GUI fixture', repr(received), 'cwd', repr(working), flush=True)
            self.assertEqual(received[:4], ['--', '--full-height-check', '--workers=1', '--directional-preparation'])
            self.assertEqual(len(received), 5)
            self.assertTrue(received[4].startswith('--m1-report-root='))
            arg = Path(received[4].split('=', 1)[1])
            self.assertTrue(arg.is_absolute() and arg.samefile(self.root/'Reports'))
            self.assertTrue(Path(working).samefile(self.root))
        self.assertEqual(p.returncode, expected, (p.stdout, p.stderr))

    def check_zip(self, code):
        with zipfile.ZipFile(self.archive) as archive:
            files = {i.filename.replace('\\', '/'): archive.read(i) for i in archive.infolist()}
        expected = {'M1-sample/empty.jsonl': b'', 'M1-sample/frames.csv': b'frame\r\n1\r\n',
                    'exit-code.txt': (str(code)+'\r\n').encode()}
        if not code:
            expected['M1-sample/report-finalization.json'] = b'{}'
        self.assertEqual(files, expected)

    def test_complete_waits_for_gui_and_never_overwrites(self):
        self.invoke(0)
        self.check_zip(0)
        before = self.archive.read_bytes()
        self.invoke(2)
        self.assertEqual(before, self.archive.read_bytes())
        self.archive.unlink()
        self.invoke(2)
        self.assertFalse(self.archive.exists())

    def test_partial_exit_retains_available_files(self):
        (self.root/'partial').touch()
        self.invoke(1)
        self.check_zip(1)

    def test_unsupported_path_cannot_start_game(self):
        new = self.root/'has=equals'
        new.mkdir()
        for name in ('Player', package.LAUNCHER):
            shutil.move(str(self.root/name), new)
        self.root = new
        self.invoke(3)
        self.assertFalse((self.root/'Reports').exists())
