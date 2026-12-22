/* 034254331 周桄健*/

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
  // 先保存下一个兄弟，再递归释放当前子树，避免遍历已释放的节点。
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
  // 在孩子兄弟链表中顺序查找，耗时与当前节点的子节点个数有关。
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
  // 头插到子节点链表，并同步更新节点数。
  child->nextSibling = node->firstChild;
  node->firstChild = child;
  trie->nodeCount++;
  return child;
}

bool TrieInsert(Trie* trie, const String& text, Textbook* book) {
  if (!trie->root || !book || text.empty()) {
    return false;
  }
  // 按字节沿 Trie 路径向下走，没有对应边就创建节点。
  TrieNode* node = trie->root;
  for (size_t i = 0; i < text.size(); ++i) {
    unsigned char ch = NormalizeTrieByte(static_cast<unsigned char>(text[i]));
    node = TrieGetOrCreateChild(trie, node, ch);
    if (!node) {
      return false;
    }
  }
  // 在词尾教材链表中查重，再把新引用头插进去。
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
  // 先按字节定位字符串末尾节点。
  const TrieNode* node = trie->root;
  for (size_t i = 0; i < text.size(); ++i) {
    unsigned char ch = NormalizeTrieByte(static_cast<unsigned char>(text[i]));
    node = TrieFindChildConst(node, ch);
    if (!node) {
      return false;
    }
  }
  // 查找阶段只读；命中后再修改词尾节点的引用链表。
  TrieNode* mutableNode = const_cast<TrieNode*>(node);
  TrieBookRef** from = &mutableNode->books;
  while (*from) {
    if ((*from)->book == book) {
      TrieBookRef* victim = *from;
      *from = victim->next;
      delete victim;
      trie->refCount--;
      // 不回收空节点，省去向上回溯；统计字段保持有效。
      return true;
    }
    from = &(*from)->next;
  }
  return false;
}

static void TrieCollect(const TrieNode* node, TextbookList* out) {
  // 先收集当前词尾，再遍历全部子节点，即收集整棵子树。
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
  // 先沿前缀走到对应节点，再收集其子树中的所有教材。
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
