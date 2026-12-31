"""Exercise interactive menu using a real POSIX pseudo-terminal (not piped I/O)."""
import csv
import errno
import os
from pathlib import Path
import select
import shutil
import subprocess
import tempfile
import time
import unittest

if os.name == 'posix':
    import pty
    import termios

PROMPT = '存在未保存的修改'
BOOK = '1|1|11|高数|测试作者|测试社|2020|10|5|0|'


@unittest.skipUnless(os.name == 'posix', 'POSIX pseudo-terminal required')
class InteractiveExitTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        (self.root / 'data').mkdir()
        self.exe = self.root / 'textbook_system'
        shutil.copy2(Path(__file__).resolve().parents[1] / self.exe.name, self.exe)

    def menu(self, commands):
        master, slave = pty.openpty()
        child = None
        try:
            flags = termios.tcgetattr(slave)
            flags[3] &= ~termios.ECHO
            termios.tcsetattr(slave, termios.TCSANOW, flags)
            child = subprocess.Popen([str(self.exe)], cwd=self.root,
                                     stdin=slave, stdout=slave, stderr=slave)
            os.close(slave)
            slave = None
            os.write(master, (commands.replace('|', '\n') + '\n').encode())
            output = bytearray()
            deadline = time.monotonic() + 15
            while time.monotonic() < deadline:
                if not select.select([master], [], [], 0.2)[0]:
                    continue
                try:
                    data = os.read(master, 65536)
                except OSError as err:
                    if err.errno == errno.EIO:
                        break
                    raise
                if not data:
                    break
                output.extend(data)
            text = output.decode('utf-8')
            self.assertEqual(child.wait(timeout=1), 0, text)
            self.assertIn('已退出系统', text)
            return text
        finally:
            os.close(master)
            if slave is not None:
                os.close(slave)
            if child is not None and child.poll() is None:
                child.kill()
                child.wait()

    def test_clean_or_failed_mutation(self):
        out = self.menu('1|2|missing|0|7|0')
        self.assertNotIn(PROMPT, out)
        self.assertFalse((self.root / 'data/sessions').exists())

    def test_import_return_and_save(self):
        sample = self.root / 'data/textbooks_1000.csv'
        sample.write_text('11,Test,A,P,2020,1,5\n', encoding='utf-8')
        out = self.menu('9||0|0|2|1|11|0|0|1')
        self.assertEqual(out.count(PROMPT), 2)
        self.assertIn('库存:5', out)
        folder, = (self.root / 'data/sessions').iterdir()
        with (folder / 'books.csv').open(encoding='utf-8', newline='') as fp:
            self.assertEqual(list(csv.reader(fp))[1][-1], '5')
        out = self.menu('11|1|9||0')
        self.assertIn('恢复成功', out)
        self.assertIn('重复 ISBN 1 条', out)
        self.assertNotIn(PROMPT, out)
        self.assertEqual(list((self.root / 'data/sessions').iterdir()), [folder])

    def test_failed_save_then_discard(self):
        blocked = self.root / 'data/sessions'
        blocked.write_text('keep', encoding='utf-8')
        out = self.menu(BOOK + '0|1|2|1|11|0|0|2')
        self.assertEqual(out.count(PROMPT), 2)
        self.assertIn('保存失败', out)
        self.assertIn('库存:5', out)
        self.assertEqual(blocked.read_text(), 'keep')

    def test_mutations_after_save(self):
        for edit in ('1|3|11|1|0|', '5|1|班级|11|1|0|',
                     '6|1|课程|秋|11|1|0|', '7|', '1|2|11|0|'):
            with self.subTest(edit=edit):
                root = self.root / 'data/sessions'
                out = self.menu(BOOK + '1|3|11|1|0|10|' + edit + '0|2')
                self.assertEqual(out.count(PROMPT), 1)
                self.assertIn('保存成功', out)
                before = {p: p.read_bytes() for p in root.rglob('*') if p.is_file()}
                self.menu('11|1|1|3|11|1|0|0|2')
                self.assertEqual({p: p.read_bytes() for p in root.rglob('*') if p.is_file()}, before)

    def test_manual_save_clears_dirty(self):
        out = self.menu(BOOK + '10|1|3|11|0|0|0')
        self.assertIn('库存调整失败', out)
        self.assertNotIn(PROMPT, out)


if __name__ == '__main__':
    unittest.main()
