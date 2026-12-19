#include "avl_tree.h"

#include <new>

static int max_int(int a, int b) { return a > b ? a : b; }

int AvlHeight(const AVLNode* node) { return node ? node->height : 0; }

static void avl_update(AVLNode* node) {
  node->height = 1 + max_int(AvlHeight(node->left), AvlHeight(node->right));
}

static int avl_balance(const AVLNode* node) {
  return AvlHeight(node->left) - AvlHeight(node->right);
}

static AVLNode* rot_left(AVLNode* node) {
  AVLNode* newRoot = node->right;
  node->right = newRoot->left;
  newRoot->left = node;
  avl_update(node);
  avl_update(newRoot);
  return newRoot;
}

static AVLNode* rot_right(AVLNode* node) {
  AVLNode* newRoot = node->left;
  node->left = newRoot->right;
  newRoot->right = node;
  avl_update(node);
  avl_update(newRoot);
  return newRoot;
}

static AVLNode* avl_rebalance(AVLNode* node) {
  avl_update(node);
  int bf = avl_balance(node);
  if (bf > 1) {
    if (avl_balance(node->left) < 0) {
      node->left = rot_left(node->left);
    }
    return rot_right(node);
  }
  if (bf < -1) {
    if (avl_balance(node->right) > 0) {
      node->right = rot_right(node->right);
    }
    return rot_left(node);
  }
  return node;
}

void AvlInit(AVLTree* tree, int field) {
  tree->root = nullptr;
  tree->field = field;
  tree->size = 0;
}

static void avl_free(AVLNode* node) {
  if (!node) {
    return;
  }
  avl_free(node->left);
  avl_free(node->right);
  delete node;
}

void AvlDestroy(AVLTree* tree) {
  avl_free(tree->root);
  tree->root = nullptr;
  tree->size = 0;
}

static AVLNode* avl_insert_node(AVLNode* node, Textbook* book, int field,
                                bool* inserted) {
  if (!node) {
    AVLNode* fresh = new (std::nothrow) AVLNode();
    if (!fresh) {
      *inserted = false;
      return nullptr;
    }
    fresh->book = book;
    fresh->height = 1;
    *inserted = true;
    return fresh;
  }
  int cmp = IndexCompare(book, node->book, field);
  if (cmp < 0) {
    node->left = avl_insert_node(node->left, book, field, inserted);
  } else if (cmp > 0) {
    node->right = avl_insert_node(node->right, book, field, inserted);
  } else {
    *inserted = false;
    return node;
  }
  if (!*inserted) {
    return node;
  }
  return avl_rebalance(node);
}

bool AvlInsert(AVLTree* tree, Textbook* book) {
  if (!book) {
    return false;
  }
  bool inserted = false;
  tree->root = avl_insert_node(tree->root, book, tree->field, &inserted);
  if (inserted) {
    tree->size++;
  }
  return inserted;
}

static AVLNode* avl_delete_node(AVLNode* node, const Textbook* keyBook,
                                int field, bool* removed) {
  if (!node) {
    return nullptr;
  }
  int cmp = IndexCompare(keyBook, node->book, field);
  if (cmp < 0) {
    node->left = avl_delete_node(node->left, keyBook, field, removed);
  } else if (cmp > 0) {
    node->right = avl_delete_node(node->right, keyBook, field, removed);
  } else {
    *removed = true;
    if (!node->left || !node->right) {
      AVLNode* child = node->left ? node->left : node->right;
      delete node;
      return child;
    }
    AVLNode* successor = node->right;
    while (successor->left) {
      successor = successor->left;
    }
    node->book = successor->book;
    node->right = avl_delete_node(node->right, successor->book, field, removed);
  }
  if (!*removed) {
    return node;
  }
  return avl_rebalance(node);
}

bool AvlDelete(AVLTree* tree, const Textbook* book) {
  if (!tree->root || !book) {
    return false;
  }
  bool removed = false;
  tree->root = avl_delete_node(tree->root, book, tree->field, &removed);
  if (removed) {
    tree->size--;
  }
  return removed;
}

Textbook* AvlFind(const AVLTree* tree, const Textbook* keyBook) {
  if (!keyBook) {
    return nullptr;
  }
  const AVLNode* node = tree->root;
  while (node) {
    int cmp = IndexCompare(keyBook, node->book, tree->field);
    if (cmp == 0) {
      return node->book;
    }
    node = cmp < 0 ? node->left : node->right;
  }
  return nullptr;
}

static long long IndexNumberValue(const Textbook* book, int field) {
  switch (field) {
    case INDEX_YEAR:
      return book->publishYear;
    case INDEX_PRICE:
      return book->priceCents;
    case INDEX_STOCK:
      return book->stock;
    default:
      return 0;
  }
}

static void avl_range_number(const AVLNode* node, int field, long long low,
                             long long high, TextbookList* out) {
  if (!node) {
    return;
  }
  long long value = IndexNumberValue(node->book, field);
  if (value < low) {
    avl_range_number(node->right, field, low, high, out);
  } else if (value > high) {
    avl_range_number(node->left, field, low, high, out);
  } else {
    avl_range_number(node->left, field, low, high, out);
    TextbookListPush(out, node->book);
    avl_range_number(node->right, field, low, high, out);
  }
}

void AvlRangeQueryNumber(const AVLTree* tree, long long low, long long high,
                         TextbookList* out) {
  TextbookListClear(out);
  if (!tree->root || low > high) {
    return;
  }
  avl_range_number(tree->root, tree->field, low, high, out);
}

static void avl_range_publisher(const AVLNode* node, const String& low,
                                const String& high, TextbookList* out) {
  if (!node) {
    return;
  }
  int cmpLow = node->book->publisher.compare(low);
  int cmpHigh = node->book->publisher.compare(high);
  if (cmpLow < 0) {
    avl_range_publisher(node->right, low, high, out);
  } else if (cmpHigh > 0) {
    avl_range_publisher(node->left, low, high, out);
  } else {
    avl_range_publisher(node->left, low, high, out);
    TextbookListPush(out, node->book);
    avl_range_publisher(node->right, low, high, out);
  }
}

void AvlRangeQueryPublisher(const AVLTree* tree, const String& low,
                            const String& high, TextbookList* out) {
  TextbookListClear(out);
  if (!tree->root || low > high) {
    return;
  }
  avl_range_publisher(tree->root, low, high, out);
}
