#include "trie.h"

#include <new>

unsigned char NormalizeTrieByte(unsigned char c) {
  if (c >= 'A' && c <= 'Z') {
    return static_cast<unsigned char>(c + ('a' - 'A'));
  }
  return c;
}

static TrieNode* TrieNewNode(unsigned char edgeChar) {
  TrieNode* node = new (std::nothrow) TrieNode();
  if (!node) {
    return nullptr;
  }
  node->edgeChar = edgeChar;
  return node;
}

void TrieInit(Trie* trie) {
  trie->root = TrieNewNode(0);
  trie->nodeCount = trie->root ? 1 : 0;
  trie->refCount = 0;
}

static void TrieFreeNode(TrieNode* node) {
  if (!node) {
    return;
  }
  TrieNode* child = node->firstChild;
  while (child) {
    TrieNode* next = child->nextSibling;
    TrieFreeNode(child);
    child = next;
  }
  TrieBookRef* ref = node->books;
  while (ref) {
    TrieBookRef* next = ref->next;
    delete ref;
    ref = next;
  }
  delete node;
}

void TrieDestroy(Trie* trie) {
  TrieFreeNode(trie->root);
  trie->root = nullptr;
  trie->nodeCount = 0;
  trie->refCount = 0;
}

static TrieNode* TrieFindChild(TrieNode* node, unsigned char ch) {
  for (TrieNode* child = node->firstChild; child;
       child = child->nextSibling) {
    if (child->edgeChar == ch) {
      return child;
    }
  }
  return nullptr;
}

static const TrieNode* TrieFindChildConst(const TrieNode* node,
                                          unsigned char ch) {
  for (const TrieNode* child = node->firstChild; child;
       child = child->nextSibling) {
    if (child->edgeChar == ch) {
      return child;
    }
  }
  return nullptr;
}

static TrieNode* TrieGetOrCreateChild(Trie* trie, TrieNode* node,
                                      unsigned char ch) {
  TrieNode* found = TrieFindChild(node, ch);
  if (found) {
    return found;
  }
  TrieNode* child = TrieNewNode(ch);
  if (!child) {
    return nullptr;
  }
  child->nextSibling = node->firstChild;
  node->firstChild = child;
  trie->nodeCount++;
  return child;
}

bool TrieInsert(Trie* trie, const String& text, Textbook* book) {
  if (!trie->root || !book || text.empty()) {
    return false;
  }
  TrieNode* node = trie->root;
  for (size_t i = 0; i < text.size(); ++i) {
    unsigned char ch = NormalizeTrieByte(static_cast<unsigned char>(text[i]));
    node = TrieGetOrCreateChild(trie, node, ch);
    if (!node) {
      return false;
    }
  }
  for (TrieBookRef* ref = node->books; ref; ref = ref->next) {
    if (ref->book == book) {
      return false;
    }
  }
  TrieBookRef* ref = new (std::nothrow) TrieBookRef();
  if (!ref) {
    return false;
  }
  ref->book = book;
  ref->next = node->books;
  node->books = ref;
  trie->refCount++;
  return true;
}

bool TrieRemove(Trie* trie, const String& text, const Textbook* book) {
  if (!trie->root || !book || text.empty()) {
    return false;
  }
  const TrieNode* node = trie->root;
  for (size_t i = 0; i < text.size(); ++i) {
    unsigned char ch = NormalizeTrieByte(static_cast<unsigned char>(text[i]));
    node = TrieFindChildConst(node, ch);
    if (!node) {
      return false;
    }
  }
  TrieNode* mutableNode = const_cast<TrieNode*>(node);
  TrieBookRef** from = &mutableNode->books;
  while (*from) {
    if ((*from)->book == book) {
      TrieBookRef* victim = *from;
      *from = victim->next;
      delete victim;
      trie->refCount--;
      return true;
    }
    from = &(*from)->next;
  }
  return false;
}

static void TrieCollect(const TrieNode* node, TextbookList* out) {
  for (const TrieBookRef* ref = node->books; ref; ref = ref->next) {
    TextbookListPush(out, ref->book);
  }
  for (const TrieNode* child = node->firstChild; child;
       child = child->nextSibling) {
    TrieCollect(child, out);
  }
}

void TriePrefixSearch(const Trie* trie, const String& prefix,
                      TextbookList* out) {
  TextbookListClear(out);
  if (!trie->root || prefix.empty()) {
    return;
  }
  const TrieNode* node = trie->root;
  for (size_t i = 0; i < prefix.size(); ++i) {
    unsigned char ch = NormalizeTrieByte(static_cast<unsigned char>(prefix[i]));
    node = TrieFindChildConst(node, ch);
    if (!node) {
      return;
    }
  }
  TrieCollect(node, out);
}
