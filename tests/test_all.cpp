#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include "my_string.h"

#include "avl_tree.h"
#include "catalog.h"
#include "circular_queue.h"
#include "hash_table.h"
#include "heap_topn.h"
#include "linked_list.h"
#include "op_stack.h"
#include "textbook.h"
#include "trie.h"

static int gPass = 0;
static int gFail = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    if (cond) {                                                         \
      gPass++;                                                          \
    } else {                                                            \
      gFail++;                                                          \
      std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);       \
    }                                                                   \
  } while (0)

static void InitBook(Textbook* b, const char* isbn, const char* title,
                     const char* author, const char* publisher, int year,
                     long long cents, int stock) {
  b->isbn = isbn;
  b->title = title;
  b->author = author;
  b->publisher = publisher;
  b->publishYear = year;
  b->priceCents = cents;
  b->stock = stock;
}

static void TestString() {
  String empty;
  CHECK(empty.empty());
  CHECK(empty.size() == 0);
  CHECK(empty.length() == 0);
  CHECK(empty.compare("") == 0);
  CHECK(empty == "");
  CHECK(empty.back() == '\0');

  String text("hello");
  CHECK(text.size() == 5 && text.length() == 5 && !text.empty());
  CHECK(text.compare("hello") == 0);
  CHECK(text.compare("hell") > 0);
  CHECK(text.compare("world") < 0);
  CHECK(text == "hello");
  CHECK(!(text != "hello"));
  CHECK(text < "world");
  CHECK(text > "abc");
  CHECK(text <= "hello");
  CHECK(text >= "hello");

  String copy(text);
  CHECK(copy == text);
  CHECK(copy.c_str() != text.c_str());
  copy[0] = 'H';
  CHECK(copy == "Hello");
  CHECK(text == "hello");

  String assigned;
  assigned = text;
  CHECK(assigned == text);
  assigned = "changed";
  CHECK(assigned == "changed");
  CHECK(text == "hello");

  String built("abc");
  built += "def";
  built += String("ghi");
  built.push_back('!');
  CHECK(built == "abcdefghi!");
  CHECK(built.find('a') == 0);
  CHECK(built.find('g') == 6);
  CHECK(built.find('z') == String::npos);
  CHECK(built.find('a', 1) == String::npos);
  built.pop_back();
  CHECK(built == "abcdefghi");

  CHECK((String("x") + "y" + String("z")) == "xyz");
  CHECK((String("pre") + "fix") == "prefix");
  CHECK(("pre" + String("fix")) == "prefix");
  CHECK((String("a") + String("b")) == "ab");

  String padded("  hello world  ");
  CHECK(padded.trim() == "hello world");
  CHECK(padded.substr(2, 5) == "hello");
  CHECK(padded.substr(2, 2) == "he");
  CHECK(padded.substr(100) == "");
  CHECK(padded.substr(2) == "hello world  ");
  CHECK(padded.starts_with("  he"));
  CHECK(!padded.starts_with("hello"));
  CHECK(String("   ").trim() == "");

  String csv("a,b,c");
  CHECK(csv.find(',', 0) == 1);
  CHECK(csv.find(',', 2) == 3);
  CHECK(csv.find(',', 4) == String::npos);

  String source("move me");
  String moved(static_cast<String&&>(source));
  CHECK(moved == "move me");
  CHECK(source.empty());
  String moveAssigned;
  moveAssigned = static_cast<String&&>(moved);
  CHECK(moveAssigned == "move me");
  CHECK(moved.empty());

  String afterClear("xyz");
  afterClear.clear();
  CHECK(afterClear.empty());
  afterClear.clear();
  CHECK(afterClear == "");
  afterClear.push_back('k');
  CHECK(afterClear == "k");

  CHECK(IntToString(0) == "0");
  CHECK(IntToString(123) == "123");
  CHECK(IntToString(-456) == "-456");
  CHECK(IntToString(-2147483647 - 1) == "-2147483648");
}

static bool ListHasIsbn(const TextbookList& list, const String& isbn) {
  for (size_t i = 0; i < list.size; ++i) {
    if (list.items[i]->isbn == isbn) {
      return true;
    }
  }
  return false;
}

static void TestPriceAndValidation() {
  long long cents = 0;
  CHECK(ParsePriceToCents("39.8", &cents, false) && cents == 3980);
  CHECK(ParsePriceToCents("39.80", &cents, false) && cents == 3980);
  CHECK(ParsePriceToCents("40", &cents, false) && cents == 4000);
  CHECK(ParsePriceToCents(" 12.34 ", &cents, false) && cents == 1234);
  CHECK(ParsePriceToCents("0.01", &cents, false) && cents == 1);
  CHECK(ParsePriceToCents("100000", &cents, false) && cents == 10000000);
  CHECK(!ParsePriceToCents("0", &cents, false));
  CHECK(ParsePriceToCents("0", &cents, true) && cents == 0);
  CHECK(ParsePriceToCents("0.00", &cents, true) && cents == 0);
  CHECK(!ParsePriceToCents("-1", &cents, false));
  CHECK(!ParsePriceToCents("abc", &cents, false));
  CHECK(!ParsePriceToCents("12.345", &cents, false));
  CHECK(!ParsePriceToCents("12.", &cents, false));
  CHECK(!ParsePriceToCents(".5", &cents, false));
  CHECK(!ParsePriceToCents("", &cents, false));
  CHECK(!ParsePriceToCents("100000.01", &cents, false));
  CHECK(FormatPrice(3980) == "39.80");
  CHECK(FormatPrice(5) == "0.05");

  Textbook b;
  String err;
  InitBook(&b, "9780000000001", "高等数学", "张伟", "高等教育出版社", 2020,
           3980, 10);
  CHECK(IsValidTextbook(b, &err));
  Textbook bad = b;
  bad.isbn = "12A";
  CHECK(!IsValidTextbook(bad, &err));
  bad = b;
  bad.title = "";
  CHECK(!IsValidTextbook(bad, &err));
  bad = b;
  bad.publishYear = 1800;
  CHECK(!IsValidTextbook(bad, &err));
  bad = b;
  bad.priceCents = 0;
  CHECK(!IsValidTextbook(bad, &err));
  bad = b;
  bad.stock = -1;
  CHECK(!IsValidTextbook(bad, &err));
}

static void TestHashTable() {
  HashTable ht;
  HashInit(&ht);
  CHECK(HashSize(&ht) == 0);
  CHECK(HashFind(&ht, "9780000000000") == nullptr);
  CHECK(!HashDelete(&ht, "9780000000000", nullptr));

  const int kCount = 200;
  Textbook* books = new Textbook[kCount];
  for (int i = 0; i < kCount; ++i) {
    char isbn[32];
    std::snprintf(isbn, sizeof(isbn), "978%010d", i + 1);
    InitBook(&books[i], isbn, "测试教材", "作者", "出版社", 2020, 1000, i);
    CHECK(HashInsert(&ht, &books[i]));
  }
  CHECK(HashSize(&ht) == static_cast<size_t>(kCount));
  CHECK(!HashInsert(&ht, &books[0]));
  CHECK(HashSize(&ht) == static_cast<size_t>(kCount));
  CHECK(HashFind(&ht, books[0].isbn) == &books[0]);
  CHECK(HashFind(&ht, books[123].isbn) == &books[123]);
  CHECK(HashFind(&ht, "9789999999999") == nullptr);

  for (int i = 0; i < kCount; i += 3) {
    Textbook* removed = nullptr;
    CHECK(HashDelete(&ht, books[i].isbn, &removed));
    CHECK(removed == &books[i]);
    CHECK(HashFind(&ht, books[i].isbn) == nullptr);
  }
  CHECK(!HashDelete(&ht, books[0].isbn, nullptr));
  for (int i = 1; i < kCount; ++i) {
    bool deleted = (i % 3) == 0;
    CHECK((HashFind(&ht, books[i].isbn) == nullptr) == deleted);
  }
  for (int i = 1; i < kCount; ++i) {
    if (i % 3 != 0) {
      CHECK(HashDelete(&ht, books[i].isbn, nullptr));
    }
  }
  CHECK(HashSize(&ht) == 0);
  HashDestroy(&ht);
  delete[] books;
}

static void TestTrie() {
  Textbook b1;
  Textbook b2;
  Textbook b3;
  Textbook b4;
  InitBook(&b1, "9780000000001", "Data Structure", "Alice", "P", 2020, 100,
           1);
  InitBook(&b2, "9780000000002", "Data Mining", "Alice", "P", 2020, 100, 1);
  InitBook(&b3, "9780000000003", "Database", "Bob", "P", 2020, 100, 1);
  InitBook(&b4, "9780000000004", "高等数学", "张伟", "P", 2020, 100, 1);

  Trie titles;
  Trie authors;
  TrieInit(&titles);
  TrieInit(&authors);
  CHECK(TrieInsert(&titles, b1.title, &b1));
  CHECK(TrieInsert(&titles, b2.title, &b2));
  CHECK(TrieInsert(&titles, b3.title, &b3));
  CHECK(TrieInsert(&titles, b4.title, &b4));
  CHECK(!TrieInsert(&titles, b1.title, &b1));
  CHECK(TrieInsert(&authors, b1.author, &b1));
  CHECK(TrieInsert(&authors, b2.author, &b2));
  CHECK(TrieInsert(&authors, b3.author, &b3));
  CHECK(TrieInsert(&authors, b4.author, &b4));

  TextbookList out;
  TextbookListInit(&out);
  TriePrefixSearch(&titles, "dat", &out);
  CHECK(out.size == 3);
  CHECK(ListHasIsbn(out, "9780000000001"));
  CHECK(ListHasIsbn(out, "9780000000002"));
  CHECK(ListHasIsbn(out, "9780000000003"));
  TriePrefixSearch(&titles, "DATA S", &out);
  CHECK(out.size == 1 && ListHasIsbn(out, "9780000000001"));
  TriePrefixSearch(&titles, "高等", &out);
  CHECK(out.size == 1 && ListHasIsbn(out, "9780000000004"));
  TriePrefixSearch(&titles, "xyz", &out);
  CHECK(out.size == 0);
  TriePrefixSearch(&titles, "", &out);
  CHECK(out.size == 0);

  TriePrefixSearch(&authors, "ali", &out);
  CHECK(out.size == 2);
  TriePrefixSearch(&authors, "BOB", &out);
  CHECK(out.size == 1 && ListHasIsbn(out, "9780000000003"));

  CHECK(!TrieRemove(&titles, b2.title, &b3));
  CHECK(TrieRemove(&titles, b2.title, &b2));
  TriePrefixSearch(&titles, "data", &out);
  CHECK(out.size == 2);
  CHECK(!ListHasIsbn(out, "9780000000002"));

  TextbookListDestroy(&out);
  TrieDestroy(&titles);
  TrieDestroy(&authors);
}

static long long FieldForTest(const Textbook* b, int field) {
  if (field == FIELD_PRICE) return b->priceCents;
  if (field == FIELD_YEAR) return b->publishYear;
  return b->stock;
}

static void TestAVLTree() {
  const int kN = 500;
  Textbook* books = new Textbook[kN];
  for (int i = 0; i < kN; ++i) {
    char isbn[32];
    std::snprintf(isbn, sizeof(isbn), "978%010d", i + 1);
    char pub[16];
    std::snprintf(pub, sizeof(pub), "P%d", i % 10);
    InitBook(&books[i], isbn, "T", "A", pub, 2000 + i,
             static_cast<long long>((i * 37) % 10000 + 1), i % 100);
  }

  AVLTree byYear;
  AvlInit(&byYear, INDEX_YEAR);
  for (int i = 0; i < kN; ++i) {
    CHECK(AvlInsert(&byYear, &books[i]));
  }
  CHECK(byYear.size == static_cast<size_t>(kN));
  CHECK(!AvlInsert(&byYear, &books[0]));
  CHECK(AvlHeight(byYear.root) <= 20);
  CHECK(AvlFind(&byYear, &books[100]) == &books[100]);
  Textbook missing = books[0];
  missing.isbn = "9789999999999";
  CHECK(AvlFind(&byYear, &missing) == nullptr);

  TextbookList out;
  TextbookListInit(&out);
  AvlRangeQueryNumber(&byYear, 2010, 2019, &out);
  CHECK(out.size == 10);
  for (size_t i = 0; i < out.size; ++i) {
    CHECK(out.items[i]->publishYear >= 2010 &&
          out.items[i]->publishYear <= 2019);
    if (i > 0) {
      CHECK(CompareBookField(out.items[i - 1], out.items[i], FIELD_YEAR) <= 0);
    }
  }
  AvlRangeQueryNumber(&byYear, 2019, 2010, &out);
  CHECK(out.size == 0);
  AvlRangeQueryNumber(&byYear, 3000, 3100, &out);
  CHECK(out.size == 0);

  AVLTree byPublisher;
  AvlInit(&byPublisher, INDEX_PUBLISHER);
  for (int i = 0; i < kN; ++i) {
    CHECK(AvlInsert(&byPublisher, &books[i]));
  }
  AvlRangeQueryPublisher(&byPublisher, "P3", "P3", &out);
  CHECK(out.size == 50);
  for (size_t i = 0; i < out.size; ++i) {
    CHECK(out.items[i]->publisher == "P3");
  }
  AvlRangeQueryPublisher(&byPublisher, "P1", "P2", &out);
  CHECK(out.size == 100);

  AVLTree byPrice;
  AvlInit(&byPrice, INDEX_PRICE);
  for (int i = 0; i < kN; ++i) {
    CHECK(AvlInsert(&byPrice, &books[i]));
  }
  AvlRangeQueryNumber(&byPrice, 1000, 2000, &out);
  size_t expected = 0;
  for (int i = 0; i < kN; ++i) {
    if (FieldForTest(&books[i], FIELD_PRICE) >= 1000 &&
        FieldForTest(&books[i], FIELD_PRICE) <= 2000) {
      expected++;
    }
  }
  CHECK(out.size == expected);
  for (size_t i = 1; i < out.size; ++i) {
    CHECK(CompareBookField(out.items[i - 1], out.items[i], FIELD_PRICE) <= 0);
  }

  for (int i = 0; i < kN; i += 5) {
    CHECK(AvlDelete(&byPrice, &books[i]));
    CHECK(AvlFind(&byPrice, &books[i]) == nullptr);
  }
  CHECK(byPrice.size == static_cast<size_t>(kN - kN / 5));
  CHECK(!AvlDelete(&byPrice, &books[0]));
  for (int i = 0; i < kN; ++i) {
    if (i % 5 == 0) {
      CHECK(!AvlDelete(&byPrice, &books[i]));
    } else {
      CHECK(AvlDelete(&byPrice, &books[i]));
    }
  }
  CHECK(byPrice.size == 0);

  AvlDestroy(&byYear);
  AvlDestroy(&byPublisher);
  AvlDestroy(&byPrice);
  TextbookListDestroy(&out);
  delete[] books;
}

static int RefOrder(const Textbook* a, const Textbook* b, int field,
                    bool ascending) {
  long long va = FieldForTest(a, field);
  long long vb = FieldForTest(b, field);
  if (va != vb) {
    int cmp = va < vb ? -1 : 1;
    return ascending ? cmp : -cmp;
  }
  return a->isbn.compare(b->isbn);
}

static void TestTopN() {
  const int kN = 100;
  Textbook* books = new Textbook[kN];
  for (int i = 0; i < kN; ++i) {
    char isbn[32];
    std::snprintf(isbn, sizeof(isbn), "978%010d", i + 1);
    InitBook(&books[i], isbn, "T", "A", "P", 2000 + (i * 17) % 25,
             static_cast<long long>((i * 37) % 1000 + 1), (i * 53) % 100);
  }
  TextbookList all;
  TextbookListInit(&all);
  for (int i = 0; i < kN; ++i) {
    TextbookListPush(&all, &books[i]);
  }

  int fields[] = {FIELD_PRICE, FIELD_YEAR, FIELD_STOCK};
  size_t ns[] = {0, 1, 10, 50, 100, 200};
  for (int fi = 0; fi < 3; ++fi) {
    int field = fields[fi];
    for (int dir = 0; dir < 2; ++dir) {
      bool asc = dir == 0;
      Textbook** ref = new Textbook*[kN];
      for (int i = 0; i < kN; ++i) ref[i] = &books[i];
      for (int i = 0; i < kN; ++i) {
        for (int j = 0; j + 1 < kN - i; ++j) {
          if (RefOrder(ref[j], ref[j + 1], field, asc) > 0) {
            Textbook* t = ref[j];
            ref[j] = ref[j + 1];
            ref[j + 1] = t;
          }
        }
      }
      for (size_t ni = 0; ni < sizeof(ns) / sizeof(ns[0]); ++ni) {
        size_t n = ns[ni];
        size_t expected = (n == 0 || n >= static_cast<size_t>(kN))
                              ? static_cast<size_t>(kN)
                              : n;
        TextbookList out;
        TextbookListInit(&out);
        CHECK(TopNByField(all, field, asc, n, &out));
        CHECK(out.size == expected);
        for (size_t i = 0; i < out.size; ++i) {
          CHECK(out.items[i]->isbn == ref[i]->isbn);
        }
        if (out.size >= 2) {
          for (size_t i = 1; i < out.size; ++i) {
            CHECK(CompareBookOrder(out.items[i - 1], out.items[i], field,
                                   asc) <= 0);
          }
        }
        TextbookListDestroy(&out);
      }
      delete[] ref;
    }
  }

  TextbookList empty;
  TextbookListInit(&empty);
  TextbookList out;
  TextbookListInit(&out);
  CHECK(TopNByField(empty, FIELD_PRICE, false, 0, &out));
  CHECK(out.size == 0);
  TextbookListDestroy(&empty);
  TextbookListDestroy(&out);
  TextbookListDestroy(&all);
  delete[] books;
}

static void TestCircularQueue() {
  CircularQueue q;
  QueueInit(&q, 4);
  CHECK(QueueIsEmpty(&q));
  CHECK(!QueueIsFull(&q));
  CHECK(QueueFront(&q) == nullptr);
  PickupRequest out;
  CHECK(!QueueDeQueue(&q, &out));

  PickupRequest r;
  r.requestId = 1;
  r.studentNo = "S1";
  r.isbn = "A";
  r.quantity = 1;
  CHECK(QueuePushFront(&q, r));
  CHECK(QueueSize(&q) == 1);
  CHECK(QueueFront(&q)->requestId == 1);
  CHECK(QueueDeQueue(&q, &out) && out.requestId == 1);
  CHECK(QueueIsEmpty(&q));

  for (int i = 1; i <= 4; ++i) {
    r.requestId = i;
    r.isbn = i % 2 == 0 ? "A" : "B";
    CHECK(QueueEnQueue(&q, r));
  }
  CHECK(QueueIsFull(&q));
  r.requestId = 5;
  CHECK(!QueueEnQueue(&q, r));
  CHECK(QueueFront(&q)->requestId == 1);
  CHECK(QueueContainsIsbn(&q, "A"));
  CHECK(!QueueContainsIsbn(&q, "Z"));

  CHECK(QueueDeQueue(&q, &out) && out.requestId == 1);
  CHECK(QueueDeQueue(&q, &out) && out.requestId == 2);
  r.requestId = 5;
  CHECK(QueueEnQueue(&q, r));
  r.requestId = 6;
  CHECK(QueueEnQueue(&q, r));
  CHECK(QueueIsFull(&q));
  int expectedOrder[] = {3, 4, 5, 6};
  for (int i = 0; i < 4; ++i) {
    CHECK(QueueDeQueue(&q, &out));
    CHECK(out.requestId == expectedOrder[i]);
  }
  CHECK(QueueIsEmpty(&q));

  r.requestId = 7;
  CHECK(QueueEnQueue(&q, r));
  r.requestId = 8;
  CHECK(QueuePushFront(&q, r));
  CHECK(QueueDeQueue(&q, &out) && out.requestId == 8);
  CHECK(QueueDeQueue(&q, &out) && out.requestId == 7);
  QueueDestroy(&q);

  CircularQueue big;
  QueueInit(&big);
  CHECK(big.capacity == kPickupQueueCapacity);
  QueueDestroy(&big);
}

static void CollectRecord(const SelectionRecord& r, void* arg) {
  int* sum = static_cast<int*>(arg);
  *sum += r.recordId;
}

static void TestLinkedList() {
  LinkedList list;
  ListInit(&list);
  CHECK(ListSize(&list) == 0);
  CHECK(ListFind(&list, 1) == nullptr);
  SelectionRecord removed;
  CHECK(!ListDelete(&list, 1, &removed));

  SelectionRecord r;
  r.courseName = "数据结构";
  r.isbn = "A";
  r.quantity = 10;
  r.semester = "2026春";
  for (int i = 1; i <= 3; ++i) {
    r.recordId = i;
    r.isbn = i == 2 ? "B" : "A";
    CHECK(ListInsert(&list, r));
  }
  CHECK(ListSize(&list) == 3);
  CHECK(list.head->record.recordId == 1);
  CHECK(list.tail->record.recordId == 3);
  CHECK(ListFind(&list, 2) != nullptr);
  CHECK(ListFindByIsbn(&list, "B") != nullptr);
  int sum = 0;
  ListTraverse(&list, CollectRecord, &sum);
  CHECK(sum == 6);

  CHECK(ListDelete(&list, 2, &removed));
  CHECK(removed.recordId == 2 && removed.isbn == "B");
  CHECK(ListSize(&list) == 2);
  CHECK(list.head->next == list.tail);
  CHECK(ListDelete(&list, 1, &removed));
  CHECK(list.head == list.tail && list.tail->record.recordId == 3);
  CHECK(ListDelete(&list, 3, &removed));
  CHECK(ListSize(&list) == 0 && list.head == nullptr && list.tail == nullptr);
  CHECK(!ListDelete(&list, 3, &removed));
  ListDestroy(&list);
}

static void TestOpStack() {
  OpStack stack;
  OpStackInit(&stack);
  CHECK(OpStackIsEmpty(&stack));
  CHECK(OpStackTop(&stack) == nullptr);
  CHECK(OpStackSize(&stack) == 0);
  OperationRecord out;
  CHECK(!OpStackPop(&stack, &out));

  for (int i = 1; i <= 20; ++i) {
    OperationRecord rec;
    rec.type = OP_STOCK_CHANGE;
    rec.recordId = i;
    rec.oldStock = i * 10;
    CHECK(OpStackPush(&stack, rec));
  }
  CHECK(OpStackSize(&stack) == 20);
  CHECK(OpStackTop(&stack)->recordId == 20);
  for (int i = 20; i >= 1; --i) {
    CHECK(OpStackPop(&stack, &out));
    CHECK(out.recordId == i && out.oldStock == i * 10);
  }
  CHECK(OpStackIsEmpty(&stack));
  OpStackDestroy(&stack);
}

static void TestCatalogQueries() {
  Catalog cat;
  CatalogInit(&cat);
  CHECK(CatalogSize(&cat) == 0);

  Textbook b1;
  InitBook(&b1, "9780000000001", "数据结构与算法", "李四", "清华大学出版社",
           2020, 4550, 3);
  Textbook b2;
  InitBook(&b2, "9780000000002", "高等数学", "张伟", "高等教育出版社", 2018,
           3980, 0);
  Textbook b3;
  InitBook(&b3, "9780000000003", "Data Structures", "Alice", "清华大学出版社",
           2024, 8800, 10);
  Textbook b4;
  InitBook(&b4, "9780000000004", "数据库系统", "张伟", "高等教育出版社", 2021,
           5900, 2);
  Textbook b5;
  InitBook(&b5, "9780000000005", "计算机网络", "王芳", "人民邮电出版社", 2019,
           4200, 8);

  String err;
  CHECK(CatalogAddBook(&cat, b1, &err));
  CHECK(CatalogAddBook(&cat, b2, &err));
  CHECK(CatalogAddBook(&cat, b3, &err));
  CHECK(CatalogAddBook(&cat, b4, &err));
  CHECK(CatalogAddBook(&cat, b5, &err));
  CHECK(CatalogSize(&cat) == 5);
  CHECK(!CatalogAddBook(&cat, b1, &err));
  Textbook bad = b1;
  bad.isbn = "9780000000099";
  bad.priceCents = 0;
  CHECK(!CatalogAddBook(&cat, bad, &err));
  CHECK(CatalogSize(&cat) == 5);

  CHECK(CatalogFindByIsbn(&cat, "9780000000003") ==
        cat.books.items[2]);
  CHECK(CatalogFindByIsbn(&cat, "9789999999999") == nullptr);

  TextbookList out;
  TextbookListInit(&out);
  CatalogPrefixTitle(&cat, "数据", &out);
  CHECK(out.size == 2);
  CHECK(ListHasIsbn(out, "9780000000001"));
  CHECK(ListHasIsbn(out, "9780000000004"));
  CatalogPrefixTitle(&cat, "高等", &out);
  CHECK(out.size == 1 && ListHasIsbn(out, "9780000000002"));
  CatalogPrefixTitle(&cat, "data", &out);
  CHECK(out.size == 1 && ListHasIsbn(out, "9780000000003"));
  CatalogPrefixTitle(&cat, "不存在", &out);
  CHECK(out.size == 0);
  CatalogPrefixAuthor(&cat, "张", &out);
  CHECK(out.size == 2);
  CatalogPrefixAuthor(&cat, "ALICE", &out);
  CHECK(out.size == 1 && ListHasIsbn(out, "9780000000003"));

  CatalogFilterPublisher(&cat, "清华大学出版社", &out);
  CHECK(out.size == 2);
  CHECK(ListHasIsbn(out, "9780000000001"));
  CHECK(ListHasIsbn(out, "9780000000003"));
  CatalogFilterPublisher(&cat, "不存在出版社", &out);
  CHECK(out.size == 0);
  CatalogFilterYear(&cat, 2019, 2022, &out);
  CHECK(out.size == 3);
  for (size_t i = 1; i < out.size; ++i) {
    CHECK(out.items[i - 1]->publishYear <= out.items[i]->publishYear);
  }
  CatalogFilterPrice(&cat, 4000, 6000, &out);
  CHECK(out.size == 3);
  CHECK(ListHasIsbn(out, "9780000000001"));
  CHECK(ListHasIsbn(out, "9780000000004"));
  CHECK(ListHasIsbn(out, "9780000000005"));
  CatalogFilterPrice(&cat, 9000, 10000, &out);
  CHECK(out.size == 0);

  CatalogTopN(&cat, FIELD_PRICE, false, 2, &out);
  CHECK(out.size == 2);
  CHECK(out.items[0]->isbn == "9780000000003");
  CHECK(out.items[1]->isbn == "9780000000004");
  CatalogTopN(&cat, FIELD_PRICE, true, 3, &out);
  CHECK(out.size == 3);
  CHECK(out.items[0]->isbn == "9780000000002");
  CHECK(out.items[1]->isbn == "9780000000005");
  CHECK(out.items[2]->isbn == "9780000000001");
  CatalogTopN(&cat, FIELD_STOCK, false, 0, &out);
  CHECK(out.size == 5);
  CHECK(out.items[0]->isbn == "9780000000003");
  CHECK(out.items[4]->isbn == "9780000000002");

  CatalogStockReminder(&cat, 3, &out);
  CHECK(out.size == 2);
  CHECK(out.items[0]->isbn == "9780000000002");
  CHECK(out.items[1]->isbn == "9780000000004");
  CatalogStockReminder(&cat, 0, &out);
  CHECK(out.size == 0);
  CatalogStockReminder(&cat, -5, &out);
  CHECK(out.size == 0);
  CatalogStockReminder(&cat, 100, &out);
  CHECK(out.size == 5);
  for (size_t i = 1; i < out.size; ++i) {
    CHECK(out.items[i - 1]->stock <= out.items[i]->stock);
  }

  CHECK(CatalogDeleteBook(&cat, "9780000000003", &err));
  CHECK(CatalogSize(&cat) == 4);
  CHECK(CatalogFindByIsbn(&cat, "9780000000003") == nullptr);
  CatalogPrefixTitle(&cat, "data", &out);
  CHECK(out.size == 0);
  CatalogFilterPublisher(&cat, "清华大学出版社", &out);
  CHECK(out.size == 1);
  CatalogFilterPrice(&cat, 8000, 9000, &out);
  CHECK(out.size == 0);
  CHECK(!CatalogDeleteBook(&cat, "9780000000003", &err));
  TextbookListDestroy(&out);
  CatalogDestroy(&cat);
}

static void TestCatalogFlows() {
  Catalog cat;
  CatalogInit(&cat);
  String err;
  Textbook b1;
  InitBook(&b1, "9780000000011", "数据结构", "李四", "清华大学出版社", 2020,
           4550, 10);
  Textbook b2;
  InitBook(&b2, "9780000000012", "高等数学", "张伟", "高等教育出版社", 2018,
           3980, 3);
  CHECK(CatalogAddBook(&cat, b1, &err));
  CHECK(CatalogAddBook(&cat, b2, &err));

  CHECK(CatalogAdjustStock(&cat, b1.isbn, 2, &err));
  CHECK(CatalogFindByIsbn(&cat, b1.isbn)->stock == 12);
  TextbookList out;
  TextbookListInit(&out);
  CatalogStockReminder(&cat, 11, &out);
  CHECK(out.size == 1 && ListHasIsbn(out, b2.isbn));
  CHECK(!ListHasIsbn(out, b1.isbn));
  CHECK(!CatalogAdjustStock(&cat, b2.isbn, -5, &err));
  CHECK(CatalogFindByIsbn(&cat, b2.isbn)->stock == 3);
  CHECK(!CatalogAdjustStock(&cat, b2.isbn, 0, &err));
  CHECK(!CatalogAdjustStock(&cat, "9789999999999", 1, &err));

  String msg;
  CHECK(CatalogUndoLast(&cat, &msg, &err));
  CHECK(CatalogFindByIsbn(&cat, b1.isbn)->stock == 10);
  CatalogStockReminder(&cat, 11, &out);
  CHECK(out.size == 2);
  CHECK(out.items[0]->isbn == b2.isbn);
  CHECK(out.items[1]->isbn == b1.isbn);
  CHECK(!CatalogUndoLast(&cat, &msg, &err));

  SelectionRecord rec;
  rec.courseName = "数据结构课程";
  rec.semester = "2026春";
  rec.isbn = b1.isbn;
  rec.quantity = 2;
  int rec1 = 0;
  CHECK(CatalogAddSelection(&cat, rec, &rec1, &err));
  CHECK(rec1 == 1);
  rec.courseName = "数学课程";
  rec.isbn = b2.isbn;
  rec.quantity = 1;
  int rec2 = 0;
  CHECK(CatalogAddSelection(&cat, rec, &rec2, &err));
  CHECK(rec2 == 2);
  SelectionRecord badRec = rec;
  badRec.isbn = "9789999999999";
  CHECK(!CatalogAddSelection(&cat, badRec, &rec1, &err));
  badRec = rec;
  badRec.quantity = 0;
  CHECK(!CatalogAddSelection(&cat, badRec, &rec1, &err));
  badRec = rec;
  badRec.courseName = "";
  CHECK(!CatalogAddSelection(&cat, badRec, &rec1, &err));
  CHECK(!CatalogCancelSelection(&cat, 99, &err));
  CHECK(ListSize(&cat.selections) == 2);
  CHECK(!CatalogDeleteBook(&cat, b1.isbn, &err));

  CHECK(CatalogCancelSelection(&cat, 1, &err));
  CHECK(ListSize(&cat.selections) == 1);
  CHECK(!CatalogCancelSelection(&cat, 1, &err));
  CHECK(CatalogUndoLast(&cat, &msg, &err));
  CHECK(ListSize(&cat.selections) == 2);
  CHECK(ListFind(&cat.selections, 1) != nullptr);
  CHECK(CatalogUndoLast(&cat, &msg, &err));
  CHECK(ListSize(&cat.selections) == 1);
  CHECK(ListFind(&cat.selections, 1) != nullptr);
  CHECK(ListFind(&cat.selections, 2) == nullptr);
  CHECK(CatalogUndoLast(&cat, &msg, &err));
  CHECK(ListSize(&cat.selections) == 0);
  CHECK(!CatalogUndoLast(&cat, &msg, &err));

  CHECK(CatalogDeleteBook(&cat, b2.isbn, &err));
  CHECK(CatalogSize(&cat) == 1);

  int requestId = 0;
  CHECK(!CatalogEnqueuePickup(&cat, "", b1.isbn, 1, &requestId, &err));
  CHECK(!CatalogEnqueuePickup(&cat, "S1", "9789999999999", 1, &requestId, &err));
  CHECK(!CatalogEnqueuePickup(&cat, "S1", b1.isbn, 0, &requestId, &err));
  CHECK(CatalogEnqueuePickup(&cat, "S1", b1.isbn, 4, &requestId, &err));
  CHECK(requestId == 1);
  CHECK(QueueSize(&cat.pickupQueue) == 1);
  CHECK(!CatalogDeleteBook(&cat, b1.isbn, &err));
  PickupRequest served;
  CHECK(CatalogServePickup(&cat, &served, &err));
  CHECK(served.requestId == 1 && served.quantity == 4);
  CHECK(CatalogFindByIsbn(&cat, b1.isbn)->stock == 6);
  CHECK(QueueIsEmpty(&cat.pickupQueue));
  CHECK(CatalogUndoLast(&cat, &msg, &err));
  CHECK(CatalogFindByIsbn(&cat, b1.isbn)->stock == 10);
  CHECK(QueueSize(&cat.pickupQueue) == 1);
  CHECK(QueueFront(&cat.pickupQueue)->requestId == 1);
  CHECK(QueueFront(&cat.pickupQueue)->isbn == b1.isbn);

  CHECK(CatalogServePickup(&cat, &served, &err));
  CHECK(CatalogFindByIsbn(&cat, b1.isbn)->stock == 6);
  CHECK(CatalogEnqueuePickup(&cat, "S2", b1.isbn, 7, &requestId, &err));
  CHECK(requestId == 2);
  CHECK(!CatalogServePickup(&cat, &served, &err));
  CHECK(QueueSize(&cat.pickupQueue) == 1);
  CHECK(QueueFront(&cat.pickupQueue)->requestId == 2);
  CHECK(CatalogFindByIsbn(&cat, b1.isbn)->stock == 6);

  TextbookListDestroy(&out);
  CatalogDestroy(&cat);

  Catalog emptyCat;
  CatalogInit(&emptyCat);
  CHECK(!CatalogServePickup(&emptyCat, &served, &err));
  CHECK(!CatalogUndoLast(&emptyCat, &msg, &err));
  CatalogDestroy(&emptyCat);
}

int main() {
  TestString();
  TestPriceAndValidation();
  TestHashTable();
  TestTrie();
  TestAVLTree();
  TestTopN();
  TestCircularQueue();
  TestLinkedList();
  TestOpStack();
  TestCatalogQueries();
  TestCatalogFlows();

  std::printf("测试完成：通过 %d，失败 %d\n", gPass, gFail);
  return gFail == 0 ? 0 : 1;
}
