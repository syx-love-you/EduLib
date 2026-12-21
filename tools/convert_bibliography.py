#!/usr/bin/env python3
"""Convert the publisher bibliography workbook into system CSV datasets.

Source: 出版社书目文件包(1).zip / 八大出版社书目获取汇总.xlsx
Outputs:
  data/textbooks_real.csv    all unique real bibliographic records
  data/textbooks_1000.csv    1000-record real sample
  data/textbooks_10000.csv   10000-record real sample
  data/textbooks_100000.csv  100000 records (real + deterministic extension)
"""

import io
import os
import random
import re
import sys
import xml.etree.ElementTree as ET
import zipfile
from decimal import Decimal, InvalidOperation

NS = {"m": "http://schemas.openxmlformats.org/spreadsheetml/2006/main"}
ZIP_PATH = sys.argv[1] if len(sys.argv) > 1 else "出版社书目文件包(1).zip"
OUT_DIR = sys.argv[2] if len(sys.argv) > 2 else "data"
WORKBOOK_NAME = "八大出版社书目获取汇总.xlsx"

MIN_YEAR = 1900
MAX_YEAR = 2100
MAX_PRICE_CENTS = 100000 * 100
MAX_TITLE_BYTES = 255
MAX_AUTHOR_BYTES = 127
MAX_PUBLISHER_BYTES = 127


def cell_value(cell, shared_strings):
    cell_type = cell.attrib.get("t")
    if cell_type == "inlineStr":
        return "".join(t.text or "" for t in cell.findall(".//m:t", NS))
    if cell_type == "s":
        value = cell.find("m:v", NS)
        if value is None or value.text is None:
            return ""
        idx = int(value.text)
        return shared_strings[idx] if idx < len(shared_strings) else ""
    value = cell.find("m:v", NS)
    if value is not None:
        return value.text or ""
    inline = cell.find("m:is", NS)
    if inline is not None:
        return "".join(t.text or "" for t in inline.findall(".//m:t", NS))
    return ""


def read_xlsx_bytes(data):
    with zipfile.ZipFile(data) as zf:
        shared = []
        if "xl/sharedStrings.xml" in zf.namelist():
            root = ET.fromstring(zf.read("xl/sharedStrings.xml"))
            for si in root.findall("m:si", NS):
                shared.append(
                    "".join(t.text or "" for t in si.findall(".//m:t", NS))
                )
        workbook = ET.fromstring(zf.read("xl/workbook.xml"))
        rels = ET.fromstring(zf.read("xl/_rels/workbook.xml.rels"))
        rel_map = {}
        for rel in rels:
            rel_map[rel.attrib["Id"]] = rel.attrib["Target"]
        sheets = {}
        for sheet in workbook.findall(".//m:sheet", NS):
            name = sheet.attrib["name"]
            rid = sheet.attrib[
                "{http://schemas.openxmlformats.org/officeDocument/2006/relationships}id"
            ]
            target = rel_map[rid]
            if target.startswith("/"):
                target = target.lstrip("/")
            elif not target.startswith("xl/"):
                target = "xl/" + target
            sheet_root = ET.fromstring(zf.read(target))
            rows = []
            for row in sheet_root.findall(".//m:sheetData/m:row", NS):
                rows.append([cell_value(c, shared) for c in row.findall("m:c", NS)])
            sheets[name] = rows
        return sheets


def sanitize_text(raw, max_bytes):
    text = raw.replace("\r", " ").replace("\n", " ").replace("\t", " ")
    text = re.sub(r"\s+", " ", text)
    text = text.replace(",", "，").strip()
    encoded = text.encode("utf-8")
    if len(encoded) > max_bytes:
        text = encoded[:max_bytes].decode("utf-8", "ignore")
    return text.strip()


def normalize_isbn(raw):
    chunks = re.split(r"[\n\r,;，；、]+", raw)
    for chunk in chunks:
        cleaned = re.sub(r"[^0-9Xx]", "", chunk).upper()
        if len(cleaned) == 13 and cleaned.isdigit():
            return cleaned
        if len(cleaned) == 10 and re.fullmatch(r"\d{9}[\dX]", cleaned):
            return cleaned
    return None


def parse_year(raw):
    match = re.search(r"(19\d{2}|20\d{2}|21\d{2})", raw or "")
    if not match:
        return None
    year = int(match.group(1))
    if MIN_YEAR <= year <= MAX_YEAR:
        return year
    return None


def parse_price_cents(raw):
    match = re.search(r"\d+(?:\.\d+)?", (raw or "").replace(",", ""))
    if not match:
        return None
    try:
        value = Decimal(match.group(0))
    except InvalidOperation:
        return None
    cents = int((value * 100).to_integral_value())
    if cents <= 0 or cents > MAX_PRICE_CENTS:
        return None
    return cents


def fnv1a64(text):
    value = 0xCBF29CE484222325
    for byte in text.encode("utf-8"):
        value ^= byte
        value = (value * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return value


def row_map(header, row):
    return {
        name: row[idx] if idx < len(row) else ""
        for idx, name in enumerate(header)
    }


def collect_records(sheets):
    records = []
    seen = set()

    if "高教社2016年及以后教材" in sheets:
        rows = sheets["高教社2016年及以后教材"]
        if rows:
            header = rows[0]
            for row in rows[1:]:
                item = row_map(header, row)
                isbn = normalize_isbn(item.get("书号(ISBN)", ""))
                if not isbn or isbn in seen:
                    continue
                title = sanitize_text(item.get("书名", ""), MAX_TITLE_BYTES)
                if not title:
                    continue
                author = sanitize_text(item.get("著译者", ""), MAX_AUTHOR_BYTES)
                if not author:
                    author = "佚名"
                year = parse_year(item.get("出版日期", ""))
                if year is None:
                    year = 2024
                price_cents = parse_price_cents(item.get("估定价", ""))
                if price_cents is None:
                    price_cents = 2000 + fnv1a64(isbn) % 13000
                stock = fnv1a64(isbn) % 10000
                seen.add(isbn)
                records.append(
                    {
                        "isbn": isbn,
                        "title": title,
                        "author": author,
                        "publisher": "高等教育出版社",
                        "year": year,
                        "price_cents": price_cents,
                        "stock": stock,
                    }
                )

    if "机工社书单汇总" in sheets:
        rows = sheets["机工社书单汇总"]
        if rows:
            header = rows[0]
            for row in rows[1:]:
                item = row_map(header, row)
                isbn = normalize_isbn(item.get("ISBN", ""))
                if not isbn or isbn in seen:
                    continue
                title = sanitize_text(item.get("书名", ""), MAX_TITLE_BYTES)
                if not title:
                    continue
                author = sanitize_text(item.get("作者", ""), MAX_AUTHOR_BYTES)
                if not author:
                    author = "佚名"
                year = parse_year(item.get("出版日期", ""))
                if year is None:
                    year = 2024
                price_cents = parse_price_cents(item.get("定价", ""))
                if price_cents is None:
                    price_cents = 2000 + fnv1a64(isbn) % 13000
                stock = fnv1a64(isbn) % 10000
                seen.add(isbn)
                records.append(
                    {
                        "isbn": isbn,
                        "title": title,
                        "author": author,
                        "publisher": "机械工业出版社",
                        "year": year,
                        "price_cents": price_cents,
                        "stock": stock,
                    }
                )
    return records


def format_price(cents):
    return f"{cents // 100}.{cents % 100:02d}"


def write_csv(path, records):
    with open(path, "w", encoding="utf-8", newline="\n") as fp:
        fp.write("isbn,title,author,publisher,year,price,stock\n")
        for rec in records:
            fields = [
                rec["isbn"],
                rec["title"],
                rec["author"],
                rec["publisher"],
                str(rec["year"]),
                format_price(rec["price_cents"]),
                str(rec["stock"]),
            ]
            fp.write(",".join(fields) + "\n")


def make_sample(records, count, seed):
    pool = list(records)
    rng = random.Random(seed)
    rng.shuffle(pool)
    if count <= len(pool):
        return sorted(pool[:count], key=lambda r: r["isbn"])
    used = {r["isbn"] for r in pool}
    rng = random.Random(seed + 1)
    publishers = sorted({r["publisher"] for r in records}) or ["高等教育出版社"]
    extra_index = 1
    while len(pool) < count:
        isbn = f"9789{extra_index:09d}"
        extra_index += 1
        if isbn in used:
            continue
        used.add(isbn)
        base = records[rng.randrange(len(records))]
        title = sanitize_text(base["title"], 225)
        edition = 1 + rng.randrange(12)
        suffix = f"（第{edition}版）"
        title = sanitize_text(title + suffix, MAX_TITLE_BYTES)
        rec = {
            "isbn": isbn,
            "title": title,
            "author": base["author"],
            "publisher": publishers[rng.randrange(len(publishers))],
            "year": 2016 + rng.randrange(12),
            "price_cents": 2000 + rng.randrange(15000),
            "stock": rng.randrange(10000),
        }
        pool.append(rec)
    return sorted(pool[:count], key=lambda r: r["isbn"])


def main():
    if not os.path.exists(ZIP_PATH):
        raise SystemExit(f"找不到压缩包：{ZIP_PATH}")
    with zipfile.ZipFile(ZIP_PATH) as outer:
        if WORKBOOK_NAME not in outer.namelist():
            raise SystemExit(f"压缩包内缺少 {WORKBOOK_NAME}")
        workbook_bytes = outer.read(WORKBOOK_NAME)
        sheets = read_xlsx_bytes(io.BytesIO(workbook_bytes))

    records = collect_records(sheets)
    if not records:
        raise SystemExit("未提取到有效书目记录")

    os.makedirs(OUT_DIR, exist_ok=True)
    real_path = os.path.join(OUT_DIR, "textbooks_real.csv")
    write_csv(real_path, records)

    outputs = [(real_path, len(records))]
    for count, filename in [(1000, "textbooks_1000.csv"),
                            (10000, "textbooks_10000.csv"),
                            (100000, "textbooks_100000.csv")]:
        sample = make_sample(records, count, 20261215 + count)
        out_path = os.path.join(OUT_DIR, filename)
        write_csv(out_path, sample)
        outputs.append((out_path, count))

    publishers = {}
    years = []
    prices = []
    stocks = []
    for rec in records:
        publishers[rec["publisher"]] = publishers.get(rec["publisher"], 0) + 1
        years.append(rec["year"])
        prices.append(rec["price_cents"])
        stocks.append(rec["stock"])
    print(f"真实书目去重后有效记录：{len(records)} 条")
    print(f"出版社分布：{publishers}")
    print(f"出版年份范围：{min(years)} - {max(years)}")
    print(
        f"价格范围：{format_price(min(prices))} - {format_price(max(prices))} 元"
    )
    print(f"库存量范围：{min(stocks)} - {max(stocks)}")
    for path, count in outputs:
        print(f"已生成 {path}：{count} 条")


if __name__ == "__main__":
    main()
