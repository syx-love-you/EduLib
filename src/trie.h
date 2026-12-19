#ifndef TRIE_H_
#define TRIE_H_

#include <cstddef>
#include "my_string.h"

#include "textbook.h"

struct TrieBookRef {
  Textbook* book = nullptr;
  TrieBookRef* next = nullptr;
};

struct TrieNode {
  unsigned char edgeChar = 0;
  TrieNode* firstChild = nullptr;
  TrieNode* nextSibling = nullptr;
  TrieBookRef* books = nullptr;
};

struct Trie {
  TrieNode* root = nullptr;
  size_t nodeCount = 0;
  size_t refCount = 0;
};

unsigned char NormalizeTrieByte(unsigned char c);
void TrieInit(Trie* trie);
void TrieDestroy(Trie* trie);
bool TrieInsert(Trie* trie, const String& text, Textbook* book);
bool TrieRemove(Trie* trie, const String& text, const Textbook* book);
void TriePrefixSearch(const Trie* trie, const String& prefix,
                      TextbookList* out);

#endif  // TRIE_H_
