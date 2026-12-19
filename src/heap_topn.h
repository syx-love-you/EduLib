#ifndef HEAP_TOPN_H_
#define HEAP_TOPN_H_

#include <cstddef>

#include "textbook.h"

void SortBooksByField(Textbook** items, size_t count, int field, bool ascending);
bool TopNByField(const TextbookList& books, int field, bool ascending, size_t n,
                 TextbookList* out);

#endif  // HEAP_TOPN_H_
