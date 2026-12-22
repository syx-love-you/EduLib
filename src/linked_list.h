/* 034254331 何疆鑫*/

#ifndef LINKED_LIST_H_
#define LINKED_LIST_H_

#include <cstddef>
#include "my_string.h"

struct SelectionRecord {
  int recordId = 0;
  String courseName;
  String isbn;
  int quantity = 0;
  String semester;
};

struct SelectionNode {
  SelectionRecord record;
  SelectionNode* next = nullptr;
};

struct LinkedList {
  SelectionNode* head = nullptr;
  SelectionNode* tail = nullptr;
  size_t size = 0;
};

void ListInit(LinkedList* list);
void ListDestroy(LinkedList* list);
bool ListInsert(LinkedList* list, const SelectionRecord& record);
bool ListDelete(LinkedList* list, int recordId,
                SelectionRecord* removedOut = nullptr);
SelectionNode* ListFind(LinkedList* list, int recordId);
const SelectionNode* ListFind(const LinkedList* list, int recordId);
const SelectionNode* ListFindByIsbn(const LinkedList* list,
                                    const String& isbn);
void ListTraverse(const LinkedList* list,
                  void (*visit)(const SelectionRecord&, void*), void* arg);
size_t ListSize(const LinkedList* list);

#endif  // LINKED_LIST_H_
