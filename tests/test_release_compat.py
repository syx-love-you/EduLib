"""Smoke-test a known release and restore its synthetic snapshot in a candidate.

Pass executable paths; neither input installation is modified. The donor must
support v1.1.0-style sessions and ship the 1,000-record sample beside its binary.
"""
import argparse
import csv
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def run_cli(exe, commands):
    result = subprocess.run(
        [str(exe)], cwd=exe.parent, check=True, timeout=45,
        input=(commands.replace('|', '\n') + '\n0\n').encode('utf-8'),
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
    )
    return result.stdout.decode('utf-8')


def require(output, *expected):
    for text in expected:
        if text not in output:
            raise AssertionError(f'missing expected output: {text!r}\n{output}')


def files_snapshot(folder):
    return {p.relative_to(folder): p.read_bytes()
            for p in folder.rglob('*') if p.is_file()}


def verify_launcher(donor_path, candidate_path):
    if os.name != 'nt':
        return
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        outside = root / '其他 工作目录'
        outside.mkdir()
        for label, exe in [('donor', donor_path), ('candidate', candidate_path)]:
            package = root / (label + ' 完整解压')
            shutil.copytree(donor_path.parent, package)
            shutil.copy2(exe, package / donor_path.name)
            if exe == candidate_path:
                shutil.copy2(Path(__file__).resolve().parents[1] / "start.cmd", package / "start.cmd")
            before = files_snapshot(package)
            launcher = package / 'start.cmd'
            # cmd /s /c strips the outer pair of quotes; the inner pair
            # protects the complete batch path. No Explorer claim.
            command = f'"{os.environ["COMSPEC"]}" /d /s /c ""{launcher}""'
            result = subprocess.run(
                command, cwd=outside, check=True, timeout=45,
                input='9\n\n2\n1\n9787040269598\n0\n0\n\n'.encode('utf-8'),
                stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            )
            require(result.stdout.decode('utf-8', errors='replace'),
                    '成功 1000 条', '库存:787', '已退出系统')
            assert files_snapshot(package) == before
            assert not list(outside.iterdir())
            print(f'Packaged start.cmd ({label}): import from a different working directory passed')


def verify(donor_path, candidate_path):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        donor_root = root / '旧版 验证'
        candidate_root = root / '新版 验证'
        for target in (donor_root, candidate_root):
            (target / 'data').mkdir(parents=True)
        donor = donor_root / donor_path.name
        candidate = candidate_root / candidate_path.name
        shutil.copy2(donor_path, donor)
        shutil.copy2(candidate_path, candidate)
        sample = donor_path.parent / 'data/textbooks_1000.csv'
        shutil.copy2(sample, donor_root / 'data/textbooks_1000.csv')
        # Test the bundled release with its own sample; no compiler required.
        out = run_cli(donor, '9||2|1|9787040269598|0|5|1|测试班|9787040269598|2|2|0|2|1|9787040269598|0|7|2|1|9787040269598|0')
        require(out, '成功 1000 条', '库存:787', '库存:785', '库存已恢复为 787')
        assert out.count('库存:787') == 2
        print('Release binary: bundled CSV, issue and undo passed')
        # Fresh donor process. Only the following synthetic records enter the snapshot.
        out = run_cli(donor, '1|1|11|高数,"上"|测试作者|测试社|2020|10.50|5|0|'
                      '5|1|班级 A|11|2|1|班级 B|11|1|2|0|'
                      '6|1|数学 "甲"|秋|11|1|1|高数|春|11|2|2|1|0|7|10')
        require(out, '保存成功')
        session, = (donor_root / 'data/sessions').iterdir()
        with (session / 'books.csv').open(encoding='utf-8', newline='') as fp:
            assert list(csv.reader(fp))[1][-1] == '3'
        before = files_snapshot(session)
        target = candidate_root / 'data/sessions' / session.name
        shutil.copytree(session, target)
        out = run_cli(candidate, '11|1|5|4|0|6|4|1|0|2|1|11|0|10')
        require(out, '恢复成功', '队首请求：请求编号:2', '学号/班级:班级 B',
                '课程:数学 "甲"', '库存:3', '保存成功')
        assert files_snapshot(session) == before
        assert files_snapshot(target) == before
        print('Cross-version restore: stock, queue, course records and old snapshot passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--donor', type=Path, required=True)
    parser.add_argument('--candidate', type=Path, required=True)
    args = parser.parse_args()
    verify(args.donor.resolve(), args.candidate.resolve())
    verify_launcher(args.donor.resolve(), args.candidate.resolve())
