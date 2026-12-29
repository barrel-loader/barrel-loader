// EventSelector — elegir cualquier evento de una lista para marcarlo como
// visto / no visto o reproducirlo. Para Atelier Lydie & Suelle DX, Atelier
// Firis DX y Atelier Sophie DX.
//
// Cómo lo lleva el juego (ver eventselector-hallazgos.md en las notas):
// - "Eventos vistos" = una tabla de bytes en .data, uno por evento (el enum
//   EVENT_*), que la partida guarda como "execFlag". Los gimmicks del campo
//   (startEvent / endEvent en saves\fieldmap\gimmick\*.xml) se ven si el de
//   inicio está visto y el de fin no. El juego marca el evento como visto
//   cuando EMPIEZA a reproducirlo.
// - Marcar aquí solo escribe ese byte (como el menú de depuración que dejaron
//   los devs, pero sin el contador ni la fecha de "visto por última vez").
//   Los gimmicks se acomodan al volver a cargar el mapa.
// - Reproducir: el mismo pedido que usan los comandos de evento
//   ({id, 0, 1} -> LoadEvent del manager), desde FMStateNormal::Update (el
//   estado "caminando libre" del campo), así que nunca se pide en un evento,
//   un menú del juego o una batalla. En Sophie ese update es otro slot de la
//   vtable y además se salta los cuadros en que el campo está ocupado (dos
//   bytes del manager del campo): esos cuadros tampoco se pide nada.
//
// - Título: en Lydie, el que le pusieron los devs a cada evento
//   (event_titles.h); en Firis, su primera línea de diálogo, o el título de los
//   devs si no tiene (event_titles_firis.h); en Sophie, igual
//   (event_titles_sophie.h, de tools/gen_eventselector_sophie.py), y ZZ01, la
//   versión alpha, lleva "Alpha:". Sale debajo del tag y en la lista desplegable (choiceNotes, API v4); con un
//   loader anterior solo se ve el tag.
//
// - Detalles (solo Firis): lo que dicen los archivos fuente de los eventos que
//   dejaron los devs (event_info_firis.h, de tools/gen_eventselector_firis_info.py):
//   título, lugar, cómo empieza, qué pide, opciones, reparto, música y sus
//   comentarios. Son anteriores al juego final. La lista desplegable también
//   los busca ("ren", "flussheim", "dev note").
//
// - Escena de prueba (solo Firis): los devs dejaron en el exe la pantalla
//   SequenceRealTimeEventTest, que carga la escena "ggu_test", pero nadie la
//   abre. Se abre como el propio juego cambia de pantalla al arrancar: se
//   quita la del título (PopScreen la destruye, con el campo que trae de
//   fondo), se crea la prueba y se pone (PushScreen). El orden importa: las dos
//   usan el mismo administrador de campo. Al salir con R3 se crea otro título.
//   En DX nadie llama al slot de botones de las pantallas (vtable[1]) ni lee
//   sus cambios de pantalla pendientes (+8/+0x10), así que los botones los
//   atiende este plugin. Los archivos de la escena los trae el Barrel Mod
//   "Test Scene ggu_test Firis".
//
// - Música de la alpha (solo Lydie): ZZ01_010 y ZZ01_020 piden la pista 41, que
//   en la lista de Firis es fm_s_forest01 ("Sound of Swaying Leaves") y en la de
//   Lydie quedó como un tema de combate. La canción viene en el paquete de
//   música de Firis (Sound\BGM\pack00), pero ese paquete no tiene números de
//   pista. Aquí la 205, una repetida de ev_serious01_a que ningún evento pide,
//   pasa a ser esa canción; el Barrel Mod "Alpha Monsters Lydie" hace que los
//   dos eventos la pidan. La lista del combate no cambia.
//
// Todo se busca por AOB / RTTI al arrancar: nada de direcciones fijas.
// Viene APAGADO por defecto (Enabled=0): cambiar eventos vistos o ver eventos
// fuera de su momento puede romper la historia. Respalda SAVEDATA antes.
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#include "aob.h"
#include "barrel.h"
#include "event_info_firis.h"
#include "event_titles.h"
#include "event_titles_firis.h"
#include "event_titles_sophie.h"

namespace {

const BarrelAPI* g_api = nullptr;
std::wstring g_ini;
constexpr char kName[] = "EventSelector";
constexpr wchar_t kSection[] = L"EventSelector";

#define LOG(...) g_api->Log(__VA_ARGS__)

uint8_t* ExeBase() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }
unsigned long long Rva(const void* p) {
  return static_cast<unsigned long long>(reinterpret_cast<const uint8_t*>(p) - ExeBase());
}

bool Section(const char* name, uint8_t** start, size_t* size) {
  uint8_t* base = ExeBase();
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  IMAGE_SECTION_HEADER* secs = IMAGE_FIRST_SECTION(nt);
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
    if (std::strncmp(reinterpret_cast<const char*>(secs[i].Name), name, 8) == 0) {
      *start = base + secs[i].VirtualAddress;
      *size = secs[i].Misc.VirtualSize;
      return true;
    }
  }
  return false;
}

// Todas las coincidencias de un patrón en .text.
std::vector<uint8_t*> FindAll(const char* pattern, size_t patLen) {
  std::vector<uint8_t*> out;
  uint8_t* text;
  size_t size;
  if (!Section(".text", &text, &size)) return out;
  uint8_t* from = text;
  while (from + patLen <= text + size) {
    uint8_t* hit = aob::FindIn(from, static_cast<size_t>(text + size - from), pattern);
    if (!hit) break;
    out.push_back(hit);
    from = hit + 1;
  }
  return out;
}

// ¿Aparece `value` (4 bytes) en algún lugar de .text?
bool TextHasDword(uint32_t value) {
  uint8_t* text;
  size_t size;
  if (!Section(".text", &text, &size) || size < 4) return false;
  for (size_t i = 0; i + 4 <= size; ++i)
    if (std::memcmp(text + i, &value, 4) == 0) return true;
  return false;
}

// ---------------------------------------------------------------------------
// Lo que hay que encontrar en el exe
// ---------------------------------------------------------------------------

// IsEventSeen(id): `cmp ecx, N; ja; movsxd rax,ecx; lea rcx,[tabla]; movzx eax,byte [rax+rcx]; ret`.
// Hay dos funciones así (la otra lee otra tabla que no se guarda); la buena es
// la que el setter del juego también escribe, con la dirección de la tabla
// relativa a la base del exe (`mov [reg+reg+tabla], dl`).
constexpr char kIsSeen[] = "81 F9 ?? ?? 00 00 77 0F 48 63 C1 48 8D 0D ?? ?? ?? ?? 0F B6 04 08 C3";
constexpr size_t kIsSeenLen = 23;

// Getters de tablas de punteros por id: `cmp ecx, N; ja; movsxd; lea rcx,[tabla]; mov rax,[rcx+rax*8]; ret`.
// La de nombres es la que tiene N = el de la tabla de vistos y empieza con "EVENT_".
constexpr char kPtrTable[] = "81 F9 ?? ?? 00 00 77 0F 48 63 C1 48 8D 0D ?? ?? ?? ?? 48 8B 04 C1 C3";
constexpr size_t kPtrTableLen = 23;

// LoadEvent(manager, &pedido, modo): igual en los dos juegos (crea el Event de
// 0x160 bytes, carga el .ebd y lo encola; si no hay otro, arranca).
constexpr char kLoadEvent[] =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 41 56 41 57 48 83 EC 40 33 DB C7 44 24 20 31 00 00 00 48 89 "
    "5C 24 28 45 8B F8 4C 8B F2 48 8B E9 E8 ?? ?? ?? ?? 4C 8D 44 24 20 BA 60 01 00 00";
// RequestEvent(&pedido): manager = [algo()+X], modo 1, `jmp LoadEvent`. Es la
// que usan los comandos de evento (36 llamadas en cada juego). Solo cambia
// cómo se codifica X (0xA8 en Lydie, 0x78 en Firis).
struct RequestPattern {
  const char* bytes;
  size_t jmpRel;  // dónde está el destino del jmp
};
constexpr RequestPattern kRequest[] = {
    {"40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 85 C0 74 ?? 48 8B 88 ?? ?? 00 00 41 B8 01 00 00 00 48 8B D3 48 "
     "83 C4 20 5B E9",
     41},
    {"40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 85 C0 74 ?? 48 8B 48 ?? 41 B8 01 00 00 00 48 8B D3 48 83 C4 20 "
     "5B E9",
     38},
};

uint8_t* g_seen = nullptr;  // tabla de vistos
int g_count = 0;            // número de eventos
const char* const* g_names = nullptr;

struct EventRequest {  // lo que arma el juego (ctor: {-1, 1, 1})
  int32_t id;
  int32_t sub;
  int64_t unk;
};
using RequestEvent_t = void(__fastcall*)(EventRequest*);
RequestEvent_t g_request = nullptr;

bool ReadableString(const char* s) {
  __try {
    return s && s[0] != 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

bool FindSeenTable() {
  for (uint8_t* p : FindAll(kIsSeen, kIsSeenLen)) {
    uint32_t n;
    std::memcpy(&n, p + 2, 4);
    uint8_t* table = aob::Rel32(p + 14, 0);
    const uint32_t rva = static_cast<uint32_t>(table - ExeBase());
    if (n < 16 || n > 0x4000 || !TextHasDword(rva)) continue;
    g_seen = table;
    g_count = static_cast<int>(n) + 1;
    LOG("EventSelector: tabla de eventos vistos en exe+0x%llX, %d eventos", Rva(table), g_count);
    return true;
  }
  LOG("EventSelector: no encontré la tabla de eventos vistos; no se hace nada");
  return false;
}

bool FindNameTable() {
  for (uint8_t* p : FindAll(kPtrTable, kPtrTableLen)) {
    uint32_t n;
    std::memcpy(&n, p + 2, 4);
    if (static_cast<int>(n) + 1 != g_count) continue;
    const auto* table = reinterpret_cast<const char* const*>(aob::Rel32(p + 14, 0));
    const char* first = table[0];
    if (!ReadableString(first) || std::strncmp(first, "EVENT_", 6) != 0 || std::strchr(first, '/')) continue;
    g_names = table;
    LOG("EventSelector: nombres de eventos en exe+0x%llX (%s, ...)", Rva(table), first);
    return true;
  }
  LOG("EventSelector: no encontré la tabla de nombres de eventos; no se hace nada");
  return false;
}

void FindRequest() {
  uint8_t* load = aob::FindUnique(kLoadEvent);
  uint8_t* req = nullptr;
  size_t jmpRel = 0;
  for (const RequestPattern& p : kRequest) {
    req = aob::FindUnique(p.bytes);
    jmpRel = p.jmpRel;
    if (req) break;
  }
  if (!load || !req) {
    LOG("EventSelector: no encontré cómo pedir un evento (LoadEvent %s, pedido %s); solo marcar visto/no visto",
        load ? "sí" : "no", req ? "sí" : "no");
    return;
  }
  if (aob::Rel32(req + jmpRel, 0) != load) {
    LOG("EventSelector: el pedido (exe+0x%llX) no salta a LoadEvent (exe+0x%llX); no se reproducen eventos",
        Rva(req), Rva(load));
    return;
  }
  g_request = reinterpret_cast<RequestEvent_t>(req);
  LOG("EventSelector: pedido de evento en exe+0x%llX (LoadEvent exe+0x%llX)", Rva(req), Rva(load));
}

// ---------------------------------------------------------------------------
// Lista: grupo = el tag sin el número final ("MM01", "QC02 FIR", "ZZ01").
// Todos los eventos del exe, también los de prueba y los que el juego no usa.
// ---------------------------------------------------------------------------

struct Entry {
  int id;
  std::string label;  // "ZZ01_120"
  std::wstring value; // igual, para el ini
};
std::vector<Entry> g_entries;  // en el orden del juego (ya viene agrupado)
std::vector<const char*> g_labels;
std::vector<const wchar_t*> g_values;

struct Group {
  std::string name;
  std::wstring value;
  int lo, hi;
};
std::vector<Group> g_groups;
std::vector<const char*> g_groupLabels;
std::vector<const wchar_t*> g_groupValues;

bool g_firis = false;
bool g_lydie = false;
std::vector<const char*> g_titles;  // paralela a g_entries; vacía si la lista no se conoce

std::wstring Widen(const std::string& s) { return std::wstring(s.begin(), s.end()); }

// Solo si la lista del exe es, uno por uno, la del juego (los dos usan los
// mismos tags para otros eventos).
bool UseTitles(const EventTitle* titles, size_t count) {
  if (g_entries.size() != count) return false;
  for (size_t i = 0; i < count; ++i) {
    if (g_entries[i].label != titles[i].tag) {
      LOG("EventSelector: el evento %zu es %s y no %s; sin títulos", i, g_entries[i].label.c_str(), titles[i].tag);
      return false;
    }
  }
  for (size_t i = 0; i < count; ++i) g_titles.push_back(titles[i].title);
  return true;
}

static_assert(std::size(kFirisInfo) == std::size(kFirisTitles));

void BuildTitles() {
  g_firis = UseTitles(kFirisTitles, std::size(kFirisTitles));
  if (g_firis || UseTitles(kSophieTitles, std::size(kSophieTitles))) return;
  g_lydie = UseTitles(kLydieTitles, std::size(kLydieTitles));
  if (!g_lydie) LOG("EventSelector: no hay títulos para esta lista de eventos");
}

void BuildList() {
  for (int id = 0; id < g_count; ++id) {
    const char* full = g_names[id];
    if (!ReadableString(full)) continue;
    std::string tag = std::strncmp(full, "EVENT_", 6) == 0 ? full + 6 : full;
    std::string group = tag;
    const size_t us = tag.rfind('_');
    if (us != std::string::npos && us > 0) group = tag.substr(0, us);
    for (char& c : group)
      if (c == '_') c = ' ';
    const int idx = static_cast<int>(g_entries.size());
    g_entries.push_back({id, tag, Widen(tag)});
    if (g_groups.empty() || g_groups.back().name != group) g_groups.push_back({group, Widen(group), idx, idx});
    g_groups.back().hi = idx;
  }
  for (const Entry& e : g_entries) {
    g_labels.push_back(e.label.c_str());
    g_values.push_back(e.value.c_str());
  }
  for (const Group& g : g_groups) {
    g_groupLabels.push_back(g.name.c_str());
    g_groupValues.push_back(g.value.c_str());
  }
  LOG("EventSelector: %zu eventos en %zu grupos", g_entries.size(), g_groups.size());
  BuildTitles();
}

// ---------------------------------------------------------------------------
// Estado
// ---------------------------------------------------------------------------

std::atomic<bool> g_enabled{false};
std::atomic<int> g_entryIdx{0};
std::atomic<int> g_groupIdx{0};
std::atomic<int> g_pendingId{-1};       // evento pedido, -1 = nada
std::atomic<ULONGLONG> g_pendingAt{0};  // se renueva mientras el menú está abierto
constexpr ULONGLONG kPendingTimeoutMs = 4000;

int g_entryOptId = -1, g_groupOptId = -1, g_seenOptId = -1, g_playNowId = -1;

int SelectedId() {
  const int idx = g_entryIdx.load();
  return (idx >= 0 && idx < static_cast<int>(g_entries.size())) ? g_entries[idx].id : -1;
}

bool IsSeen(int id) { return id >= 0 && id < g_count && g_seen[id] != 0; }

// ---------------------------------------------------------------------------
// Reproducir (hilo del juego, dentro de FMStateNormal::Update)
// ---------------------------------------------------------------------------

// FMStateNormal: vtable[3] = update(dt); en Sophie, vtable[1].
constexpr int kNormalUpdateSlot = 3;
constexpr int kSophieNormalUpdateSlot = 1;
// Inicio del update de Sophie: lee el manager del campo (rsi) y no hace nada
// si sus bytes +0x32 o +0x31 están puestos. Solo existe en Sophie.
constexpr char kSophieUpdateHead[] =
    "48 8B 35 ?? ?? ?? ?? 48 8B 2D ?? ?? ?? ?? 48 8B 1D ?? ?? ?? ?? 80 7E 32 00 0F 85 ?? ?? ?? ?? 80 7E 31 00";
uint8_t* g_sophieUpdate = nullptr;   // ese inicio, si es Sophie
uint8_t** g_sophieField = nullptr;   // el puntero global al manager del campo
using StateUpdate_t = uintptr_t(__fastcall*)(void*, float);
StateUpdate_t g_origNormalUpdate = nullptr;

void FindSophieUpdate() {
  g_sophieUpdate = aob::FindUnique(kSophieUpdateHead);
  if (!g_sophieUpdate) return;
  g_sophieField = reinterpret_cast<uint8_t**>(aob::Rel32(g_sophieUpdate + 3, 0));
  LOG("EventSelector: update de FMStateNormal de Sophie (exe+0x%llX, campo en exe+0x%llX)", Rva(g_sophieUpdate),
      Rva(g_sophieField));
}

bool InExe(const void* p) {
  uint8_t* base = ExeBase();
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  return p >= base && p < base + nt->OptionalHeader.SizeOfImage;
}

void TryPlay() {
  const int id = g_pendingId.load(std::memory_order_acquire);
  if (id < 0) return;
  if (GetTickCount64() - g_pendingAt.load() > kPendingTimeoutMs) {
    g_pendingId.store(-1);
    LOG("EventSelector: evento %s descartado (no llegaste a caminar libre en el campo a tiempo)", g_names[id]);
    return;
  }
  if (BarrelHasOptions(g_api) && g_api->IsMenuOpen()) return;  // que se vea al cerrar el menú
  g_pendingId.store(-1);
  EventRequest req{id, 0, 1};
  LOG("EventSelector: reproduciendo %s (id %d, %s)", g_names[id], id, IsSeen(id) ? "ya visto" : "no visto");
  g_request(&req);
}

uintptr_t __fastcall HookNormalUpdate(void* self, float dt) {
  // En Sophie el update borra al salir el byte +0x31, así que se lee antes.
  bool busy = false;
  if (g_sophieField)
    if (uint8_t* field = *g_sophieField) busy = field[0x31] || field[0x32];
  const uintptr_t r = g_origNormalUpdate(self, dt);
  if (!busy) TryPlay();
  return r;
}

// vtable de una clase por su RTTI (TypeDescriptor ".?AV<clase>@@" ->
// CompleteObjectLocator -> vtable). Misma búsqueda que KeyMap y MapSelector.
void** FindVtable(const char* mangled) {
  uint8_t* base = ExeBase();
  uint8_t *data, *rdata;
  size_t dataSize, rdataSize;
  if (!Section(".data", &data, &dataSize) || !Section(".rdata", &rdata, &rdataSize)) return nullptr;
  const size_t len = std::strlen(mangled) + 1;
  uint8_t* td = nullptr;
  for (size_t i = 0; i + len <= dataSize; ++i) {
    if (std::memcmp(data + i, mangled, len) == 0) {
      td = data + i - 0x10;
      break;
    }
  }
  if (!td) return nullptr;
  const uint32_t tdRva = static_cast<uint32_t>(td - base);
  for (size_t i = 0; i + 24 <= rdataSize; i += 4) {
    uint8_t* col = rdata + i;
    uint32_t sig, off, tdr, self;
    std::memcpy(&sig, col, 4);
    std::memcpy(&off, col + 4, 4);
    std::memcpy(&tdr, col + 12, 4);
    std::memcpy(&self, col + 20, 4);
    if (sig != 1 || off != 0 || tdr != tdRva || self != static_cast<uint32_t>(col - base)) continue;
    const uint64_t colVa = reinterpret_cast<uint64_t>(col);
    for (size_t j = 0; j + 16 <= rdataSize; j += 8) {
      uint64_t v;
      std::memcpy(&v, rdata + j, 8);
      if (v == colVa) return reinterpret_cast<void**>(rdata + j + 8);
    }
  }
  return nullptr;
}

bool InstallHook() {
  if (g_origNormalUpdate) return true;
  if (!g_request) return false;
  void** vt = FindVtable(".?AVFMStateNormal@@");
  if (!vt) {
    LOG("EventSelector: no encontré FMStateNormal (RTTI); no se reproducen eventos");
    return false;
  }
  void** slot = vt + (g_sophieUpdate ? kSophieNormalUpdateSlot : kNormalUpdateSlot);
  // Si otro plugin (MapSelector) ya cambió el slot, apunta fuera del exe.
  if (g_sophieUpdate && InExe(*slot) && !aob::FindIn(static_cast<uint8_t*>(*slot), 0x80, kSophieUpdateHead)) {
    LOG("EventSelector: el update de FMStateNormal no es el esperado; no se reproducen eventos");
    return false;
  }
  DWORD old;
  if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) {
    LOG("EventSelector: no se pudo escribir la vtable de FMStateNormal (error %lu)", GetLastError());
    return false;
  }
  // Si otro plugin (MapSelector, KeyMap) ya cambió el slot, se encadena.
  g_origNormalUpdate = reinterpret_cast<StateUpdate_t>(*slot);
  *slot = reinterpret_cast<void*>(&HookNormalUpdate);
  VirtualProtect(slot, sizeof(void*), old, &old);
  LOG("EventSelector: FMStateNormal::Update enganchado (vtable exe+0x%llX)", Rva(vt));
  return true;
}

// ---------------------------------------------------------------------------
// Escena de prueba "ggu_test" (Firis)
// ---------------------------------------------------------------------------

constexpr wchar_t kSceneFile[] = L"Saves\\KidsEvent\\dbfiles\\Event_ggu_test.kidscutscene";
// Inicio del constructor, justo antes de `lea rax,[vtable]`.
constexpr uint8_t kSceneCtorHead[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89,
                                      0x74, 0x24, 0x18, 0x57, 0x48, 0x81, 0xEC, 0x80, 0x01, 0x00, 0x00};
// Dentro del constructor: opciones {0x31, 0} y `call GetAllocator`.
constexpr uint8_t kAllocCall[] = {0xC7, 0x44, 0x24, 0x20, 0x31, 0x00, 0x00, 0x00,
                                  0x48, 0x89, 0x5C, 0x24, 0x28, 0xE8};
// Al terminar el arranque: crea SequenceTitle (tamaño, constructor) y la pone.
constexpr char kTitleCreateAob[] =
    "BA ?? ?? ?? ?? 48 8B C8 4C 8B 08 41 FF 51 28 48 85 C0 74 ?? 48 8B C8 E8 ?? ?? ?? ?? 48 8B F8 "
    "48 8B 8B 20 03 00 00 48 8B D7 E8";
// Final de los botones de la prueba: PopScreen(app->pantallas).
constexpr char kPopAob[] = "48 8B 0D ?? ?? ?? ?? 48 8B 89 20 03 00 00 48 83 C4 20 5B E9";
constexpr size_t kAppScreens = 0x320;   // app -> administrador de pantallas
constexpr size_t kScreenCount = 0x78;   // administrador -> cuántas hay
constexpr int kSeqInputSlot = 1;        // Sequence: vtable[1] = botones(dt)
constexpr int kSeqUpdateSlot = 2;       // vtable[2] = update(dt)
// Que el botón con el que se cerró el menú no arranque la escena sin mapa.
constexpr ULONGLONG kSceneInputDelayMs = 3000;

using SeqCtor_t = void*(__fastcall*)(void*);
using GetAllocator_t = void*(__fastcall*)();
using SeqUpdate_t = void(__fastcall*)(void*, float);
using PopScreen_t = void(__fastcall*)(void*);
using PushScreen_t = void(__fastcall*)(void*, void*);
SeqCtor_t g_sceneCtor = nullptr;
SeqCtor_t g_titleCtor = nullptr;
uint32_t g_titleSize = 0;
PopScreen_t g_popScreen = nullptr;
PushScreen_t g_pushScreen = nullptr;
uint8_t** g_app = nullptr;
GetAllocator_t g_getAllocator = nullptr;
uint32_t g_sceneSize = 0;
void** g_titleModeVt = nullptr;
void** g_titleSeqVt = nullptr;
void** g_sceneVt = nullptr;
SeqUpdate_t g_origTitleUpdate = nullptr;
SeqUpdate_t g_origSceneUpdate = nullptr;
ULONGLONG g_sceneInputFrom = 0;
std::atomic<bool> g_scenePending{false};
std::atomic<ULONGLONG> g_sceneAt{0};
int g_openSceneId = -1;
std::atomic<bool> g_openSceneShown{false};

bool FindTestScene() {
  void** vt = FindVtable(".?AVSequenceRealTimeEventTest@@");
  g_titleSeqVt = FindVtable(".?AVSequenceTitle@@");
  g_titleModeVt = FindVtable(".?AVTitle@@");
  if (!vt || !g_titleSeqVt || !g_titleModeVt) return false;  // en Lydie puede no estar: no es un error

  // Constructor: el único `lea rax,[vtable]` con ese inicio de función antes.
  uint8_t* text;
  size_t size;
  if (!Section(".text", &text, &size)) return false;
  constexpr size_t kHead = sizeof kSceneCtorHead;
  uint8_t* ctor = nullptr;
  for (size_t i = kHead; i + 0x100 <= size; ++i) {
    uint8_t* p = text + i;
    if (p[0] != 0x48 || p[1] != 0x8D || p[2] != 0x05) continue;
    if (aob::Rel32(p + 3, 0) != reinterpret_cast<uint8_t*>(vt)) continue;
    if (std::memcmp(p - kHead, kSceneCtorHead, kHead) != 0) continue;
    if (ctor) return false;
    ctor = p - kHead;
  }
  if (!ctor) return false;
  uint8_t* alloc = nullptr;
  for (size_t i = 0; i < 0x80 && !alloc; ++i)
    if (std::memcmp(ctor + i, kAllocCall, sizeof kAllocCall) == 0) alloc = aob::Rel32(ctor + i + sizeof kAllocCall, 0);
  // Tamaño: el destructor que libera hace `test dil,1; je; mov edx, tamaño`.
  const auto* dtor = static_cast<const uint8_t*>(vt[0]);
  uint32_t bytes = 0;
  for (size_t i = 0; i < 0x80 && !bytes; ++i)
    if (dtor[i] == 0x40 && dtor[i + 1] == 0xF6 && dtor[i + 2] == 0xC7 && dtor[i + 3] == 0x01 && dtor[i + 4] == 0x74 &&
        dtor[i + 6] == 0xBA)
      std::memcpy(&bytes, dtor + i + 7, 4);
  if (!alloc || bytes < 0x100 || bytes > 0x1000) {
    LOG("EventSelector: la escena de prueba está (exe+0x%llX) pero no supe cómo crearla", Rva(ctor));
    return false;
  }
  uint8_t* title = aob::FindUnique(kTitleCreateAob);
  uint8_t* pop = aob::FindIn(static_cast<uint8_t*>(vt[kSeqInputSlot]), 0x80, kPopAob);
  if (!title || !pop) {
    LOG("EventSelector: la escena de prueba está (exe+0x%llX) pero no encontré cómo cambiar de pantalla", Rva(ctor));
    return false;
  }
  std::memcpy(&g_titleSize, title + 1, 4);
  g_titleCtor = reinterpret_cast<SeqCtor_t>(aob::Rel32(title + 24, 0));
  g_pushScreen = reinterpret_cast<PushScreen_t>(aob::Rel32(title + 42, 0));
  g_app = reinterpret_cast<uint8_t**>(aob::Rel32(pop + 3, 0));
  g_popScreen = reinterpret_cast<PopScreen_t>(aob::Rel32(pop + 20, 0));
  g_sceneVt = vt;
  g_sceneCtor = reinterpret_cast<SeqCtor_t>(ctor);
  g_getAllocator = reinterpret_cast<GetAllocator_t>(alloc);
  g_sceneSize = bytes;
  LOG("EventSelector: escena de prueba ggu_test en exe+0x%llX (0x%X bytes); título exe+0x%llX (0x%X), "
      "poner exe+0x%llX, quitar exe+0x%llX",
      Rva(ctor), bytes, Rva(reinterpret_cast<void*>(g_titleCtor)), g_titleSize,
      Rva(reinterpret_cast<void*>(g_pushScreen)), Rva(reinterpret_cast<void*>(g_popScreen)));
  return true;
}

// Sin sus archivos, la pantalla de los devs truena: no revisa si están.
bool SceneFilesInstalled() {
  const std::wstring game = g_api->gameDir;
  if (GetFileAttributesW((game + kSceneFile).c_str()) != INVALID_FILE_ATTRIBUTES) return true;
  if (!GetPrivateProfileIntW(L"BarrelMods", L"Enabled", 1, g_ini.c_str())) return false;
  const std::wstring mods = game + L"barrel\\mods\\";
  WIN32_FIND_DATAW fd;
  HANDLE h = FindFirstFileW((mods + L"*").c_str(), &fd);
  if (h == INVALID_HANDLE_VALUE) return false;
  bool found = false;
  do {
    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
    if (GetFileAttributesW((mods + fd.cFileName + L"\\" + kSceneFile).c_str()) == INVALID_FILE_ATTRIBUTES) continue;
    // Apagado en el menú de Barrel Mods = el juego no lo ve.
    found = GetPrivateProfileIntW(L"BarrelMods.List", fd.cFileName, 1, g_ini.c_str()) != 0;
  } while (!found && FindNextFileW(h, &fd));
  FindClose(h);
  return found;
}

// ¿El modo de hasta arriba de la pantalla es el título? (GameModeManager en
// +0x18; su primera capa, en +8, es un vector de grupos de 0x18 bytes, y cada
// grupo otro vector de modos.)
bool OnTitle(void* seq) {
  auto* mgr = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(seq) + 0x18);
  if (!mgr) return false;
  auto* begin = *reinterpret_cast<uint8_t**>(mgr + 8);
  auto* end = *reinterpret_cast<uint8_t**>(mgr + 0x10);
  if (begin == end) return false;
  auto** mode = *reinterpret_cast<void****>(end - 0x18);
  auto** modeEnd = *reinterpret_cast<void****>(end - 0x10);
  return mode != modeEnd && *mode && *reinterpret_cast<void***>(*mode) == g_titleModeVt;
}

void* Screens() { return *reinterpret_cast<void**>(*g_app + kAppScreens); }
uint64_t ScreenCount(void* screens) {
  return *reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(screens) + kScreenCount);
}

// Como lo hace el juego: memoria de su propio administrador y constructor.
void* CreateScreen(SeqCtor_t ctor, uint32_t size) {
  struct {
    int32_t kind;
    void* unk;
  } opts{0x31, nullptr};
  void* allocator = g_getAllocator();
  using Alloc_t = void*(__fastcall*)(void*, size_t, void*);
  void* mem = (*reinterpret_cast<Alloc_t**>(allocator))[5](allocator, size, &opts);
  return mem ? ctor(mem) : nullptr;
}

// Corre al final del update de la pantalla del título. Destruye `seq`: no se
// puede usar después (el juego tampoco lo toca al volver).
void TryOpenScene(void* seq) {
  if (!g_scenePending.load(std::memory_order_acquire)) return;
  if (GetTickCount64() - g_sceneAt.load() > kPendingTimeoutMs) {
    g_scenePending.store(false);
    LOG("EventSelector: escena de prueba descartada (solo se abre desde la pantalla del título)");
    return;
  }
  if (g_api->IsMenuOpen() || !OnTitle(seq)) return;
  void* screens = Screens();
  if (ScreenCount(screens) != 1) return;
  g_scenePending.store(false);
  LOG("EventSelector: quitando la pantalla del título");
  g_popScreen(screens);
  LOG("EventSelector: creando la escena de prueba ggu_test");
  void* scene = CreateScreen(g_sceneCtor, g_sceneSize);
  g_sceneInputFrom = GetTickCount64() + kSceneInputDelayMs;
  g_pushScreen(screens, scene);
  LOG("EventSelector: escena de prueba puesta; confirmar la arranca, R3 regresa al título");
}

void __fastcall HookTitleUpdate(void* self, float dt) {
  g_origTitleUpdate(self, dt);
  TryOpenScene(self);
}

void __fastcall HookSceneUpdate(void* self, float dt) {
  static bool first = true;
  if (first) LOG("EventSelector: primer cuadro de la escena de prueba");
  if (!g_api->IsMenuOpen() && GetTickCount64() >= g_sceneInputFrom) {
    void* screens = Screens();
    reinterpret_cast<SeqUpdate_t>(g_sceneVt[kSeqInputSlot])(self, dt);
    if (ScreenCount(screens) == 0) {  // R3: la pantalla se quitó sola; `self` ya no existe
      LOG("EventSelector: fin de la escena de prueba; regresando al título");
      first = true;
      g_pushScreen(screens, CreateScreen(g_titleCtor, g_titleSize));
      return;
    }
  }
  g_origSceneUpdate(self, dt);
  if (first) LOG("EventSelector: primer cuadro de la escena de prueba terminado");
  first = false;
}

bool HookUpdate(void** vt, SeqUpdate_t hook, SeqUpdate_t* orig) {
  void** slot = vt + kSeqUpdateSlot;
  DWORD old;
  if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) {
    LOG("EventSelector: no se pudo escribir la vtable de la pantalla (error %lu)", GetLastError());
    return false;
  }
  *orig = reinterpret_cast<SeqUpdate_t>(*slot);
  *slot = reinterpret_cast<void*>(hook);
  VirtualProtect(slot, sizeof(void*), old, &old);
  return true;
}

bool InstallTitleHook() {
  if (!g_sceneCtor) return false;
  // Primero la prueba: sin su gancho no habría cómo salir de ella.
  if (!g_origSceneUpdate && !HookUpdate(g_sceneVt, &HookSceneUpdate, &g_origSceneUpdate)) return false;
  return g_origTitleUpdate || HookUpdate(g_titleSeqVt, &HookTitleUpdate, &g_origTitleUpdate);
}

// ---------------------------------------------------------------------------
// Menú
// ---------------------------------------------------------------------------

// "Details" (solo Firis): lo que dejaron los devs en los archivos fuente de
// cada evento (kFirisInfo), una página por tema. Debajo de una opción caben dos
// renglones: lo que no cabe sigue en otra página del mismo tema.
constexpr const char* kTopics[] = {"Summary", "Needs", "Leads to", "Choices", "Scene", "Cast", "Map and music", "Dev note"};
constexpr int kTopicCount = static_cast<int>(std::size(kTopics));
constexpr size_t kNoteLine = 52;  // letras que caben en un renglón

struct Page {
  int topic, part;
};
std::vector<Page> g_pages;  // valores de la opción: tema y parte
std::vector<std::string> g_pageLabels;
std::vector<const char*> g_pageLabelPtrs;
int g_detailsOptId = -1;
std::atomic<int> g_page{0};    // la que se ve
std::atomic<int> g_topic{0};   // el último tema elegido: se conserva al cambiar de evento

// "" = este evento no tiene nada de ese tema.
std::string TopicText(int entry, int topic) {
  const EventInfo& info = kFirisInfo[entry];
  const char* t = info.text[topic];
  std::string s = t ? t : "";
  if (topic == 0 && info.title) s = s.empty() ? info.title : std::string(info.title) + "\n" + s;
  return s;
}

// Parte el texto en páginas de dos renglones.
std::vector<std::string> SplitPages(const std::string& text) {
  std::vector<std::string> lines, pages;
  std::string line, word;
  auto endWord = [&] {
    if (word.empty()) return;
    if (!line.empty() && line.size() + 1 + word.size() > kNoteLine) {
      lines.push_back(line);
      line.clear();
    }
    line += (line.empty() ? "" : " ") + word;
    word.clear();
  };
  for (const char c : text) {
    if (c != ' ' && c != '\n') {
      word += c;
      continue;
    }
    endWord();
    if (c == '\n') {
      lines.push_back(line);
      line.clear();
    }
  }
  endWord();
  if (!line.empty()) lines.push_back(line);
  for (size_t i = 0; i < lines.size(); i += 2)
    pages.push_back(i + 1 < lines.size() ? lines[i] + "\n" + lines[i + 1] : lines[i]);
  return pages;
}

std::string PageText(int entry, int page) {
  const auto parts = SplitPages(TopicText(entry, g_pages[page].topic));
  return g_pages[page].part < static_cast<int>(parts.size()) ? parts[g_pages[page].part] : std::string();
}

void ShowPage(int page) {
  if (g_detailsOptId < 0) return;
  const std::string text = PageText(g_entryIdx.load(), page);
  g_page.store(page);
  g_api->SetOptionValue(g_detailsOptId, page);
  g_api->SetOptionNote(g_detailsOptId, text.empty() ? "Nothing about this event in the developers' files." : text.c_str());
}

// Al cambiar de evento: el mismo tema si lo tiene; si no, el primero que haya.
void RefreshDetails() {
  if (g_detailsOptId < 0) return;
  int first = -1, same = -1;
  for (int i = 0; i < static_cast<int>(g_pages.size()); ++i) {
    if (g_pages[i].part || PageText(g_entryIdx.load(), i).empty()) continue;
    if (first < 0) first = i;
    if (g_pages[i].topic == g_topic.load()) same = i;
  }
  ShowPage(same >= 0 ? same : first >= 0 ? first : 0);
}

// Las páginas que este evento no tiene se saltan, hacia donde iba la flecha.
void OnDetails(int32_t v, void*) {
  const int n = static_cast<int>(g_pages.size());
  if (v < 0 || v >= n) return;
  const int prev = g_page.load();
  const int dir = v == prev - 1 || (prev == 0 && v == n - 1) ? n - 1 : 1;
  for (int i = 0; i < n && PageText(g_entryIdx.load(), v).empty(); ++i) v = (v + dir) % n;
  g_topic.store(g_pages[v].topic);
  ShowPage(v);
}

void BuildPages() {
  int parts[kTopicCount]{};
  for (int e = 0; e < static_cast<int>(std::size(kFirisInfo)); ++e)
    for (int t = 0; t < kTopicCount; ++t)
      parts[t] = std::max(parts[t], static_cast<int>(SplitPages(TopicText(e, t)).size()));
  for (int t = 0; t < kTopicCount; ++t)
    for (int p = 0; p < parts[t]; ++p) {
      g_pages.push_back({t, p});
      g_pageLabels.push_back(p ? std::string(kTopics[t]) + " " + std::to_string(p + 1) : kTopics[t]);
    }
  for (const std::string& s : g_pageLabels) g_pageLabelPtrs.push_back(s.c_str());
  // Se guarda la etiqueta de la página; al abrir se vuelve a su tema.
  wchar_t saved[64]{};
  GetPrivateProfileStringW(kSection, L"Details", L"", saved, 64, g_ini.c_str());
  for (size_t i = 0; i < g_pages.size(); ++i)
    if (Widen(g_pageLabels[i]) == saved) g_topic.store(g_pages[i].topic);
}

// Lo que sale en la lista desplegable: la nota de siempre y, detrás, el título,
// el lugar y el reparto, para encontrarlo al buscar. Debajo de "Event" sigue
// solo la nota (RefreshEventNote).
std::vector<std::string> g_listNotes;
std::vector<const char*> g_listNotePtrs;
constexpr size_t kListNoteMax = 200;  // el menú mide el texto entero en cada cuadro

void BuildListNotes() {
  for (size_t i = 0; i < std::size(kFirisInfo); ++i) {
    std::string s = g_titles[i];
    const EventInfo& info = kFirisInfo[i];
    // Primero los comentarios de los devs: se buscan con "dev note".
    const std::string extra[] = {info.title ? info.title : "", info.text[7] ? "Dev note" : "",
                                 info.text[0] ? info.text[0] : "", info.text[5] ? info.text[5] : ""};
    for (const std::string& e : extra)
      if (!e.empty()) s += " - " + e;
    if (s.size() > kListNoteMax) s.resize(s.find_last_of(' ', kListNoteMax));
    g_listNotes.push_back(s);
  }
  for (const std::string& s : g_listNotes) g_listNotePtrs.push_back(s.c_str());
}

void RefreshEventNote() {
  if (!g_listNotes.empty() && g_entryOptId >= 0) g_api->SetOptionNote(g_entryOptId, g_titles[g_entryIdx.load()]);
}

void RefreshSeenOption() {
  if (g_seenOptId >= 0) g_api->SetOptionValue(g_seenOptId, IsSeen(SelectedId()) ? 1 : 0);
}

void OnEnabled(int32_t v, void*) {
  g_enabled.store(v != 0);
  if (v) InstallHook();
  LOG("EventSelector: %s", v ? "encendido" : "apagado");
}

int GroupOf(int entryIdx) {
  for (int i = 0; i < static_cast<int>(g_groups.size()); ++i)
    if (entryIdx >= g_groups[i].lo && entryIdx <= g_groups[i].hi) return i;
  return 0;
}

// Como MapSelector: las flechas recorren solo el grupo elegido y dan la vuelta
// (el menú daría un paso de 1 hacia el grupo vecino). Lo que llega de la lista
// completa (Enter, con su búsqueda) puede ser de cualquier grupo: entonces
// "Group" se cambia solo. El loader no dice de dónde vino el cambio: un paso
// de 1 (o la vuelta de toda la lista) se toma como flecha.
void OnEntry(int32_t v, void*) {
  const int n = static_cast<int>(g_entries.size());
  if (v < 0 || v >= n) return;
  const int prev = g_entryIdx.load();
  const int cur = g_groupIdx.load();
  if (cur >= 0 && cur < static_cast<int>(g_groups.size()) && (v < g_groups[cur].lo || v > g_groups[cur].hi)) {
    const bool forward = v == prev + 1 || (prev == n - 1 && v == 0);
    const bool back = v == prev - 1 || (prev == 0 && v == n - 1);
    if (forward || back) {
      v = forward ? g_groups[cur].lo : g_groups[cur].hi;
      if (g_entryOptId >= 0) g_api->SetOptionValue(g_entryOptId, v);
    }
  }
  g_entryIdx.store(v);
  const int group = GroupOf(v);
  if (g_groupIdx.exchange(group) != group && g_groupOptId >= 0) g_api->SetOptionValue(g_groupOptId, group);
  RefreshEventNote();
  RefreshDetails();
  RefreshSeenOption();
}

void OnGroup(int32_t v, void*) {
  if (v < 0 || v >= static_cast<int>(g_groups.size())) return;
  g_groupIdx.store(v);
  g_entryIdx.store(g_groups[v].lo);
  if (g_entryOptId >= 0) g_api->SetOptionValue(g_entryOptId, g_groups[v].lo);
  RefreshEventNote();
  RefreshDetails();
  RefreshSeenOption();
}

void OnSeen(int32_t v, void*) {
  const int id = SelectedId();
  if (id < 0) return;
  if (!g_enabled.load()) {
    LOG("EventSelector: apagado (Enabled=0); no se cambia %s", g_names[id]);
    RefreshSeenOption();
    return;
  }
  g_seen[id] = v ? 1 : 0;
  LOG("EventSelector: %s marcado como %s", g_names[id], v ? "visto" : "no visto");
}

std::atomic<bool> g_playNowShown{false};
void OnPlayNow(int32_t v, void*) {
  if (!v) return;
  g_playNowShown.store(true);
  const int id = SelectedId();
  if (!g_enabled.load()) {
    LOG("EventSelector: apagado (Enabled=0); no se reproduce nada");
    return;
  }
  if (id < 0 || !InstallHook()) return;
  g_pendingAt.store(GetTickCount64());
  g_pendingId.store(id, std::memory_order_release);
  LOG("EventSelector: pedido %s (se reproduce al caminar libre en el campo)", g_names[id]);
}

void OnOpenScene(int32_t v, void*) {
  if (!v) return;
  g_openSceneShown.store(true);
  if (!g_enabled.load()) {
    LOG("EventSelector: apagado (Enabled=0); no se abre la escena de prueba");
    return;
  }
  if (!SceneFilesInstalled()) {
    LOG("EventSelector: faltan los archivos de la escena de prueba (Barrel Mod \"Test Scene ggu_test Firis\")");
    return;
  }
  if (!InstallTitleHook()) return;
  g_sceneAt.store(GetTickCount64());
  g_scenePending.store(true, std::memory_order_release);
  LOG("EventSelector: pedida la escena de prueba (se abre al cerrar el menú, en el título)");
}

DWORD WINAPI PollThread(void*) {
  for (;;) {
    Sleep(200);
    const bool menu = BarrelHasOptions(g_api) && g_api->IsMenuOpen();
    if (menu && g_pendingId.load() >= 0) g_pendingAt.store(GetTickCount64());
    if (g_pendingId.load() < 0 && g_playNowShown.exchange(false) && g_playNowId >= 0)
      g_api->SetOptionValue(g_playNowId, 0);  // es un botón, no un ajuste
    if (menu && g_scenePending.load()) g_sceneAt.store(GetTickCount64());
    if (!g_scenePending.load() && g_openSceneShown.exchange(false) && g_openSceneId >= 0)
      g_api->SetOptionValue(g_openSceneId, 0);
    // "Seen" enseña lo que dice la partida (cambia al cargar otra o al ver eventos).
    if (menu) RefreshSeenOption();
  }
}

int EntryFromIni() {
  wchar_t buf[64]{};
  GetPrivateProfileStringW(kSection, L"Event", g_lydie ? L"ZZ01_120" : L"ZZ01_010", buf, 64, g_ini.c_str());
  for (size_t i = 0; i < g_entries.size(); ++i)
    if (g_entries[i].value == buf) return static_cast<int>(i);
  return 0;
}

// PlayBgm: `mov rdx,[r13+rcx*8+tabla]` ... `movss xmm7,[r13+rcx*8+tabla+0x10]`,
// con r13 = base del exe. Cada pista: ruta .kvs, ruta .at9, volumen.
constexpr char kPlayBgm[] =
    "49 8B 94 CD ?? ?? ?? ?? 4C 89 64 24 40 44 88 64 24 30 0F 29 BC 24 ?? ?? 00 00 F3 41 0F 10 BC CD ?? ?? ?? ??";
struct BgmEntry {
  const char* kvs;
  const char* at9;
  float volume;
};
constexpr int kSpareBgm = 205;  // BGM_IN_FOREST de tools/build_lydie_alpha_monsters.py
constexpr char kSpareBgmNow[] = "DISC:Sound/BGM/ev_serious01_a.kvs";
constexpr char kForestBgm[] = "DISC:Sound/BGM/pack00/a18_fm_s_forest01.kvs";

bool SameText(const char* a, const char* b) {
  __try {
    return std::strcmp(a, b) == 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

void AddForestBgm(const wchar_t* gameDir) {
  const std::wstring file = std::wstring(gameDir) + L"Data\\x64\\Sound\\BGM\\pack00\\a18_fm_s_forest01.kvs";
  if (GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES) {
    LOG("EventSelector: falta la música de Firis (pack00); la alpha usa otra canción");
    return;
  }
  uint8_t* code = aob::FindUnique(kPlayBgm);
  if (!code) {
    LOG("EventSelector: no encuentro la lista de música");
    return;
  }
  int32_t table, volume;
  std::memcpy(&table, code + 4, 4);
  std::memcpy(&volume, code + 32, 4);
  auto* list = reinterpret_cast<BgmEntry*>(ExeBase() + table);
  BgmEntry* spare = list + kSpareBgm;
  // La 203 es la misma canción: así se sabe que la 205 es la repetida.
  if (volume != table + static_cast<int32_t>(offsetof(BgmEntry, volume)) || !SameText(spare->kvs, kSpareBgmNow) ||
      !SameText(spare[-2].kvs, kSpareBgmNow)) {
    LOG("EventSelector: la lista de música no es la esperada; no la toco");
    return;
  }
  DWORD old;
  if (!VirtualProtect(&spare->kvs, sizeof(spare->kvs), PAGE_READWRITE, &old)) return;
  spare->kvs = kForestBgm;
  VirtualProtect(&spare->kvs, sizeof(spare->kvs), old, &old);
  LOG("EventSelector: pista %d = a18_fm_s_forest01 (música de la alpha)", kSpareBgm);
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

BarrelOption Opt(uint32_t type, const wchar_t* key, const char* label, const char* help, int32_t value,
                 void (*onChange)(int32_t, void*)) {
  BarrelOption o{};
  o.size = sizeof o;
  o.type = type;
  o.plugin = kName;
  o.section = kSection;
  o.key = key;
  o.label = label;
  o.help = help;
  o.value = value;
  o.onChange = onChange;
  return o;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  g_ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  if (BarrelHasPluginDescription(api) && InLoader(api, reinterpret_cast<const void*>(api->SetPluginDescription)))
    api->SetPluginDescription(kName,
                              "GAME BREAKING. Mark any event as seen or not seen, or play it. Off by default: back "
                              "up SAVEDATA first, it can break your story progress.");

  if (!FindSeenTable() || !FindNameTable()) return;
  FindRequest();
  FindSophieUpdate();
  BuildList();
  if (g_entries.empty()) return;
  if (g_lydie) AddForestBgm(api->gameDir);

  g_enabled.store(GetPrivateProfileIntW(kSection, L"Enabled", 1, g_ini.c_str()) != 0);
  g_entryIdx.store(EntryFromIni());
  g_groupIdx.store(GroupOf(g_entryIdx.load()));
  if (g_enabled.load()) InstallHook();
  LOG("EventSelector: %s, evento %s", g_enabled.load() ? "encendido" : "apagado (Enabled=0)",
      g_entries[g_entryIdx.load()].label.c_str());

  if (!BarrelHasOptions(api)) {
    LOG("EventSelector: el loader no tiene menú de opciones; no hay forma de usarlo");
    return;
  }
  BarrelOption e = Opt(BARREL_OPTION_BOOL, L"Enabled", "Enabled (game breaking)",
                       "Back up SAVEDATA first! Changing events can break your story progress.",
                       g_enabled.load() ? 1 : 0, &OnEnabled);
  api->AddOption(&e);

  BarrelOption g = Opt(BARREL_OPTION_CHOICE, L"Group", "Group",
                       "Event group (tag prefix). All events in the game are listed, unused and test ones too.",
                       g_groupIdx.load(), &OnGroup);
  g.choiceLabels = g_groupLabels.data();
  g.choiceValues = g_groupValues.data();
  g.choiceCount = static_cast<uint32_t>(g_groupLabels.size());
  g_groupOptId = api->AddOption(&g);

  BarrelOption ev = Opt(BARREL_OPTION_CHOICE, L"Event", "Event", !g_lydie ? "Event tag, with its first line of dialogue below. Open the list to search."
                                : "Event tag, with the developers' own title below (translated). Open the list to search.",
                        g_entryIdx.load(), &OnEntry);
  ev.choiceLabels = g_labels.data();
  ev.choiceValues = g_values.data();
  ev.choiceCount = static_cast<uint32_t>(g_labels.size());
  if (!g_titles.empty()) ev.choiceNotes = g_titles.data();
  const bool details = g_firis && BarrelHasOptionNotes(api) && InLoader(api, reinterpret_cast<const void*>(api->SetOptionNote));
  if (details) {
    BuildListNotes();
    ev.choiceNotes = g_listNotePtrs.data();
  }
  g_entryOptId = api->AddOption(&ev);
  RefreshEventNote();

  if (details) {
    BuildPages();
    BarrelOption d = Opt(BARREL_OPTION_CHOICE, L"Details", "Details",
                         "From the developers' own event files, translated. They are older than the final game, so some "
                         "things may differ.",
                         0, &OnDetails);
    d.choiceLabels = g_pageLabelPtrs.data();
    d.choiceCount = static_cast<uint32_t>(g_pageLabelPtrs.size());
    g_detailsOptId = api->AddOption(&d);
    RefreshDetails();
  }

  BarrelOption s = Opt(BARREL_OPTION_BOOL, L"Seen", "Seen",
                       "Seen in the loaded game. Change it to mark it. Map objects update when you re-enter the map.",
                       IsSeen(SelectedId()) ? 1 : 0, &OnSeen);
  g_seenOptId = api->AddOption(&s);

  if (g_request) {
    BarrelOption p = Opt(BARREL_OPTION_BOOL, L"PlayNow", "Play now",
                         "Plays the event when you close this menu (only while walking in the field).", 0,
                         &OnPlayNow);
    g_playNowId = api->AddOption(&p);
  }
  if (g_firis && FindTestScene()) {
    BarrelOption t = Opt(BARREL_OPTION_BOOL, L"OpenTestScene", "Open dev test scene",
                         "PS4-exclusive scene (ggu_test), so it needs its Barrel Mod. Title screen only. Confirm starts it, R3 leaves.",
                         0, &OnOpenScene);
    g_openSceneId = api->AddOption(&t);
  }
  CreateThread(nullptr, 0, &PollThread, nullptr, 0, nullptr);
}
