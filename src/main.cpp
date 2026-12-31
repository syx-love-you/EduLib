#include <filesystem>
#include <fstream>
#include <algorithm>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cwchar>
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
#include "book_csv.h"
#include "session.h"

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
  if (out->find('\0') != String::npos) {
    std::cout << "输入包含无效字符\n";
    return false;
  }
  *out = out->trim();
  return true;
}

static bool ParseIntText(const String& text, int* out) {
  String s = text.trim();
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

static bool IsInteractive() {
#ifdef _WIN32
  return _isatty(_fileno(stdin)) && _isatty(_fileno(stdout));
#else
  return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

static void PrintBookList(const TextbookList& list, const String& label,
                          size_t maxDisplay = 100) {
  std::cout << "【" << label << "】共 " << list.size << " 条\n";
  if (list.size == 0) {
    std::cout << "  （无匹配结果）\n";
    return;
  }
  // Keep redirected output non-interactive for command scripts.
  bool interactive = IsInteractive();
  size_t page = 0;
  size_t pageSize = interactive ? 20 : maxDisplay;
  size_t pages = 1 + (list.size - 1) / pageSize;
  for (;;) {
    const size_t first = page * pageSize;
    const size_t end = std::min(list.size, first + pageSize);
    for (size_t i = first; i < end; ++i) {
      std::cout << i + 1 << ".";
      PrintOneBook(list.items[i]);
    }
    if (pages == 1) break;
    if (!interactive) {
      std::cout << "  （仅显示前 " << end << " 条）\n";
      break;
    }
    std::cout << "第 " << page + 1 << "/" << pages << " 页  ";
    String input;
    if (!ReadLine("回车/n 下一页，p 上一页，输入页码跳转，0 返回：", &input)
        || input == "0") break;
    int target = 0;
    if (input.empty() || input == "n") {
      if (++page == pages) break;
    } else if (input == "p" && page > 0) {
      --page;
    } else if (ParseIntText(input, &target) && target > 0 &&
               static_cast<size_t>(target) <= pages) {
      page = static_cast<size_t>(target - 1);
    } else {
      std::cout << "页码无效\n";
    }
  }
}

static void MenuBookManage(Catalog* catalog, bool& dirty) {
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
        dirty = true;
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
        dirty = true;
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
        dirty = true;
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

static void MenuPickupQueue(Catalog* catalog, bool& dirty) {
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
        dirty = true;
        std::cout << "入队成功：请求编号 " << requestId << "\n";
      } else {
        std::cout << "入队失败：" << error << "\n";
      }
    } else if (cmd == "2") {
      PickupRequest served;
      String error;
      if (CatalogServePickup(catalog, &served, &error)) {
        dirty = true;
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

static void MenuSelections(Catalog* catalog, bool& dirty) {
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
        dirty = true;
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
        dirty = true;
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

static void MenuImportCsv(Catalog* catalog, bool& dirty) {
  String path;
  if (!ReadLine("CSV 文件路径（默认 data/textbooks_1000.csv）: ", &path)) return;
  if (path.empty()) path = "data/textbooks_1000.csv";
  if (path.size() >= 2 && path[0] == '"' && path.back() == '"')
    path = path.substr(1, path.size() - 2);
  std::ifstream file;
#ifdef _WIN32
  if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, nullptr, 0))
    file.open(std::filesystem::u8path(path.c_str()));
  else
#endif
    file.open(path.c_str());
  if (!file) {
    std::cout << "无法打开文件：" << path << "\n";
    return;
  }
  size_t added = 0, duplicates = 0, invalid = 0, row = 0;
  String line;
  bool first = true;
  while (ReadDataLine(file, &line)) {
    ++row;
    Textbook book;
    String error;
    auto result = ParseBookRow(line, first, &book, &error);
    if (result == BookRow::Skip) {
      if (line.find(',') != String::npos) first = false;
      continue;
    }
    first = false;
    if (result == BookRow::Valid) {
      if (CatalogFindByIsbn(catalog, book.isbn)) {
        ++duplicates;
        continue;
      }
      if (CatalogAddBook(catalog, book, &error)) {
        dirty = true;
        ++added;
        continue;
      }
    }
    if (++invalid <= 5) std::cout << "第 " << row << " 行：" << error << "\n";
  }
  if (file.bad()) std::cout << "读取中断，仅保留已导入的记录。\n";
  else std::cout << "导入完成：";
  std::cout << "成功 " << added << " 条，跳过/失败 " << invalid + duplicates
            << " 条（重复 ISBN " << duplicates << " 条，错误 " << invalid << " 条）\n";
}

static void MenuRestore(Catalog* catalog, bool& dirty) {
  SessionList folders;
  if (!ListSessions(&folders)) {
    std::cout << "无法读取存档目录。\n";
    return;
  }
  if (!folders.head) {
    std::cout << "暂无存档，请先使用菜单 10 保存。\n";
    return;
  }
  int count = 0;
  for (auto* node = folders.head; node; node = node->next)
    std::cout << ++count << ". " << node->path.filename().string() << "\n";
  int index = 0;
  if (!ReadInt("选择存档编号（1 最新，0 返回）：", &index) || !index) return;
  if (index < 0 || index > count) {
    std::cout << "存档编号无效。\n";
    return;
  }
  if (catalog->books.size || catalog->nextRequestId > 1 || catalog->nextRecordId > 1) {
    String confirm;
    if (!ReadLine("恢复将替换当前数据并清空撤销历史。输入 YES 确认：", &confirm)
        || confirm != "YES") {
      std::cout << "已取消恢复。\n";
      return;
    }
  }
  auto* selected = folders.head;
  while (--index) selected = selected->next;
  if (RestoreSession(selected->path, catalog)) {
    dirty = false;
    std::cout << "恢复成功，撤销历史从本次恢复后开始。\n";
  } else
    std::cout << "恢复失败：存档不完整或记录无效，当前数据未改变。\n";
}

static bool SaveCurrentSession(const Catalog& catalog) {
  std::filesystem::path saved;
  if (SaveSession(catalog, &saved)) {
    std::cout << "保存成功：" << saved.generic_string()
              << "/ （books.csv 为教材清单，state.txt 含业务信息，请妥善保管）\n";
    return true;
  }
  std::cout << "保存失败，当前数据仍保留。请检查 data/sessions 目录权限和剩余空间。\n";
  return false;
}

// Keep redirected scripts and EOF behavior unchanged. Never save without consent.
static bool ConfirmExit(const Catalog& catalog, bool dirty) {
  if (!dirty || !IsInteractive()) return true;
  for (;;) {
    String choice;
    if (!ReadLine("存在未保存的修改：1. 保存并退出  2. 不保存退出  0. 返回：", &choice))
      return false;
    if (choice == "0") return false;
    if (choice == "2") return true;
    if (choice == "1") return SaveCurrentSession(catalog);
    std::cout << "非法选项\n";
  }
}

static void PrintHelp(const char* program) {
  std::cout << "用法:\n  " << program << "            启动交互主菜单\n  "
            << program << " --bench    运行多规模性能测试并导出 CSV 和 SVG\n  "
            << program << " --plot     从已有测试 CSV 重新绘图\n  "
            << program << " --version  显示版本号\n  "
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
      // Resolve junctions before renaming staged files on redirected Windows volumes.
      HANDLE dir = CreateFileW(root.c_str(), FILE_READ_ATTRIBUTES,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                               nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
      if (dir != INVALID_HANDLE_VALUE) {
        DWORD n = GetFinalPathNameByHandleW(dir, exe, 32768, FILE_NAME_NORMALIZED);
        CloseHandle(dir);
        if (n > 5 && n < 32768 && std::wcsncmp(exe, L"\\\\?\\", 4) == 0 && exe[5] == L':')
          root = exe + 4;
      }
      std::filesystem::current_path(root, ec);
      if (ec) return 1;
    }
  }
#endif
  if (argc > 1) {
    String arg = argv[1];
    if (argc != 2) {
      PrintHelp(argv[0]);
      return 2;
    }
    if (arg == "--version") {
      std::cout << "EduLib 1.1.0\n";
      return 0;
    }
    if (arg == "--plot") return WriteCharts("data/benchmark_results.csv") ? 0 : 1;
    if (arg == "--bench") {
      bool ok = RunBenchmark("data", "data/benchmark_results.csv");
      return ok ? 0 : 1;
    }
    if (arg == "--help" || arg == "-h") {
      PrintHelp(argv[0]);
      return 0;
    }
    PrintHelp(argv[0]);
    return 2;
  }

  Catalog catalog;
  CatalogInit(&catalog);
  std::cout << "=== EduLib 1.1.0 · 高等教育教材数据管理与选用系统 ===\n";
  std::cout << "9 导入教材，10 保存，11 恢复。退出不会自动保存。\n";
  bool running = true;
  // Conservative: any successful mutation (including undo) requires a new save.
  bool dirty = false;
  while (running) {
    std::cout << "\n教材 " << catalog.books.size << " 本  |  待领用 "
              << catalog.pickupQueue.size << " 项  |  选用 "
              << catalog.selections.size << " 条  |  可撤销 "
              << catalog.undoStack.size << " 步\n"
              << "1. 教材管理\n"
              << "2. 教材查询\n"
              << "3. 排序输出 Top-N\n"
              << "4. 库存阈值提醒\n"
              << "5. 领用队列\n"
              << "6. 选用记录管理\n"
              << "7. 撤销最近操作\n"
              << "8. 性能测试（1千/1万/10万）\n"
              << "9. 从 CSV 导入教材\n"
              << "10. 保存存档（含领用信息）并导出教材 CSV\n"
              << "11. 恢复存档\n"
              << "0. 退出（不自动保存）\n";
    String cmd;
    if (!ReadLine("请选择: ", &cmd)) {
      break;
    }
    if (cmd == "0") {
      running = !ConfirmExit(catalog, dirty);
    } else if (cmd == "1") {
      MenuBookManage(&catalog, dirty);
    } else if (cmd == "2") {
      MenuQuery(&catalog);
    } else if (cmd == "3") {
      MenuTopN(&catalog);
    } else if (cmd == "4") {
      MenuStockReminder(&catalog);
    } else if (cmd == "5") {
      MenuPickupQueue(&catalog, dirty);
    } else if (cmd == "6") {
      MenuSelections(&catalog, dirty);
    } else if (cmd == "7") {
      String message;
      String error;
      if (CatalogUndoLast(&catalog, &message, &error)) {
        dirty = true;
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
      MenuImportCsv(&catalog, dirty);
    } else if (cmd == "10") {
      if (SaveCurrentSession(catalog)) dirty = false;
    } else if (cmd == "11") {
      MenuRestore(&catalog, dirty);
    } else {
      std::cout << "非法选项\n";
    }
  }
  CatalogDestroy(&catalog);
  std::cout << "已退出系统\n";
  return 0;
}
