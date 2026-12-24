#include "book_csv.h"

#include <charconv>
#include <istream>
#include <ostream>
#include <system_error>

bool ReadDataLine(std::istream& in, String* line) {
  line->clear();
  char ch;
  while (in.get(ch)) {
    if (ch == '\n') {
      if (!line->empty() && line->back() == '\r') line->pop_back();
      return true;
    }
    line->push_back(ch);
  }
  return !line->empty();
}

// Each record occupies one line. Quoted fields allow commas and doubled quotes.
bool SplitFields(const String& line, String* fields, size_t count) {
  if (line.find('\0') != String::npos || line.find('\r') != String::npos) return false;
  size_t i = 0;
  for (size_t col = 0; col < count; ++col) {
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    String& value = fields[col];
    value.clear();
    if (i < line.size() && line[i] == '"') {
      ++i;
      for (;;) {
        if (i == line.size()) return false;
        char ch = line[i++];
        if (ch == '"') {
          if (i == line.size() || line[i] != '"') break;
          ++i;
        }
        value.push_back(ch);
      }
      while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    } else {
      while (i < line.size() && line[i] != ',') {
        if (line[i] == '"') return false;
        value.push_back(line[i++]);
      }
    }
    value = value.trim();
    if (col + 1 < count && (i == line.size() || line[i++] != ',')) return false;
  }
  return i == line.size();
}

bool ParseFieldInt(const String& s, int* value) {
  if (s.empty() || (s[0] == '+' && (s.size() < 2 || s[1] == '-'))) return false;
  const char* end = s.data() + s.size();
  const auto r = std::from_chars(s.data() + (s[0] == '+'), end, *value);
  return r.ec == std::errc{} && r.ptr == end;
}

void WriteField(std::ostream& out, const String& field) {
  out << '"';
  for (size_t i = 0; i < field.size(); ++i) {
    if (field[i] == '"') out << '"';
    out << field[i];
  }
  out << '"';
}


BookRow ParseBookRow(const String& input, bool first, Textbook* book, String* error) {
  String stripped;
  const bool bom = first && input.starts_with("\xef\xbb\xbf");
  if (bom) stripped = input.substr(3);
  const String& line = bom ? stripped : input;
  if (line.empty()) return BookRow::Skip;
  String f[7];
  if (!SplitFields(line, f, 7)) {
    *error = "需要 7 列，请检查分隔符和引号";
    return BookRow::Invalid;
  }
  if (first && f[0] == "isbn" && f[1] == "title" && f[2] == "author" &&
      f[3] == "publisher" && f[4] == "year" && f[5] == "price" && f[6] == "stock")
    return BookRow::Skip;
  book->isbn = f[0];
  book->title = f[1];
  book->author = f[2];
  book->publisher = f[3];
  if (!ParseFieldInt(f[4], &book->publishYear)) *error = "年份应为整数";
  else if (!ParsePriceToCents(f[5], &book->priceCents, false)) *error = "价格格式或范围错误";
  else if (!ParseFieldInt(f[6], &book->stock)) *error = "库存应为整数";
  else if (IsValidTextbook(*book, error)) return BookRow::Valid;
  return BookRow::Invalid;
}

void WriteBookRow(std::ostream& out, const Textbook& b) {
  out << b.isbn << ',';
  WriteField(out, b.title);
  out << ',';
  WriteField(out, b.author);
  out << ',';
  WriteField(out, b.publisher);
  out << ',' << b.publishYear << ',' << FormatPrice(b.priceCents) << ',' << b.stock << '\n';
}
