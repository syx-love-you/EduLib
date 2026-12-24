#include "catalog.h"

#include <new>
#include <climits>

static void SetError(String* error, const String& message) {
  if (error) {
    *error = message;
  }
}

void CatalogInit(Catalog* catalog) {
  TextbookListInit(&catalog->books);
  HashInit(&catalog->byIsbn);
  TrieInit(&catalog->titleTrie);
  TrieInit(&catalog->authorTrie);
  AvlInit(&catalog->byPublisher, INDEX_PUBLISHER);
  AvlInit(&catalog->byYear, INDEX_YEAR);
  AvlInit(&catalog->byPrice, INDEX_PRICE);
  AvlInit(&catalog->byStock, INDEX_STOCK);
  QueueInit(&catalog->pickupQueue);
  ListInit(&catalog->selections);
  OpStackInit(&catalog->undoStack);
  catalog->nextRecordId = 1;
  catalog->nextRequestId = 1;
}

void CatalogDestroy(Catalog* catalog) {
  TrieDestroy(&catalog->titleTrie);
  TrieDestroy(&catalog->authorTrie);
  AvlDestroy(&catalog->byPublisher);
  AvlDestroy(&catalog->byYear);
  AvlDestroy(&catalog->byPrice);
  AvlDestroy(&catalog->byStock);
  HashDestroy(&catalog->byIsbn);
  QueueDestroy(&catalog->pickupQueue);
  ListDestroy(&catalog->selections);
  OpStackDestroy(&catalog->undoStack);
  for (size_t i = 0; i < catalog->books.size; ++i) {
    delete catalog->books.items[i];
  }
  TextbookListDestroy(&catalog->books);
}

size_t CatalogSize(const Catalog* catalog) { return catalog->books.size; }

Textbook* CatalogFindByIsbn(const Catalog* catalog, const String& isbn) {
  return HashFind(&catalog->byIsbn, isbn);
}

static void CatalogDetachBookFromIndexes(Catalog* catalog, Textbook* book) {
  HashDelete(&catalog->byIsbn, book->isbn);
  TrieRemove(&catalog->titleTrie, book->title, book);
  TrieRemove(&catalog->authorTrie, book->author, book);
  AvlDelete(&catalog->byPublisher, book);
  AvlDelete(&catalog->byYear, book);
  AvlDelete(&catalog->byPrice, book);
  AvlDelete(&catalog->byStock, book);
}

bool CatalogAddBook(Catalog* catalog, const Textbook& book, String* error) {
  if (!IsValidTextbook(book, error)) {
    return false;
  }
  if (CatalogFindByIsbn(catalog, book.isbn)) {
    SetError(error, "重复 ISBN：该教材已存在");
    return false;
  }
  Textbook* bookPtr = new (std::nothrow) Textbook(book);
  if (!bookPtr) {
    SetError(error, "内存不足，无法添加教材");
    return false;
  }
  bool ok = HashInsert(&catalog->byIsbn, bookPtr);
  if (ok) {
    ok = TrieInsert(&catalog->titleTrie, bookPtr->title, bookPtr);
  }
  if (ok) {
    ok = TrieInsert(&catalog->authorTrie, bookPtr->author, bookPtr);
  }
  if (ok) {
    ok = AvlInsert(&catalog->byPublisher, bookPtr);
  }
  if (ok) {
    ok = AvlInsert(&catalog->byYear, bookPtr);
  }
  if (ok) {
    ok = AvlInsert(&catalog->byPrice, bookPtr);
  }
  if (ok) {
    ok = AvlInsert(&catalog->byStock, bookPtr);
  }
  if (ok) {
    ok = TextbookListPush(&catalog->books, bookPtr);
  }
  if (!ok) {
    CatalogDetachBookFromIndexes(catalog, bookPtr);
    delete bookPtr;
    SetError(error, "内存不足，添加教材失败");
    return false;
  }
  return true;
}

bool CatalogDeleteBook(Catalog* catalog, const String& isbn,
                       String* error) {
  Textbook* book = CatalogFindByIsbn(catalog, isbn);
  if (!book) {
    SetError(error, "查询不存在教材：ISBN " + isbn);
    return false;
  }
  if (ListFindByIsbn(&catalog->selections, isbn)) {
    SetError(error, "该教材存在选用记录，请先取消选用后再删除");
    return false;
  }
  if (QueueContainsIsbn(&catalog->pickupQueue, isbn)) {
    SetError(error, "该教材存在待领用队列请求，无法删除");
    return false;
  }
  // A later book may reuse this ISBN. Preserve the order of unrelated undo entries.
  OpStack& history = catalog->undoStack;
  size_t kept = 0;
  for (size_t i = 0; i < history.size; ++i) {
    if (history.data[i].isbn == isbn) continue;
    if (kept != i) history.data[kept] = history.data[i];
    ++kept;
  }
  while (history.size > kept) history.data[--history.size] = OperationRecord{};
  CatalogDetachBookFromIndexes(catalog, book);
  for (size_t i = 0; i < catalog->books.size; ++i) {
    if (catalog->books.items[i] == book) {
      catalog->books.items[i] = catalog->books.items[--catalog->books.size];
      break;
    }
  }
  delete book;
  return true;
}

static bool CatalogSetStock(Catalog* catalog, Textbook* book, int newStock) {
  if (newStock < 0) {
    return false;
  }
  int oldStock = book->stock;
  if (oldStock == newStock) {
    return true;
  }
  if (!AvlDelete(&catalog->byStock, book)) {
    return false;
  }
  book->stock = newStock;
  if (!AvlInsert(&catalog->byStock, book)) {
    book->stock = oldStock;
    AvlInsert(&catalog->byStock, book);
    return false;
  }
  return true;
}

bool CatalogAdjustStock(Catalog* catalog, const String& isbn, int delta,
                        String* error) {
  Textbook* book = CatalogFindByIsbn(catalog, isbn);
  if (!book) {
    SetError(error, "查询不存在教材：ISBN " + isbn);
    return false;
  }
  if (delta == 0) {
    SetError(error, "库存变化量不能为 0");
    return false;
  }
  long long newStockLL = static_cast<long long>(book->stock) + delta;
  if (newStockLL < 0) {
    SetError(error, "库存不足：调整后库存不能为负数");
    return false;
  }
  if (newStockLL > 1000000000LL) {
    SetError(error, "库存数值过大");
    return false;
  }
  int oldStock = book->stock;
  if (!CatalogSetStock(catalog, book, static_cast<int>(newStockLL))) {
    SetError(error, "库存索引更新失败");
    return false;
  }
  OperationRecord record;
  record.type = OP_STOCK_CHANGE;
  record.isbn = isbn;
  record.oldStock = oldStock;
  if (!OpStackPush(&catalog->undoStack, record)) {
    CatalogSetStock(catalog, book, oldStock);
    SetError(error, "撤销栈内存不足，库存调整失败");
    return false;
  }
  return true;
}

void CatalogPrefixTitle(const Catalog* catalog, const String& prefix,
                        TextbookList* out) {
  TriePrefixSearch(&catalog->titleTrie, prefix, out);
}

void CatalogPrefixAuthor(const Catalog* catalog, const String& prefix,
                         TextbookList* out) {
  TriePrefixSearch(&catalog->authorTrie, prefix, out);
}

void CatalogFilterPublisher(const Catalog* catalog,
                            const String& publisher, TextbookList* out) {
  AvlRangeQueryPublisher(&catalog->byPublisher, publisher, publisher, out);
}

void CatalogFilterYear(const Catalog* catalog, int lowYear, int highYear,
                       TextbookList* out) {
  AvlRangeQueryNumber(&catalog->byYear, lowYear, highYear, out);
}

void CatalogFilterPrice(const Catalog* catalog, long long lowCents,
                        long long highCents, TextbookList* out) {
  AvlRangeQueryNumber(&catalog->byPrice, lowCents, highCents, out);
}

bool CatalogTopN(const Catalog* catalog, int field, bool ascending, size_t n,
                 TextbookList* out) {
  return TopNByField(catalog->books, field, ascending, n, out);
}

void CatalogStockReminder(const Catalog* catalog, int threshold,
                          TextbookList* out) {
  if (threshold <= 0) {
    TextbookListClear(out);
    return;
  }
  AvlRangeQueryNumber(&catalog->byStock, 0,
                      static_cast<long long>(threshold) - 1, out);
}

bool CatalogEnqueuePickup(Catalog* catalog, const String& studentNo,
                          const String& isbn, int quantity,
                          int* outRequestId, String* error) {
  if (studentNo.empty()) {
    SetError(error, "学号/班级不能为空");
    return false;
  }
  if (quantity <= 0) {
    SetError(error, "领用数量必须大于 0");
    return false;
  }
  if (!CatalogFindByIsbn(catalog, isbn)) {
    SetError(error, "查询不存在教材：ISBN " + isbn);
    return false;
  }
  if (QueueIsFull(&catalog->pickupQueue)) {
    SetError(error, "领用队列已满，无法入队");
    return false;
  }
  if (catalog->nextRequestId == INT_MAX) {
    SetError(error, "编号已达上限");
    return false;
  }
  PickupRequest request;
  request.requestId = catalog->nextRequestId;
  request.studentNo = studentNo;
  request.isbn = isbn;
  request.quantity = quantity;
  if (!QueueEnQueue(&catalog->pickupQueue, request)) {
    SetError(error, "领用队列入队失败");
    return false;
  }
  catalog->nextRequestId++;
  if (outRequestId) {
    *outRequestId = request.requestId;
  }
  return true;
}

bool CatalogServePickup(Catalog* catalog, PickupRequest* servedOut,
                        String* error) {
  const PickupRequest* front = QueueFront(&catalog->pickupQueue);
  if (!front) {
    SetError(error, "领用队列为空，无法出队");
    return false;
  }
  PickupRequest request = *front;
  Textbook* book = CatalogFindByIsbn(catalog, request.isbn);
  if (!book) {
    SetError(error, "领用请求中的教材不存在：ISBN " + request.isbn);
    return false;
  }
  if (book->stock < request.quantity) {
    SetError(error, "库存不足，无法完成领用：当前库存 " +
                        IntToString(book->stock) + "，需求 " +
                        IntToString(request.quantity));
    return false;
  }
  int oldStock = book->stock;
  if (!CatalogSetStock(catalog, book, oldStock - request.quantity)) {
    SetError(error, "库存索引更新失败");
    return false;
  }
  PickupRequest dequeued;
  QueueDeQueue(&catalog->pickupQueue, &dequeued);
  OperationRecord record;
  record.type = OP_PICKUP_SERVE;
  record.isbn = request.isbn;
  record.quantity = request.quantity;
  record.oldStock = oldStock;
  record.request = request;
  if (!OpStackPush(&catalog->undoStack, record)) {
    CatalogSetStock(catalog, book, oldStock);
    QueuePushFront(&catalog->pickupQueue, request);
    SetError(error, "撤销栈内存不足，领用失败");
    return false;
  }
  if (servedOut) {
    *servedOut = request;
  }
  return true;
}

bool CatalogAddSelection(Catalog* catalog, const SelectionRecord& input,
                         int* outRecordId, String* error) {
  if (input.courseName.empty()) {
    SetError(error, "课程名称不能为空");
    return false;
  }
  if (input.semester.empty()) {
    SetError(error, "学期不能为空");
    return false;
  }
  if (input.quantity <= 0) {
    SetError(error, "选用数量必须大于 0");
    return false;
  }
  if (!CatalogFindByIsbn(catalog, input.isbn)) {
    SetError(error, "查询不存在教材：ISBN " + input.isbn);
    return false;
  }
  if (catalog->nextRecordId == INT_MAX) {
    SetError(error, "编号已达上限");
    return false;
  }
  SelectionRecord record = input;
  record.recordId = catalog->nextRecordId;
  if (!ListInsert(&catalog->selections, record)) {
    SetError(error, "内存不足，无法新增选用记录");
    return false;
  }
  OperationRecord op;
  op.type = OP_SELECT_ADD;
  op.recordId = record.recordId;
  op.isbn = record.isbn;
  op.quantity = record.quantity;
  if (!OpStackPush(&catalog->undoStack, op)) {
    ListDelete(&catalog->selections, record.recordId, nullptr);
    SetError(error, "撤销栈内存不足，新增选用失败");
    return false;
  }
  catalog->nextRecordId++;
  if (outRecordId) {
    *outRecordId = record.recordId;
  }
  return true;
}

bool CatalogCancelSelection(Catalog* catalog, int recordId,
                            String* error) {
  SelectionRecord snapshot;
  if (!ListDelete(&catalog->selections, recordId, &snapshot)) {
    SetError(error, "选用记录不存在：记录编号 " + IntToString(recordId));
    return false;
  }
  OperationRecord op;
  op.type = OP_SELECT_CANCEL;
  op.recordId = recordId;
  op.isbn = snapshot.isbn;
  op.quantity = snapshot.quantity;
  op.snapshot = snapshot;
  if (!OpStackPush(&catalog->undoStack, op)) {
    ListInsert(&catalog->selections, snapshot);
    SetError(error, "撤销栈内存不足，取消选用失败");
    return false;
  }
  return true;
}

bool CatalogUndoLast(Catalog* catalog, String* messageOut,
                     String* error) {
  const OperationRecord* top = OpStackTop(&catalog->undoStack);
  if (!top) {
    SetError(error, "没有可撤销的操作");
    return false;
  }
  OperationRecord record = *top;
  String message;
  switch (record.type) {
    case OP_SELECT_ADD: {
      SelectionRecord removed;
      if (!ListDelete(&catalog->selections, record.recordId, &removed)) {
        SetError(error, "撤销失败：选用记录不存在");
        return false;
      }
      message = "已撤销选用登记：记录编号 " +
                IntToString(record.recordId);
      break;
    }
    case OP_SELECT_CANCEL: {
      if (!ListInsert(&catalog->selections, record.snapshot)) {
        SetError(error, "撤销失败：内存不足");
        return false;
      }
      message = "已撤销取消选用：记录编号 " +
                IntToString(record.recordId);
      break;
    }
    case OP_PICKUP_SERVE: {
      Textbook* book = CatalogFindByIsbn(catalog, record.isbn);
      if (!book) {
        SetError(error, "撤销失败：教材不存在，ISBN " + record.isbn);
        return false;
      }
      int currentStock = book->stock;
      if (!CatalogSetStock(catalog, book, record.oldStock)) {
        SetError(error, "撤销失败：库存索引更新失败");
        return false;
      }
      if (!QueuePushFront(&catalog->pickupQueue, record.request)) {
        CatalogSetStock(catalog, book, currentStock);
        SetError(error, "撤销失败：领用队列回退失败");
        return false;
      }
      message = "已撤销领用出队：请求编号 " +
                IntToString(record.request.requestId) +
                "，库存已恢复为 " + IntToString(record.oldStock);
      break;
    }
    case OP_STOCK_CHANGE: {
      Textbook* book = CatalogFindByIsbn(catalog, record.isbn);
      if (!book) {
        SetError(error, "撤销失败：教材不存在，ISBN " + record.isbn);
        return false;
      }
      if (!CatalogSetStock(catalog, book, record.oldStock)) {
        SetError(error, "撤销失败：库存索引更新失败");
        return false;
      }
      message = "已撤销库存调整：ISBN " + record.isbn + "，库存恢复为 " +
                IntToString(record.oldStock);
      break;
    }
  }
  OpStackPop(&catalog->undoStack, nullptr);
  if (messageOut) {
    *messageOut = message;
  }
  return true;
}
