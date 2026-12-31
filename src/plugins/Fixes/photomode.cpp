// El modo Fotos (Atelier Sophie DX).
//
// Al abrirlo el juego oscurece la pantalla 0.25 s y, ya en negro, arma a todo el
// grupo (0x83F90): por cada personaje pide su modelo y lo espera, y luego pide sus
// movimientos (63 de Sophie, unos 40 de cada compañero) de uno en uno: pide, espera
// y sigue con el otro. Con los ocho son más de 300 archivos en fila india, con el
// juego detenido. De transición solo hay 0.25 s al oscurecer y 0.25 al aclarar.
//
// No se puede cargar menos: la pose que se elige es un lugar en la lista de
// movimientos ya cargados, así que tienen que estar todos y en el mismo orden.
//
// Lo que hace el plugin: en cuanto se crea el modo Fotos (ahí empieza a oscurecer)
// saca la misma lista que va a pedir el juego y la reparte en sus tres filas de
// carga. El juego sigue pidiendo todo en su orden de siempre; su tabla (busca por
// nombre) le da el que ya está o el que viene en camino.
//
// La lista sale de los datos del juego, no de veces anteriores: quién está en el
// grupo (+0x3C1), con qué traje (la función que lo decide, 0x434EC0) y la ficha de
// ese traje (0x4359A0), que trae la carpeta, el nombre base y los movimientos.
//
// En cada fila caben 63 pedidos y si se llena el juego se queda sin su archivo: se
// van metiendo conforme hay lugar, en cada cuadro y en cada movimiento que pide el
// juego. Varias filas armando movimientos a la vez ya lo hace el juego (los pide en
// la 1 y en la 2); modelos en dos filas lo hace nopopin.cpp desde el 2026-12-24.
//
// Cada archivo lleva una referencia del plugin, igual que cuando dos personajes
// usan el mismo. Se sueltan cuando el juego ya armó a todos; nunca antes de que el
// archivo termine de cargar (llegaría a cero en la fila).
//
// Direcciones del exe de antes: modo Fotos 0x91A00 (vtable 0x8B30F0), cada cuadro
// 0x91E50, armar al grupo 0x83F90, un movimiento 0x43A340, pedir movimiento
// 0x61F7C0, pedir modelo 0x6224C0 con datos de 0x634FD0, soltar 0x61AAB0.
#include "photomode.h"

#include <windows.h>

#include <MinHook.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "aob.h"

namespace photomode {
namespace {

using LogFn = void (*)(const char*, ...);

// FMStatePhotoMode(this): lo crea justo al abrir el modo. El lea de su vtable está en +0x21.
constexpr const char* kCreate =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 48 8B D9 E8 ?? ?? ?? ?? 33 FF C7 44 24 20 31 00 00 00 48 8D 05 ?? ?? "
    "?? ?? 48 89 7B 18 48 89 03 48 89 7B 20 48 89 7B 30 48 89 7B 38 48 89 7B 40 48 89 7B 48 48 89 7C 24 28 E8 ?? ?? ?? "
    "?? 4C 8D 44 24 20 BA 90 00 00 00";
constexpr size_t kCreateVtable = 0x24, kFrameSlot = 2;
// bool Frame(this, dt): vtable +0x10.
constexpr uint8_t kFrameStart[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xD9,
                                   0x0F, 0x29, 0x74, 0x24, 0x20, 0x48, 0x8B, 0x49, 0x18};
// Arma a todo el grupo.
constexpr const char* kBuild =
    "48 89 5C 24 18 48 89 7C 24 20 55 41 54 41 55 41 56 41 57 48 8D 6C 24 C9 48 81 EC A0 00 00 00 48 8B 1D ?? ?? ?? ?? "
    "4C 8B E9 48 8B CB 44 8B 63 54 44 89 65 67 E8";
// La lista del grupo: el orden (int), las fichas (0x3D0 cada una) y el final del orden.
constexpr const char* kParty =
    "48 89 5C 24 08 48 89 6C 24 18 56 57 41 56 48 83 EC 20 48 8B D9 48 8D 35 ?? ?? ?? ?? 4C 8D 35 ?? ?? ?? ?? 48 8D 2D "
    "?? ?? ?? ?? 66 0F 1F 44 00 00 48 63 06 33 FF 83 F8 08 77 0A 48 69 F8 D0 03 00 00 49 03 FE 48 89 7C 24 48 48 85 FF "
    "74 ?? 80 BF C1 03 00 00 00";
constexpr size_t kPartyOrder = 0x18, kPartyBase = 0x1F, kPartyEnd = 0x26;
constexpr size_t kMemberSize = 0x3D0, kMemberJoined = 0x3C1;
constexpr int kMembers = 9;
// Al armar a uno: su traje (call en +0xB) y el número de su modelo (call en +0x23).
constexpr const char* kLooks =
    "48 8B 05 ?? ?? ?? ?? 48 8B 78 58 E8 ?? ?? ?? ?? 8B 4D 7F 8B D8 E8 ?? ?? ?? ?? 8B 4D 5F 44 8B C8 4C 8B 17 E8 ?? ?? "
    "?? ??";
constexpr size_t kLooksCostume = 0x0B, kLooksModel = 0x23;
// bool HasMotion(modelo, i): de aquí sale la función que da la ficha de un traje.
constexpr const char* kHasMotion =
    "48 89 5C 24 08 48 89 74 24 10 48 89 7C 24 18 55 41 54 41 55 41 56 41 57 48 8D 6C 24 C9 48 81 EC 00 01 00 00 4C 8B "
    "F9 48 63 FA 8B 89 44 08 00 00 E8 ?? ?? ?? ??";
constexpr size_t kHasMotionSheet = 0x30;
// Y de su final, la que dice si un archivo existe ("RES:" + nombre).
constexpr const char* kExists =
    "48 8D 4D D7 E8 ?? ?? ?? ?? 48 83 7D EF 10 48 8D 4D D7 48 0F 43 4D D7 E8 ?? ?? ?? ?? 84 C0 0F 95";
constexpr size_t kExistsCall = 0x17;
// El ciclo de los movimientos: confirma que siguen siendo 0x91.
constexpr const char* kLoop =
    "33 DB 49 8B 4D 10 8B D3 E8 ?? ?? ?? ?? 84 C0 74 0E 49 8B 4D 10 45 33 C0 8B D3 E8 ?? ?? ?? ?? FF C3 81 FB 91 00 00 "
    "00 7C D9";
constexpr int kMotions = 0x91;
// void LoadMotion(modelo, i, sinEsperar).
constexpr const char* kMotion =
    "48 89 5C 24 18 55 56 41 55 41 56 41 57 48 8D 6C 24 C9 48 81 EC 00 01 00 00 45 0F B6 E8 48 63 DA 4C 8B F9 E8 ?? ?? "
    "?? ?? 4D 63 8F 44 08 00 00 4D 69 F1 B8 17 00 00 48 8B 00 49 81 C6 98 BD 01 00 4C 03 F0 49 83 7E 30 00";
// Donde pide el archivo de un movimiento: (nombre, fila 2, -1).
constexpr const char* kAskMotion =
    "41 83 C8 FF 41 8D 50 03 E8 ?? ?? ?? ?? 48 85 C0 74 1F 41 B0 01 48 8B D0 49 8B CF E8";
constexpr size_t kAskMotionCall = 0x08;
// Donde pide el modelo: Make(datos, 0, bandera) y Ask(nombre, fila 1, datos).
constexpr const char* kAskModel =
    "41 8B D4 48 8D 4D F0 E8 ?? ?? ?? ?? 48 83 7C 24 58 10 48 8D 4C 24 40 4C 8D 45 F0 BA 01 00 00 00 48 0F 43 4C 24 40 "
    "E8 ?? ?? ?? ??";
constexpr size_t kAskModelMake = 0x07, kAskModelCall = 0x26;
// Las filas de carga y soltar un archivo (como en nopopin.cpp).
constexpr const char* kRows = "4B 8D 0C 7F 48 C1 E1 04 48 8D 05 ?? ?? ?? ?? 48 03 C8 48 8B D7 E8";
constexpr const char* kRelease =
    "48 89 5C 24 10 48 89 6C 24 18 56 48 83 EC 20 48 8B 35 ?? ?? ?? ?? 48 8B D9 48 8D 4E 10 FF 15 ?? ?? ?? ?? 83 03 "
    "FF 8B 2B 75";
constexpr size_t kRowsAt = 11, kRowSize = 0x30, kRowRoom = 0x18, kRowPending = 0x20;
constexpr int kRowCount = 3;
constexpr int kLeaveRoom = 13;  // lugares que se le dejan al juego en cada fila
constexpr size_t kFileState = 4;
constexpr int kDone = 4, kFailed = 5;

// La ficha de un traje (textos std::string de 0x20).
constexpr size_t kSheetFolder = 0, kSheetBase = 0x20, kSheetModel = 0x40, kSheetFirst = 0x60, kSheetFace = 0xE0,
                 kSheetOther = 0xC0, kSheetMotions = 0x598;

using CreateFn = void* (*)(void* self);
using FrameFn = bool (*)(void* self, float dt);
using BuildFn = void (*)(void* self);
using MotionFn = uint64_t (*)(uint8_t* model, int i, bool noWait);
using NumberFn = int (*)(int id);
using SheetFn = const uint8_t* (*)(int costume);
using ExistsFn = bool (*)(const char* name);
using AskFn = uint8_t* (*)(const char* name, int row, int value);
using AskModelFn = uint8_t* (*)(const char* name, int row, void* data);
using MakeFn = void* (*)(void* data, int a, int b);
using ReleaseFn = int (*)(uint8_t* file);

uint8_t *g_create = nullptr, *g_frame = nullptr, *g_build = nullptr, *g_motion = nullptr;
CreateFn g_origCreate = nullptr;
FrameFn g_origFrame = nullptr;
BuildFn g_origBuild = nullptr;
MotionFn g_origMotion = nullptr;
const int32_t *g_order = nullptr, *g_orderEnd = nullptr;
const uint8_t* g_members = nullptr;
NumberFn g_costume = nullptr, g_modelOf = nullptr;
SheetFn g_sheet = nullptr;
ExistsFn g_exists = nullptr;
AskFn g_ask = nullptr;
AskModelFn g_askModel = nullptr;
MakeFn g_make = nullptr;
ReleaseFn g_release = nullptr;
const uint8_t* g_rows = nullptr;
LogFn g_log = nullptr;

// Todo lo de abajo lo toca solo el hilo principal.
struct Item {
  std::string name;
  int flag;  // modelo: el segundo número de sus datos; -1 = movimiento
};
std::vector<Item> g_plan;
size_t g_next = 0;
std::vector<uint8_t*> g_held;  // cada uno con una referencia del plugin
bool g_building = false, g_built = false;
int g_people = 0;
double g_opened = 0;

double NowMs() {
  LARGE_INTEGER t, f;
  QueryPerformanceCounter(&t);
  QueryPerformanceFrequency(&f);
  return static_cast<double>(t.QuadPart) * 1000 / static_cast<double>(f.QuadPart);
}

std::string Text(const uint8_t* s) {
  const size_t len = *reinterpret_cast<const size_t*>(s + 0x10), cap = *reinterpret_cast<const size_t*>(s + 0x18);
  const char* text = cap >= 16 ? *reinterpret_cast<const char* const*>(s) : reinterpret_cast<const char*>(s);
  return len && len < 128 && len <= cap && text ? std::string(text, len) : std::string();
}

// Igual que el juego al pedir el modelo (0x42FAD7): el segundo número de sus datos.
int ModelFlag(int model) {
  if (model >= 1 && model <= 8) return 0xFF01;
  if ((model >= 9 && model <= 11) || (model >= 0x283 && model <= 0x28A) || (model >= 0x2A1 && model <= 0x2A5))
    return 0xFF01;
  return 0x1234;
}

// Lo que va a pedir el juego, en su mismo orden.
void MakePlan() {
  g_plan.clear();
  g_next = 0;
  g_people = 0;
  for (const int32_t* p = g_order; p < g_orderEnd; ++p) {
    if (*p < 0 || *p >= kMembers) continue;
    const uint8_t* const member = g_members + *p * kMemberSize;
    if (!member[kMemberJoined]) continue;
    const int id = *reinterpret_cast<const int*>(member);
    if (id < 0 || id >= kMembers) continue;
    const uint8_t* const sheet = g_sheet(g_costume(id));
    if (!sheet) continue;
    const std::string folder = Text(sheet + kSheetFolder), base = Text(sheet + kSheetBase);
    if (folder.empty() || base.empty()) continue;
    ++g_people;
    const std::string model = Text(sheet + kSheetModel);
    if (!model.empty()) g_plan.push_back({folder + "/" + model + ".elixir.gz", ModelFlag(g_modelOf(id))});
    const std::string at = folder + "/" + base + "/";
    for (size_t field : {kSheetFirst, kSheetFace, kSheetOther}) {
      const std::string name = Text(sheet + field);
      if (!name.empty()) g_plan.push_back({at + name + ".elixir.gz", -1});
    }
    for (int i = 0; i < kMotions; ++i) {
      const std::string motion = Text(sheet + kSheetMotions + 0x20 * i);
      if (!motion.empty()) g_plan.push_back({at + base + "_" + motion + ".elixir.gz", -1});
    }
  }
}

int Pending(int row) { return *reinterpret_cast<const volatile int*>(g_rows + row * kRowSize + kRowPending); }
int Room(int row) {
  return *reinterpret_cast<const int*>(g_rows + row * kRowSize + kRowRoom) - 1 - kLeaveRoom - Pending(row);
}

// Mete a las filas lo que quepa de la lista, a la menos cargada.
void Feed() {
  while (g_next < g_plan.size()) {
    int row = 0;
    for (int i = 1; i < kRowCount; ++i)
      if (Pending(i) < Pending(row)) row = i;
    if (Room(row) <= 0) return;
    const Item& item = g_plan[g_next++];
    if (!g_exists(("RES:" + item.name).c_str())) continue;
    uint8_t* file;
    if (item.flag < 0) {
      file = g_ask(item.name.c_str(), row, -1);
    } else {
      alignas(16) uint8_t data[0x20] = {};
      g_make(data, 0, item.flag);
      file = g_askModel(item.name.c_str(), row, data);
    }
    if (file) g_held.push_back(file);
  }
}

// Suelta lo que ya terminó de cargar; lo demás se queda para el siguiente cuadro.
void Drop() {
  for (size_t i = g_held.size(); i-- > 0;) {
    const int state = *reinterpret_cast<const volatile int*>(g_held[i] + kFileState);
    if (state != kDone && state != kFailed) continue;
    uint8_t* const file = g_held[i];
    g_held[i] = g_held.back();
    g_held.pop_back();
    g_release(file);
  }
}

void* HkCreate(void* self) {
  void* const made = g_origCreate(self);
  Drop();  // por si quedó algo de la vez pasada
  g_built = false;
  g_opened = NowMs();
  MakePlan();
  Feed();
  return made;
}

bool HkFrame(void* self, float dt) {
  if (g_built) {
    if (!g_held.empty()) Drop();
  } else {
    Feed();
  }
  return g_origFrame(self, dt);
}

uint64_t HkMotion(uint8_t* model, int i, bool noWait) {
  if (g_building) Feed();
  return g_origMotion(model, i, noWait);
}

void HkBuild(void* self) {
  const double start = NowMs();
  const size_t asked = g_held.size();
  int loading = 0;
  for (const uint8_t* f : g_held) {
    const int state = *reinterpret_cast<const volatile int*>(f + kFileState);
    loading += state != kDone && state != kFailed;
  }
  g_building = true;
  g_origBuild(self);
  g_building = false;
  g_built = true;
  const double end = NowMs();
  g_log("Fixes: modo Fotos: %d personajes, %zu archivos pedidos desde que empezó a oscurecer (%zu ya estaban listos al "
        "quedar en negro); en armarlos el juego tardó %.0f ms; desde que se abrió, %.0f ms",
        g_people, g_held.size(), asked - loading, end - start, end - g_opened);
  g_plan.clear();
  g_next = 0;
  Drop();
}

bool Same(const uint8_t* at, const uint8_t* bytes, size_t n) { return !std::memcmp(at, bytes, n); }

}  // namespace

bool Find() {
  uint8_t* const create = aob::FindUnique(kCreate);
  uint8_t* const build = aob::FindUnique(kBuild);
  uint8_t* const party = aob::FindUnique(kParty);
  uint8_t* const looks = aob::FindUnique(kLooks);
  uint8_t* const has = aob::FindUnique(kHasMotion);
  uint8_t* const exists = aob::FindUnique(kExists);
  uint8_t* const loop = aob::FindUnique(kLoop);
  uint8_t* const motion = aob::FindUnique(kMotion);
  uint8_t* const askMotion = aob::FindUnique(kAskMotion);
  uint8_t* const askModel = aob::FindUnique(kAskModel);
  uint8_t* const rows = aob::FindUnique(kRows);
  uint8_t* const release = aob::FindUnique(kRelease);
  if (!create || !build || !party || !looks || !has || !exists || !loop || !motion || !askMotion || !askModel || !rows ||
      !release || aob::Rel32(loop + 9) != has)
    return false;
  uint8_t* const frame = reinterpret_cast<uint8_t**>(aob::Rel32(create + kCreateVtable))[kFrameSlot];
  if (!Same(frame, kFrameStart, sizeof kFrameStart)) return false;
  const auto* const order = reinterpret_cast<const int32_t*>(aob::Rel32(party + kPartyOrder));
  const auto* const orderEnd = reinterpret_cast<const int32_t*>(aob::Rel32(party + kPartyEnd));
  if (orderEnd <= order || orderEnd - order > kMembers) return false;
  g_create = create;
  g_frame = frame;
  g_build = build;
  g_motion = motion;
  g_order = order;
  g_orderEnd = orderEnd;
  g_members = aob::Rel32(party + kPartyBase);
  const auto call = [](uint8_t* at) { return aob::Rel32(at + 1); };
  g_costume = reinterpret_cast<NumberFn>(call(looks + kLooksCostume));
  g_modelOf = reinterpret_cast<NumberFn>(call(looks + kLooksModel));
  g_sheet = reinterpret_cast<SheetFn>(call(has + kHasMotionSheet));
  g_exists = reinterpret_cast<ExistsFn>(call(exists + kExistsCall));
  g_ask = reinterpret_cast<AskFn>(call(askMotion + kAskMotionCall));
  g_askModel = reinterpret_cast<AskModelFn>(call(askModel + kAskModelCall));
  g_make = reinterpret_cast<MakeFn>(call(askModel + kAskModelMake));
  g_rows = aob::Rel32(rows + kRowsAt);
  g_release = reinterpret_cast<ReleaseFn>(release);
  return true;
}

bool Install(LogFn log) {
  g_log = log;
  struct Hook {
    uint8_t* at;
    void* to;
    void** orig;
  } const hooks[] = {{g_create, reinterpret_cast<void*>(&HkCreate), reinterpret_cast<void**>(&g_origCreate)},
                     {g_frame, reinterpret_cast<void*>(&HkFrame), reinterpret_cast<void**>(&g_origFrame)},
                     {g_build, reinterpret_cast<void*>(&HkBuild), reinterpret_cast<void**>(&g_origBuild)},
                     {g_motion, reinterpret_cast<void*>(&HkMotion), reinterpret_cast<void**>(&g_origMotion)}};
  constexpr int n = static_cast<int>(sizeof hooks / sizeof *hooks);
  int made = 0;
  while (made < n && MH_CreateHook(hooks[made].at, hooks[made].to, hooks[made].orig) == MH_OK) ++made;
  bool ok = made == n;
  for (int i = 0; ok && i < n; ++i) ok = MH_EnableHook(hooks[i].at) == MH_OK;
  if (!ok)
    for (int i = 0; i < made; ++i) MH_RemoveHook(hooks[i].at);
  log(ok ? "Fixes: modo Fotos: los movimientos del grupo se piden todos juntos desde que empieza a oscurecer"
         : "Fixes: modo Fotos: no se pudo enganchar; queda como siempre");
  return ok;
}

}  // namespace photomode
