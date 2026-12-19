#include "heap_topn.h"

#include <new>

static void SwapBook(Textbook** a, Textbook** b) {
  Textbook* t = *a;
  *a = *b;
  *b = t;
}

static void HeapSiftDown(Textbook** items, size_t root, size_t count,
                         int field, bool ascending) {
  while (true) {
    size_t left = root * 2 + 1;
    if (left >= count) {
      break;
    }
    size_t worst = root;
    if (CompareBookOrder(items[worst], items[left], field, ascending) < 0) {
      worst = left;
    }
    size_t right = left + 1;
    if (right < count &&
        CompareBookOrder(items[worst], items[right], field, ascending) < 0) {
      worst = right;
    }
    if (worst == root) {
      break;
    }
    SwapBook(&items[root], &items[worst]);
    root = worst;
  }
}

static void HeapSiftUp(Textbook** items, size_t pos, int field,
                       bool ascending) {
  while (pos > 0) {
    size_t parent = (pos - 1) / 2;
    if (CompareBookOrder(items[pos], items[parent], field, ascending) <= 0) {
      break;
    }
    SwapBook(&items[pos], &items[parent]);
    pos = parent;
  }
}

void SortBooksByField(Textbook** items, size_t count, int field,
                      bool ascending) {
  if (count < 2) {
    return;
  }
  for (size_t start = count / 2; start > 0; --start) {
    HeapSiftDown(items, start - 1, count, field, ascending);
  }
  for (size_t end = count; end > 1; --end) {
    SwapBook(&items[0], &items[end - 1]);
    HeapSiftDown(items, 0, end - 1, field, ascending);
  }
}

bool TopNByField(const TextbookList& books, int field, bool ascending,
                 size_t n, TextbookList* out) {
  TextbookListClear(out);
  size_t count = books.size;
  if (count == 0) {
    return true;
  }
  size_t k = (n == 0 || n >= count) ? count : n;
  if (!TextbookListReserve(out, k)) {
    return false;
  }
  if (k == count) {
    for (size_t i = 0; i < count; ++i) {
      out->items[i] = books.items[i];
    }
    out->size = count;
    SortBooksByField(out->items, out->size, field, ascending);
    return true;
  }

  Textbook** heap = new (std::nothrow) Textbook*[k];
  if (!heap) {
    return false;
  }
  size_t heapSize = 0;
  for (size_t i = 0; i < count; ++i) {
    Textbook* book = books.items[i];
    if (heapSize < k) {
      heap[heapSize] = book;
      HeapSiftUp(heap, heapSize, field, ascending);
      heapSize++;
    } else if (CompareBookOrder(book, heap[0], field, ascending) < 0) {
      heap[0] = book;
      HeapSiftDown(heap, 0, heapSize, field, ascending);
    }
  }
  SortBooksByField(heap, heapSize, field, ascending);
  for (size_t i = 0; i < heapSize; ++i) {
    out->items[i] = heap[i];
  }
  out->size = heapSize;
  delete[] heap;
  return true;
}
