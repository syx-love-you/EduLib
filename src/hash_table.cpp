#include "hash_table.h"

#include <cassert>
#include <new>

static const size_t kInitialBuckets = 16;

uint64_t StrHash(const uint8_t* data, size_t len) {
  uint64_t h = 0x811C9DC5;
  for (size_t i = 0; i < len; ++i) {
    h = (h + data[i]) * 0x01000193;
  }
  return h;
}

static uint64_t HashIsbn(const String& isbn) {
  return StrHash(reinterpret_cast<const uint8_t*>(isbn.data()), isbn.size());
}

static HashNode** AllocBuckets(size_t capacity) {
  return new (std::nothrow) HashNode*[capacity]();
}

void HashInit(HashTable* table) {
  table->capacity = kInitialBuckets;
  table->mask = table->capacity - 1;
  table->size = 0;
  table->buckets = AllocBuckets(table->capacity);
  if (!table->buckets) {
    table->capacity = 0;
    table->mask = 0;
  }
}

void HashDestroy(HashTable* table) {
  if (table->buckets) {
    for (size_t i = 0; i < table->capacity; ++i) {
      HashNode* node = table->buckets[i];
      while (node) {
        HashNode* next = node->next;
        delete node;
        node = next;
      }
    }
    delete[] table->buckets;
  }
  table->buckets = nullptr;
  table->capacity = 0;
  table->mask = 0;
  table->size = 0;
}

static void HashRehash(HashTable* table) {
  size_t newCapacity = table->capacity == 0 ? kInitialBuckets
                                            : table->capacity * 2;
  HashNode** newBuckets = AllocBuckets(newCapacity);
  if (!newBuckets) {
    return;
  }
  size_t newMask = newCapacity - 1;
  for (size_t i = 0; i < table->capacity; ++i) {
    HashNode* node = table->buckets[i];
    while (node) {
      HashNode* next = node->next;
      size_t pos = node->hcode & newMask;
      node->next = newBuckets[pos];
      newBuckets[pos] = node;
      node = next;
    }
  }
  delete[] table->buckets;
  table->buckets = newBuckets;
  table->capacity = newCapacity;
  table->mask = newMask;
}

Textbook* HashFind(const HashTable* table, const String& isbn) {
  if (!table->buckets || table->capacity == 0) {
    return nullptr;
  }
  uint64_t hcode = HashIsbn(isbn);
  size_t pos = hcode & table->mask;
  HashNode* node = table->buckets[pos];
  while (node) {
    if (node->book->isbn == isbn) {
      return node->book;
    }
    node = node->next;
  }
  return nullptr;
}

bool HashInsert(HashTable* table, Textbook* book) {
  if (!book) {
    return false;
  }
  if (!table->buckets && table->capacity == 0) {
    HashInit(table);
    if (!table->buckets) {
      return false;
    }
  }
  if (HashFind(table, book->isbn)) {
    return false;
  }
  HashNode* node = new (std::nothrow) HashNode();
  if (!node) {
    return false;
  }
  node->book = book;
  node->hcode = HashIsbn(book->isbn);

  if (table->size + 1 > table->capacity) {
    HashRehash(table);
  }
  size_t pos = node->hcode & table->mask;
  node->next = table->buckets[pos];
  table->buckets[pos] = node;
  table->size++;
  return true;
}

bool HashDelete(HashTable* table, const String& isbn,
                Textbook** removedOut) {
  if (!table->buckets || table->capacity == 0) {
    return false;
  }
  uint64_t hcode = HashIsbn(isbn);
  size_t pos = hcode & table->mask;
  HashNode** from = &table->buckets[pos];
  while (*from) {
    if ((*from)->book->isbn == isbn) {
      HashNode* node = *from;
      *from = node->next;
      if (removedOut) {
        *removedOut = node->book;
      }
      delete node;
      table->size--;
      return true;
    }
    from = &(*from)->next;
  }
  return false;
}

size_t HashSize(const HashTable* table) { return table->size; }
