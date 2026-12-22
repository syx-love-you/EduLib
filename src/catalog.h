#ifndef CATALOG_H_
#define CATALOG_H_

#include <cstddef>
#include "my_string.h"

#include "avl_tree.h"
#include "circular_queue.h"
#include "hash_table.h"
#include "heap_topn.h"
#include "linked_list.h"
#include "op_stack.h"
#include "textbook.h"
#include "trie.h"

struct Catalog {
  TextbookList books;
  HashTable byIsbn;
  Trie titleTrie;
  Trie authorTrie;
  AVLTree byPublisher;
  AVLTree byYear;
  AVLTree byPrice;
  AVLTree byStock;
  CircularQueue pickupQueue;
  LinkedList selections;
  OpStack undoStack;
  int nextRecordId = 1;
  int nextRequestId = 1;
};

void CatalogInit(Catalog* catalog);
void CatalogDestroy(Catalog* catalog);
size_t CatalogSize(const Catalog* catalog);

bool CatalogAddBook(Catalog* catalog, const Textbook& book, String* error);
bool CatalogDeleteBook(Catalog* catalog, const String& isbn,
                       String* error);
bool CatalogAdjustStock(Catalog* catalog, const String& isbn,
                        int delta, String* error);

Textbook* CatalogFindByIsbn(const Catalog* catalog, const String& isbn);
void CatalogPrefixTitle(const Catalog* catalog, const String& prefix,
                        TextbookList* out);
void CatalogPrefixAuthor(const Catalog* catalog, const String& prefix,
                         TextbookList* out);
void CatalogFilterPublisher(const Catalog* catalog,
                            const String& publisher, TextbookList* out);
void CatalogFilterYear(const Catalog* catalog, int lowYear, int highYear,
                       TextbookList* out);
void CatalogFilterPrice(const Catalog* catalog, long long lowCents,
                        long long highCents, TextbookList* out);
bool CatalogTopN(const Catalog* catalog, int field, bool ascending, size_t n,
                 TextbookList* out);
void CatalogStockReminder(const Catalog* catalog, int threshold,
                          TextbookList* out);

bool CatalogEnqueuePickup(Catalog* catalog, const String& studentNo,
                          const String& isbn, int quantity,
                          int* outRequestId, String* error);
bool CatalogServePickup(Catalog* catalog, PickupRequest* servedOut,
                        String* error);

bool CatalogAddSelection(Catalog* catalog, const SelectionRecord& input,
                         int* outRecordId, String* error);
bool CatalogCancelSelection(Catalog* catalog, int recordId,
                            String* error);
bool CatalogUndoLast(Catalog* catalog, String* messageOut,
                     String* error);

#endif  // CATALOG_H_
