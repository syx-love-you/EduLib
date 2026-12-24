#include <filesystem>
#ifdef _WIN32
#include <windows.h>
#endif
#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "my_string.h"

#include "benchmark.h"
#include "report.h"
#include "catalog.h"

static String Trim(const String& text) {
  size_t begin = 0;
  while (begin < text.size() &&
         std::isspace(static_cast<unsigned char>(text[begin]))) {
    ++begin;
  }
  size_t end = text.size();
  while (end > begin &&
         std::isspace(static_cast<unsigned char>(text[end - 1]))) {
    --end;
  }
  return text.substr(begin, end - begin);
}

static bool ReadLine(const String& prompt, String* out) {
  std::cout << prompt;
  out->clear();
  bool gotAny = false;
  char ch = 0;
  while (std::cin.get(ch)) {
    gotAny = true;
    if (ch == '\n') {
      break;
    }
    if (ch != '\r') {
      out->push_back(ch);
    }
  }
  if (!gotAny) {
    return false;
  }
  *out = Trim(*out);
  return true;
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

static bool ParseIntText(const String& text, int* out) {
  String s = Trim(text);
  if (s.empty()) {
    return false;
  }
  errno = 0;
  char* end = nullptr;
  long value = std::strtol(s.c_str(), &end, 10);
  if (errno != 0 || end == s.c_str() || *end != '\0' ||
      value < INT_MIN || value > INT_MAX) {
    return false;
  }
  *out = static_cast<int>(value);
  return true;
}

static bool ReadInt(const String& prompt, int* out) {
  String line;
  if (!ReadLine(prompt, &line)) {
    return false;
  }
  if (!ParseIntText(line, out)) {
    std::cout << "输入非法：请输入整数\n";
    return false;
  }
  return true;
}

static void PrintOneBook(const Textbook* b) {
  std::cout << "  ISBN:" << b->isbn << " | 书名:" << b->title
            << " | 作者:" << b->author << " | 出版社:" << b->publisher
            << " | 年份:" << b->publishYear
            << " | 价格:" << FormatPrice(b->priceCents)
            << " | 库存:" << b->stock << "\n";
}

static void PrintBookList(const TextbookList& list, const String& label,
                          size_t maxDisplay = 100) {
  std::cout << "【" << label << "】共 " << list.size << " 条\n";
  if (list.size == 0) {
    std::cout << "  （无匹配结果）\n";
    return;
  }
  size_t limit = list.size < maxDisplay ? list.size : maxDisplay;
  for (size_t i = 0; i < limit; ++i) {
    std::cout << i + 1 << ".";
    PrintOneBook(list.items[i]);
  }
  if (list.size > limit) {
    std::cout << "  （共 " << list.size << " 条，仅显示前 " << limit
              << " 条）\n";
  }
}

static void MenuBookManage(Catalog* catalog) {
  while (true) {
    std::cout << "\n--- 教材管理 ---\n"
              << "1. 添加教材\n2. 按 ISBN 删除教材\n3. 调整库存\n"
              << "4. 显示全部教材\n0. 返回\n";
    String cmd;
    if (!ReadLine("请选择: ", &cmd)) {
      return;
    }
    if (cmd == "0") {
      return;
    }
    if (cmd == "1") {
      Textbook book;
      String priceText;
      int year = 0;
      int stock = 0;
      if (!ReadLine("ISBN: ", &book.isbn) ||
          !ReadLine("书名: ", &book.title) ||
          !ReadLine("作者: ", &book.author) ||
          !ReadLine("出版社: ", &book.publisher)) {
        return;
      }
      if (!ReadInt("出版年份: ", &year) || !ReadLine("价格(元): ", &priceText) ||
          !ReadInt("库存量: ", &stock)) {
        continue;
      }
      book.publishYear = year;
      book.stock = stock;
      if (!ParsePriceToCents(priceText, &book.priceCents, false)) {
        std::cout << "价格非法：必须大于 0，最多两位小数，不超过 100000 元\n";
        continue;
      }
      String error;
      if (CatalogAddBook(catalog, book, &error)) {
        std::cout << "添加成功：ISBN " << book.isbn << "\n";
      } else {
        std::cout << "添加失败：" << error << "\n";
      }
    } else if (cmd == "2") {
      String isbn;
      if (!ReadLine("要删除的 ISBN: ", &isbn)) {
        return;
      }
      String error;
      if (CatalogDeleteBook(catalog, isbn, &error)) {
        std::cout << "删除成功：ISBN " << isbn << "\n";
      } else {
        std::cout << "删除失败：" << error << "\n";
      }
    } else if (cmd == "3") {
      String isbn;
      int delta = 0;
      if (!ReadLine("ISBN: ", &isbn) || !ReadInt("库存变化量(正数入库，负数出库): ", &delta)) {
        continue;
      }
      String error;
      if (CatalogAdjustStock(catalog, isbn, delta, &error)) {
        Textbook* book = CatalogFindByIsbn(catalog, isbn);
        std::cout << "库存调整成功：ISBN " << isbn << " 当前库存 "
                  << (book ? book->stock : 0) << "\n";
      } else {
        std::cout << "库存调整失败：" << error << "\n";
      }
    } else if (cmd == "4") {
      PrintBookList(catalog->books, "全部教材", 100);
    } else {
      std::cout << "非法选项\n";
    }
  }
}

static void MenuQuery(Catalog* catalog) {
  TextbookList result;
  TextbookListInit(&result);
  while (true) {
    std::cout << "\n--- 教材查询 ---\n"
              << "1. 按 ISBN 查询（哈希表）\n"
              << "2. 按书名前缀检索（Trie）\n"
              << "3. 按作者前缀检索（Trie）\n"
              << "4. 按出版社筛选（AVL）\n"
              << "5. 按出版年份区间筛选（AVL）\n"
              << "6. 按价格区间筛选（AVL）\n0. 返回\n";
    String cmd;
    if (!ReadLine("请选择: ", &cmd)) {
      TextbookListDestroy(&result);
      return;
    }
    if (cmd == "0") {
      break;
    }
    if (cmd == "1") {
      String isbn;
      if (!ReadLine("ISBN: ", &isbn)) {
        TextbookListDestroy(&result);
        return;
      }
      Textbook* book = CatalogFindByIsbn(catalog, isbn);
      if (book) {
        std::cout << "查询成功：\n";
        PrintOneBook(book);
      } else {
        std::cout << "查询不存在教材：ISBN " << isbn << "\n";
      }
    } else if (cmd == "2" || cmd == "3") {
      String prefix;
      if (!ReadLine("前缀: ", &prefix)) {
        TextbookListDestroy(&result);
        return;
      }
      if (prefix.empty()) {
        std::cout << "前缀不能为空\n";
        continue;
      }
      if (cmd == "2") {
        CatalogPrefixTitle(catalog, prefix, &result);
        PrintBookList(result, "书名前缀检索：" + prefix);
      } else {
        CatalogPrefixAuthor(catalog, prefix, &result);
        PrintBookList(result, "作者前缀检索：" + prefix);
      }
    } else if (cmd == "4") {
      String publisher;
      if (!ReadLine("出版社: ", &publisher)) {
        TextbookListDestroy(&result);
        return;
      }
      CatalogFilterPublisher(catalog, publisher, &result);
      PrintBookList(result, "出版社筛选：" + publisher);
    } else if (cmd == "5") {
      int low = 0;
      int high = 0;
      if (!ReadInt("起始年份: ", &low) || !ReadInt("结束年份: ", &high)) {
        continue;
      }
      if (low > high) {
        std::cout << "区间非法：起始年份不能大于结束年份\n";
        continue;
      }
      CatalogFilterYear(catalog, low, high, &result);
      PrintBookList(result, "出版年份区间筛选：" + IntToString(low) +
                                "-" + IntToString(high));
    } else if (cmd == "6") {
      String lowText;
      String highText;
      if (!ReadLine("最低价格(元): ", &lowText) ||
          !ReadLine("最高价格(元): ", &highText)) {
        TextbookListDestroy(&result);
        return;
      }
      long long lowCents = 0;
      long long highCents = 0;
      if (!ParsePriceToCents(lowText, &lowCents, true) ||
          !ParsePriceToCents(highText, &highCents, true)) {
        std::cout << "价格区间非法：应为非负数，最多两位小数\n";
        continue;
      }
      if (lowCents > highCents) {
        std::cout << "区间非法：最低价格不能大于最高价格\n";
        continue;
      }
      CatalogFilterPrice(catalog, lowCents, highCents, &result);
      PrintBookList(result, "价格区间筛选：" + FormatPrice(lowCents) + "-" +
                                FormatPrice(highCents));
    } else {
      std::cout << "非法选项\n";
    }
  }
  TextbookListDestroy(&result);
}

static void MenuTopN(Catalog* catalog) {
  TextbookList result;
  TextbookListInit(&result);
  int fieldChoice = 0;
  int orderChoice = 0;
  int nInput = 0;
  if (!ReadInt("排序字段（1 价格 / 2 出版年份 / 3 库存量）: ", &fieldChoice) ||
      !ReadInt("排序方向（1 降序 / 2 升序）: ", &orderChoice) ||
      !ReadInt("输出前 N 本（0 或超过总数表示全部）: ", &nInput)) {
    TextbookListDestroy(&result);
    return;
  }
  int field = FIELD_PRICE;
  const char* fieldName = "价格";
  if (fieldChoice == 1) {
    field = FIELD_PRICE;
    fieldName = "价格";
  } else if (fieldChoice == 2) {
    field = FIELD_YEAR;
    fieldName = "出版年份";
  } else if (fieldChoice == 3) {
    field = FIELD_STOCK;
    fieldName = "库存量";
  } else {
    std::cout << "排序字段非法\n";
    TextbookListDestroy(&result);
    return;
  }
  if (orderChoice != 1 && orderChoice != 2) {
    std::cout << "排序方向非法\n";
    TextbookListDestroy(&result);
    return;
  }
  bool ascending = orderChoice == 2;
  if (nInput < 0) {
    std::cout << "N 非法：不能为负数（0 表示全部）\n";
    TextbookListDestroy(&result);
    return;
  }
  if (!CatalogTopN(catalog, field, ascending,
                   static_cast<size_t>(nInput), &result)) {
    std::cout << "排序输出失败：内存不足\n";
    TextbookListDestroy(&result);
    return;
  }
  String label = String("按") + fieldName +
                      (ascending ? "升序" : "降序") + "排序输出，N=" +
                      IntToString(nInput);
  PrintBookList(result, label, result.size);
  TextbookListDestroy(&result);
}

static void MenuStockReminder(Catalog* catalog) {
  int threshold = 0;
  if (!ReadInt("库存阈值（输出库存量低于该阈值的教材）: ", &threshold)) {
    return;
  }
  if (threshold < 0) {
    std::cout << "阈值非法：不能为负数\n";
    return;
  }
  TextbookList result;
  TextbookListInit(&result);
  CatalogStockReminder(catalog, threshold, &result);
  PrintBookList(result, "库存低于阈值 " + IntToString(threshold) +
                            " 的教材清单（按库存升序）");
  TextbookListDestroy(&result);
}

static void PrintQueue(const Catalog* catalog) {
  const CircularQueue* queue = &catalog->pickupQueue;
  if (QueueIsEmpty(queue)) {
    std::cout << "领用队列为空\n";
    return;
  }
  std::cout << "领用队列共 " << queue->size << " 条：\n";
  for (size_t i = 0; i < queue->size; ++i) {
    size_t pos = (queue->front + i) % queue->capacity;
    const PickupRequest& r = queue->data[pos];
    std::cout << i + 1 << ". 请求编号:" << r.requestId
              << " | 学号/班级:" << r.studentNo << " | ISBN:" << r.isbn
              << " | 数量:" << r.quantity << "\n";
  }
}

static void MenuPickupQueue(Catalog* catalog) {
  while (true) {
    std::cout << "\n--- 领用队列 ---\n"
              << "1. 领用请求入队\n2. 出队并办理领用（扣减库存）\n"
              << "3. 查看队列\n4. 查看队首\n0. 返回\n";
    String cmd;
    if (!ReadLine("请选择: ", &cmd)) {
      return;
    }
    if (cmd == "0") {
      return;
    }
    if (cmd == "1") {
      String studentNo;
      String isbn;
      int quantity = 0;
      if (!ReadLine("学号/班级: ", &studentNo) ||
          !ReadLine("ISBN: ", &isbn) ||
          !ReadInt("领用数量: ", &quantity)) {
        continue;
      }
      String error;
      int requestId = 0;
      if (CatalogEnqueuePickup(catalog, studentNo, isbn, quantity,
                               &requestId, &error)) {
        std::cout << "入队成功：请求编号 " << requestId << "\n";
      } else {
        std::cout << "入队失败：" << error << "\n";
      }
    } else if (cmd == "2") {
      PickupRequest served;
      String error;
      if (CatalogServePickup(catalog, &served, &error)) {
        std::cout << "领用成功：请求编号 " << served.requestId
                  << " | 学号/班级:" << served.studentNo
                  << " | ISBN:" << served.isbn
                  << " | 数量:" << served.quantity << "\n";
        Textbook* book = CatalogFindByIsbn(catalog, served.isbn);
        if (book) {
          std::cout << "当前库存：" << book->stock << "\n";
        }
      } else {
        std::cout << "领用失败：" << error << "\n";
      }
    } else if (cmd == "3") {
      PrintQueue(catalog);
    } else if (cmd == "4") {
      const PickupRequest* front = QueueFront(&catalog->pickupQueue);
      if (!front) {
        std::cout << "领用队列为空\n";
      } else {
        std::cout << "队首请求：请求编号:" << front->requestId
                  << " | 学号/班级:" << front->studentNo
                  << " | ISBN:" << front->isbn
                  << " | 数量:" << front->quantity << "\n";
      }
    } else {
      std::cout << "非法选项\n";
    }
  }
}

static void PrintSelection(const SelectionRecord& r) {
  std::cout << "记录编号:" << r.recordId << " | 课程:" << r.courseName
            << " | 学期:" << r.semester << " | ISBN:" << r.isbn
            << " | 选用数量:" << r.quantity << "\n";
}

static void MenuSelections(Catalog* catalog) {
  while (true) {
    std::cout << "\n--- 选用记录管理 ---\n"
              << "1. 新增选用记录\n2. 取消选用（退订）\n"
              << "3. 遍历选用记录\n4. 按记录编号查找\n0. 返回\n";
    String cmd;
    if (!ReadLine("请选择: ", &cmd)) {
      return;
    }
    if (cmd == "0") {
      return;
    }
    if (cmd == "1") {
      SelectionRecord record;
      if (!ReadLine("课程名称: ", &record.courseName) ||
          !ReadLine("学期: ", &record.semester) ||
          !ReadLine("ISBN: ", &record.isbn) ||
          !ReadInt("选用数量: ", &record.quantity)) {
        continue;
      }
      String error;
      int recordId = 0;
      if (CatalogAddSelection(catalog, record, &recordId, &error)) {
        std::cout << "新增选用成功：记录编号 " << recordId << "\n";
      } else {
        std::cout << "新增选用失败：" << error << "\n";
      }
    } else if (cmd == "2") {
      int recordId = 0;
      if (!ReadInt("要取消的选用记录编号: ", &recordId)) {
        continue;
      }
      String error;
      if (CatalogCancelSelection(catalog, recordId, &error)) {
        std::cout << "取消选用成功：记录编号 " << recordId << "\n";
      } else {
        std::cout << "取消选用失败：" << error << "\n";
      }
    } else if (cmd == "3") {
      if (catalog->selections.size == 0) {
        std::cout << "选用记录为空\n";
      } else {
        for (const SelectionNode* node = catalog->selections.head; node;
             node = node->next) {
          PrintSelection(node->record);
        }
      }
    } else if (cmd == "4") {
      int recordId = 0;
      if (!ReadInt("记录编号: ", &recordId)) {
        continue;
      }
      const SelectionNode* node = ListFind(&catalog->selections, recordId);
      if (!node) {
        std::cout << "选用记录不存在：记录编号 " << recordId << "\n";
      } else {
        PrintSelection(node->record);
      }
    } else {
      std::cout << "非法选项\n";
    }
  }
}

static bool SplitCsvLine(const String& line, String fields[7]) {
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
  return true;
}

static bool LoadCsvIntoCatalog(Catalog* catalog, const String& path,
                               size_t* addedOut, size_t* failedOut) {
#ifdef _WIN32
  // Console input is UTF-8. Also accept redirected input in the system code page.
  std::FILE* fp = nullptr;
  if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, nullptr, 0)) {
    fp = _wfopen(std::filesystem::u8path(path.c_str()).c_str(), L"r");
  } else {
    fp = std::fopen(path.c_str(), "r");
  }
#else
  std::FILE* fp = std::fopen(path.c_str(), "r");
#endif
  if (!fp) {
    return false;
  }
  String line;
  size_t added = 0;
  size_t failed = 0;
  bool firstLine = true;
  while (ReadFileLine(fp, &line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty()) {
      continue;
    }
    if (firstLine) {
      firstLine = false;
      if (line.size() >= 3 && std::memcmp(line.c_str(), "\xef\xbb\xbf", 3) == 0)
        line = line.substr(3);
      if (line == "isbn,title,author,publisher,year,price,stock" || line.empty()) continue;
    }
    String fields[7];
    if (!SplitCsvLine(line, fields)) {
      ++failed;
      continue;
    }
    for (String& field : fields) field = Trim(field);
    Textbook book;
    book.isbn = fields[0];
    book.title = fields[1];
    book.author = fields[2];
    book.publisher = fields[3];
    int year = 0;
    int stock = 0;
    if (!ParseIntText(fields[4], &year) ||
        !ParsePriceToCents(fields[5], &book.priceCents, false) ||
        !ParseIntText(fields[6], &stock)) {
      failed++;
      continue;
    }
    book.publishYear = year;
    book.stock = stock;
    String error;
    if (CatalogAddBook(catalog, book, &error)) {
      added++;
    } else {
      failed++;
    }
  }
  std::fclose(fp);
  if (addedOut) {
    *addedOut = added;
  }
  if (failedOut) {
    *failedOut = failed;
  }
  return true;
}

static void MenuImportCsv(Catalog* catalog) {
  String path;
  if (!ReadLine("CSV 文件路径（默认 data/textbooks_1000.csv）: ", &path)) {
    return;
  }
  if (path.empty()) {
    path = "data/textbooks_1000.csv";
  }
  size_t added = 0;
  size_t failed = 0;
  if (!LoadCsvIntoCatalog(catalog, path, &added, &failed)) {
    std::cout << "无法打开文件：" << path << "\n";
    return;
  }
  std::cout << "导入完成：成功 " << added << " 条，跳过/失败 " << failed
            << " 条\n";
}

static void PrintHelp(const char* program) {
  std::cout << "用法:\n  " << program << "            启动交互主菜单\n  "
            << program << " --bench    运行多规模性能测试并导出 CSV 和 SVG\n  "
            << program << " --plot     从已有测试 CSV 重新绘图\n  "
            << program << " --help     显示帮助\n";
}

int main(int argc, char** argv) {
#ifdef _WIN32
  SetConsoleCP(CP_UTF8);
  SetConsoleOutputCP(CP_UTF8);
  // Resolve the bundled data and report folders when launched via Explorer.
  wchar_t exe[32768];
  DWORD length = GetModuleFileNameW(nullptr, exe, 32768);
  if (length && length < 32768) {
    std::error_code ec;
    auto root = std::filesystem::path(exe).parent_path();
    if (std::filesystem::is_directory(root / "data", ec)) {
      std::filesystem::current_path(root, ec);
      if (ec) return 1;
    }
  }
#endif
  if (argc > 1) {
    String arg = argv[1];
    if (arg == "--plot") return WriteCharts("data/benchmark_results.csv") ? 0 : 1;
    if (arg == "--bench") {
      bool ok = RunBenchmark("data", "data/benchmark_results.csv");
      return ok ? 0 : 1;
    }
    if (arg == "--help" || arg == "-h") {
      PrintHelp(argv[0]);
      return 0;
    }
  }

  Catalog catalog;
  CatalogInit(&catalog);
  std::cout << "=== 高等教育教材数据管理与选用系统 ===\n";
  bool running = true;
  while (running) {
    std::cout << "\n1. 教材管理\n"
              << "2. 教材查询\n"
              << "3. 排序输出 Top-N\n"
              << "4. 库存阈值提醒\n"
              << "5. 领用队列\n"
              << "6. 选用记录管理\n"
              << "7. 撤销最近操作\n"
              << "8. 性能测试（1千/1万/10万）\n"
              << "9. 从 CSV 导入教材\n"
              << "0. 退出\n";
    String cmd;
    if (!ReadLine("请选择: ", &cmd)) {
      break;
    }
    if (cmd == "0") {
      running = false;
    } else if (cmd == "1") {
      MenuBookManage(&catalog);
    } else if (cmd == "2") {
      MenuQuery(&catalog);
    } else if (cmd == "3") {
      MenuTopN(&catalog);
    } else if (cmd == "4") {
      MenuStockReminder(&catalog);
    } else if (cmd == "5") {
      MenuPickupQueue(&catalog);
    } else if (cmd == "6") {
      MenuSelections(&catalog);
    } else if (cmd == "7") {
      String message;
      String error;
      if (CatalogUndoLast(&catalog, &message, &error)) {
        std::cout << message << "\n";
      } else {
        std::cout << "撤销失败：" << error << "\n";
      }
    } else if (cmd == "8") {
      if (RunBenchmark("data", "data/benchmark_results.csv")) {
        std::cout << "性能测试完成，已更新 report 目录中的四张 SVG 曲线图\n";
      } else {
        std::cout << "性能测试或绘图失败，请查看上方提示\n";
      }
    } else if (cmd == "9") {
      MenuImportCsv(&catalog);
    } else {
      std::cout << "非法选项\n";
    }
  }
  CatalogDestroy(&catalog);
  std::cout << "已退出系统\n";
  return 0;
}
