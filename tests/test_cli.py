"""Run after building the program: python tests/test_cli.py"""
import csv
import math
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class MenuTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        (self.root / "data").mkdir()
        name = "textbook_system.exe" if os.name == "nt" else "textbook_system"
        self.exe = self.root / name
        shutil.copy(Path(__file__).resolve().parents[1] / name, self.exe)

    def menu(self, commands):
        result = subprocess.run(
            [str(self.exe)], cwd=self.root, check=True, timeout=15,
            input=(commands.replace("|", "\n") + "\n0\n").encode(),
            stdout=subprocess.PIPE,
        )
        return result.stdout.decode()

    def test_delete(self):
        book = "1|1|11|高数|张三|甲社|2020|10|5|0|"
        other = book.replace("11", "22")
        new = book.replace("|5|", "|99|")
        remove = "1|2|11|0|"
        for edit in ("1|3|11|1|0|", "5|1|A|11|2|2|0|"):
            with self.subTest(edit=edit):
                out = self.menu(book + edit + remove + new + "7|5|4|0|2|1|11|0")
                self.assertIn("库存:99", out)
                self.assertIn("领用队列为空", out)
        out = self.menu(book + other + "1|3|22|2|3|11|1|0|" + remove + "7|2|1|22|0")
        self.assertIn("库存:5", out)
        out = self.menu(book + "6|1|课程|秋|11|2|2|1|0|" + remove + "7|6|4|1|0")
        self.assertIn("选用记录不存在", out)

    def test_import(self):
        for prefix, failures in [
            ("\ufeffisbn,title,author,publisher,year,price,stock\n", 0),
            ("broken\n", 1),
            ("12,   ,A,P,2020,1,1\n", 1),
        ]:
            with self.subTest(prefix=prefix):
                (self.root / "中文.csv").write_bytes((prefix + "11,A,B,C,2020,1,1\n").encode())
                self.assertIn(f"成功 1 条，跳过/失败 {failures} 条", self.menu("9|中文.csv"))

    def test_benchmark_preserves_existing_dataset(self):
        dataset = self.root / "data/textbooks_1000.csv"
        original = b"isbn,title,author,publisher,year,price,stock\n11,Test,A,P,2020,1,4\n"
        dataset.write_bytes(original)
        result = subprocess.run([str(self.exe), "--bench"], cwd=self.root,
                                capture_output=True, timeout=240)
        self.assertEqual(result.returncode, 0, result.stderr.decode(errors="replace"))
        self.assertEqual(dataset.read_bytes(), original)
        self.assertFalse((self.root / "data/textbooks_10000.csv").exists())
        self.assertFalse((self.root / "data/textbooks_100000.csv").exists())
        self.assertIn("原文件不变".encode(), result.stdout)
        with (self.root / "data/benchmark_results.csv").open(newline="", encoding="utf-8") as fp:
            rows = list(csv.DictReader(fp))
        self.assertEqual(len(rows), 24)
        self.assertEqual(len({(r["test"], r["scale"], r["method"]) for r in rows}), 24)
        for row in rows:
            self.assertTrue(math.isfinite(float(row["avg_ms"])) and float(row["avg_ms"]) >= 0)
        self.assertEqual(len(list((self.root / "report").glob("*.svg"))), 4)

    def test_blocked_csv(self):
        (self.root / "data/benchmark_results.csv").mkdir()
        result = subprocess.run([str(self.exe), "--bench"], cwd=self.root,
                                capture_output=True, timeout=15)
        self.assertEqual(result.returncode, 1)
        self.assertNotIn("结果 CSV".encode(), result.stdout)


    def test_csv_details(self):
        path = self.root / '带 空格.csv'
        path.write_text('11,"A,B","作""者",甲社,2026,12,3\n'
                        '11,重复,A,B,2026,2,1\n'
                        '12,"未闭合,A,B,2026,2,1\n'
                        '13,A,B,C,2026,3,1,2\n'
                        '14,A,B,C,2026,3,0\n', encoding="utf-8")
        out = self.menu('9|"带 空格.csv"|2|1|11|0')
        for text in ('成功 2 条', '重复 ISBN 1 条', '错误 2 条', '第 3 行', '第 4 行',
                     '书名:A,B', '作者:作"者'):
            self.assertIn(text, out)

    def test_round_trip(self):
        out = self.menu('1|1|11|高数,"上"|张三|甲社|2020|10.50|5|0|'
                        '5|1|班级 A|11|2|1|班级 B|11|1|2|0|'
                        '6|1|数学 "甲"|秋|11|1|1|高数|春|11|2|2|1|0|7|10')
        self.assertIn('保存成功', out)
        folder, = (self.root / 'data/sessions').iterdir()
        with (folder / 'books.csv').open(encoding='utf8', newline='') as f:
            self.assertEqual(list(csv.reader(f))[1], ['11','高数,"上"','张三','甲社','2020','10.50','3'])
        restored = self.menu('11|1|7|5|4|1|C|11|2|0|6|4|1|1|D|冬|11|1|0|'
                             '2|2|高|3|张|4|甲社|5|2020|2020|6|10|11|0|4|4')
        for text in ('恢复成功', '没有可撤销', '队首请求：请求编号:2', '学号/班级:班级 B',
                     '课程:数学 "甲"', '入队成功：请求编号 3', '新增选用成功：记录编号 3'):
            self.assertIn(text, restored)
        self.assertEqual(restored.count('库存:3'), 6)
        self.assertIn('书名:高数,"上"', self.menu(f'9|{folder / "books.csv"}|2|1|11|0'))

    def test_restore_protects_current_catalog(self):
        add = '1|1|11|A|B|C|2020|3|7|0|'
        self.menu(add + '5|1|班级|11|1|0|10')
        folder, = (self.root / 'data/sessions').iterdir()
        state = folder / 'state.txt'
        original = state.read_bytes()
        self.assertIn('已取消恢复', self.menu(add + '11|1|no'))
        for damaged in (original.replace(b'Q,1,11,', b'Q,1,99,'),
                        original.split(b'END')[0], original + b'x'):
            state.write_bytes(damaged)
            out = self.menu(add + '1|3|11|1|0|11|1|YES|2|1|11|0|7')
            self.assertIn('恢复失败', out)
            self.assertIn('库存:8', out)
            self.assertIn('库存恢复为 7', out)

    def test_versions(self):
        self.menu('1|1|11|A|B|C|2020|3|7|0|10')
        self.menu('11|1|1|3|11|1|0|10')
        self.assertIn('库存:8', self.menu('11|1|2|1|11|0'))
        self.assertIn('库存:7', self.menu('11|2|2|1|11|0'))

    def test_corrupt_plot_keeps_chart(self):
        report = self.root / "report"
        report.mkdir()
        chart = report / "curve_hash_vs_linear.svg"
        chart.write_bytes(b'previous')
        results = self.root / 'data/benchmark_results.csv'
        results.write_text("test,scale,method,avg_ms,space_bytes\nhash_lookup,1000,hash,1xyz,0\n")
        result = subprocess.run([str(self.exe), '--plot'], cwd=self.root,
                                capture_output=True, timeout=10)
        self.assertEqual(result.returncode, 1)
        self.assertIn('第 2 行'.encode(), result.stderr)
        self.assertEqual(chart.read_bytes(), b'previous')


if __name__ == "__main__":
    unittest.main()
