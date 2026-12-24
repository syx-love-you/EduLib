"""Run after building the program: python tests/test_cli.py"""
import csv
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
        self.assertTrue((self.root / "data/textbooks_10000.csv").is_file())
        self.assertTrue((self.root / "data/textbooks_100000.csv").is_file())
        self.assertIn("使用内存模拟数据集".encode(), result.stdout)
        with (self.root / "data/benchmark_results.csv").open(newline="", encoding="utf-8") as fp:
            rows = list(csv.DictReader(fp))
        self.assertEqual(len(rows), 24)
        self.assertEqual(len({(r["test"], r["scale"], r["method"]) for r in rows}), 24)

    def test_blocked_csv(self):
        (self.root / "data/benchmark_results.csv").mkdir()
        result = subprocess.run([str(self.exe), "--bench"], cwd=self.root,
                                capture_output=True, timeout=15)
        self.assertEqual(result.returncode, 1)
        self.assertNotIn("结果 CSV".encode(), result.stdout)


if __name__ == "__main__":
    unittest.main()
