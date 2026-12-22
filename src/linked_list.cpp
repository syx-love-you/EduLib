/* 034254331 何疆鑫*/

#include "linked_list.h"

#include <new>

void ListInit(LinkedList* list) {
  list->head = nullptr;
  list->tail = nullptr;
  list->size = 0;
}

void ListDestroy(LinkedList* list) {
  SelectionNode* node = list->head;
  while (node) {
    SelectionNode* next = node->next;
    delete node;
    node = next;
  }
  list->head = nullptr;
  list->tail = nullptr;
  list->size = 0;
}

bool ListInsert(LinkedList* list, const SelectionRecord& record) {
  SelectionNode* node = new (std::nothrow) SelectionNode();
  if (!node) {
    return false;
  }
  node->record = record;
  node->next = nullptr;
  if (list->tail) {
    list->tail->next = node;
  } else {
    list->head = node;
  }
  list->tail = node;
  list->size++;
  return true;
}

bool ListDelete(LinkedList* list, int recordId, SelectionRecord* removedOut) {
  SelectionNode* prev = nullptr;
  SelectionNode* node = list->head;
  while (node) {
    if (node->record.recordId == recordId) {
      if (prev) {
        prev->next = node->next;
      } else {
        list->head = node->next;
      }
      if (list->tail == node) {
        list->tail = prev;
      }
      if (removedOut) {
        *removedOut = node->record;
      }
      delete node;
      list->size--;
      return true;
    }
    prev = node;
    node = node->next;
  }
  return false;
}

SelectionNode* ListFind(LinkedList* list, int recordId) {
  for (SelectionNode* node = list->head; node; node = node->next) {
    if (node->record.recordId == recordId) {
      return node;
    }
  }
  return nullptr;
}

const SelectionNode* ListFind(const LinkedList* list, int recordId) {
  for (const SelectionNode* node = list->head; node; node = node->next) {
    if (node->record.recordId == recordId) {
      return node;
    }
  }
  return nullptr;
}

const SelectionNode* ListFindByIsbn(const LinkedList* list,
                                    const String& isbn) {
  for (const SelectionNode* node = list->head; node; node = node->next) {
    if (node->record.isbn == isbn) {
      return node;
    }
  }
  return nullptr;
}

void ListTraverse(const LinkedList* list,
                  void (*visit)(const SelectionRecord&, void*), void* arg) {
  for (const SelectionNode* node = list->head; node; node = node->next) {
    visit(node->record, arg);
  }
}

size_t ListSize(const LinkedList* list) { return list->size; }
