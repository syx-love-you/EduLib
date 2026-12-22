/* 034254330 孙曰鑫*/

#ifndef HASH_TABLE_H_
#define HASH_TABLE_H_

#include <cstddef>
#include <cstdint>
#include "my_string.h"

#include "textbook.h"

// 索引不拥有教材对象，入表期间须保持教材指针有效且 ISBN 不变。
struct HashNode {
  Textbook* book = nullptr;
  HashNode* next = nullptr;
  // 缓存哈希值，供扩容时重新分桶。
  uint64_t hcode = 0;
};

// 链地址法：每个桶保存一条单链表的头指针，同桶节点通过 next 相连。
struct HashTable {
  HashNode** buckets = nullptr;
  size_t capacity = 0;
  // 桶数为 2 的幂，mask 为桶数减一。
  size_t mask = 0;
  // size 统计教材数量，capacity 统计桶数。
  size_t size = 0;
};

uint64_t StrHash(const uint8_t* data, size_t len);
void HashInit(HashTable* table);
void HashDestroy(HashTable* table);
// 按 ISBN 去重，重复插入返回 false。
bool HashInsert(HashTable* table, Textbook* book);
// 精确匹配成功时返回原教材指针，未找到时返回 nullptr。
Textbook* HashFind(const HashTable* table, const String& isbn);
// 删除成功时，若提供 removedOut，则写回对应的教材指针。
bool HashDelete(HashTable* table, const String& isbn,
                Textbook** removedOut = nullptr);
size_t HashSize(const HashTable* table);

#endif
