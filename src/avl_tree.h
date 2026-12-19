#ifndef AVL_TREE_H_
#define AVL_TREE_H_

#include <cstddef>
#include "my_string.h"

#include "textbook.h"

struct AVLNode {
  Textbook* book = nullptr;
  AVLNode* left = nullptr;
  AVLNode* right = nullptr;
  int height = 1;
};

struct AVLTree {
  AVLNode* root = nullptr;
  int field = INDEX_YEAR;
  size_t size = 0;
};

int AvlHeight(const AVLNode* node);
void AvlInit(AVLTree* tree, int field);
void AvlDestroy(AVLTree* tree);
bool AvlInsert(AVLTree* tree, Textbook* book);
bool AvlDelete(AVLTree* tree, const Textbook* book);
Textbook* AvlFind(const AVLTree* tree, const Textbook* keyBook);
void AvlRangeQueryNumber(const AVLTree* tree, long long low, long long high,
                         TextbookList* out);
void AvlRangeQueryPublisher(const AVLTree* tree, const String& low,
                            const String& high, TextbookList* out);

#endif  // AVL_TREE_H_
