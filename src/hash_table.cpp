/* 034254330 孙曰鑫*/

#include "hash_table.h"

#include <cassert>
#include <new>

static const size_t kInitialBuckets = 16;

// 按字节累积哈希值，每轮先加当前字节再乘常数，耗时与书号长度成正比。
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
  // 末尾的 () 将各桶头初始化为 nullptr，分配失败时 nothrow 返回 nullptr。
  return new (std::nothrow) HashNode*[capacity]();
}

void HashInit(HashTable* table) {
  table->capacity = kInitialBuckets;
  // 桶数为 2 的幂时，h & (capacity - 1) 等价于 h % capacity。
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
        // 释放前保存后继，只删除索引节点，教材由调用方管理。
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

// 桶数翻倍后，原来同桶的节点可能分开，因此需要逐个重新分桶。
static void HashRehash(HashTable* table) {
  size_t newCapacity = table->capacity == 0 ? kInitialBuckets
                                            : table->capacity * 2;
  HashNode** newBuckets = AllocBuckets(newCapacity);
  // 扩容失败时保留原表，插入仍可沿用旧桶。
  if (!newBuckets) {
    return;
  }
  size_t newMask = newCapacity - 1;
  for (size_t i = 0; i < table->capacity; ++i) {
    HashNode* node = table->buckets[i];
    while (node) {
      HashNode* next = node->next;
      // 复用缓存的哈希值，将原节点头插到新桶，节点总数不变。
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

// 先定位桶，再沿链表查找。书号长度固定、分布均匀且负载受控时平均 O(1)，最坏 O(n)。
Textbook* HashFind(const HashTable* table, const String& isbn) {
  if (!table->buckets || table->capacity == 0) {
    return nullptr;
  }
  uint64_t hcode = HashIsbn(isbn);
  size_t pos = hcode & table->mask;
  HashNode* node = table->buckets[pos];
  while (node) {
    // 桶号相同不代表书号相同，仍需比较完整 ISBN。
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
  // 拒绝重复书号；不同书号即使发生冲突，也可以插入同一桶。
  if (HashFind(table, book->isbn)) {
    return false;
  }
  HashNode* node = new (std::nothrow) HashNode();
  if (!node) {
    return false;
  }
  node->book = book;
  node->hcode = HashIsbn(book->isbn);

  // 负载因子为 size / capacity。预计插入后超过 1 时尝试扩容。
  if (table->size + 1 > table->capacity) {
    HashRehash(table);
  }
  // 扩容可能改变掩码，需在扩容后计算桶号。
  size_t pos = node->hcode & table->mask;
  // 头插时先接上原链表，再更新桶头，避免丢失已有节点。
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
  // 指向桶头或前驱的 next，以统一处理链首和链内删除。
  HashNode** from = &table->buckets[pos];
  while (*from) {
    if ((*from)->book->isbn == isbn) {
      HashNode* node = *from;
      // 让原本指向当前节点的指针改指后继，删除尾节点时后继为空。
      *from = node->next;
      if (removedOut) {
        *removedOut = node->book;
      }
      delete node;
      table->size--;
      return true;
    }
    // 移到当前节点的 next 字段，下一轮 *from 就是后继节点。
    from = &(*from)->next;
  }
  return false;
}

size_t HashSize(const HashTable* table) { return table->size; }
