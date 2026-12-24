#pragma once

#include <chrono>
#include <cstdio>
#include <filesystem>

// A failed write must leave the previous CSV or chart intact. Stage on the
// same volume, then replace the destination with a single rename.
class PendingFile {
 public:
  explicit PendingFile(const std::filesystem::path& dest) : dest_(dest) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!dest.parent_path().empty()) fs::create_directories(dest.parent_path(), ec);
    if (ec || fs::is_directory(dest, ec)) return;
    auto tmp = dest;
    char suffix[48];
    auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    std::snprintf(suffix, sizeof(suffix), ".pending-%lld", static_cast<long long>(ticks));
    tmp += suffix;
    if (fs::create_directory(tmp, ec)) path_ = tmp / "output";
  }
  PendingFile(const PendingFile&) = delete;
  PendingFile& operator=(const PendingFile&) = delete;
  ~PendingFile() {
    if (path_.empty()) return;
    std::error_code ec;
    std::filesystem::remove(path_, ec);
    std::filesystem::remove(path_.parent_path(), ec);
  }
  const std::filesystem::path& path() const { return path_; }
  bool commit() {
    std::error_code ec;
    std::filesystem::rename(path_, dest_, ec);
    return !ec;
  }
 private:
  std::filesystem::path dest_, path_;
};
