#include "aob.h"

#include <windows.h>

#include <vector>

namespace aob {
namespace {

struct Pattern {
  std::vector<uint8_t> bytes;
  std::vector<bool> mask;  // true = hay que comparar
};

Pattern Parse(const char* p) {
  Pattern out;
  while (*p) {
    while (*p == ' ') ++p;
    if (!*p) break;
    if (p[0] == '?') {
      out.bytes.push_back(0);
      out.mask.push_back(false);
      p += (p[1] == '?') ? 2 : 1;
      continue;
    }
    auto hex = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return 0;
    };
    out.bytes.push_back(static_cast<uint8_t>(hex(p[0]) << 4 | hex(p[1])));
    out.mask.push_back(true);
    p += 2;
  }
  return out;
}

bool MatchAt(const uint8_t* at, const Pattern& pat) {
  for (size_t i = 0; i < pat.bytes.size(); ++i)
    if (pat.mask[i] && at[i] != pat.bytes[i]) return false;
  return true;
}

bool TextSection(uint8_t** start, size_t* size) {
  auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
  IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
    if (memcmp(sec->Name, ".text", 6) == 0) {
      *start = base + sec->VirtualAddress;
      *size = sec->Misc.VirtualSize;
      return true;
    }
  }
  return false;
}

}  // namespace

uint8_t* FindUnique(const char* pattern, size_t* count) {
  const Pattern pat = Parse(pattern);
  uint8_t* text = nullptr;
  size_t size = 0;
  if (count) *count = 0;
  if (pat.bytes.empty() || !TextSection(&text, &size) || size < pat.bytes.size()) return nullptr;

  uint8_t* found = nullptr;
  size_t n = 0;
  const size_t last = size - pat.bytes.size();
  const uint8_t first = pat.bytes[0];
  const bool firstFixed = pat.mask[0];
  for (size_t i = 0; i <= last; ++i) {
    if (firstFixed && text[i] != first) continue;
    if (MatchAt(text + i, pat)) {
      if (!found) found = text + i;
      ++n;
    }
  }
  if (count) *count = n;
  return n == 1 ? found : nullptr;
}

std::vector<uint8_t*> FindAll(const char* pattern) {
  std::vector<uint8_t*> out;
  const Pattern pat = Parse(pattern);
  uint8_t* text = nullptr;
  size_t size = 0;
  if (pat.bytes.empty() || !TextSection(&text, &size) || size < pat.bytes.size()) return out;
  for (size_t i = 0; i + pat.bytes.size() <= size; ++i)
    if (MatchAt(text + i, pat)) out.push_back(text + i);
  return out;
}

size_t CountCallsTo(const void* target) {
  uint8_t* text = nullptr;
  size_t size = 0;
  if (!target || !TextSection(&text, &size) || size < 5) return 0;
  const auto t = reinterpret_cast<intptr_t>(target);
  size_t n = 0;
  for (size_t i = 0; i + 5 <= size; ++i) {
    if (text[i] != 0xE8) continue;
    int32_t d;
    memcpy(&d, text + i + 1, 4);
    if (reinterpret_cast<intptr_t>(text + i + 5) + d == t) ++n;
  }
  return n;
}

uint8_t* FindIn(uint8_t* from, size_t len, const char* pattern) {
  const Pattern pat = Parse(pattern);
  if (pat.bytes.empty() || len < pat.bytes.size()) return nullptr;
  for (size_t i = 0; i + pat.bytes.size() <= len; ++i)
    if (MatchAt(from + i, pat)) return from + i;
  return nullptr;
}

}  // namespace aob
