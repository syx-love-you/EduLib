#include "session.h"

#include <cstdio>
#include <chrono>
#include <ctime>
#include <fstream>
#include <new>
#include <utility>
#include "book_csv.h"

namespace fs = std::filesystem;
namespace {
const fs::path root = "data/sessions";

bool WriteSession(const fs::path& dir, const Catalog& c) {
  std::ofstream books(dir / "books.csv");
  if (!books) return false;
  books << kBookHeader << '\n';
  for (size_t i = 0; i < c.books.size; ++i) WriteBookRow(books, *c.books.items[i]);
  books.close();
  if (!books) return false;

  std::ofstream state(dir / "state.txt");
  if (!state) return false;
  const auto& q = c.pickupQueue;
  state << "EduLib-1," << c.books.size << ',' << q.size << ',' << c.selections.size
        << ',' << c.nextRequestId << ',' << c.nextRecordId << '\n';
  for (size_t i = 0; i < q.size; ++i) {
    const auto& r = q.data[(q.front + i) % q.capacity];
    state << "Q," << r.requestId << ',' << r.isbn << ',' << r.quantity << ',';
    WriteField(state, r.studentNo);
    state << '\n';
  }
  for (auto* node = c.selections.head; node; node = node->next) {
    const auto& r = node->record;
    state << "S," << r.recordId << ',' << r.isbn << ',' << r.quantity << ',';
    WriteField(state, r.courseName);
    state << ',';
    WriteField(state, r.semester);
    state << '\n';
  }
  state << "END\n";
  state.close();
  return !state.fail();
}

bool ReadSession(const fs::path& dir, Catalog* c) {
  std::ifstream state(dir / "state.txt"), books(dir / "books.csv");
  String line, f[6];
  int count, pending, selections;
  if (!ReadDataLine(state, &line) || !SplitFields(line, f, 6) || f[0] != "EduLib-1"
      || !ParseFieldInt(f[1], &count) || count < 0
      || !ParseFieldInt(f[2], &pending) || pending < 0 || size_t(pending) > kPickupQueueCapacity
      || !ParseFieldInt(f[3], &selections) || selections < 0
      || !ParseFieldInt(f[4], &c->nextRequestId) || c->nextRequestId < 1
      || !ParseFieldInt(f[5], &c->nextRecordId) || c->nextRecordId < 1
      || !ReadDataLine(books, &line) || line != kBookHeader) return false;
  String error;
  for (int i = 0; i < count; ++i) {
    Textbook book;
    if (!ReadDataLine(books, &line) || ParseBookRow(line, false, &book, &error) != BookRow::Valid ||
        !CatalogAddBook(c, book, &error)) return false;
  }
  if (ReadDataLine(books, &line) || books.bad()) return false;

  int lastId = 0;
  for (int i = 0; i < pending; ++i) {
    PickupRequest r;
    if (!ReadDataLine(state, &line) || !SplitFields(line, f, 5) || f[0] != "Q"
        || !ParseFieldInt(f[1], &r.requestId) || r.requestId <= lastId
        || r.requestId >= c->nextRequestId || !CatalogFindByIsbn(c, f[2])
        || !ParseFieldInt(f[3], &r.quantity) || r.quantity <= 0 || f[4].empty()) return false;
    lastId = r.requestId;
    r.isbn = f[2];
    r.studentNo = f[4];
    if (!QueueEnQueue(&c->pickupQueue, r)) return false;
  }
  // Undoing a cancellation may append an older record after a newer one.
  int maxId = 0;
  for (int i = 0; i < selections; ++i) {
    SelectionRecord r;
    if (!ReadDataLine(state, &line) || !SplitFields(line, f, 6) || f[0] != "S"
        || !ParseFieldInt(f[1], &r.recordId) || r.recordId < 1
        || r.recordId >= c->nextRecordId || !CatalogFindByIsbn(c, f[2])
        || !ParseFieldInt(f[3], &r.quantity) || r.quantity <= 0
        || f[4].empty() || f[5].empty()) return false;
    if (r.recordId <= maxId && ListFind(&c->selections, r.recordId)) return false;
    if (r.recordId > maxId) maxId = r.recordId;
    r.isbn = f[2];
    r.courseName = f[4];
    r.semester = f[5];
    if (!ListInsert(&c->selections, r)) return false;
  }
  return ReadDataLine(state, &line) && line == "END" && !ReadDataLine(state, &line) && !state.bad();
}
}  // namespace

bool SaveSession(const Catalog& c, fs::path* saved) {
  std::error_code ec;
  fs::create_directories(root, ec);
  if (ec) return false;
  const auto now = std::chrono::system_clock::now();
  const auto stamp = std::chrono::system_clock::to_time_t(std::chrono::time_point_cast<std::chrono::seconds>(now));
  char date[24], name[40];
  auto* local = std::localtime(&stamp);
  if (!local || !std::strftime(date, sizeof(date), "%Y%m%d-%H%M%S", local)) return false;
  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
  std::snprintf(name, sizeof(name), "%s-%03d", date, int(ms.count() % 1000));
  const auto dest = root / name;
  auto stage = dest;
  stage += ".pending";
  if (fs::exists(dest, ec) || ec || !fs::create_directory(stage, ec)) return false;
  // Publish only complete sessions. An interrupted write never replaces a previous save.
  if (WriteSession(stage, c)) {
    fs::rename(stage, dest, ec);
    if (!ec) {
      *saved = dest;
      return true;
    }
  }
  fs::remove(stage / "books.csv", ec);
  fs::remove(stage / "state.txt", ec);
  fs::remove(stage, ec);
  return false;
}

SessionList::~SessionList() {
  while (head) {
    auto* old = head;
    head = head->next;
    delete old;
  }
}

bool ListSessions(SessionList* folders) {
  std::error_code ec;
  if (!fs::exists(root, ec)) return !ec;
  for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
    auto name = it->path().filename();
    if (name.native().size() != 19) continue;
    bool valid = true;
    for (int i = 0; i < 19; ++i) {
      auto ch = name.native()[i];
      if ((i == 8 || i == 15) ? ch != '-' : (ch < '0' || ch > '9')) valid = false;
    }
    if (!valid || !it->is_directory(ec)) continue;
    auto** link = &folders->head;
    while (*link && (*link)->path > it->path()) link = &(*link)->next;
    auto* node = new (std::nothrow) SessionFolder{it->path(), *link};
    if (!node) return false;
    *link = node;
  }
  return !ec;
}

bool RestoreSession(const fs::path& dir, Catalog* c) {
  Catalog next;
  CatalogInit(&next);
  bool ok = ReadSession(dir, &next);
  if (ok) std::swap(*c, next);
  CatalogDestroy(&next);
  return ok;
}
