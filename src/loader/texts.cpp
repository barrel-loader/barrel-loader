// Textos sueltos: barrel\mods\<mod>\Text_EN\<loquesea>.txt, una línea por texto:
//
//   4194336   Fast Forward
//
// El número es el String_No de Saves\Text_XX\strCombineAll.xml. El juego mete
// esa tabla en un std::map<int, std::string> y pide cada texto por su número
// con dos funciones (las únicas que leen la tabla; iguales en Firis y en
// Lydie & Suelle):
//   const char* GetText(tabla, número)
//   void GetText(tabla, número, std::string* salida)
// Se enganchan las dos y, si un mod activo trae ese número, contestan con el
// texto del mod. La tabla del juego y los PAK no se tocan, así que apagar el
// mod en el menú regresa el texto original al momento.
//
// El número es además el id de la acción de algunos botones ("Skip"): aquí
// solo cambia lo que se lee, no lo que hace el botón.
//
// No pasan por aquí los diálogos de los eventos (Event\...\*.ebm) ni lo que
// está dibujado en texturas.
#include "texts.h"

#include <windows.h>

#include <MinHook.h>

#include <algorithm>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "aob.h"
#include "log.h"

namespace barrel::texts {
namespace {

// El std::string del juego (MSVC 2013/2015): texto corto adentro, largo por
// puntero.
struct GameString {
  union {
    char buf[16];
    const char* ptr;
  };
  size_t size;
  size_t capacity;
  const char* c_str() const { return capacity < 16 ? buf : ptr; }
};
static_assert(sizeof(GameString) == 0x20);

enum : int { kUnchecked, kGood, kRefused };

struct Entry {
  std::string text;  // nunca cambia: el juego se queda con el puntero
  GameString str;    // el mismo texto, para la función que copia
  const char* mod;
  const std::atomic<bool>* enabled;
  std::atomic<int> state{kUnchecked};
};

// número -> textos en orden de prioridad. No cambia después de cargar.
using Table = std::unordered_map<int32_t, std::vector<std::unique_ptr<Entry>>>;
std::unordered_map<std::string, Table> g_langs;  // "text_en" -> tabla
std::atomic<const Table*> g_table{nullptr};      // la del idioma del juego
std::mutex g_langMu;
std::string g_lang;  // con g_langMu

bool g_logAll = false;
std::mutex g_logMu;
std::unordered_set<int32_t> g_logged;

using GetTextPtr_t = const char*(__fastcall*)(void* table, int32_t id);
using GetTextStr_t = void(__fastcall*)(void* table, int32_t id, GameString* out);
using Assign_t = GameString*(__fastcall*)(GameString* self, const GameString* src, size_t pos, size_t n);
GetTextPtr_t g_origPtr = nullptr;
GetTextStr_t g_origStr = nullptr;
Assign_t g_assign = nullptr;

// Firis 0x1B85A0 y 0x1B86A0; Lydie & Suelle 0x23BA00 y 0x23BB00.
constexpr const char* kGetTextPtr = "89 54 24 10 57 48 83 EC 30 48 8B F9 81 FA 02 00 FF 7F 0F 84";
constexpr const char* kGetTextStr =
    "81 FA 02 00 FF 7F 0F 84 ?? ?? ?? ?? 48 89 74 24 18 89 54 24 10 57 48 83 EC 40 49 83 78 18 10";
// Al final de la segunda: salida->assign(texto, 0, npos).
constexpr const char* kAssignCall = "49 83 C9 FF 45 33 C0 48 8B CF E8";

// Los %d, %s... de un texto, en orden ("d", "s"). El "% of" de "10% off" no
// cuenta: los del juego nunca llevan espacio.
std::string Formats(const char* s) {
  std::string r;
  for (; *s; ++s) {
    if (*s != '%') continue;
    const char* p = s + 1;
    if (*p == '%') {
      s = p;
      continue;
    }
    while (*p && strchr("-+#0123456789.*", *p)) {
      if (*p == '*') r += '*';
      ++p;
    }
    while (*p == 'l' || *p == 'h') r += *p++;
    if (!*p || !strchr("diuxXscfgeEG", *p)) continue;
    r += *p;
    s = p;
  }
  return r;
}

// El texto del mod que reemplaza a `id`, o nullptr.
const Entry* Find(int32_t id, const char* original) {
  const Table* t = g_table.load(std::memory_order_acquire);
  if (!t) return nullptr;
  const auto it = t->find(id);
  if (it == t->end()) return nullptr;
  for (const auto& e : it->second) {
    if (!e->enabled->load(std::memory_order_relaxed)) continue;
    int state = e->state.load(std::memory_order_relaxed);
    if (state == kUnchecked) {
      // El juego rellena los %d y %s con sus datos: si el texto nuevo pide
      // otros, o más, leería basura y podría tronar. Pedir menos no hace daño.
      const std::string have = Formats(original), want = Formats(e->text.c_str());
      const int found = have.compare(0, want.size(), want) == 0 ? kGood : kRefused;
      if (e->state.compare_exchange_strong(state, found)) {
        state = found;
        if (found == kGood)
          log::Write("Barrel Mods: texto %d: \"%s\" -> \"%s\" (%s)", id, original, e->text.c_str(), e->mod);
        else
          log::Write("Barrel Mods: texto %d de %s: no se usa, sus %%d/%%s no van con los del original (\"%s\" -> "
                     "\"%s\")", id, e->mod, original, e->text.c_str());
      }
    }
    if (state == kGood) return e.get();
  }
  return nullptr;
}

void LogText(int32_t id, const char* text) {
  {
    std::lock_guard<std::mutex> lk(g_logMu);
    if (!g_logged.insert(id).second) return;
  }
  log::Write("Barrel Mods: [texto] %d %s", id, text);
}

const char* __fastcall HookGetTextPtr(void* table, int32_t id) {
  const char* s = g_origPtr(table, id);
  if (!s) return s;
  if (g_logAll) LogText(id, s);
  const Entry* e = Find(id, s);
  return e ? e->text.c_str() : s;
}

void __fastcall HookGetTextStr(void* table, int32_t id, GameString* out) {
  g_origStr(table, id, out);
  if (!out) return;
  if (g_logAll) LogText(id, out->c_str());
  // La copia la hace el juego, con su propia memoria.
  if (const Entry* e = Find(id, out->c_str())) g_assign(out, &e->str, 0, static_cast<size_t>(-1));
}

bool ValidUtf8(const std::string& s) {
  return s.empty() || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()),
                                          nullptr, 0) > 0;
}

// Todo el archivo como UTF-8 (acepta también el "Unicode" del Bloc de notas).
bool ReadText(const std::wstring& path, std::string* out) {
  HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  LARGE_INTEGER size{};
  bool ok = GetFileSizeEx(h, &size) && size.QuadPart <= 64 * 1024 * 1024;
  if (ok) {
    out->resize(static_cast<size_t>(size.QuadPart));
    DWORD got = 0;
    ok = out->empty() || (ReadFile(h, out->data(), static_cast<DWORD>(out->size()), &got, nullptr) &&
                          got == out->size());
  }
  CloseHandle(h);
  if (!ok) return false;
  if (out->size() >= 2 && (*out)[0] == '\xFF' && (*out)[1] == '\xFE') {
    std::wstring w((out->size() - 2) / 2, L'\0');
    std::memcpy(w.data(), out->data() + 2, w.size() * 2);
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    out->assign(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out->data(), n, nullptr, nullptr);
  } else if (out->compare(0, 3, "\xEF\xBB\xBF") == 0) {
    out->erase(0, 3);
  }
  return ValidUtf8(*out);
}

bool Hook(uint8_t* at, void* detour, void** orig, const char* what) {
  MH_STATUS s = MH_CreateHook(at, detour, orig);
  if (s == MH_OK) s = MH_EnableHook(at);
  if (s != MH_OK) log::Write("Barrel Mods: ERROR al enganchar %s (%s)", what, MH_StatusToString(s));
  return s == MH_OK;
}

}  // namespace

bool IsTextFile(const std::string& key, std::string* lang) {
  const size_t from = key.compare(0, 6, "saves\\") == 0 ? 6 : 0;
  const size_t slash = key.find('\\', from);
  if (slash == std::string::npos || key.size() < 4 || key.compare(key.size() - 4, 4, ".txt") != 0) return false;
  const std::string dir = key.substr(from, slash - from);
  if (dir != "text" && dir.compare(0, 5, "text_") != 0) return false;
  *lang = dir;
  return true;
}

size_t Load(const std::wstring& path, const std::string& lang, const std::string& label,
            const std::atomic<bool>* enabled) {
  std::string all;
  if (!ReadText(path, &all)) {
    log::Write("Barrel Mods: no pude leer los textos de %ls (guárdalo como UTF-8); se ignora", path.c_str());
    return 0;
  }
  Table& table = g_langs[lang];
  size_t count = 0, bad = 0, line = 0, firstBad = 0;
  for (size_t at = 0; at < all.size();) {
    size_t end = all.find('\n', at);
    if (end == std::string::npos) end = all.size();
    std::string s = all.substr(at, end - at);
    at = end + 1;
    ++line;
    while (!s.empty() && strchr(" \t\r", s.back())) s.pop_back();
    const size_t a = s.find_first_not_of(" \t");
    if (a == std::string::npos || s[a] == ';' || s[a] == '#' || s.compare(a, 2, "//") == 0) continue;
    // número, espacio, texto. El número solo (sin texto) deja el texto vacío.
    size_t b = a;
    int64_t id = 0;
    while (b < s.size() && s[b] >= '0' && s[b] <= '9' && id <= INT32_MAX) id = id * 10 + (s[b++] - '0');
    if (b == a || id <= 0 || id > INT32_MAX || (b < s.size() && s[b] != ' ' && s[b] != '\t')) {
      if (!bad++) firstBad = line;
      continue;
    }
    const size_t t = s.find_first_not_of(" \t", b);
    auto e = std::make_unique<Entry>();
    if (t != std::string::npos) e->text = s.substr(t);
    e->mod = label.c_str();
    e->enabled = enabled;
    e->str.size = e->text.size();
    std::memset(e->str.buf, 0, sizeof e->str.buf);
    if (e->text.size() < 16) {
      std::memcpy(e->str.buf, e->text.data(), e->text.size());
      e->str.capacity = 15;
    } else {
      e->str.ptr = e->text.c_str();
      e->str.capacity = e->text.size();
    }
    auto& list = table[static_cast<int32_t>(id)];
    if (!list.empty()) {
      const bool same = list.back()->enabled == enabled;
      log::Write("Barrel Mods: el texto %lld está dos veces (%s y %s); gana el primero%s", static_cast<long long>(id),
                 list.front()->mod, e->mod, same ? "" : " que esté activo");
      if (same) continue;
    }
    list.push_back(std::move(e));
    ++count;
  }
  if (bad)
    log::Write("Barrel Mods: %ls: %zu línea(s) sin la forma \"número texto\" (la primera, la %zu); se ignoran",
               path.c_str(), bad, firstBad);
  return count;
}

bool Any() {
  return std::any_of(g_langs.begin(), g_langs.end(), [](const auto& l) { return !l.second.empty(); });
}

void NoteFile(const std::string& key) {
  if (key.compare(0, 10, "saves\\text") != 0) return;
  const size_t slash = key.find('\\', 6);
  if (slash == std::string::npos || key.compare(slash, 18, "\\strcombineall.xml") != 0) return;
  const std::string lang = key.substr(6, slash - 6);
  std::lock_guard<std::mutex> lk(g_langMu);
  if (lang == g_lang) return;
  g_lang = lang;
  const auto it = g_langs.find(lang);
  const Table* t = it == g_langs.end() || it->second.empty() ? nullptr : &it->second;
  g_table.store(t, std::memory_order_release);
  log::Write("Barrel Mods: el juego usa los textos de %s; %zu cambiado(s) por los mods", lang.c_str(),
             t ? t->size() : 0);
}

void Install(bool logAll) {
  g_logAll = logAll;
  uint8_t* ptr = aob::FindUnique(kGetTextPtr);
  uint8_t* str = aob::FindUnique(kGetTextStr);
  uint8_t* assign = str ? aob::FindIn(str, 0x180, kAssignCall) : nullptr;
  if (!ptr || !assign) {
    log::Write("Barrel Mods: no encontré cómo pide el juego sus textos (%d%d%d); los Text_* no se van a usar",
               ptr != nullptr, str != nullptr, assign != nullptr);
    return;
  }
  g_assign = reinterpret_cast<Assign_t>(aob::Rel32(assign + 11));
  const bool ok = Hook(ptr, reinterpret_cast<void*>(&HookGetTextPtr), reinterpret_cast<void**>(&g_origPtr),
                       "los textos") &&
                  Hook(str, reinterpret_cast<void*>(&HookGetTextStr), reinterpret_cast<void**>(&g_origStr),
                       "los textos (copia)");
  const uint8_t* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  if (ok)
    log::Write("Barrel Mods: textos del juego enganchados en exe+0x%llX y exe+0x%llX",
               static_cast<unsigned long long>(ptr - exe), static_cast<unsigned long long>(str - exe));
}

}  // namespace barrel::texts
