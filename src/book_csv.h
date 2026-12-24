#pragma once

#include <iosfwd>

#include "textbook.h"

inline constexpr char kBookHeader[] = "isbn,title,author,publisher,year,price,stock";

enum class BookRow { Skip, Valid, Invalid };
bool ReadDataLine(std::istream& in, String* line);
bool SplitFields(const String& line, String* fields, size_t count);
bool ParseFieldInt(const String& s, int* value);
void WriteField(std::ostream& out, const String& field);
BookRow ParseBookRow(const String& line, bool first, Textbook* book, String* error);
void WriteBookRow(std::ostream& out, const Textbook& book);
