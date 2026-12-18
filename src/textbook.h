#ifndef TEXTBOOK_H_
#define TEXTBOOK_H_

#include <cstddef>
#include "my_string.h"

const int kMinYear = 1900;
const int kMaxYear = 2100;
const long long kMaxPriceCents = 100000LL * 100;

enum BookField {
  FIELD_PRICE = 0,
  FIELD_YEAR = 1,
  FIELD_STOCK = 2,
};

enum IndexField {
  INDEX_PUBLISHER = 0,
  INDEX_YEAR = 1,
  INDEX_PRICE = 2,
  INDEX_STOCK = 3,
};

struct Textbook {
  String isbn;
  String title;
  String author;
  String publisher;
  int publishYear = 0;
  long long priceCents = 0;
  int stock = 0;
};

struct TextbookList {
  Textbook** items = nullptr;
  size_t size = 0;
  size_t capacity = 0;
};

void TextbookListInit(TextbookList* list);
void TextbookListDestroy(TextbookList* list);
void TextbookListClear(TextbookList* list);
bool TextbookListReserve(TextbookList* list, size_t capacity);
bool TextbookListPush(TextbookList* list, Textbook* book);

bool IsValidIsbn(const String& isbn);
bool IsValidTextbook(const Textbook& book, String* error);
bool ParsePriceToCents(const String& text, long long* outCents,
                       bool allowZero = false);
String FormatPrice(long long cents);

long long BookFieldValue(const Textbook* book, int field);
int CompareBookField(const Textbook* a, const Textbook* b, int field);
int CompareBookOrder(const Textbook* a, const Textbook* b, int field,
                     bool ascending);
int IndexCompare(const Textbook* a, const Textbook* b, int indexField);

#endif  // TEXTBOOK_H_
