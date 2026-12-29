// MapSelector — elegir cualquier mapa o área de una lista y que el jugador
// vaya ahí. Atelier Sophie DX, Atelier Firis DX y Atelier Lydie & Suelle DX.
//
// Cómo lo hace el juego (ver selector-mapas-hallazgos.md en las notas):
// las puertas (FMGimmickFieldMapChange) y el viaje rápido (FMStateFastTravel)
// arman un FMChangeInfo {mapa, 0, x, y, z, 0, 0} y llaman a
// RequestChangeFieldMap(manager, &info, 1, 0, 1, ...), que encola un
// FMStateChangeFieldMap (pantalla de carga + mapa nuevo). La posición de
// llegada "normal" sale de la tabla de mapas del juego (entrada id, +0x2C).
// Aquí se hace lo mismo que el viaje rápido, desde FMStateNormal::Update (el
// estado "caminando libre" del campo), así que nunca se pide en un evento, un
// menú del juego o una batalla.
//
// Sophie es igual por dentro, con tres diferencias: la petición lleva además el
// mapa donde estás y el gimmick que la hizo (-1 = ninguno), FMChangeInfo mide
// 0x28 bytes, y el update de FMStateNormal es otro lugar de la vtable.
//
// Todo se busca por AOB / RTTI al arrancar: nada de direcciones fijas.
// Viene APAGADO por defecto (Enabled=0): saltar a un mapa que la historia
// todavía no abre puede romper el progreso. Respalda SAVEDATA antes.
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "aob.h"
#include "barrel.h"
#include "mapfiles.h"

namespace {

const BarrelAPI* g_api = nullptr;
std::wstring g_ini;

#define LOG(...) g_api->Log(__VA_ARGS__)

uint8_t* ExeBase() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }
unsigned long long Rva(const void* p) {
  return static_cast<unsigned long long>(reinterpret_cast<const uint8_t*>(p) - ExeBase());
}

// ---------------------------------------------------------------------------
// Lo que hay que encontrar en el exe
// ---------------------------------------------------------------------------

enum class Game { kUnknown, kFiris, kLydie, kSophie };
Game g_game = Game::kUnknown;

// GetFieldMapTag(id): `cmp edx, N; ja; movsxd rax,edx; lea rcx,[tabla]; mov rax,[rcx+rax*8]; ret`.
// Igual en los tres juegos (Firis N=337, Lydie N=340, Sophie N=335).
constexpr char kTagGetter[] = "81 FA ?? ?? 00 00 77 0F 48 63 C2 48 8D 0D ?? ?? ?? ?? 48 8B 04 C1 C3 33 C0 C3";

// Firis, FMStateFastTravel: `mov r10,[tabla de mapas]` ... vector en +0x10, entradas de 0x60.
constexpr char kFirisTable[] =
    "4C 8B 15 ?? ?? ?? ?? 45 33 C0 44 89 4C 24 ?? C7 44 24 ?? 00 00 00 00 45 85 C9 78 ?? 49 8B 4A 18 48 B8 AB AA AA "
    "AA AA AA AA 2A 49 2B 4A 10";
// Firis: `mov rcx,[manager]` ... `call RequestChangeFieldMap` (+35).
constexpr char kFirisRequest[] =
    "48 8B 0D ?? ?? ?? ?? 48 8D 54 24 ?? 89 44 24 ?? 45 33 C9 33 C0 C6 44 24 20 01 41 B0 01 48 89 44 24 ?? E8";
// Lydie: lo mismo en otra función; vector en +0x28, entradas de 0x50.
constexpr char kLydieTable[] =
    "4C 8B 15 ?? ?? ?? ?? 0F 57 C0 F3 0F 11 44 24 ?? 44 89 4C 24 ?? 45 85 C9 78 ?? 49 8B 4A 30 48 B8 67 66 66 66 66 "
    "66 66 66 49 2B 4A 28";
// Lydie: `call GetManager` ... `call RequestChangeFieldMap` (+35).
constexpr char kLydieRequest[] =
    "E8 ?? ?? ?? ?? C6 44 24 30 00 48 8D 54 24 40 48 8B C8 C6 44 24 28 00 45 33 C9 C6 44 24 20 01 41 B0 01 E8";

// Sophie: una petición que recibe el id y saca la llegada de la tabla (nadie la
// llama, quedó en el exe); de ella salen la tabla (vector en +0x28, entradas de
// 0x50, como Lydie) y, en +0xBE, el `call RequestChangeFieldMap`.
constexpr char kSophieTable[] =
    "4C 8B 1D ?? ?? ?? ?? 45 33 D2 44 89 4C 24 50 0F 57 C0 F3 0F 11 44 24 54 49 8B D8 8B FA 45 85 C9 78 ?? 4D 8B 43 "
    "30 48 B8 67 66 66 66 66 66 66 66 4D 2B 43 28";
constexpr size_t kSophieTableCall = 0xBE;
// Sophie, el comando que manda a otro mapa: `call GetCurrentMap` ...
// `mov rcx,[manager]` (+15) ... `call RequestChangeFieldMap` (+0x6E).
constexpr char kSophieRequest[] =
    "E8 ?? ?? ?? ?? F3 0F 10 47 5C 4C 8D 4C 24 50 48 8B 0D ?? ?? ?? ?? 4C 8D 45 80 89 45 80 83 CA FF 8B 47 58";
constexpr size_t kSophieRequestCall = 0x6E;

// Firis toma un byte por la pila y Lydie tres; los de más se ignoran.
using Request_t = void(__fastcall*)(void* mgr, const void* info, uint8_t a, uint8_t b, uint8_t c, uint8_t d,
                                    uint8_t e);
using GetMgr_t = void*(__fastcall*)();
// Sophie: gimmick = el que lo pidió (-1 ninguno), from = mapa actual, event =
// evento al llegar (-1 ninguno), time = horas y minutos que pasan, fade =
// oscurecer antes; a y b solo los prende el mapa del mundo.
using RequestSophie_t = void(__fastcall*)(void* mgr, int32_t gimmick, const int32_t* from, const void* info,
                                          int32_t event, uint64_t time, uint8_t fade, uint8_t a, uint8_t b);
using GetCurrentMap_t = int32_t(__fastcall*)();

Request_t g_request = nullptr;
RequestSophie_t g_requestSophie = nullptr;
GetCurrentMap_t g_currentMap = nullptr;  // Sophie
void** g_mgrGlobal = nullptr;  // Firis y Sophie
GetMgr_t g_getMgr = nullptr;   // Lydie
uint8_t** g_tableGlobal = nullptr;
size_t g_tableVecOff = 0, g_entrySize = 0;
const char* const* g_tags = nullptr;
int g_tagCount = 0;

// FMChangeInfo (0x1C bytes), igual en Firis y Lydie; en Sophie sigue con ceros hasta 0x28.
struct ChangeInfo {
  int32_t map;
  float unk04;  // 0
  float x, y, z;
  uint32_t unk14, unk18;  // 0
};
static_assert(sizeof(ChangeInfo) == 0x1C);
struct ChangeInfoSophie {
  ChangeInfo base;
  uint32_t unk1C[3];  // 0
};
static_assert(sizeof(ChangeInfoSophie) == 0x28);

bool FindTagTable() {
  // Es el único getter con esta forma en los tres exes; además se revisa que
  // apunte a FIELDMAP_* para no adivinar.
  size_t n = 0;
  uint8_t* fn = aob::FindUnique(kTagGetter, &n);
  if (!fn) {
    LOG("MapSelector: no encontré GetFieldMapTag (%zu coincidencias)", n);
    return false;
  }
  auto* table = reinterpret_cast<const char* const*>(aob::Rel32(fn + 14));
  int32_t maxId;
  std::memcpy(&maxId, fn + 2, 4);
  if (maxId < 10 || maxId > 4000 || !table[0] || std::strncmp(table[0], "FIELDMAP_", 9) != 0) {
    LOG("MapSelector: GetFieldMapTag en exe+0x%llX no apunta a FIELDMAP_*", Rva(fn));
    return false;
  }
  g_tags = table;
  g_tagCount = maxId + 1;
  LOG("MapSelector: %d mapas (FIELDMAP_*) en exe+0x%llX", g_tagCount, Rva(table));
  return true;
}

bool FindGameFunctions() {
  if (uint8_t* t = aob::FindUnique(kFirisTable)) {
    uint8_t* r = aob::FindUnique(kFirisRequest);
    if (!r) {
      LOG("MapSelector: Firis, pero no encontré RequestChangeFieldMap");
      return false;
    }
    g_game = Game::kFiris;
    g_tableGlobal = reinterpret_cast<uint8_t**>(aob::Rel32(t + 3));
    g_tableVecOff = 0x10;
    g_entrySize = 0x60;
    g_mgrGlobal = reinterpret_cast<void**>(aob::Rel32(r + 3));
    g_request = reinterpret_cast<Request_t>(aob::Rel32(r + 35));
  } else if (uint8_t* t2 = aob::FindUnique(kLydieTable)) {
    uint8_t* r = aob::FindUnique(kLydieRequest);
    if (!r) {
      LOG("MapSelector: Lydie, pero no encontré RequestChangeFieldMap");
      return false;
    }
    g_game = Game::kLydie;
    g_tableGlobal = reinterpret_cast<uint8_t**>(aob::Rel32(t2 + 3));
    g_tableVecOff = 0x28;
    g_entrySize = 0x50;
    g_getMgr = reinterpret_cast<GetMgr_t>(aob::Rel32(r + 1));
    g_request = reinterpret_cast<Request_t>(aob::Rel32(r + 35));
  } else if (uint8_t* t3 = aob::FindUnique(kSophieTable)) {
    uint8_t* r = aob::FindUnique(kSophieRequest);
    uint8_t* call = t3 + kSophieTableCall;
    // Las dos llevan a la misma función; si no cuadran, mejor no adivinar.
    if (!r || *call != 0xE8 || r[kSophieRequestCall] != 0xE8 ||
        aob::Rel32(call + 1) != aob::Rel32(r + kSophieRequestCall + 1)) {
      LOG("MapSelector: Sophie, pero no encontré RequestChangeFieldMap");
      return false;
    }
    g_game = Game::kSophie;
    g_tableGlobal = reinterpret_cast<uint8_t**>(aob::Rel32(t3 + 3));
    g_tableVecOff = 0x28;
    g_entrySize = 0x50;
    g_currentMap = reinterpret_cast<GetCurrentMap_t>(aob::Rel32(r + 1));
    g_mgrGlobal = reinterpret_cast<void**>(aob::Rel32(r + 18));
    g_requestSophie = reinterpret_cast<RequestSophie_t>(aob::Rel32(call + 1));
  } else {
    LOG("MapSelector: no encontré la tabla de mapas (¿otro juego u otra versión del exe?)");
    return false;
  }
  LOG("MapSelector: %s; tabla de mapas en exe+0x%llX, petición en exe+0x%llX",
      g_game == Game::kFiris ? "Firis" : g_game == Game::kLydie ? "Lydie" : "Sophie", Rva(g_tableGlobal),
      Rva(g_requestSophie ? reinterpret_cast<void*>(g_requestSophie) : reinterpret_cast<void*>(g_request)));
  return true;
}

// ---------------------------------------------------------------------------
// Lista de destinos
// ---------------------------------------------------------------------------

struct Dest {
  int id;
  std::string label;   // al armar: "Tipo - Nombre"; luego solo "Nombre"
  std::wstring value;  // tag sin FIELDMAP_, para el ini
  std::string cat;     // "Field", "Inside", "Battle"...
  bool noMap = false;  // el juego no tiene su modelo (ver mapfiles.h)
  std::string shown;   // lo que va al menú: label, en rojo si no hay mapa
};
std::vector<Dest> g_dests;
std::vector<const char*> g_labels;
std::vector<const wchar_t*> g_values;

// Tipos de destino, en el orden del menú. Cada uno ocupa [lo, hi] en g_dests
// (la lista va ordenada por tipo): "Category" elige el tipo y "Destination"
// solo recorre los suyos, como dos combos ligados.
struct Category {
  std::string name;
  std::wstring value;
  int lo, hi;
};
std::vector<Category> g_cats;
std::vector<const char*> g_catLabels;
std::vector<const wchar_t*> g_catValues;

struct NamedMap {
  const char* tag;
  const char* label;
};
const NamedMap kFirisMaps[] = {
#include "maps_firis.inc"
};
const NamedMap kSophieMaps[] = {
#include "maps_sophie.inc"
};

int IdOfTag(const char* tag) {
  const size_t len = std::strlen(tag);
  for (int i = 0; i < g_tagCount; ++i) {
    if (!g_tags[i] || std::strncmp(g_tags[i] + 9, tag, len) != 0) continue;
    const char* rest = g_tags[i] + 9 + len;
    while (*rest == ' ') ++rest;  // en Sophie hay dos con espacios al final
    if (!*rest) return i;
  }
  return -1;
}

std::wstring Widen(const std::string& s) { return std::wstring(s.begin(), s.end()); }

// Lydie no trae los PAK extraídos: la etiqueta sale del tag.
// "S22_L_SKYGARDEN_04" -> "Area - Sky Garden 4"; "S85_DLC_LILY_01" -> "DLC - Lily 1";
// "S65_BF_POINT_01" -> "Battle - Point 1"; "EX_POINT000" -> "Unused - EX_POINT000".
std::string PrettyLydie(const std::string& tag) {
  static const struct {
    const char* from;
    const char* to;
  } kWords[] = {
      {"SKYGARDEN", "Sky Garden"},       {"HORRORFOREST", "Horror Forest"}, {"STARPLAIN", "Star Plain"},
      {"ICECAVE", "Ice Cave"},           {"LAVAFALL", "Lava Fall"},         {"UNDERSEA", "Undersea"},
      {"FROZENPALACE", "Frozen Palace"}, {"CHRONOWORLD", "Chrono World"},   {"BLACKHORIZON", "Black Horizon"},
      {"DESPAIRLAND", "Despair Land"},   {"GRASSLAND", "Grassland"},        {"CASTLEHALL", "Castle Hall"},
  };
  if (tag.rfind("EX_POINT", 0) == 0) return "Unused - " + tag;
  // Nombres del propio juego (str_fm_info 917588 y 917589): el bosque y el
  // atelier de Firis que quedaron de las pruebas de Lydie & Suelle.
  if (tag == "S07_M_FOREST_01") return "Area - Journey Forest (α)";
  if (tag == "S43_I_ATELIER") return "Inside - Journey Atelier (α)";
  // Partes separadas por '_'.
  std::vector<std::string> parts;
  size_t s = 0;
  for (size_t i = 0; i <= tag.size(); ++i) {
    if (i == tag.size() || tag[i] == '_') {
      parts.push_back(tag.substr(s, i - s));
      s = i + 1;
    }
  }
  auto has = [&](const char* w) {
    for (size_t i = 1; i < parts.size(); ++i)
      if (parts[i] == w) return true;
    return false;
  };
  std::string cat = "Area";
  if (has("BF")) {
    cat = "Battle";  // escenarios de batalla
  } else if (has("EV")) {
    cat = "Event";  // escenarios de eventos
  } else if (has("DLC")) {
    cat = "DLC";
  } else if (has("I")) {
    cat = "Inside";
  } else if (has("T")) {
    cat = "Town";
  }
  std::string name;
  for (size_t i = 1; i < parts.size(); ++i) {  // parts[0] = "Sxx"
    std::string w = parts[i];
    if (w.size() <= 1 || w == "BF" || w == "EV" || (w == "DLC" && cat == "DLC")) continue;
    bool digits = true;
    for (char c : w) digits = digits && std::isdigit(static_cast<unsigned char>(c));
    if (digits) {
      w = std::to_string(std::atoi(w.c_str()));
    } else {
      bool mapped = false;
      for (const auto& m : kWords)
        if (w == m.from) {
          w = m.to;
          mapped = true;
          break;
        }
      if (!mapped)
        for (size_t c = 1; c < w.size(); ++c) w[c] = static_cast<char>(std::tolower(static_cast<unsigned char>(w[c])));
    }
    if (!name.empty()) name += ' ';
    name += w;
  }
  return cat + " - " + (name.empty() ? tag : name);
}

void BuildDestinations() {
  auto addNamed = [](const auto& maps) {
    for (const NamedMap& m : maps) {
      const int id = IdOfTag(m.tag);
      if (id >= 0) g_dests.push_back({id, m.label, Widen(m.tag), {}});
    }
  };
  if (g_game == Game::kFiris) {
    addNamed(kFirisMaps);
  } else if (g_game == Game::kSophie) {
    addNamed(kSophieMaps);
  } else {
    // Todos los mapas de la tabla, también los de batalla, eventos, sin usar
    // y los que quedaron de Firis dentro del exe: el chiste es poder verlos.
    for (int id = 0; id < g_tagCount; ++id) {
      const char* full = g_tags[id];
      if (!full || std::strncmp(full, "FIELDMAP_", 9) != 0 || std::strcmp(full, "FIELDMAP_NONE") == 0) continue;
      const std::string tag = full + 9;
      std::string label = PrettyLydie(tag);
      for (const Dest& d : g_dests)
        if (d.label == label) {
          label += " (" + tag + ")";  // p. ej. las dos "Atelier 1"
          break;
        }
      g_dests.push_back({id, label, Widen(tag)});
    }
  }
  // Sin mapa: "(no map)" en el nombre, calculado al arrancar (un mod que trae
  // el mapa lo quita). En Sophie la lista ya lo trae escrito; se recalcula igual.
  // El loader de Sophie no aplica [Maps] de los mod.ini.
  const std::vector<bool> missing =
      mapfiles::Missing(g_tags, g_tagCount, g_api->gameDir, g_ini, g_game != Game::kSophie, g_api->Log);
  static const std::string kNoMap = " (no map)";
  for (Dest& d : g_dests) {
    if (d.label.size() > kNoMap.size() && d.label.compare(d.label.size() - kNoMap.size(), kNoMap.size(), kNoMap) == 0)
      d.label.resize(d.label.size() - kNoMap.size());
    d.noMap = !missing.empty() && d.id < static_cast<int>(missing.size()) && missing[d.id];
    if (d.noMap) d.label += kNoMap;
  }
  // "Tipo - Nombre" -> tipo aparte; se ordena por tipo (estable: dentro de cada
  // tipo, el orden del juego).
  static const char* const kOrder[] = {"Field", "Area", "Dungeon", "Town", "Inside", "Cave",
                                       "DLC",   "Event", "Battle", "Test", "Unused"};
  auto rank = [](const std::string& c) {
    for (size_t i = 0; i < std::size(kOrder); ++i)
      if (c == kOrder[i]) return static_cast<int>(i);
    return static_cast<int>(std::size(kOrder));
  };
  for (Dest& d : g_dests) {
    const size_t sep = d.label.find(" - ");
    if (sep == std::string::npos) {
      d.cat = "Other";
    } else {
      d.cat = d.label.substr(0, sep);
      d.label = d.label.substr(sep + 3);
    }
  }
  std::stable_sort(g_dests.begin(), g_dests.end(),
                   [&](const Dest& a, const Dest& b) { return rank(a.cat) < rank(b.cat); });
  for (int i = 0; i < static_cast<int>(g_dests.size()); ++i) {
    if (g_cats.empty() || g_cats.back().name != g_dests[i].cat)
      g_cats.push_back({g_dests[i].cat, Widen(g_dests[i].cat), i, i});
    g_cats.back().hi = i;
  }
  // Sin mapa: el nombre en rojo si el loader sabe pintarlo (v8); uno más viejo
  // enseñaría la marca.
  const bool red = BarrelHasWarningValues(g_api);
  for (Dest& d : g_dests) d.shown = (d.noMap && red ? BARREL_NOTE_WARNING : "") + d.label;
  for (const Dest& d : g_dests) {
    g_labels.push_back(d.shown.c_str());
    g_values.push_back(d.value.c_str());
  }
  for (const Category& c : g_cats) {
    g_catLabels.push_back(c.name.c_str());
    g_catValues.push_back(c.value.c_str());
  }
  LOG("MapSelector: %zu destinos en %zu tipos", g_dests.size(), g_cats.size());
}

// ---------------------------------------------------------------------------
// Viaje
// ---------------------------------------------------------------------------

std::atomic<bool> g_enabled{false};
std::atomic<int> g_destIdx{0};
std::atomic<int> g_catIdx{0};
std::atomic<int> g_pendingId{-1};          // id de mapa pedido, -1 = nada
std::atomic<ULONGLONG> g_pendingAt{0};     // se renueva mientras el menú está abierto fuera del campo
constexpr ULONGLONG kPendingTimeoutMs = 4000;  // si no llegas al campo en este rato, se descarta

void* Manager() {
  if (g_mgrGlobal) return *g_mgrGlobal;
  if (g_getMgr) return g_getMgr();
  return nullptr;
}

// Punto de llegada normal del mapa: la misma tabla que usa el viaje rápido.
bool ArrivalPoint(int id, float out[3]) {
  uint8_t* table = g_tableGlobal ? *g_tableGlobal : nullptr;
  if (!table) return false;
  uint8_t* begin = *reinterpret_cast<uint8_t**>(table + g_tableVecOff);
  uint8_t* end = *reinterpret_cast<uint8_t**>(table + g_tableVecOff + 8);
  if (!begin || end <= begin) return false;
  const size_t count = static_cast<size_t>(end - begin) / g_entrySize;
  if (id < 0 || static_cast<size_t>(id) >= count) return false;
  std::memcpy(out, begin + static_cast<size_t>(id) * g_entrySize + 0x2C, 12);
  return !(out[0] == 0.0f && out[1] == 0.0f && out[2] == 0.0f);
}

// Último viaje, para el registro de crashes (más abajo).
std::atomic<ULONGLONG> g_travelAt{0};
std::atomic<int> g_travelId{-1};
std::atomic<bool> g_crashLogged{false};
constexpr ULONGLONG kCrashWatchMs = 30000;

const char* TagOf(int id) { return id >= 0 && id < g_tagCount && g_tags[id] ? g_tags[id] + 9 : "?"; }

// Hilo del juego, dentro de FMStateNormal::Update.
void TryTravel() {
  const int id = g_pendingId.load(std::memory_order_acquire);
  if (id < 0) return;
  // Con el menú de mods abierto el campo sigue corriendo: se viaja al momento,
  // sin tener que cerrarlo.
  if (GetTickCount64() - g_pendingAt.load() > kPendingTimeoutMs) {
    g_pendingId.store(-1);
    LOG("MapSelector: se descartó el viaje a %s (no estabas caminando en el campo)", TagOf(id));
    return;
  }
  g_pendingId.store(-1);
  if (!g_enabled.load()) return;

  auto* mgr = static_cast<uint8_t*>(Manager());
  if (!mgr) {
    LOG("MapSelector: sin manager de estados del campo; no se viaja");
    return;
  }
  // El propio update del campo revisa estos dos bytes antes de hacer nada: si
  // ya hay un cambio de estado en curso, no se encima otro.
  if (mgr[0x31] || mgr[0x32]) {
    LOG("MapSelector: el campo está ocupado (cambio de estado en curso); intenta otra vez");
    return;
  }
  float pos[3] = {0, 0, 0};
  if (!ArrivalPoint(id, pos)) {
    // Mapas sin usar: no hay punto de llegada. Se intenta igual en (0,0,0);
    // puede que no haya suelo o que el juego truene al cargarlo.
    pos[0] = pos[1] = pos[2] = 0.0f;
    LOG("MapSelector: %s no tiene punto de llegada en la tabla del juego; se intenta en (0,0,0), puede tronar",
        TagOf(id));
  }
  ChangeInfoSophie full{};
  ChangeInfo& info = full.base;
  info.map = id;
  info.x = pos[0];
  info.y = pos[1];
  info.z = pos[2];
  LOG("MapSelector: viajando a %s (id %d) en (%.2f, %.2f, %.2f)", TagOf(id), id, pos[0], pos[1], pos[2]);
  g_travelAt.store(GetTickCount64());
  g_travelId.store(id);
  g_crashLogged.store(false);
  if (g_requestSophie) {
    // Mismos argumentos que una puerta, pero sin gimmick, evento ni tiempo.
    const int32_t from = g_currentMap();
    g_requestSophie(mgr, -1, &from, &full, -1, 0, 1, 0, 0);
    return;
  }
  // Mismos argumentos que el viaje rápido de Firis y la función equivalente de Lydie.
  g_request(mgr, &info, 1, 0, 1, 0, 0);
}

// ---------------------------------------------------------------------------
// Registro de crashes después de un viaje
// ---------------------------------------------------------------------------
// Algunos mapas (escenarios de batalla, sin usar...) truenan al cargarse. Para
// saber dónde y poder arreglarlo, durante kCrashWatchMs después de cada viaje
// un manejador de excepciones (VEH) escribe en el log la excepción y la pila.
// Solo mira, no la maneja: el juego truena igual que siempre.

void Where(uint64_t addr, char* out, size_t n) {
  HMODULE mod = nullptr;
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         reinterpret_cast<LPCWSTR>(addr), &mod) && mod) {
    char path[MAX_PATH]{};
    GetModuleFileNameA(mod, path, MAX_PATH);
    const char* name = std::strrchr(path, '\\');
    name = name ? name + 1 : path;
    if (mod == GetModuleHandleW(nullptr)) name = "exe";
    std::snprintf(out, n, "%s+0x%llX", name, static_cast<unsigned long long>(addr - reinterpret_cast<uint64_t>(mod)));
  } else {
    std::snprintf(out, n, "0x%llX", static_cast<unsigned long long>(addr));
  }
}

// Cuando el hilo de carga no puede leer un recurso, el juego copia su nombre a
// un buffer, llama DebugBreak() y luego sigue por un camino de respaldo (crea
// el recurso a partir de un stream vacío). Sin depurador, el DebugBreak truena
// el juego antes de llegar al respaldo. Aquí, solo para esa llamada, se brinca
// el int3 (como si hubiera un depurador que sigue) y se apunta el nombre.
constexpr char kResFail[] =
    "4C 8D 43 78 BA 80 00 00 00 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 48 8D 4C 24 30";
uintptr_t g_resFailRet = 0;        // dirección después de call [DebugBreak]
const char* g_resFailName = nullptr;
std::atomic<int> g_resFailCount{0};

void FindResFail() {
  if (uint8_t* m = aob::FindUnique(kResFail)) {
    g_resFailName = reinterpret_cast<const char*>(aob::Rel32(m + 12));
    g_resFailRet = reinterpret_cast<uintptr_t>(m + 27);
    LOG("MapSelector: aviso de recurso faltante en exe+0x%llX; se brinca y se usa el respaldo del juego",
        Rva(m + 21));
  } else {
    LOG("MapSelector: no encontré el aviso de recurso faltante; esos mapas pueden tronar");
  }
}

bool SkipResFailBreak(EXCEPTION_POINTERS* ep) {
  if (!g_resFailRet || ep->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT) return false;
  CONTEXT* c = ep->ContextRecord;
  if (*reinterpret_cast<const uintptr_t*>(c->Rsp) != g_resFailRet) return false;
  auto* ip = reinterpret_cast<const uint8_t*>(c->Rip);
  if (*ip == 0xCC) ++ip;  // DebugBreak = int3; ret
  if (*ip != 0xC3) return false;
  c->Rip = reinterpret_cast<DWORD64>(ip);
  if (g_resFailCount.fetch_add(1) < 30)
    LOG("MapSelector: el juego no pudo cargar \"%.128s\"; se sigue con su respaldo (recurso vacío)", g_resFailName);
  return true;
}

LONG CALLBACK CrashWatch(EXCEPTION_POINTERS* ep) {
  if (SkipResFailBreak(ep)) return EXCEPTION_CONTINUE_EXECUTION;
  const DWORD code = ep->ExceptionRecord->ExceptionCode;
  const bool fatal = code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_BREAKPOINT ||
                     code == EXCEPTION_ILLEGAL_INSTRUCTION || code == EXCEPTION_STACK_OVERFLOW ||
                     code == 0xC0000409 /* STATUS_STACK_BUFFER_OVERRUN */;
  if (!fatal || g_travelId.load() < 0 || GetTickCount64() - g_travelAt.load() > kCrashWatchMs) {
    return EXCEPTION_CONTINUE_SEARCH;
  }
  if (g_crashLogged.exchange(true)) return EXCEPTION_CONTINUE_SEARCH;
  const CONTEXT* c = ep->ContextRecord;
  char at[96];
  Where(c->Rip, at, sizeof at);
  const auto* ex = ep->ExceptionRecord;
  LOG("MapSelector: excepción (posible crash) %.1f s después de viajar a %s (id %d): código 0x%08lX en %s", 
      (GetTickCount64() - g_travelAt.load()) / 1000.0, TagOf(g_travelId.load()), g_travelId.load(), code, at);
  if (code == EXCEPTION_ACCESS_VIOLATION && ex->NumberParameters >= 2)
    LOG("MapSelector:   %s en 0x%llX", ex->ExceptionInformation[0] == 0 ? "lectura" : "escritura",
        static_cast<unsigned long long>(ex->ExceptionInformation[1]));
  LOG("MapSelector:   rax=%llX rbx=%llX rcx=%llX rdx=%llX rsi=%llX rdi=%llX r8=%llX r9=%llX",
      c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi, c->R8, c->R9);
  // Pila: desenrollado con el .pdata del exe (sin símbolos).
  CONTEXT ctx = *c;
  std::string stack;
  for (int i = 0; i < 24 && ctx.Rip; ++i) {
    char w[96];
    Where(ctx.Rip, w, sizeof w);
    if (!stack.empty()) stack += " < ";
    stack += w;
    DWORD64 imageBase = 0;
    PRUNTIME_FUNCTION fn = RtlLookupFunctionEntry(ctx.Rip, &imageBase, nullptr);
    if (!fn) {  // función hoja: la dirección de regreso está en [rsp]
      ctx.Rip = *reinterpret_cast<DWORD64*>(ctx.Rsp);
      ctx.Rsp += 8;
      continue;
    }
    void* handlerData = nullptr;
    DWORD64 establisher = 0;
    RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, ctx.Rip, fn, &ctx, &handlerData, &establisher, nullptr);
  }
  LOG("MapSelector:   pila: %s", stack.c_str());
  return EXCEPTION_CONTINUE_SEARCH;
}

// FMStateNormal: vtable[3] = update(dt) (dt en xmm1, devuelve bool en al); en
// Sophie es vtable[1].
// Se cambia el puntero en la vtable, como KeyMap: si los dos están, se encadenan.
int NormalUpdateSlot() { return g_game == Game::kSophie ? 1 : 3; }
// Al principio de ese update en Sophie: `cmp byte [rsi+0x32],0; jne; cmp byte [rsi+0x31],0`.
constexpr char kSophieUpdateHead[] = "80 7E 32 00 0F 85 ?? ?? ?? ?? 80 7E 31 00";
using StateUpdate_t = uintptr_t(__fastcall*)(void*, float);
StateUpdate_t g_origNormalUpdate = nullptr;

// Una vez: qué mapas no tienen punto de llegada (para saber cuáles son puro
// hueco sin tener que probarlos uno por uno).
void LogMissingArrivals() {
  std::string list;
  int n = 0;
  for (const Dest& d : g_dests) {
    float p[3];
    if (ArrivalPoint(d.id, p)) continue;
    if (!list.empty()) list += ", ";
    list += TagOf(d.id);
    ++n;
  }
  LOG("MapSelector: %d de %zu mapas sin punto de llegada: %s", n, g_dests.size(), n ? list.c_str() : "-");
}

void LogRiverDrops();

uintptr_t __fastcall HookNormalUpdate(void* self, float dt) {
  // En Sophie el update borra al salir el byte +0x31, así que se lee antes: en
  // esos cuadros no se hace nada y el viaje pedido espera al siguiente.
  bool busy = false;
  if (g_game == Game::kSophie)
    if (auto* mgr = static_cast<uint8_t*>(Manager())) busy = mgr[0x31] || mgr[0x32];
  const uintptr_t r = g_origNormalUpdate(self, dt);
  static bool logged = false;
  if (!logged) {
    logged = true;
    LogMissingArrivals();
  }
  LogRiverDrops();
  if (!busy) TryTravel();
  return r;
}

// vtable de una clase por su RTTI (TypeDescriptor ".?AV<clase>@@" ->
// CompleteObjectLocator -> vtable). Misma búsqueda que KeyMap.
void** FindVtable(const char* mangled) {
  uint8_t* base = ExeBase();
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  IMAGE_SECTION_HEADER* secs = IMAGE_FIRST_SECTION(nt);
  const WORD nsec = nt->FileHeader.NumberOfSections;
  auto section = [&](const char* name, uint8_t** start, size_t* size) {
    for (WORD i = 0; i < nsec; ++i) {
      if (std::strncmp(reinterpret_cast<const char*>(secs[i].Name), name, 8) == 0) {
        *start = base + secs[i].VirtualAddress;
        *size = secs[i].Misc.VirtualSize;
        return true;
      }
    }
    return false;
  };
  uint8_t *data, *rdata;
  size_t dataSize, rdataSize;
  if (!section(".data", &data, &dataSize) || !section(".rdata", &rdata, &rdataSize)) return nullptr;

  const size_t len = std::strlen(mangled) + 1;
  uint8_t* td = nullptr;
  for (size_t i = 0; i + len <= dataSize; ++i) {
    if (std::memcmp(data + i, mangled, len) == 0) {
      td = data + i - 0x10;
      break;
    }
  }
  if (!td) return nullptr;
  const auto tdRva = static_cast<uint32_t>(td - base);
  for (size_t i = 0; i + 24 <= rdataSize; i += 4) {
    uint32_t col[6];
    std::memcpy(col, rdata + i, sizeof col);
    const auto colRva = static_cast<uint32_t>(rdata + i - base);
    if (col[0] != 1 || col[1] != 0 || col[3] != tdRva || col[5] != colRva) continue;
    const uint64_t colVa = reinterpret_cast<uint64_t>(base) + colRva;
    for (size_t j = 0; j + 8 <= rdataSize; j += 8) {
      uint64_t q;
      std::memcpy(&q, rdata + j, 8);
      if (q == colVa) return reinterpret_cast<void**>(rdata + j + 8);
    }
  }
  return nullptr;
}

// ---------------------------------------------------------------------------
// Ríos con datos inválidos (Meteor Rise y otros escenarios de batalla)
// ---------------------------------------------------------------------------
// El lector de elixir::EXResourceRiver arma cada río en un buffer de pila de
// 0x8C8 bytes: ~50 valores fijos, un conteo en [rbp-0xC] y luego conteo
// entradas de 16 bytes en [rbp-8+i*16], sin tope (caben 128). Con los datos de
// algunos escenarios de batalla el conteo sale basura y escribe fuera de la pila
// (crash en el memcpy de exe+0x71511D en Firis). Aquí se revisa el conteo
// antes del ciclo: si es mayor que 128 (o negativo) se deja de leer ríos de
// ese recurso y se queda con los que ya estaban bien; el mapa carga sin el
// resto. Mismo código en Firis y Lydie.
constexpr char kRiverCount[] =
    "48 8B 07 48 8D 55 F4 41 B9 04 00 00 00 45 33 C0 48 8B CF FF 50 20 "
    "41 8B F5 44 39 6D F4 7E ?? 0F 1F 80 00 00 00 00 48 8B 07 48 8D 55 F8 48 63 DE";
constexpr char kRiverLoopEnd[] = "41 FF C4 44 3B A5 48 08 00 00 0F 8C ?? ?? ?? ??";
volatile LONG* g_riverDropped = nullptr;
LONG g_riverLogged = 0;

// Memoria ejecutable a menos de 2 GB del exe, para llegar con un jmp rel32.
uint8_t* AllocNear(uint8_t* target, size_t size) {
  SYSTEM_INFO si;
  GetSystemInfo(&si);
  const uintptr_t gran = si.dwAllocationGranularity;
  uintptr_t addr = (reinterpret_cast<uintptr_t>(target) & ~(gran - 1)) - gran;
  const uintptr_t lowest = reinterpret_cast<uintptr_t>(target) - 0x7FF00000ull;
  for (; addr > lowest && addr > gran; addr -= gran) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof mbi)) break;
    if (mbi.State != MEM_FREE) continue;
    if (void* p = VirtualAlloc(reinterpret_cast<void*>(addr), size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))
      return static_cast<uint8_t*>(p);
  }
  return nullptr;
}

void InstallRiverGuard() {
  static bool done = false;
  if (done) return;
  done = true;
  uint8_t* m = aob::FindUnique(kRiverCount);
  if (!m) {
    LOG("MapSelector: no encontré el lector de ríos (EXResourceRiver); sin protección");
    return;
  }
  uint8_t* site = m + 0x16;                    // mov esi,r13d; cmp [rbp-0xC],r13d; jle after
  uint8_t* loop = site + 0x10;                 // inicio del ciclo de entradas
  uint8_t* after = site + 9 + static_cast<int8_t>(site[8]);
  uint8_t* le = aob::FindIn(site, 0x400, kRiverLoopEnd);
  if (!le) {
    LOG("MapSelector: lector de ríos sin salida reconocible; sin protección");
    return;
  }
  uint8_t* exitp = le + 16;                    // después del ciclo de ríos: regresa el recurso
  uint8_t* cave = AllocNear(site, 0x1000);
  if (!cave) {
    LOG("MapSelector: sin memoria cerca del exe para el parche de ríos");
    return;
  }
  const uint8_t code[] = {
      0x41, 0x8B, 0xF5,                          // 0:  mov esi, r13d
      0x8B, 0x45, 0xF4,                          // 3:  mov eax, [rbp-0xC]
      0x3D, 0x80, 0x00, 0x00, 0x00,              // 6:  cmp eax, 128
      0x76, 0x15,                                // 11: jbe ok (34)
      0xF0, 0xFF, 0x05, 0x6C, 0x00, 0x00, 0x00,  // 13: lock inc dword [cave+0x80]
      0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,        // 20: jmp [exit]
      0, 0, 0, 0, 0, 0, 0, 0,                    // 26: exit
      0x85, 0xC0,                                // 34: ok: test eax, eax
      0x7E, 0x0E,                                // 36: jle 52
      0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,        // 38: jmp [loop]
      0, 0, 0, 0, 0, 0, 0, 0,                    // 44: loop
      0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,        // 52: jmp [after]
      0, 0, 0, 0, 0, 0, 0, 0,                    // 58: after
  };
  std::memcpy(cave, code, sizeof code);
  std::memcpy(cave + 26, &exitp, 8);
  std::memcpy(cave + 44, &loop, 8);
  std::memcpy(cave + 58, &after, 8);
  g_riverDropped = reinterpret_cast<volatile LONG*>(cave + 0x80);

  uint8_t patch[9] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90};
  const int32_t rel = static_cast<int32_t>(cave - (site + 5));
  std::memcpy(patch + 1, &rel, 4);
  DWORD old;
  if (!VirtualProtect(site, sizeof patch, PAGE_EXECUTE_READWRITE, &old)) {
    LOG("MapSelector: no se pudo parchar el lector de ríos (error %lu)", GetLastError());
    return;
  }
  std::memcpy(site, patch, sizeof patch);
  VirtualProtect(site, sizeof patch, old, &old);
  FlushInstructionCache(GetCurrentProcess(), site, sizeof patch);
  LOG("MapSelector: protección de ríos puesta en exe+0x%llX (ríos con más de 128 puntos se descartan)", Rva(site));
}

void LogRiverDrops() {
  if (!g_riverDropped) return;
  const LONG n = *g_riverDropped;
  if (n == g_riverLogged) return;
  LOG("MapSelector: %ld río(s) con datos inválidos descartados al cargar %s (sin esto el juego truena)",
      n - g_riverLogged, TagOf(g_travelId.load()));
  g_riverLogged = n;
}

void** g_normalVt = nullptr;

bool InExe(const uint8_t* p) {
  uint8_t* base = ExeBase();
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  return p >= base && p < base + nt->OptionalHeader.SizeOfImage;
}

bool InstallHook() {
  if (g_origNormalUpdate) return true;
  if (!g_normalVt) g_normalVt = FindVtable(".?AVFMStateNormal@@");
  if (!g_normalVt) {
    LOG("MapSelector: no encontré FMStateNormal (RTTI); no se puede viajar");
    return false;
  }
  void** slot = g_normalVt + NormalUpdateSlot();
  // Si otro plugin ya cambió el slot, apunta fuera del exe y no hay qué revisar.
  auto* update = static_cast<uint8_t*>(*slot);
  if (g_game == Game::kSophie && InExe(update) && !aob::FindIn(update, 0x80, kSophieUpdateHead)) {
    LOG("MapSelector: el update de FMStateNormal no es el esperado; no se puede viajar");
    return false;
  }
  DWORD old;
  if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) {
    LOG("MapSelector: no se pudo escribir la vtable de FMStateNormal (error %lu)", GetLastError());
    return false;
  }
  g_origNormalUpdate = reinterpret_cast<StateUpdate_t>(*slot);
  *slot = reinterpret_cast<void*>(&HookNormalUpdate);
  VirtualProtect(slot, sizeof(void*), old, &old);
  LOG("MapSelector: FMStateNormal::Update enganchado (vtable exe+0x%llX)", Rva(g_normalVt));
  FindResFail();
  AddVectoredExceptionHandler(1, &CrashWatch);
  if (g_game != Game::kSophie) InstallRiverGuard();  // Sophie no tiene EXResourceRiver
  return true;
}

// ---------------------------------------------------------------------------
// Menú y tecla
// ---------------------------------------------------------------------------

int g_travelNowId = -1;
int g_travelKey = VK_F8;

void Queue(const char* why) {
  if (!g_enabled.load()) {
    LOG("MapSelector: apagado (Enabled=0); no se viaja");
    return;
  }
  const int idx = g_destIdx.load();
  if (idx < 0 || idx >= static_cast<int>(g_dests.size())) return;
  g_pendingAt.store(GetTickCount64());
  g_pendingId.store(g_dests[idx].id, std::memory_order_release);
  LOG("MapSelector: viaje pedido (%s) a \"%s - %s\"", why, g_dests[idx].cat.c_str(), g_dests[idx].label.c_str());
}

void OnEnabled(int32_t v, void*) {
  g_enabled.store(v != 0);
  if (v) InstallHook();
  LOG("MapSelector: %s", v ? "encendido" : "apagado");
}
int g_destOptId = -1, g_catOptId = -1;

// Aviso debajo de "Destination" si el elegido no tiene mapa (API v4).
void ShowNoMapNote(int destIdx) {
  if (g_destOptId < 0 || !BarrelHasOptionNotes(g_api) || destIdx < 0 || destIdx >= static_cast<int>(g_dests.size()))
    return;
  // En rojo si el loader lo sabe pintar (v7); uno más viejo enseñaría la marca.
  static const char* const kNote = "It never finishes loading, or the game crashes.";
  static const std::string kRed = std::string(BARREL_NOTE_WARNING) + kNote;
  g_api->SetOptionNote(g_destOptId,
                       g_dests[destIdx].noMap ? (BarrelHasWarningNotes(g_api) ? kRed.c_str() : kNote) : nullptr);
}

int CatOf(int destIdx) {
  for (int i = 0; i < static_cast<int>(g_cats.size()); ++i)
    if (destIdx >= g_cats[i].lo && destIdx <= g_cats[i].hi) return i;
  return 0;
}

// Las flechas recorren solo el tipo elegido y dan la vuelta (el menú daría un
// paso de 1 hacia el tipo vecino). Lo que llega de la lista completa (Enter)
// puede ser de cualquier tipo: entonces "Category" se cambia sola.
// El loader no dice de dónde vino el cambio: un paso de 1 (o la vuelta de toda
// la lista) se toma como flecha.
void OnDest(int32_t v, void*) {
  if (v < 0 || v >= static_cast<int>(g_dests.size())) return;
  const int prev = g_destIdx.load();
  const Category& c = g_cats[g_catIdx.load()];
  if (v < c.lo || v > c.hi) {
    const int n = static_cast<int>(g_dests.size());
    const bool forward = v == prev + 1 || (prev == n - 1 && v == 0);
    const bool back = v == prev - 1 || (prev == 0 && v == n - 1);
    if (forward || back) {
      v = forward ? c.lo : c.hi;
      if (g_destOptId >= 0) g_api->SetOptionValue(g_destOptId, v);
    } else {
      const int cat = CatOf(v);
      g_catIdx.store(cat);
      if (g_catOptId >= 0) g_api->SetOptionValue(g_catOptId, cat);
    }
  }
  g_destIdx.store(v);
  ShowNoMapNote(v);
}

// Al cambiar de tipo, el destino salta al primero de ese tipo.
void OnCat(int32_t v, void*) {
  if (v < 0 || v >= static_cast<int>(g_cats.size())) return;
  g_catIdx.store(v);
  g_destIdx.store(g_cats[v].lo);
  if (g_destOptId >= 0) g_api->SetOptionValue(g_destOptId, g_cats[v].lo);
  ShowNoMapNote(g_cats[v].lo);
}
// "Travel now" se queda en ON mientras el viaje está pendiente, para que se vea
// que sí hizo algo; KeyThread lo regresa a OFF cuando arranca o se descarta.
std::atomic<bool> g_travelNowShown{false};
void OnTravelNow(int32_t v, void*) {
  if (!v) return;
  Queue("menu");
  g_travelNowShown.store(true);
}
void OnKey(int32_t v, void*) { g_travelKey = v; }

bool GameHasFocus() {
  DWORD pid = 0;
  GetWindowThreadProcessId(GetForegroundWindow(), &pid);
  return pid == GetCurrentProcessId();
}

DWORD WINAPI KeyThread(void*) {
  bool wasDown = false;
  for (;;) {
    Sleep(30);
    const bool menu = BarrelHasOptions(g_api) && g_api->IsMenuOpen();
    // El tiempo con el menú abierto no cuenta para el límite del viaje pedido.
    if (menu && g_pendingId.load() >= 0) g_pendingAt.store(GetTickCount64());
    if (g_pendingId.load() < 0 && g_travelNowShown.exchange(false) && g_travelNowId >= 0)
      g_api->SetOptionValue(g_travelNowId, 0);  // es un botón, no un ajuste
    const bool down = g_travelKey && (GetAsyncKeyState(g_travelKey) & 0x8000) != 0;
    if (down && !wasDown && !menu && GameHasFocus()) Queue("tecla");
    wasDown = down;
  }
}

int KeyFromIni() {
  wchar_t buf[16]{};
  GetPrivateProfileStringW(L"MapSelector", L"TravelKey", L"F8", buf, 16, g_ini.c_str());
  if ((buf[0] == L'F' || buf[0] == L'f') && buf[1] >= L'1' && buf[1] <= L'9') {
    const int n = _wtoi(buf + 1);
    if (n >= 1 && n <= 24) return VK_F1 + n - 1;
  }
  if (buf[0] && !buf[1]) {
    const wchar_t c = static_cast<wchar_t>(towupper(buf[0]));
    if ((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9')) return c;
  }
  return VK_F8;
}

int DestFromIni() {
  wchar_t buf[64]{};
  GetPrivateProfileStringW(L"MapSelector", L"Destination", L"", buf, 64, g_ini.c_str());
  for (size_t i = 0; i < g_dests.size(); ++i)
    if (g_dests[i].value == buf) return static_cast<int>(i);
  return 0;
}

// El loader de Lydie (otra rama) tiene otra cosa en el lugar de
// SetPluginDescription: solo se llama si el puntero vive en el loader.
bool InLoader(const BarrelAPI* api, const void* fn) {
  HMODULE fnMod = nullptr, logMod = nullptr;
  constexpr DWORD kFlags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
  if (!fn || !GetModuleHandleExW(kFlags, static_cast<LPCWSTR>(fn), &fnMod)) return false;
  if (!GetModuleHandleExW(kFlags, reinterpret_cast<LPCWSTR>(api->Log), &logMod)) return false;
  return fnMod == logMod;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  g_ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  if (BarrelHasPluginDescription(api) && InLoader(api, reinterpret_cast<const void*>(api->SetPluginDescription)))
    api->SetPluginDescription("MapSelector",
                              "Pick any map or area and travel there. Off by default: back up SAVEDATA first, "
                              "jumping ahead of the story can break your progress.");

  if (!FindTagTable() || !FindGameFunctions()) return;
  BuildDestinations();
  if (g_dests.empty()) return;

  g_enabled.store(GetPrivateProfileIntW(L"MapSelector", L"Enabled", 1, g_ini.c_str()) != 0);
  g_destIdx.store(DestFromIni());
  g_catIdx.store(CatOf(g_destIdx.load()));
  {
    // Si "Category" se guardó y el destino guardado es de otro tipo, manda el tipo.
    wchar_t buf[32]{};
    GetPrivateProfileStringW(L"MapSelector", L"Category", L"", buf, 32, g_ini.c_str());
    for (int i = 0; i < static_cast<int>(g_cats.size()); ++i)
      if (g_cats[i].value == buf && i != g_catIdx.load()) {
        g_catIdx.store(i);
        g_destIdx.store(g_cats[i].lo);
      }
  }
  g_travelKey = KeyFromIni();
  if (g_enabled.load()) InstallHook();
  LOG("MapSelector: %s, destino \"%s - %s\"", g_enabled.load() ? "encendido" : "apagado (Enabled=0)",
      g_dests[g_destIdx.load()].cat.c_str(), g_dests[g_destIdx.load()].label.c_str());

  if (BarrelHasOptions(api)) {
    BarrelOption e{};
    e.size = sizeof e;
    e.type = BARREL_OPTION_BOOL;
    e.plugin = "MapSelector";
    e.section = L"MapSelector";
    e.key = L"Enabled";
    e.label = "Enabled";
    e.help = "Back up SAVEDATA first! Jumping ahead of the story can break progress.";
    e.value = g_enabled.load() ? 1 : 0;
    e.onChange = &OnEnabled;
    api->AddOption(&e);

    BarrelOption c{};
    c.size = sizeof c;
    c.type = BARREL_OPTION_CHOICE;
    c.plugin = "MapSelector";
    c.section = L"MapSelector";
    c.key = L"Category";
    c.label = "Category";
    c.help = "Kind of place. Destination below only lists this kind.";
    c.value = g_catIdx.load();
    c.choiceLabels = g_catLabels.data();
    c.choiceValues = g_catValues.data();
    c.choiceCount = static_cast<uint32_t>(g_catLabels.size());
    c.onChange = &OnCat;
    g_catOptId = api->AddOption(&c);

    BarrelOption d{};
    d.size = sizeof d;
    d.type = BARREL_OPTION_CHOICE;
    d.plugin = "MapSelector";
    d.section = L"MapSelector";
    d.key = L"Destination";
    d.label = "Destination";
    d.help = "Map or area to travel to. You arrive at its normal entrance.";
    d.value = g_destIdx.load();
    d.choiceLabels = g_labels.data();
    d.choiceValues = g_values.data();
    d.choiceCount = static_cast<uint32_t>(g_labels.size());
    d.onChange = &OnDest;
    g_destOptId = api->AddOption(&d);
    ShowNoMapNote(g_destIdx.load());

    BarrelOption t{};
    t.size = sizeof t;
    t.type = BARREL_OPTION_BOOL;
    t.plugin = "MapSelector";
    t.section = L"MapSelector";
    t.key = L"TravelNow";
    t.label = "Travel now";
    t.help = "Travels right away (only while walking in the field). Goes back to OFF when the trip starts.";
    t.value = 0;
    t.onChange = &OnTravelNow;
    g_travelNowId = api->AddOption(&t);

    BarrelOption k{};
    k.size = sizeof k;
    k.type = BARREL_OPTION_KEY;
    k.plugin = "MapSelector";
    k.section = L"MapSelector";
    k.key = L"TravelKey";
    k.label = "Travel key";
    k.help = "Travel to the chosen destination (only while walking in the field).";
    k.value = g_travelKey;
    k.onChange = &OnKey;
    api->AddOption(&k);
  }
  CreateThread(nullptr, 0, &KeyThread, nullptr, 0, nullptr);
}
