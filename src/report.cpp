#include "report.h"
#include "pending_file.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <charconv>
#include "book_csv.h"

namespace {
struct Chart {
  const char* test;
  const char* file;
  const char* title;
  const char* method[2];
  const char* label[2];
  double ms[2][3] = {};
};

constexpr int scales[] = {1000, 10000, 100000};
constexpr const char* colors[] = {"#1859b8", "#bd4916"};

bool Draw(const Chart& chart) {
  double low = 0, high = 0;
  auto exponent = [](double v) { return std::log10(std::max(v, 0.00005)); };
  low = high = exponent(chart.ms[0][0]);
  for (const auto& series : chart.ms)
    for (double v : series) {
      low = std::min(low, std::floor(exponent(v)));
      high = std::max(high, std::ceil(exponent(v)));
    }
  high = std::max(low + 1, high);
  auto y = [=](double v) { return 370 - 248 * (exponent(v) - low) / (high - low); };
  PendingFile file(chart.file);
  if (file.path().empty()) return false;
  std::ofstream out(file.path());
  out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"800\" height=\"470\" "
         "viewBox=\"0 0 800 470\" font-family=\"Microsoft YaHei, sans-serif\" "
         "fill=\"#182e46\" text-anchor=\"middle\">"
         "<rect width=\"800\" height=\"470\" fill=\"white\"/>\n"
         "<text x=\"400\" y=\"36\" font-size=\"22\" font-weight=\"bold\">"
      << chart.title << "</text>\n"
         "<text x=\"28\" y=\"245\" transform=\"rotate(-90 28 245)\" "
         "font-size=\"14\">平均耗时（ms，对数刻度）</text>\n"
         "<text x=\"435\" y=\"454\">教材数量（条）</text>\n";
  for (int k = static_cast<int>(low); k <= high; ++k) {
    double tick = std::pow(10., k);
    out << "<path d=\"M108 " << y(tick) << " H765\" stroke=\"#d8e1eb\"/>"
        << "<text x=\"96\" y=\"" << y(tick)+5
        << "\" font-size=\"13\" text-anchor=\"end\">" << tick << "</text>\n";
  }
  constexpr int x[] = {165, 435, 705};
  for (int i = 0; i < 3; ++i)
    out << "<text x=\"" << x[i] << "\" y=\"424\">" << scales[i] << "</text>\n";
  out << std::fixed << std::setprecision(4);
  for (int j = 0; j < 2; ++j) {
    const double* v = chart.ms[j];
    out << "<g fill=\"" << colors[j] << "\"><text x=\"" << 300+j*208
        << "\" y=\"74\" font-weight=\"bold\">" << chart.label[j] << "</text>\n"
        << "<polyline fill=\"none\" stroke=\"" << colors[j]
        << "\" stroke-width=\"3\" points=\"";
    for (int i = 0; i < 3; ++i) out << x[i] << ',' << y(v[i]) << ' ';
    out << "\"/>\n";
    for (int i = 0; i < 3; ++i) {
      bool below = v[i] < chart.ms[1-j][i] || (v[i] == chart.ms[1-j][i] && j == 0);
      out << "<circle cx=\"" << x[i] << "\" cy=\"" << y(v[i]) << "\" r=\"5\"/>"
          << "<text class=\"point-value\" x=\"" << x[i] << "\" y=\""
          << y(v[i]) + (below ? 22 : -13) << "\" font-size=\"15\" "
             "paint-order=\"stroke\" stroke=\"white\" stroke-width=\"3\">"
          << v[i] << "</text>\n";
    }
    out << "</g>\n";
  }
  out << "</svg>\n";
  out.close();
  return !out.fail() && file.commit();
}
}  // namespace

bool WriteCharts(const char* csvPath) {
  Chart charts[] = {
    {"hash_lookup", "report/curve_hash_vs_linear.svg", "ISBN 检索耗时对比",
     {"hash", "linear"}, {"哈希表", "线性检索"}},
    {"trie_prefix", "report/curve_trie_vs_linear.svg", "书名前缀检索耗时对比",
     {"trie", "linear"}, {"Trie 前缀检索", "线性匹配"}},
    {"topn_price", "report/curve_topn_vs_sort.svg", "价格 Top-100 耗时对比",
     {"heap_topn", "full_sort"}, {"堆 Top-N", "全排序"}},
    {"stock_threshold", "report/curve_stock_filter_vs_scan.svg", "库存阈值筛选耗时对比",
     {"avl_filter", "linear_scan"}, {"AVL 筛选", "线性遍历"}}
  };
  std::ifstream in(csvPath);
  String line;
  if (!ReadDataLine(in, &line) || line != "test,scale,method,avg_ms,space_bytes") {
    std::fprintf(stderr, "测试文件不存在或表头无效：%s\n", csvPath);
    return false;
  }
  int row = 1;
  for (int i = 0; i < 3; ++i) {
    for (Chart& c : charts) {
      for (int j = 0; j < 2; ++j) {
        ++row;
        String f[5];
        bool valid = ReadDataLine(in, &line) && SplitFields(line, f, 5) &&
                     f[0] == c.test && f[1] == IntToString(scales[i]) &&
                     f[2] == c.method[j] && !f[3].empty() && !f[4].empty();
        if (valid) {
          double& ms = c.ms[j][i];
          unsigned long long bytes;
          const char* endMs = f[3].data() + f[3].size();
          const char* endBytes = f[4].data() + f[4].size();
          auto t = std::from_chars(f[3].data(), endMs, ms);
          auto b = std::from_chars(f[4].data(), endBytes, bytes);
          valid = t.ec == std::errc{} && t.ptr == endMs && ms >= 0 && std::isfinite(ms)
                  && b.ec == std::errc{} && b.ptr == endBytes;
        }
        if (!valid) {
          std::fprintf(stderr, "测试文件第 %d 行无效：%s\n", row, csvPath);
          return false;
        }
      }
    }
  }
  if (!(in >> std::ws).eof() || in.bad()) {
    std::fprintf(stderr, "测试文件包含多余数据：%s\n", csvPath);
    return false;
  }
  std::error_code ec;
  std::filesystem::create_directories("report", ec);
  for (const auto& c : charts) {
    if (ec || !Draw(c)) {
      std::fprintf(stderr, "CSV 已保存，无法写入曲线图：%s\n", c.file);
      return false;
    }
    std::printf("已生成曲线图：%s\n", c.file);
  }
  return true;
}
