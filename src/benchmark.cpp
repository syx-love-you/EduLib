#include "benchmark.h"
#include "report.h"

#include <cstdio>
#include <cstring>
#include <chrono>
#include <new>
#include "my_string.h"

#include "avl_tree.h"
#include "hash_table.h"
#include "heap_topn.h"
#include "textbook.h"
#include "trie.h"

static const size_t kScales[] = {1000, 10000, 100000};
static const int kRepeats = 3;
static const size_t kHashQueries = 1000;
static const size_t kTrieQueries = 200;
static const size_t kTopN = 100;
static const int kStockThreshold = 100;

static volatile unsigned long long gSink = 0;
static bool gSanityOk = true;

static uint64_t NextRand(uint64_t* state) {
  *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
  return *state >> 16;
}

static double NowMs() {
  using Clock = std::chrono::steady_clock;
  return std::chrono::duration<double, std::milli>(
             Clock::now().time_since_epoch()).count();
}

static const char* kTitleWords[] = {
    "高等", "线性", "大学", "数据", "计算机", "操作系统", "网络", "数据库",
    "软件", "算法", "微观经济", "物理", "化学", "历史", "马克思", "体育",
    "军事", "创新", "创业", "概率", "统计", "离散", "编译", "人工智能",
    "工程", "电路", "信号", "通信", "控制", "材料", "生物", "环境"};
static const int kTitleWordCount =
    static_cast<int>(sizeof(kTitleWords) / sizeof(kTitleWords[0]));

static const char* kTitleSuffix[] = {
    "教程", "基础", "实践", "原理", "导论", "设计", "分析", "概论"};
static const int kTitleSuffixCount =
    static_cast<int>(sizeof(kTitleSuffix) / sizeof(kTitleSuffix[0]));

static const char* kSurnames[] = {
    "张", "王", "李", "赵", "刘", "陈", "杨", "黄", "周", "吴",
    "徐", "孙", "胡", "朱", "高", "林", "何", "郭", "马", "罗"};
static const char* kGivenNames[] = {
    "伟", "芳", "娜", "敏", "静", "强", "磊", "军", "洋", "勇",
    "艳", "杰", "涛", "明", "超", "秀", "慧", "平", "刚", "桂"};
static const int kAuthorNameCount = 20;

static const char* kPublishers[] = {
    "高等教育出版社", "人民教育出版社", "清华大学出版社", "北京大学出版社",
    "科学出版社",     "机械工业出版社",   "电子工业出版社", "人民邮电出版社",
    "复旦大学出版社", "上海交通大学出版社", "外语教学与研究出版社",
    "中国人民大学出版社", "化学工业出版社", "中国建筑工业出版社",
    "经济科学出版社"};
static const int kPublisherCount =
    static_cast<int>(sizeof(kPublishers) / sizeof(kPublishers[0]));

static bool WriteBooksCsv(const char* path, const TextbookList& books) {
  // Only create a new synthetic sample; never truncate an existing dataset.
  FILE* fp = std::fopen(path, "wx");
  if (!fp) {
    return false;
  }
  std::fprintf(fp, "isbn,title,author,publisher,year,price,stock\n");
  for (size_t i = 0; i < books.size; ++i) {
    const Textbook* b = books.items[i];
    std::fprintf(fp, "%s,%s,%s,%s,%d,%.2f,%d\n", b->isbn.c_str(),
                 b->title.c_str(), b->author.c_str(), b->publisher.c_str(),
                 b->publishYear,
                 static_cast<double>(b->priceCents) / 100.0, b->stock);
  }
  const bool failed = std::ferror(fp) != 0;
  return std::fclose(fp) == 0 && !failed;
}

static void GenerateBooks(size_t n, TextbookList* books, uint64_t seed) {
  TextbookListInit(books);
  TextbookListReserve(books, n);
  uint64_t state = seed;
  for (size_t i = 0; i < n; ++i) {
    Textbook* b = new Textbook();
    char isbn[32];
    std::snprintf(isbn, sizeof(isbn), "978%010zu", i + 1);
    b->isbn = isbn;
    const char* w1 = kTitleWords[NextRand(&state) % kTitleWordCount];
    const char* w2 = kTitleWords[NextRand(&state) % kTitleWordCount];
    const char* suffix =
        kTitleSuffix[NextRand(&state) % kTitleSuffixCount];
    b->title = String(w1) + w2 + suffix;
    const char* surname = kSurnames[NextRand(&state) % kAuthorNameCount];
    const char* given = kGivenNames[NextRand(&state) % kAuthorNameCount];
    b->author = String(surname) + given;
    b->publisher = kPublishers[NextRand(&state) % kPublisherCount];
    b->publishYear = 2000 + static_cast<int>(NextRand(&state) % 27);
    b->priceCents = 1000 + static_cast<long long>(NextRand(&state) % 25000);
    b->stock = static_cast<int>(NextRand(&state) % 10000);
    TextbookListPush(books, b);
  }
}

static void FreeBooks(TextbookList* books) {
  for (size_t i = 0; i < books->size; ++i) {
    delete books->items[i];
  }
  TextbookListDestroy(books);
}

static bool ParseNonNegativeInt(const String& text, int* out) {
  if (text.empty()) {
    return false;
  }
  long long value = 0;
  for (size_t i = 0; i < text.size(); ++i) {
    unsigned char c = static_cast<unsigned char>(text[i]);
    if (c < '0' || c > '9') {
      return false;
    }
    value = value * 10 + (c - '0');
    if (value > 2000000000LL) {
      return false;
    }
  }
  *out = static_cast<int>(value);
  return true;
}

static bool SplitCsvFields(const String& line, String fields[7]) {
  size_t start = 0;
  for (int i = 0; i < 6; ++i) {
    size_t comma = line.find(',', start);
    if (comma == String::npos) {
      return false;
    }
    fields[i] = line.substr(start, comma - start);
    start = comma + 1;
  }
  fields[6] = line.substr(start);
  return fields[6].find(',') == String::npos;
}

static bool ReadFileLine(std::FILE* fp, String* out) {
  out->clear();
  bool gotAny = false;
  int ch = 0;
  while ((ch = std::fgetc(fp)) != EOF) {
    gotAny = true;
    if (ch == '\n') {
      break;
    }
    if (ch != '\r') {
      out->push_back(static_cast<char>(ch));
    }
  }
  return gotAny;
}

static bool LoadBooksCsv(const char* path, size_t expected,
                         TextbookList* books) {
  TextbookListInit(books);
  std::FILE* fp = std::fopen(path, "r");
  if (!fp) {
    return false;
  }
  String line;
  bool firstLine = true;
  bool ok = true;
  while (ReadFileLine(fp, &line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty()) {
      continue;
    }
    if (firstLine) {
      firstLine = false;
      if (line.starts_with("isbn,")) {
        continue;
      }
    }
    String fields[7];
    if (!SplitCsvFields(line, fields)) {
      ok = false;
      break;
    }
    Textbook book;
    book.isbn = fields[0];
    book.title = fields[1];
    book.author = fields[2];
    book.publisher = fields[3];
    int year = 0;
    int stock = 0;
    if (!ParseNonNegativeInt(fields[4], &year) ||
        !ParsePriceToCents(fields[5], &book.priceCents, false) ||
        !ParseNonNegativeInt(fields[6], &stock)) {
      ok = false;
      break;
    }
    book.publishYear = year;
    book.stock = stock;
    String error;
    if (!IsValidTextbook(book, &error)) {
      ok = false;
      break;
    }
    Textbook* copy = new (std::nothrow) Textbook(book);
    if (!copy) {
      ok = false;
      break;
    }
    if (!TextbookListPush(books, copy)) {
      delete copy;
      ok = false;
      break;
    }
  }
  std::fclose(fp);
  if (!ok || books->size != expected) {
    FreeBooks(books);
    return false;
  }
  return true;
}

static void WriteRow(FILE* fp, const char* test, size_t scale,
                     const char* method, double avgMs, size_t spaceBytes) {
  std::printf("%-18s %8zu %-12s %12.4f %12zu\n", test, scale, method, avgMs,
              spaceBytes);
  if (fp) {
    std::fprintf(fp, "%s,%zu,%s,%.4f,%zu\n", test, scale, method, avgMs,
                 spaceBytes);
  }
}

static void RunHashBenchmark(FILE* fp, size_t scale, const TextbookList& books,
                             uint64_t seed) {
  HashTable table;
  HashInit(&table);
  for (size_t i = 0; i < books.size; ++i) {
    HashInsert(&table, books.items[i]);
  }
  size_t spaceHash = table.capacity * sizeof(HashNode*) +
                     table.size * sizeof(HashNode);

  Textbook** queries = new Textbook*[kHashQueries];
  uint64_t state = seed ^ 0x9E3779B97F4A7C15ULL;
  for (size_t i = 0; i < kHashQueries; ++i) {
    queries[i] = books.items[NextRand(&state) % books.size];
  }

  double hashSum = 0.0;
  double linearSum = 0.0;
  for (int rep = 0; rep < kRepeats; ++rep) {
    unsigned long long acc = 0;
    double t0 = NowMs();
    for (size_t i = 0; i < kHashQueries; ++i) {
      Textbook* found = HashFind(&table, queries[i]->isbn);
      if (found) {
        acc += static_cast<unsigned long long>(found->stock) + 1;
      } else {
        gSanityOk = false;
      }
    }
    double t1 = NowMs();
    hashSum += t1 - t0;
    gSink += acc;

    acc = 0;
    t0 = NowMs();
    for (size_t i = 0; i < kHashQueries; ++i) {
      const String& key = queries[i]->isbn;
      const Textbook* found = nullptr;
      for (size_t j = 0; j < books.size; ++j) {
        if (books.items[j]->isbn == key) {
          found = books.items[j];
          break;
        }
      }
      if (found) {
        acc += static_cast<unsigned long long>(found->stock) + 1;
      } else {
        gSanityOk = false;
      }
    }
    t1 = NowMs();
    linearSum += t1 - t0;
    gSink += acc;
  }

  WriteRow(fp, "hash_lookup", scale, "hash", hashSum / kRepeats, spaceHash);
  WriteRow(fp, "hash_lookup", scale, "linear", linearSum / kRepeats, 0);

  delete[] queries;
  HashDestroy(&table);
}

static bool StartsWithPrefix(const String& text,
                             const String& prefix) {
  if (text.size() < prefix.size()) {
    return false;
  }
  for (size_t i = 0; i < prefix.size(); ++i) {
    unsigned char a = NormalizeTrieByte(static_cast<unsigned char>(text[i]));
    unsigned char b =
        NormalizeTrieByte(static_cast<unsigned char>(prefix[i]));
    if (a != b) {
      return false;
    }
  }
  return true;
}

static void RunTrieBenchmark(FILE* fp, size_t scale, const TextbookList& books,
                             uint64_t seed) {
  Trie trie;
  TrieInit(&trie);
  for (size_t i = 0; i < books.size; ++i) {
    TrieInsert(&trie, books.items[i]->title, books.items[i]);
  }
  size_t spaceTrie = trie.nodeCount * sizeof(TrieNode) +
                     trie.refCount * sizeof(TrieBookRef);

  String* prefixes = new String[kTrieQueries];
  uint64_t state = seed ^ 0xD1B54A32D192ED03ULL;
  for (size_t i = 0; i < kTrieQueries; ++i) {
    const String& title =
        books.items[NextRand(&state) % books.size]->title;
    size_t len = title.size() < 6 ? title.size() : 6;
    prefixes[i] = title.substr(0, len);
  }

  TextbookList trieOut;
  TextbookList linearOut;
  TextbookListInit(&trieOut);
  TextbookListInit(&linearOut);

  double trieSum = 0.0;
  double linearSum = 0.0;
  for (int rep = 0; rep < kRepeats; ++rep) {
    unsigned long long trieAcc = 0;
    unsigned long long linearAcc = 0;
    double t0 = NowMs();
    for (size_t i = 0; i < kTrieQueries; ++i) {
      TriePrefixSearch(&trie, prefixes[i], &trieOut);
      trieAcc += trieOut.size;
    }
    double t1 = NowMs();
    trieSum += t1 - t0;

    t0 = NowMs();
    for (size_t i = 0; i < kTrieQueries; ++i) {
      TextbookListClear(&linearOut);
      for (size_t j = 0; j < books.size; ++j) {
        if (StartsWithPrefix(books.items[j]->title, prefixes[i])) {
          TextbookListPush(&linearOut, books.items[j]);
        }
      }
      linearAcc += linearOut.size;
    }
    t1 = NowMs();
    linearSum += t1 - t0;

    if (trieAcc != linearAcc) {
      gSanityOk = false;
    }
    gSink += trieAcc + linearAcc;
  }

  WriteRow(fp, "trie_prefix", scale, "trie", trieSum / kRepeats, spaceTrie);
  WriteRow(fp, "trie_prefix", scale, "linear", linearSum / kRepeats, 0);

  TextbookListDestroy(&linearOut);
  TextbookListDestroy(&trieOut);
  delete[] prefixes;
  TrieDestroy(&trie);
}

static void RunTopNBenchmark(FILE* fp, size_t scale, const TextbookList& books) {
  TextbookList topOut;
  TextbookList fullOut;
  TextbookListInit(&topOut);
  TextbookListInit(&fullOut);
  TextbookListReserve(&fullOut, books.size);

  double heapSum = 0.0;
  double sortSum = 0.0;
  for (int rep = 0; rep < kRepeats; ++rep) {
    unsigned long long acc = 0;
    double t0 = NowMs();
    TopNByField(books, FIELD_PRICE, false, kTopN, &topOut);
    if (!topOut.items || topOut.size == 0) {
      gSanityOk = false;
    } else {
      acc += topOut.size + topOut.items[0]->stock;
    }
    double t1 = NowMs();
    heapSum += t1 - t0;

    t0 = NowMs();
    fullOut.size = books.size;
    for (size_t i = 0; i < books.size; ++i) {
      fullOut.items[i] = books.items[i];
    }
    SortBooksByField(fullOut.items, fullOut.size, FIELD_PRICE, false);
    if (fullOut.size >= kTopN) {
      acc += kTopN + fullOut.items[0]->stock;
    }
    t1 = NowMs();
    sortSum += t1 - t0;
    gSink += acc;

    if (topOut.size != kTopN) {
      gSanityOk = false;
    } else {
      for (size_t i = 0; i < kTopN; ++i) {
        if (topOut.items[i]->isbn != fullOut.items[i]->isbn) {
          gSanityOk = false;
          break;
        }
      }
    }
  }

  size_t spaceHeap = kTopN * sizeof(Textbook*);
  size_t spaceSort = books.size * sizeof(Textbook*);
  WriteRow(fp, "topn_price", scale, "heap_topn", heapSum / kRepeats,
           spaceHeap);
  WriteRow(fp, "topn_price", scale, "full_sort", sortSum / kRepeats,
           spaceSort);

  TextbookListDestroy(&fullOut);
  TextbookListDestroy(&topOut);
}

static void RunStockBenchmark(FILE* fp, size_t scale,
                              const TextbookList& books) {
  AVLTree byStock;
  AvlInit(&byStock, INDEX_STOCK);
  for (size_t i = 0; i < books.size; ++i) {
    AvlInsert(&byStock, books.items[i]);
  }
  size_t spaceAvl = byStock.size * sizeof(AVLNode);

  TextbookList avlOut;
  TextbookList linearOut;
  TextbookListInit(&avlOut);
  TextbookListInit(&linearOut);

  double avlSum = 0.0;
  double linearSum = 0.0;
  for (int rep = 0; rep < kRepeats; ++rep) {
    unsigned long long avlAcc = 0;
    unsigned long long linearAcc = 0;
    double t0 = NowMs();
    AvlRangeQueryNumber(&byStock, 0, kStockThreshold - 1, &avlOut);
    for (size_t i = 0; i < avlOut.size; ++i) {
      avlAcc += static_cast<unsigned long long>(avlOut.items[i]->stock) + 1;
    }
    double t1 = NowMs();
    avlSum += t1 - t0;

    t0 = NowMs();
    TextbookListClear(&linearOut);
    for (size_t i = 0; i < books.size; ++i) {
      if (books.items[i]->stock < kStockThreshold) {
        TextbookListPush(&linearOut, books.items[i]);
        linearAcc +=
            static_cast<unsigned long long>(books.items[i]->stock) + 1;
      }
    }
    t1 = NowMs();
    linearSum += t1 - t0;

    if (avlOut.size != linearOut.size || avlAcc != linearAcc) {
      gSanityOk = false;
    }
    gSink += avlAcc + linearAcc;
  }

  WriteRow(fp, "stock_threshold", scale, "avl_filter", avlSum / kRepeats,
           spaceAvl);
  WriteRow(fp, "stock_threshold", scale, "linear_scan", linearSum / kRepeats,
           0);

  TextbookListDestroy(&linearOut);
  TextbookListDestroy(&avlOut);
  AvlDestroy(&byStock);
}

bool RunBenchmark(const char* dataDir, const char* resultCsvPath) {
  std::printf("性能测试开始：规模 1千 / 1万 / 10万，每组重复 %d 次取平均\n",
              kRepeats);
  std::printf("说明：哈希查询 %zu 次；Trie 前缀查询 %zu 次；Top-N 取 %zu；"
              "库存阈值 %d\n\n",
              kHashQueries, kTrieQueries, kTopN, kStockThreshold);
  std::printf("%-18s %8s %-12s %12s %12s\n", "测试项", "规模", "方法",
              "平均耗时ms", "空间开销");
  std::printf("--------------------------------------------------------------"
              "------\n");

  FILE* fp = std::fopen(resultCsvPath, "w");
  if (fp) {
    std::fprintf(fp, "test,scale,method,avg_ms,space_bytes\n");
  } else {
    std::perror(resultCsvPath);
    return false;
  }

  gSanityOk = true;
  for (size_t si = 0; si < sizeof(kScales) / sizeof(kScales[0]); ++si) {
    size_t scale = kScales[si];
    TextbookList books;
    char csvPath[512];
    std::snprintf(csvPath, sizeof(csvPath), "%s/textbooks_%zu.csv", dataDir,
                  scale);
    if (LoadBooksCsv(csvPath, scale, &books)) {
      std::printf("已读取数据集：%s\n", csvPath);
    } else {
      GenerateBooks(scale, &books, 20261215ULL + scale);
      if (WriteBooksCsv(csvPath, books)) {
        std::printf("已生成并保存模拟数据集：%s\n", csvPath);
      } else {
        std::printf("使用内存模拟数据集（未覆盖原文件，或无法写入）：%s\n",
                    csvPath);
      }
    }
    RunHashBenchmark(fp, scale, books, 1001ULL + scale);
    RunTrieBenchmark(fp, scale, books, 2002ULL + scale);
    RunTopNBenchmark(fp, scale, books);
    RunStockBenchmark(fp, scale, books);
    FreeBooks(&books);
    std::printf("\n");
  }

  const bool failed = std::ferror(fp) != 0;
  if (std::fclose(fp) != 0 || failed) {
    std::fprintf(stderr, "结果文件写入不完整：%s\n", resultCsvPath);
    return false;
  }
  if (gSanityOk) {
    std::printf("一致性校验：通过（各对比方法结果一致）\n");
  } else {
    std::printf("一致性校验：失败（请检查实现）\n");
  }
  std::printf("结果 CSV：%s\n", resultCsvPath);
  std::printf("测试数据目录：%s\n", dataDir);
  return gSanityOk && WriteCharts(resultCsvPath);
}
