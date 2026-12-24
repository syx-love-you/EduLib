#pragma once

#include <filesystem>

#include "catalog.h"

bool SaveSession(const Catalog& catalog, std::filesystem::path* saved);
struct SessionFolder {
  std::filesystem::path path;
  SessionFolder* next;
};

struct SessionList {
  SessionFolder* head = nullptr;
  SessionList() = default;
  SessionList(const SessionList&) = delete;
  SessionList& operator=(const SessionList&) = delete;
  ~SessionList();
};

bool ListSessions(SessionList* folders);
bool RestoreSession(const std::filesystem::path& folder, Catalog* catalog);
