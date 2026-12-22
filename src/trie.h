/* 034254329 周桄健*/

#ifndef TRIE_H_
#define TRIE_H_

#include <cstddef>
#include "my_string.h"

#include "textbook.h"

// 词尾可能有同名教材，用单链表保存教材引用。
struct TrieBookRef {
  Textbook* book = nullptr;
  TrieBookRef* next = nullptr;
};

// 孩子兄弟表示法：firstChild 指向首个子节点，nextSibling 连接同级节点。
struct TrieNode {
  unsigned char edgeChar = 0;        // 父节点到本节点的边字符（按字节存储）
  TrieNode* firstChild = nullptr;    // 第一个子节点
  TrieNode* nextSibling = nullptr;   // 下一个兄弟节点
  TrieBookRef* books = nullptr;      // 以本节点结尾的教材链表
};

struct Trie {
  TrieNode* root = nullptr;  // 根节点不表示字符
  size_t nodeCount = 0;      // 节点总数，供空间统计使用
  size_t refCount = 0;       // 教材引用总数，供空间统计使用
};

// ASCII 大写转小写；UTF-8 中文等其他字节保持不变。
unsigned char NormalizeTrieByte(unsigned char c);
// 初始化：只创建根节点。
void TrieInit(Trie* trie);
// 销毁全部节点和教材引用。
void TrieDestroy(Trie* trie);
// 插入一个完整字符串；同一本教材不会在词尾重复记录。
bool TrieInsert(Trie* trie, const String& text, Textbook* book);
// 只删除指定教材在词尾的引用，不删除空节点。
bool TrieRemove(Trie* trie, const String& text, const Textbook* book);
// 查找以 prefix 开头的全部教材，结果先清空再写入 out。
void TriePrefixSearch(const Trie* trie, const String& prefix,
                      TextbookList* out);

#endif  // TRIE_H_
