#!/usr/bin/env python3
"""Read data/benchmark_results.csv and draw four SVG comparison curves."""

import csv
import os
from xml.sax.saxutils import escape

CSV_PATH = os.environ.get("BENCH_CSV", "data/benchmark_results.csv")
OUT_DIR = os.environ.get("BENCH_OUT_DIR", "report")

CONFIGS = [
    (
        "hash_lookup",
        "哈希检索与线性检索耗时对比",
        [("hash", "哈希检索"), ("linear", "线性检索")],
        "curve_hash_vs_linear.svg",
    ),
    (
        "trie_prefix",
        "Trie 前缀检索与线性匹配耗时对比",
        [("trie", "Trie 前缀检索"), ("linear", "线性匹配")],
        "curve_trie_vs_linear.svg",
    ),
    (
        "topn_price",
        "按价格 Top-N（堆）与全排序耗时对比",
        [("heap_topn", "堆 Top-N"), ("full_sort", "全排序")],
        "curve_topn_vs_sort.svg",
    ),
    (
        "stock_threshold",
        "库存阈值筛选（AVL）与线性遍历耗时对比",
        [("avl_filter", "AVL 阈值筛选"), ("linear_scan", "线性遍历")],
        "curve_stock_filter_vs_scan.svg",
    ),
]

COLORS = ["#2563eb", "#ea580c", "#059669", "#7c3aed"]
SCALE_LABELS = {1000: "1千", 10000: "1万", 100000: "10万"}


def load_rows(path):
    rows = []
    with open(path, newline="", encoding="utf-8") as fp:
        reader = csv.DictReader(fp)
        for row in reader:
            rows.append(
                {
                    "test": row["test"],
                    "scale": int(row["scale"]),
                    "method": row["method"],
                    "avg_ms": float(row["avg_ms"]),
                    "space_bytes": int(row["space_bytes"]),
                }
            )
    return rows


def fmt_ms(value):
    if value >= 100:
        return f"{value:.0f}"
    if value >= 10:
        return f"{value:.1f}"
    if value >= 1:
        return f"{value:.2f}"
    return f"{value:.3f}"


def fmt_label(value):
    if abs(value) >= 100:
        return f"{value:.0f}"
    if abs(value) >= 1:
        return f"{value:.2f}"
    return f"{value:.4f}"


def draw_chart(title, scales, series, out_path):
    width, height = 760, 470
    left, right, top, bottom = 88, 36, 64, 70
    plot_w = width - left - right
    plot_h = height - top - bottom

    max_val = 0.0
    for _, values in series:
        for value in values:
            if value > max_val:
                max_val = value
    if max_val <= 0:
        max_val = 1.0
    y_max = max_val * 1.15

    count = len(scales)

    def x_pos(index):
        if count <= 1:
            return left + plot_w / 2
        pad = 52
        return left + pad + (plot_w - 2 * pad) * index / (count - 1)

    def y_pos(value):
        return top + plot_h - (value / y_max) * plot_h

    parts = []
    parts.append(
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" '
        f'height="{height}" viewBox="0 0 {width} {height}">'
    )
    parts.append("<style>")
    parts.append(
        "text { font-family: 'Microsoft YaHei', 'SimHei', "
        "'Noto Sans CJK SC', 'WenQuanYi Micro Hei', sans-serif; fill: #1f2937; }"
    )
    parts.append(".title { font-size: 20px; font-weight: bold; }")
    parts.append(".axis-label { font-size: 14px; }")
    parts.append(".tick-label { font-size: 12px; fill: #4b5563; }")
    parts.append(".legend-text { font-size: 13px; }")
    parts.append(".point-value { font-size: 11px; }")
    parts.append("</style>")
    parts.append(f'<rect width="{width}" height="{height}" fill="#ffffff"/>')
    parts.append(
        f'<text class="title" x="{width / 2}" y="34" '
        f'text-anchor="middle">{escape(title)}</text>'
    )

    ticks = 5
    for i in range(ticks + 1):
        val = y_max * i / ticks
        y = y_pos(val)
        parts.append(
            f'<line x1="{left}" y1="{y:.1f}" x2="{left + plot_w}" '
            f'y2="{y:.1f}" stroke="#e5e7eb" stroke-width="1"/>'
        )
        parts.append(
            f'<text class="tick-label" x="{left - 10}" y="{y + 4:.1f}" '
            f'text-anchor="end">{escape(fmt_label(val))}</text>'
        )

    parts.append(
        f'<line x1="{left}" y1="{top}" x2="{left}" y2="{top + plot_h}" '
        f'stroke="#374151" stroke-width="1.5"/>'
    )
    parts.append(
        f'<line x1="{left}" y1="{top + plot_h}" x2="{left + plot_w}" '
        f'y2="{top + plot_h}" stroke="#374151" stroke-width="1.5"/>'
    )

    parts.append(
        f'<text class="axis-label" x="{left + plot_w / 2}" '
        f'y="{height - 20}" text-anchor="middle">数据规模</text>'
    )
    parts.append(
        f'<text class="axis-label" x="22" y="{top + plot_h / 2}" '
        f'text-anchor="middle" '
        f'transform="rotate(-90 22 {top + plot_h / 2})">平均耗时 (ms)</text>'
    )

    for i, scale in enumerate(scales):
        x = x_pos(i)
        parts.append(
            f'<line x1="{x:.1f}" y1="{top + plot_h}" x2="{x:.1f}" '
            f'y2="{top + plot_h + 6}" stroke="#374151" stroke-width="1.5"/>'
        )
        label = SCALE_LABELS.get(scale, str(scale))
        parts.append(
            f'<text class="tick-label" x="{x:.1f}" y="{top + plot_h + 24}" '
            f'text-anchor="middle">{escape(label)} ({scale})</text>'
        )

    for si, (label, values) in enumerate(series):
        color = COLORS[si % len(COLORS)]
        points = []
        for i, value in enumerate(values):
            points.append(f"{x_pos(i):.1f},{y_pos(value):.1f}")
        parts.append(
            f'<polyline points="{" ".join(points)}" fill="none" '
            f'stroke="{color}" stroke-width="2.5"/>'
        )
        for i, value in enumerate(values):
            x = x_pos(i)
            y = y_pos(value)
            parts.append(
                f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4.5" '
                f'fill="{color}" stroke="#ffffff" stroke-width="1.5"/>'
            )
            dy = -12 if si == 0 else 18
            parts.append(
                f'<text class="point-value" x="{x:.1f}" y="{y + dy:.1f}" '
                f'text-anchor="middle" fill="{color}">'
                f'{escape(fmt_ms(value))}</text>'
            )

    legend_x = left + plot_w - 190
    legend_y = top + 12
    for li, (label, _) in enumerate(series):
        color = COLORS[li % len(COLORS)]
        y = legend_y + li * 24
        parts.append(
            f'<line x1="{legend_x}" y1="{y}" x2="{legend_x + 28}" '
            f'y2="{y}" stroke="{color}" stroke-width="2.5"/>'
        )
        parts.append(
            f'<circle cx="{legend_x + 14}" cy="{y}" r="4" fill="{color}"/>'
        )
        parts.append(
            f'<text class="legend-text" x="{legend_x + 36}" y="{y + 4}">'
            f"{escape(label)}</text>"
        )

    parts.append("</svg>")
    with open(out_path, "w", encoding="utf-8") as fp:
        fp.write("\n".join(parts))


def main():
    if not os.path.exists(CSV_PATH):
        raise SystemExit(f"找不到结果文件：{CSV_PATH}，请先运行 make bench")
    rows = load_rows(CSV_PATH)
    os.makedirs(OUT_DIR, exist_ok=True)

    for test, title, methods, filename in CONFIGS:
        test_rows = [row for row in rows if row["test"] == test]
        if not test_rows:
            print(f"跳过 {test}：CSV 中没有数据")
            continue
        scales = sorted({row["scale"] for row in test_rows})
        series = []
        for method, label in methods:
            values = []
            for scale in scales:
                matched = [
                    row["avg_ms"]
                    for row in test_rows
                    if row["method"] == method and row["scale"] == scale
                ]
                values.append(matched[0] if matched else 0.0)
            series.append((label, values))
        out_path = os.path.join(OUT_DIR, filename)
        draw_chart(title, scales, series, out_path)
        print(f"已生成曲线图：{out_path}")


if __name__ == "__main__":
    main()
