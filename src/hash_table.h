#ifndef HASH_TABLE_H_
#define HASH_TABLE_H_

#include <cstddef>
#include <cstdint>
#include "my_string.h"

#include "textbook.h"

struct HashNode {
  Textbook* book = nullptr;
  HashNode* next = nullptr;
  uint64_t hcode = 0;
};

struct HashTable {
  HashNode** buckets = nullptr;
  size_t capacity = 0;
  size_t mask = 0;
  size_t size = 0;
};

uint64_t StrHash(const uint8_t* data, size_t len);
void HashInit(HashTable* table);
void HashDestroy(HashTable* table);
bool HashInsert(HashTable* table, Textbook* book);
Textbook* HashFind(const HashTable* table, const String& isbn);
bool HashDelete(HashTable* table, const String& isbn,
                Textbook** removedOut = nullptr);
size_t HashSize(const HashTable* table);

#endif  // HASH_TABLE_H_
