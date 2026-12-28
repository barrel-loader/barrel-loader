#include "game.h"

#include <windows.h>
#include <shlobj.h>

#include <cstring>

#include "aob.h"
#include "barrel.h"
#include "log.h"

namespace barrel::game {
namespace {

uint32_t g_id = BARREL_GAME_UNKNOWN;
const char* g_name = "?";
std::wstring g_userDir;

// Busca en las secciones de datos del exe la cadena ancha
// "KoeiTecmo\Atelier ...". Devuelve "Atelier ..." hasta la siguiente '\'.
std::wstring FolderInExe() {
  static const wchar_t kNeedle[] = L"KoeiTecmo\\Atelier ";
  const size_t needleBytes = (std::size(kNeedle) - 1) * sizeof(wchar_t);
  auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
    if (std::memcmp(sec->Name, ".rdata", 7) != 0 && std::memcmp(sec->Name, ".data", 6) != 0) continue;
    const uint8_t* p = base + sec->VirtualAddress;
    const size_t n = sec->Misc.VirtualSize;
    for (size_t off = 0; off + needleBytes + 2 <= n; off += 2) {
      if (std::memcmp(p + off, kNeedle, needleBytes) != 0) continue;
      const auto* w = reinterpret_cast<const wchar_t*>(p + off) + std::size(kNeedle) - 1 - 8;  // desde "Atelier "
      std::wstring out;
      for (size_t k = 0; k < 64 && w[k] && w[k] != L'\\'; ++k) out += w[k];
      // Firis trae además "KoeiTecmo\A18\" (otra cosa); solo vale "Atelier ... DX"
      // o "Atelier Sophie 2" / "Atelier Ryza 2" (no son DX).
      if (out == L"Atelier Sophie 2" || out == L"Atelier Ryza 2") return out;
      if (out.size() > 11 && out.compare(out.size() - 3, 3, L" DX") == 0) return out;
    }
  }
  return {};
}

// GetGlyph(?, clave, fuente, estilo): fuente 0 = la principal del idioma.
using GetGlyph_t = const Glyph*(__fastcall*)(void*, uint32_t, int, int);
GetGlyph_t g_getGlyph = nullptr;

constexpr const char* kGetGlyph =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 54 41 56 41 57 48 83 EC 20 "
    "44 8B FA 49 63 ?? 41 8B D0 41 8B ?? 48 8B ?? E8";

const Glyph* SafeGlyph(uint32_t key) {
  __try {
    return g_getGlyph(nullptr, key, 0, -1);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return nullptr;
  }
}

// Lydie y Sophie: `movsxd rax, [idioma]; lea rcx, [tabla]; mov rax, [rcx+rax*8]; ret`.
// Hay varias (tabla de carpetas y de sufijos); vale la que tiene "Res_KR/"
// (Lydie) o "Res_JP/" (Sophie) en [1].
constexpr const char* kLangTable = "48 63 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 48 8B 04 C1 C3";
constexpr int kLangCount = 6;  // Lydie: "", KR, TW, SC, "/", EN. Sophie: "", JP, EN ("Res/"), KR, SC, TC

bool SafeEntryEq(const char* const* table, int i, const char* want) {
  __try {
    return table[i] && std::strcmp(table[i], want) == 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

// Copia a `buf` la entrada de la tabla para el idioma actual.
bool SafeLang(const int32_t* idx, const char* const* table, char (&buf)[16]) {
  __try {
    const int32_t i = *idx;
    if (i < 0 || i >= kLangCount || !table[i]) return false;
    return strncpy_s(buf, table[i], _TRUNCATE) == 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

}  // namespace

bool ResDir(std::string* out) {
  static const int32_t* idx = nullptr;
  static const char* const* table = nullptr;
  static bool searched = false;
  if (!searched) {
    searched = true;
    const char* second = g_id == BARREL_GAME_SOPHIE ? "Res_JP/" : "Res_KR/";
    for (uint8_t* p : aob::FindAll(kLangTable)) {
      auto* t = reinterpret_cast<const char* const*>(aob::Rel32(p + 10));
      if (!SafeEntryEq(t, 1, second)) continue;
      idx = reinterpret_cast<const int32_t*>(aob::Rel32(p + 3));
      table = t;
      log::Write("menú: idioma del juego en exe+0x%llX (tabla exe+0x%llX)", (unsigned long long)Rva(idx),
                 (unsigned long long)Rva(table));
      break;
    }
    if (!idx) log::Write("menú: no encontré dónde guarda el juego el idioma");
  }
  char buf[16] = {};
  if (!idx || !SafeLang(idx, table, buf)) return false;
  *out = buf;  // "Res_EN/", "/" o ""
  while (!out->empty() && out->back() == '/') out->pop_back();
  return true;
}

void Detect() {
  const std::wstring folder = FolderInExe();
  if (folder == L"Atelier Firis DX") {
    g_id = BARREL_GAME_FIRIS;
    g_name = "Atelier Firis DX";
  } else if (folder == L"Atelier Lydie and Suelle DX") {
    g_id = BARREL_GAME_LYDIE;
    g_name = "Atelier Lydie & Suelle DX";
  } else if (folder == L"Atelier Sophie DX") {
    g_id = BARREL_GAME_SOPHIE;
    g_name = "Atelier Sophie DX";
  } else if (folder == L"Atelier Sophie 2") {
    g_id = BARREL_GAME_SOPHIE2;
    g_name = "Atelier Sophie 2";
  } else if (folder == L"Atelier Ryza 2") {
    g_id = BARREL_GAME_RYZA2;
    g_name = "Atelier Ryza 2";
  }
  PWSTR docs = nullptr;
  if (!folder.empty() && SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs)))
    g_userDir = std::wstring(docs) + L"\\KoeiTecmo\\" + folder + L"\\";
  CoTaskMemFree(docs);
  if (g_id != BARREL_GAME_UNKNOWN)
    log::Write("juego: %s (datos del usuario en %ls)", g_name, g_userDir.c_str());
  else
    log::Write("juego: NO reconocido (carpeta en el exe: \"%ls\"); los plugins que dependen del juego se apagan",
               folder.c_str());
}

uint32_t Id() { return g_id; }
const char* Name() { return g_name; }
const std::wstring& UserDir() { return g_userDir; }
std::wstring SettingIni() { return g_userDir.empty() ? std::wstring() : g_userDir + L"Setting.ini"; }

// La función que relee IS_CIRCLE_DECIDE de Setting.ini (la misma que busca
// KeyMap): +0x0B lea r8, ["IS_CIRCLE_DECIDE"]; +0x33 sete byte ptr [opción].
int CircleDecides() {
  static const uint8_t* option = [] {
    constexpr const char* kPattern =
        "48 83 EC 28 48 8B 0D ?? ?? ?? ?? 4C 8D 05 ?? ?? ?? ?? 48 81 C1 ?? 00 00 00 C6 05 ?? ?? ?? ?? 01 "
        "45 33 C9 48 8D 15 ?? ?? ?? ?? 48 8B 01 FF 50 20 83 F8 01 0F 94 05";
    size_t n = 0;
    uint8_t* fn = aob::FindUnique(kPattern, &n);
    const uint8_t* at = nullptr;
    if (fn && std::strcmp(reinterpret_cast<const char*>(aob::Rel32(fn + 0x0E)), "IS_CIRCLE_DECIDE") == 0)
      at = aob::Rel32(fn + 0x36);
    if (at) log::Write("menú: botón que confirma en exe+0x%llX", (unsigned long long)Rva(at));
    else log::Write("menú: no encontré el botón que confirma (%zu coincidencias); se usa Setting.ini", n);
    return at;
  }();
  return option ? (*option != 0) : -1;
}

uintptr_t Rva(const void* p) {
  if (!p) return 0;
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

bool Find() {
  size_t n = 0;
  if (uint8_t* p = aob::FindUnique(kGetGlyph, &n); p && aob::FindIn(p, 0x140, "4C 6B ?? 1C"))
    g_getGlyph = reinterpret_cast<GetGlyph_t>(p);
  if (g_getGlyph)
    log::Write("menú: glifos en exe+0x%llX", (unsigned long long)Rva(g_getGlyph));
  else
    log::Write("menú: no encontré la búsqueda de glifos (%zu coincidencias); sin texto", n);
  return g_getGlyph != nullptr;
}

const Glyph* GetGlyph(uint32_t cp) {
  if (!g_getGlyph) return nullptr;
  uint32_t key = cp;  // UTF-8 como número (big-endian)
  if (cp >= 0x80 && cp < 0x800) key = (0xC0u | (cp >> 6)) << 8 | (0x80u | (cp & 0x3F));
  else if (cp >= 0x800 && cp < 0x10000)
    key = (0xE0u | (cp >> 12)) << 16 | (0x80u | ((cp >> 6) & 0x3F)) << 8 | (0x80u | (cp & 0x3F));
  const Glyph* g = SafeGlyph(key);
  return g && g->key == key ? g : nullptr;
}

}  // namespace barrel::game
