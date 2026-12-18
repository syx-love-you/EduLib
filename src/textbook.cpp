#include "textbook.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <new>

static const size_t kMaxIsbnLen = 19;
static const size_t kMaxTitleLen = 255;
static const size_t kMaxAuthorLen = 127;
static const size_t kMaxPublisherLen = 127;

void TextbookListInit(TextbookList* list) {
  list->items = nullptr;
  list->size = 0;
  list->capacity = 0;
}

void TextbookListDestroy(TextbookList* list) {
  delete[] list->items;
  list->items = nullptr;
  list->size = 0;
  list->capacity = 0;
}

void TextbookListClear(TextbookList* list) { list->size = 0; }

bool TextbookListReserve(TextbookList* list, size_t capacity) {
  if (capacity <= list->capacity) {
    return true;
  }
  size_t newCapacity = list->capacity == 0 ? 16 : list->capacity;
  while (newCapacity < capacity) {
    newCapacity *= 2;
  }
  Textbook** newItems =
      new (std::nothrow) Textbook*[newCapacity];
  if (!newItems) {
    return false;
  }
  for (size_t i = 0; i < list->size; ++i) {
    newItems[i] = list->items[i];
  }
  delete[] list->items;
  list->items = newItems;
  list->capacity = newCapacity;
  return true;
}

bool TextbookListPush(TextbookList* list, Textbook* book) {
  if (list->size == list->capacity &&
      !TextbookListReserve(list, list->size + 1)) {
    return false;
  }
  list->items[list->size++] = book;
  return true;
}

static String TrimSpace(const String& text) {
  size_t begin = 0;
  while (begin < text.size() &&
         std::isspace(static_cast<unsigned char>(text[begin]))) {
    ++begin;
  }
  size_t end = text.size();
  while (end > begin &&
         std::isspace(static_cast<unsigned char>(text[end - 1]))) {
    --end;
  }
  return text.substr(begin, end - begin);
}

bool IsValidIsbn(const String& isbn) {
  if (isbn.empty() || isbn.size() > kMaxIsbnLen) {
    return false;
  }
  for (size_t i = 0; i < isbn.size(); ++i) {
    unsigned char c = static_cast<unsigned char>(isbn[i]);
    if (!std::isdigit(c) && c != '-' && c != 'X' && c != 'x') {
      return false;
    }
  }
  return true;
}

bool IsValidTextbook(const Textbook& book, String* error) {
  if (!IsValidIsbn(book.isbn)) {
    if (error) {
      *error = "ISBN 非法：不能为空，长度不超过 19，只能包含数字、-、X";
    }
    return false;
  }
  if (book.title.empty() || book.title.size() > kMaxTitleLen) {
    if (error) {
      *error = "书名非法：不能为空且长度不超过 255 字节";
    }
    return false;
  }
  if (book.author.empty() || book.author.size() > kMaxAuthorLen) {
    if (error) {
      *error = "作者非法：不能为空且长度不超过 127 字节";
    }
    return false;
  }
  if (book.publisher.empty() || book.publisher.size() > kMaxPublisherLen) {
    if (error) {
      *error = "出版社非法：不能为空且长度不超过 127 字节";
    }
    return false;
  }
  if (book.publishYear < kMinYear || book.publishYear > kMaxYear) {
    if (error) {
      *error = "出版年份非法：应在 1900 到 2100 之间";
    }
    return false;
  }
  if (book.priceCents <= 0 || book.priceCents > kMaxPriceCents) {
    if (error) {
      *error = "价格非法：必须大于 0 且不超过 100000 元";
    }
    return false;
  }
  if (book.stock < 0) {
    if (error) {
      *error = "库存非法：库存量不能为负数";
    }
    return false;
  }
  return true;
}

bool ParsePriceToCents(const String& text, long long* outCents,
                       bool allowZero) {
  String s = TrimSpace(text);
  if (s.empty()) {
    return false;
  }

  size_t pos = 0;
  long long intPart = 0;
  bool hasDigit = false;
  while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
    hasDigit = true;
    intPart = intPart * 10 + (s[pos] - '0');
    if (intPart > kMaxPriceCents / 100 + 1) {
      return false;
    }
    ++pos;
  }
  if (!hasDigit) {
    return false;
  }

  long long fracPart = 0;
  int fracDigits = 0;
  if (pos < s.size()) {
    if (s[pos] != '.') {
      return false;
    }
    ++pos;
    while (pos < s.size() &&
           std::isdigit(static_cast<unsigned char>(s[pos]))) {
      if (fracDigits >= 2) {
        return false;
      }
      fracPart = fracPart * 10 + (s[pos] - '0');
      ++fracDigits;
      ++pos;
    }
    if (fracDigits == 0 || pos != s.size()) {
      return false;
    }
    if (fracDigits == 1) {
      fracPart *= 10;
    }
  }

  long long cents = intPart * 100 + fracPart;
  if (cents > kMaxPriceCents) {
    return false;
  }
  if (cents == 0 && !allowZero) {
    return false;
  }
  *outCents = cents;
  return true;
}

String FormatPrice(long long cents) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%lld.%02lld", cents / 100, cents % 100);
  return String(buf);
}

long long BookFieldValue(const Textbook* book, int field) {
  switch (field) {
    case FIELD_PRICE:
      return book->priceCents;
    case FIELD_YEAR:
      return book->publishYear;
    case FIELD_STOCK:
      return book->stock;
    default:
      return 0;
  }
}

static int ComparePrimary(const Textbook* a, const Textbook* b, int field) {
  long long va = BookFieldValue(a, field);
  long long vb = BookFieldValue(b, field);
  if (va < vb) {
    return -1;
  }
  if (va > vb) {
    return 1;
  }
  return 0;
}

int CompareBookField(const Textbook* a, const Textbook* b, int field) {
  int cmp = ComparePrimary(a, b, field);
  if (cmp != 0) {
    return cmp;
  }
  return a->isbn.compare(b->isbn);
}

int CompareBookOrder(const Textbook* a, const Textbook* b, int field,
                     bool ascending) {
  int cmp = ComparePrimary(a, b, field);
  if (cmp != 0) {
    return ascending ? cmp : -cmp;
  }
  return a->isbn.compare(b->isbn);
}

int IndexCompare(const Textbook* a, const Textbook* b, int indexField) {
  int cmp = 0;
  switch (indexField) {
    case INDEX_PUBLISHER:
      cmp = a->publisher.compare(b->publisher);
      break;
    case INDEX_YEAR:
      cmp = (a->publishYear > b->publishYear) -
            (a->publishYear < b->publishYear);
      break;
    case INDEX_PRICE:
      cmp = (a->priceCents > b->priceCents) -
            (a->priceCents < b->priceCents);
      break;
    case INDEX_STOCK:
      cmp = (a->stock > b->stock) - (a->stock < b->stock);
      break;
    default:
      break;
  }
  if (cmp != 0) {
    return cmp;
  }
  return a->isbn.compare(b->isbn);
}
