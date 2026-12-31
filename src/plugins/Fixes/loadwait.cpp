
#include "loadwait.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <intrin.h>
#include <string>
#include <vector>

#include <MinHook.h>

#include "aob.h"

namespace loadwait {
namespace {

constexpr float kNoWait = 1.0f;  // más que los 0.8 s del reloj del estado 5

// Buscar una función aunque otro plugin ya la tenga enganchada. FastLoader se carga
// antes y engancha varias de estas mismas; su enganche cambia los primeros cinco bytes
// por un salto (E9) y el patrón ya no aparece, y todo esto se quedaría apagado
// en Sophie. Lo que sigue de la función queda igual, así que se busca con eso.
// Enganchar encima no quita al otro: primero corre este y luego el suyo.
std::vector<uint8_t*> FindEvery(const char* pattern) {
  std::vector<uint8_t*> found = aob::FindAll(pattern);
  constexpr size_t kJump = 5 * 3;  // "XX " por byte
  if (strlen(pattern) > kJump)
    for (uint8_t* p : aob::FindAll((std::string("E9 ?? ?? ?? ?? ") + (pattern + kJump)).c_str())) found.push_back(p);
  return found;
}
uint8_t* FindOne(const char* pattern) {
  const std::vector<uint8_t*> found = FindEvery(pattern);
  return found.size() == 1 ? found[0] : nullptr;
}

// Título, estado 3 ("presiona un botón"): de su final salen el reloj y el cambio de estado.
constexpr const char* kPress =
    "40 53 48 83 EC 20 F3 0F 58 89 ?? ?? ?? ?? 48 8B D9 4C 8D 05 ?? ?? ?? ?? BA 01 00 00 00 "
    "F3 0F 11 89 ?? ?? ?? ?? 33 C9 E8";
// Título, estado 5: crea la ventana de carga y la actualiza (el estado 6 usa otra
// igual con otra lista: la buena la crea con tipo 0).
constexpr const char* kLoadWindow =
    "48 89 5C 24 10 57 48 83 EC 40 48 8B D9 0F 29 74 24 30 48 8B 89 ?? ?? ?? ?? 0F 28 F1 48 85 C9 74 ?? "
    "E8 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B BB ?? ?? ?? ?? 48 85 FF 74 ?? 48 8B CF E8 ?? ?? ?? ?? "
    "BA 38 00 00 00 48 8B CF E8 ?? ?? ?? ?? 33 FF 48 89 BB ?? ?? ?? ?? 48 8B 8B ?? ?? ?? ?? BA 09 00 00 00 E8";
// Ventana de carga -> abrir la lista de partidas.
constexpr const char* kOpenList =
    "48 89 5C 24 08 57 48 81 EC 40 01 00 00 48 8B 05 ?? ?? ?? ?? 48 8B D9 C6 05 ?? ?? ?? ?? 01 48 8D 4C 24 20 "
    "48 8B FA C6 40 ?? 01 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 E8";
// Dibujar la ventana de carga.
constexpr const char* kDrawWindow =
    "40 53 48 83 EC 20 48 8B D9 48 85 D2 74 1B 48 8B 49 10 E8 ?? ?? ?? ?? 48 8B 4B 20 E8 ?? ?? ?? ?? "
    "48 8B 4B 18 E8 ?? ?? ?? ?? 32 C0 48 83 C4 20 5B C3";

using Update_t = int64_t(__fastcall*)(void* title, float dt);
using OpenList_t = int64_t(__fastcall*)(void* list, void* owner);
using DrawWindow_t = bool(__fastcall*)(void* window, void* device);

uint8_t *g_loadWindowAt = nullptr, *g_openListAt = nullptr, *g_drawAt = nullptr;
uint32_t g_timerOff = 0;
uint32_t g_windowOff = 0;  // título -> ventana de carga (+0x800)
uint8_t g_phaseOff = 0;    // ventana de carga -> fase (+0x2C): 0 espera fija, 1 leyendo partidas
Update_t g_origLoadWindow = nullptr;
OpenList_t g_origOpenList = nullptr;
DrawWindow_t g_origDraw = nullptr;
LogFn g_log = nullptr;
NowFn g_now = nullptr;

// Todo pasa en el hilo principal del juego.
bool g_skipping = false;    // estado 5 con la espera quitada, antes de abrir la lista
double g_state5 = 0;        // cuándo empezó el estado 5
int g_skipped = 0;          // cuadros que se adelantaron
void* g_window = nullptr;   // la ventana de carga del estado 5 (la de Load Game), si existe
int g_hidden = 0;           // cuadros en que no se dibujó "Please wait"
 
// Dibujar un recuadro de esa clase (recorre sus piezas y las dibuja).
constexpr const char* kBoxDraw =
    "48 89 5C 24 10 48 89 6C 24 18 48 89 74 24 20 57 48 83 EC 20 48 8B 69 48 40 32 FF 48 8B 41 50 "
    "48 8B F1 48 8B 59 30 48 03 C5 48 3B E8 74";
// Crear un recuadro de esa clase: mov dword [rbx+disp8], plantilla de "Please wait".
constexpr const char* kBoxCtor =
    "48 89 07 48 85 C0 74 ?? 0F 57 C0 0F 11 00 48 8B 07 C7 44 24 20 31 00 00 00 48 89 74 24 28 48 89 38 "
    "C7 43 ?? ?? 00 00 00 48 89 73";

using BoxDraw_t = bool(__fastcall*)(void* box);
uint8_t* g_boxDrawAt = nullptr;
BoxDraw_t g_origBoxDraw = nullptr;
uint8_t g_layoutOff = 0;
uint32_t g_waitLayout = 0;

bool g_flow = false;        // en el flujo de Load Game
ULONGLONG g_flowSeen = 0;   // último cuadro en que el flujo se confirmó (por si se corta sin avisar)
int g_boxHidden = 0;
const void* g_boxFrom[8] = {};  // de dónde se pidió dibujar (ya apuntado en el log)

void Flow(bool on) {
  if (on && !g_flow) g_boxHidden = 0;
  if (!on && g_flow && g_log)
    g_log("Fixes: Load Game: fin del flujo; recuadros \"Please wait\" escondidos: %d cuadros", g_boxHidden);
  g_flow = on;
  g_flowSeen = GetTickCount64();
}

bool __fastcall HkBoxDraw(void* box) {
  if (g_flow && GetTickCount64() - g_flowSeen < 10000) {
    const void* from = _ReturnAddress();
    const uint32_t layout = *reinterpret_cast<const uint32_t*>(static_cast<uint8_t*>(box) + g_layoutOff);
    int k = 0;
    while (k < 8 && g_boxFrom[k] && g_boxFrom[k] != from) ++k;
    if (k < 8 && !g_boxFrom[k]) {
      g_boxFrom[k] = from;
      if (g_log) {
        const auto* exe = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
        g_log("Fixes: Load Game: recuadro pedido desde exe+0x%llX, plantilla 0x%X (%s)",
              static_cast<unsigned long long>(static_cast<const uint8_t*>(from) - exe), layout,
              layout == g_waitLayout ? "Please wait: no se dibuja" : "otra: se dibuja");
      }
    }
    if (layout == g_waitLayout) {
      ++g_boxHidden;
      return false;
    }
  }
  return g_origBoxDraw(box);
}

bool InstallBoxes(LogFn log) {
  g_boxDrawAt = FindOne(kBoxDraw);
  uint8_t* ctor = FindOne(kBoxCtor);
  if (!g_boxDrawAt || !ctor) {
    if (log) log("Fixes: Load Game: falta el patrón del recuadro (dibujo %s, crear %s)", g_boxDrawAt ? "sí" : "no",
                 ctor ? "sí" : "no");
    return false;
  }
  g_layoutOff = ctor[0x23];
  g_waitLayout = *reinterpret_cast<const uint32_t*>(ctor + 0x24);
  if (MH_CreateHook(g_boxDrawAt, reinterpret_cast<void*>(&HkBoxDraw), reinterpret_cast<void**>(&g_origBoxDraw)) !=
      MH_OK)
    return false;
  if (MH_EnableHook(g_boxDrawAt) != MH_OK) {
    MH_RemoveHook(g_boxDrawAt);
    return false;
  }
  if (log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    log("Fixes: Load Game: recuadros en exe+0x%llX (plantilla de \"Please wait\" 0x%X en +0x%X)",
        static_cast<unsigned long long>(g_boxDrawAt - exe), g_waitLayout, g_layoutOff);
  }
  return true;
}
 

// Poner el mensaje del panel (índice 0 a 5).
constexpr const char* kMsgSet =
    "48 8B C4 48 89 70 18 48 89 78 20 55 48 8D 68 A1 48 81 EC E0 00 00 00 48 83 79 18 00 48 8B F1 48 63 FA "
    "0F 84 ?? ?? ?? ?? 83 FF 05 0F 87";
// Mostrar el panel.
constexpr const char* kMsgShow =
    "40 53 48 83 EC 20 80 79 08 00 48 8B D9 75 ?? 48 8B 49 18 48 85 C9 74 ?? B2 01 E8 ?? ?? ?? ?? 48 8B 4B 20 "
    "48 85 C9 74 ?? C6 81 B6 01 00 00 00";
constexpr int kMsgPleaseWait = 5;

using MsgSet_t = void(__fastcall*)(void* panel, int msg);
using MsgShow_t = void(__fastcall*)(void* panel);
uint8_t *g_msgSetAt = nullptr, *g_msgShowAt = nullptr;
MsgSet_t g_origMsgSet = nullptr;
MsgShow_t g_origMsgShow = nullptr;
void* g_waitPanel = nullptr;  // el panel que tiene puesto "Please wait…"
int g_msgHidden = 0;
bool g_enterWait = false;     // se está entrando a una espera que ya no tiene tiempo fijo
bool g_listWait = false;      // se encontró esa espera; si no, se usa el flujo del título

void __fastcall HkMsgSet(void* panel, int msg) {
  if (msg == kMsgPleaseWait)
    g_waitPanel = panel;
  else if (panel == g_waitPanel)
    g_waitPanel = nullptr;
  g_origMsgSet(panel, msg);
}

void __fastcall HkMsgShow(void* panel) {
  const bool waiting =
      g_listWait ? g_enterWait : panel == g_waitPanel && g_flow && GetTickCount64() - g_flowSeen < 10000;
  if (panel && waiting) {
    ++g_msgHidden;
    return;
  }
  g_origMsgShow(panel);
}

// ---- La espera fija de la lista (Sophie) ----
// Los estados de la lista: 0 pide leer las partidas en otro hilo y muestra el panel;
// 1 espera a que el hilo termine Y a que pase 1 s; 2 enseña la lista. Aquí el 1 solo
// espera al hilo. Es la misma lista del título y del menú de guardar, así que en los
// dos se quita. El panel no se muestra: sin el segundo fijo solo sería un parpadeo.

// Estado 0, al entrar.
constexpr const char* kWaitEnter =
    "40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? 48 8B CB "
    "E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? BA 05 00 00 00 48 8B C8 48 8B D8 E8 ?? ?? ?? ?? 48 8B 13 48 8B CB "
    "48 83 C4 20 5B 48 FF 62 30";
// Estado 1, cada cuadro: reloj += dt; si el hilo sigue leyendo o el reloj no pasa del límite, espera.
constexpr const char* kWaitUpdate =
    "40 57 48 83 EC 20 F3 0F 58 49 1C 48 8B F9 F3 0F 11 49 1C 80 3D ?? ?? ?? ?? 00 75 ?? 0F 2F 0D ?? ?? ?? ?? 76";

using WaitEnter_t = void(__fastcall*)(void* list);
using WaitUpdate_t = int64_t(__fastcall*)(void* list, float dt);
uint8_t *g_waitEnterAt = nullptr, *g_waitUpdateAt = nullptr;
WaitEnter_t g_origWaitEnter = nullptr;
WaitUpdate_t g_origWaitUpdate = nullptr;
const uint8_t* g_reading = nullptr;  // el juego lo pone en 1 mientras el hilo lee
float g_waitLimit = 0;
double g_waitSince = 0;
int g_waits = 0;

void __fastcall HkWaitEnter(void* list) {
  g_waitSince = g_now();
  g_enterWait = true;
  g_origWaitEnter(list);
  g_enterWait = false;
}

int64_t __fastcall HkWaitUpdate(void* list, float dt) {
  if (!*g_reading && g_log && ++g_waits <= 20)
    g_log("Fixes: lista de partidas: leídas a los %.0f ms, la lista sale ya (antes esperaba %.1f s fijos)",
          g_now() - g_waitSince, g_waitLimit);
  return g_origWaitUpdate(list, dt + g_waitLimit + 0.01f);
}

// ---- Partidas repetidas en la lista (Sophie) ----
// El lector de partidas nace con su vector (+0x20 inicio, +0x28 fin) de 99 lugares
// fijos (0x325CD0 lo agranda a 99 y llena cada uno). Cada vez que se abre la lista,
// StartRead(lector) lanza un hilo que AGREGA al final (push_back en 0x1313E0) una
// entrada por cada partida que encuentra, y nadie quita las de la vez pasada: a la
// segunda vez la lista sale con las partidas dos veces. Aquí, al empezar el hilo
// (StartRead ya esperó al hilo de la vez pasada), el vector se regresa a sus 99
// lugares. Los 99 de fábrica no se tocan (vaciarlos del todo truena el juego).
// Las entradas viejas no se liberan: son unos KB.
// Hilo de lectura (0x325F70): (?, lector); crea la tarea con &lector+0x20.
constexpr const char* kReadThread =
    "48 89 5C 24 08 57 48 83 EC 30 33 DB C7 44 24 20 31 00 00 00 48 89 5C 24 28 48 8B FA E8 ?? ?? ?? ?? "
    "4C 8D 44 24 20 BA 38 04 00 00 48 8B C8 4C 8B 08 41 FF 51 28 48 85 C0 74 15 48 8D 57 20 45 33 C9 45 33 C0";
constexpr size_t kListBegin = 0x20, kListEnd = 0x28, kListCap = 0x30;
constexpr ptrdiff_t kFixedSlots = 99;

using ReadThread_t = int64_t(__fastcall*)(void* arg, void* reader);
ReadThread_t g_origReadThread = nullptr;
int g_listCleared = 0;

int64_t __fastcall HkReadThread(void* arg, void* reader) {
  if (reader) {
    auto* r = static_cast<uint8_t*>(reader);
    void** begin = *reinterpret_cast<void***>(r + kListBegin);
    void*** end = reinterpret_cast<void***>(r + kListEnd);
    void** cap = *reinterpret_cast<void***>(r + kListCap);
    if (begin && *end && cap && *end >= begin && cap >= *end) {
      ptrdiff_t n = *end - begin;
      if (n > kFixedSlots) {
        if (g_log && ++g_listCleared <= 5)
          g_log("Fixes: lista de partidas: se quitan %lld entradas repetidas de la vez pasada",
                static_cast<long long>(n - kFixedSlots));
        *end = begin + kFixedSlots;
      }
    }
  }
  return g_origReadThread(arg, reader);
}

void InstallListClear(LogFn log) {
  uint8_t* at = FindOne(kReadThread);
  if (!at) {
    if (log) log("Fixes: lista de partidas repetidas: no se reconoció esa parte del juego; queda como siempre");
    return;
  }
  if (MH_CreateHook(at, reinterpret_cast<void*>(&HkReadThread), reinterpret_cast<void**>(&g_origReadThread)) != MH_OK ||
      MH_EnableHook(at) != MH_OK) {
    MH_RemoveHook(at);
    if (log) log("Fixes: lista de partidas repetidas: no se pudo enganchar; queda como siempre");
    return;
  }
  if (log)
    log("Fixes: lista de partidas: sin entradas repetidas (hilo de lectura exe+0x%llX)",
        static_cast<unsigned long long>(at - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))));
}

bool InstallListWait(LogFn log) {
  g_waitEnterAt = FindOne(kWaitEnter);
  g_waitUpdateAt = FindOne(kWaitUpdate);
  if (g_waitUpdateAt) {
    g_reading = g_waitUpdateAt + 26 + *reinterpret_cast<const int32_t*>(g_waitUpdateAt + 21);
    g_waitLimit = *reinterpret_cast<const float*>(g_waitUpdateAt + 35 + *reinterpret_cast<const int32_t*>(g_waitUpdateAt + 31));
  }
  if (!g_waitEnterAt || !g_waitUpdateAt || !(g_waitLimit > 0 && g_waitLimit < 10)) {
    if (log) log("Fixes: lista de partidas: falta el patrón de la espera (entrar %s, esperar %s); queda como siempre",
                 g_waitEnterAt ? "sí" : "no", g_waitUpdateAt ? "sí" : "no");
    return false;
  }
  if (MH_CreateHook(g_waitEnterAt, reinterpret_cast<void*>(&HkWaitEnter), reinterpret_cast<void**>(&g_origWaitEnter)) !=
      MH_OK)
    return false;
  if (MH_CreateHook(g_waitUpdateAt, reinterpret_cast<void*>(&HkWaitUpdate),
                    reinterpret_cast<void**>(&g_origWaitUpdate)) != MH_OK) {
    MH_RemoveHook(g_waitEnterAt);
    return false;
  }
  if (MH_EnableHook(g_waitEnterAt) != MH_OK || MH_EnableHook(g_waitUpdateAt) != MH_OK) {
    MH_RemoveHook(g_waitEnterAt);
    MH_RemoveHook(g_waitUpdateAt);
    return false;
  }
  if (log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    log("Fixes: lista de partidas: sin la espera fija de %.1f s (entrar exe+0x%llX, esperar exe+0x%llX)", g_waitLimit,
        static_cast<unsigned long long>(g_waitEnterAt - exe), static_cast<unsigned long long>(g_waitUpdateAt - exe));
  }
  return true;
}

// ---- Cargar la partida elegida (Sophie) ----
// La página que carga hace lo mismo con "Loading…": pide leer la partida en otro
// hilo, muestra el panel (0.3 s), espera al hilo Y 1 s fijo, y lo quita (0.3 s).
// Aquí solo espera al hilo y el panel no sale. Guardar usa una espera gemela: esa
// se queda como siempre.

// Página de cargar, al entrar (mensaje 3).
constexpr const char* kLoadEnter =
    "40 53 48 83 EC 20 48 8B D9 48 8B 49 28 E8 ?? ?? ?? ?? 48 8B 4B 20 BA 03 00 00 00 E8 ?? ?? ?? ?? 48 8B 4B 20 "
    "48 8B 01 48 83 C4 20 5B 48 FF 60 30";
// La espera, cada cuadro. La de guardar es igual: la de cargar está justo después de su entrada.
constexpr const char* kLoadUpdate =
    "48 83 EC 28 F3 0F 58 49 30 F3 0F 11 49 30 80 3D ?? ?? ?? ?? 00 75 ?? 0F 2F 0D ?? ?? ?? ?? 76";

WaitEnter_t g_origLoadEnter = nullptr;
WaitUpdate_t g_origLoadUpdate = nullptr;
const uint8_t* g_loadReading = nullptr;
float g_loadLimit = 0;
double g_loadSince = 0;
int g_loads = 0;

void __fastcall HkLoadEnter(void* page) {
  g_loadSince = g_now();
  g_enterWait = true;
  g_origLoadEnter(page);
  g_enterWait = false;
}

int64_t __fastcall HkLoadUpdate(void* page, float dt) {
  if (!*g_loadReading && g_log && ++g_loads <= 20)
    g_log("Fixes: cargar partida: leída a los %.0f ms, sigue ya (antes esperaba %.1f s fijos con \"Loading\")",
          g_now() - g_loadSince, g_loadLimit);
  return g_origLoadUpdate(page, dt + g_loadLimit + 0.01f);
}

bool InstallLoadWait(LogFn log) {
  uint8_t *enter = FindOne(kLoadEnter), *update = nullptr;
  int found = 0;
  for (uint8_t* p : FindEvery(kLoadUpdate))
    if (enter && p > enter && p < enter + 0x200) update = p, ++found;
  if (found == 1) {
    g_loadReading = update + 21 + *reinterpret_cast<const int32_t*>(update + 16);
    g_loadLimit = *reinterpret_cast<const float*>(update + 30 + *reinterpret_cast<const int32_t*>(update + 26));
  }
  // Tiene que ser la misma bandera de "leyendo" que la de la lista.
  if (found != 1 || g_loadReading != g_reading || !(g_loadLimit > 0 && g_loadLimit < 10)) {
    if (log) log("Fixes: cargar partida: no se reconoció la espera (entrar %s, esperar %d); queda como siempre",
                 enter ? "sí" : "no", found);
    return false;
  }
  if (MH_CreateHook(enter, reinterpret_cast<void*>(&HkLoadEnter), reinterpret_cast<void**>(&g_origLoadEnter)) != MH_OK)
    return false;
  if (MH_CreateHook(update, reinterpret_cast<void*>(&HkLoadUpdate), reinterpret_cast<void**>(&g_origLoadUpdate)) !=
      MH_OK) {
    MH_RemoveHook(enter);
    return false;
  }
  if (MH_EnableHook(enter) != MH_OK || MH_EnableHook(update) != MH_OK) {
    MH_RemoveHook(enter);
    MH_RemoveHook(update);
    return false;
  }
  if (log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    log("Fixes: cargar partida: sin la espera fija de %.1f s (entrar exe+0x%llX, esperar exe+0x%llX)", g_loadLimit,
        static_cast<unsigned long long>(enter - exe), static_cast<unsigned long long>(update - exe));
  }
  return true;
}

// ---- Save y Load desde el atelier (Sophie) ----
// Al elegir Save o Load en el menú del escritorio, el juego oscurece la pantalla en
// 0.5 s, pero no abre la lista hasta que su reloj pasa de 1.5 s: 1 s en negro sin
// hacer nada. Aquí la abre en cuanto termina de oscurecer, con la misma pregunta que
// el juego usa en otras salidas de este menú ("¿sigue el fundido?"). Regresar al
// título y las demás opciones del menú usan otro camino: quedan como siempre.

// Actualizar el modo de guardar y cargar.
constexpr const char* kModeUpdate =
    "48 89 5C 24 18 55 48 8D 6C 24 90 48 81 EC 70 01 00 00 48 8B D9 0F 29 B4 24 60 01 00 00 48 8B 49 38 0F 28 F1";
// Dentro: opción +6C (1 Save, 2 Load), reloj +68, ya abierta +75, otros avisos +84 y +85, lista +40; reloj contra 1.5 s.
constexpr const char* kModeClock =
    "8B 4B 6C 83 F9 FF 0F 84 ?? ?? ?? ?? 0F 28 C6 F3 0F 58 43 68 F3 0F 11 43 68 40 38 73 75 0F 85 ?? ?? ?? ?? "
    "40 38 B3 84 00 00 00 74 ?? 48 8B CB E8 ?? ?? ?? ?? E9 ?? ?? ?? ?? 40 38 B3 85 00 00 00 74 ?? 48 8B CB E8 "
    "?? ?? ?? ?? E9 ?? ?? ?? ?? 4C 8B 43 40 4D 85 C0 0F 84 ?? ?? ?? ?? 0F 2F 05 ?? ?? ?? ?? 0F 86";
constexpr size_t kModeClockLimit = 0x5F;  // desplazamiento del límite, dentro del patrón de arriba
// Dentro: ¿sigue el fundido (+60)?
constexpr const char* kModeFading =
    "48 8B 4B 60 0F 28 C6 F3 0F 58 43 68 F3 0F 11 43 68 E8 ?? ?? ?? ?? 84 C0 75 ?? F3 0F 10 43 68 "
    "0F 2F 05 ?? ?? ?? ?? 76 ?? BA 03 00 00 00";

// Firis: el mismo menú, compilado de otra forma. +6C es el renglón elegido; el juego lo traduce a
// opción (1 Save, 2 Load) con una función suya, la última llamada del patrón. No tiene el +85.
constexpr const char* kModeUpdateFiris =
    "48 89 5C 24 20 55 48 8D AC 24 10 FF FF FF 48 81 EC F0 01 00 00 48 8B D9 0F 29 B4 24 E0 01 00 00 48 8B 49 38 "
    "0F 28 F1 48 85 C9 74";
constexpr const char* kModeClockFiris =
    "8B 53 6C 83 FA FF 0F 84 ?? ?? ?? ?? 0F 28 C6 F3 0F 58 43 68 F3 0F 11 43 68 40 38 7B 75 0F 85 ?? ?? ?? ?? "
    "40 38 BB 84 00 00 00 74 ?? 48 8B CB E8 ?? ?? ?? ?? E9 ?? ?? ?? ?? 48 39 7B 40 74 ?? 0F 2F 05 ?? ?? ?? ?? "
    "0F 86 ?? ?? ?? ?? 48 8B CB E8 ?? ?? ?? ?? 83 E8 01 74";
constexpr size_t kModeClockLimitFiris = 0x42, kModeOptionFiris = 0x50;

using ModeOption_t = int(__fastcall*)(void* mode, int row);
ModeOption_t g_modeOption = nullptr;  // solo Firis
using ModeUpdate_t = bool(__fastcall*)(void* mode, float dt);
using Fading_t = bool(__fastcall*)(void* fade);
ModeUpdate_t g_origMode = nullptr;
Fading_t g_fading = nullptr;
float g_modeLimit = 0;
int g_modeOpens = 0;

// ---- Load desde el atelier: la primera carga no hacía nada (Firis) ----
// Guardar y cargar dejan su resultado en banderas globales que el juego pregunta
// con una sola función (aquí "resultado"), en este orden y quedándose con la
// primera que encuentra:
//   [0] guardado bien -> 2      [4] guardado falló -> 5   (las dos de cualquier guardado)
//   [5] carga falló   -> 4      [1] partida leída  -> 1   (de cargar una partida)
// Abrir la lista de Load borra [1] y [5]; abrir la de Save borra [0] y [4]. Pero
// Load no borra las de guardado: si quedó una sin que nadie la preguntara, al
// cerrar la lista de Load el menú del escritorio recibe "guardado" (2 o 5) en vez
// de "partida leída", cierra sin aplicarla y la pantalla vuelve igual. Esa
// pregunta borra la bandera vieja, por eso la segunda vez sí carga. Save no tiene
// el problema: sus banderas son las primeras que se preguntan y su lista las borra.
// Aquí, cuando el menú pregunta por su Load y la partida ya se leyó bien, se
// descarta ese resultado viejo de guardado. Si la partida no se pudo leer, o la
// carga falló, todo queda como siempre. El log apunta lo que recibe el menú.

// La función "resultado": [4] (+0x04), [0] (+0x25), [5] (+0x3F) y [1] (+0x67).
constexpr const char* kResult =
    "48 83 EC 28 80 3D ?? ?? ?? ?? 00 74 18 C6 05 ?? ?? ?? ?? 00 B8 05 00 00 00 C6 05 ?? ?? ?? ?? 00 48 83 C4 28 C3 "
    "80 3D ?? ?? ?? ?? 00 74 11 C6 05 ?? ?? ?? ?? 00 B8 02 00 00 00 48 83 C4 28 C3 "
    "80 3D ?? ?? ?? ?? 00 74 1F C6 05 ?? ?? ?? ?? 00 B8 04 00 00 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 "
    "48 83 C4 28 C3 80 3D ?? ?? ?? ?? 00 74";
// Dentro del menú del escritorio: con "partida leída" y el renglón de Load, mira [5] antes de aplicarla.
// (No se usa la función que lee la partida: FastLoader le pone un gancho y su inicio cambia.)
constexpr const char* kDeskCheck = "83 7B 6C 02 0F 85 ?? ?? ?? ?? 40 38 3D ?? ?? ?? ?? 0F 85";
// Donde el menú de la mesa pregunta el resultado (vuelve en +0x1C).
constexpr const char* kDeskPoll =
    "48 8B 4B 40 48 85 C9 0F 84 ?? ?? ?? ?? 40 38 7B 75 0F 84 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B C8 85 C0 0F 84";
const void* g_deskPoll = nullptr;
int g_deskRow = -1;  // el renglón del menú de la mesa mientras se actualiza (Save 1, Load 2)

using Result_t = int(__fastcall*)(void* saves);
Result_t g_origResult = nullptr;
uint8_t* g_flags = nullptr;  // la bandera [0]; las demás le siguen
int g_deskOption = 0;        // la opción del menú del escritorio mientras se actualiza (0 = no)
int g_deskLogs = 0;

void Flags(char (&out)[9]) {
  for (int i = 0; i < 8; ++i) out[i] = static_cast<char>('0' + (g_flags[i] ? 1 : 0));
  out[8] = 0;
}

// Registro de lo que pasa después de abrir la lista de Load desde el escritorio (30 s): quién
// pregunta el resultado y qué recibe, cómo cambia el menú y quién aplica la partida. Sirve para
// encontrar la causa si la partida sigue sin aplicarse.
ULONGLONG g_watchUntil = 0;
int g_diag = 0;
bool Watching() { return g_watchUntil && GetTickCount64() < g_watchUntil && g_diag < 120; }
unsigned long long Rva(const void* p) {
  return static_cast<unsigned long long>(static_cast<const uint8_t*>(p) -
                                         reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr)));
}

int __fastcall HkResult(void* saves) {
  const void* from = _ReturnAddress();
  char before[9];
  Flags(before);
  // El aviso de la revisión de partidas ([2]) no es de la mesa: si se lo come, la mesa da la carga
  // por terminada antes de que elijas la partida y ya nadie la aplica. Se le esconde y se queda.
  const bool hide = from == g_deskPoll && (g_deskRow == 1 || g_deskRow == 2) && g_flags[2];
  if (hide) g_flags[2] = 0;
  const int r = g_origResult(saves);
  if (hide) g_flags[2] = 1;
  if (g_log && Watching()) {
    static const void* lastFrom = nullptr;
    static int lastR = 0;
    if (r != lastR || from != lastFrom) {  // lo mismo cada cuadro solo una vez
      lastR = r, lastFrom = from;
      char after[9];
      Flags(after);
      ++g_diag;
      g_log("Fixes: Load desde el atelier [registro]: resultado %d pedido desde exe+0x%llX (renglón %d; "
            "banderas %s -> %s)%s", r, Rva(from), from == g_deskPoll ? g_deskRow : -2, before, after,
            hide ? "; el aviso de la revisión de partidas se le escondió a la mesa" : "");
    }
  }
  return r;
}

// Aplicar la partida leída (solo la llaman el menú del escritorio y la ventana de carga del título).
constexpr const char* kApply =
    "40 53 48 83 EC 30 48 83 39 00 48 8B D9 75 ?? 48 89 7C 24 40 33 FF 48 89 7C 24 28 C7 44 24 20 31 00 00 00 E8";
using Apply_t = void(__fastcall*)(void* saves);
Apply_t g_origApply = nullptr;

void __fastcall HkApply(void* saves) {
  if (g_log && Watching()) {
    ++g_diag;
    g_log("Fixes: Load desde el atelier [registro]: se aplica la partida (pedido desde exe+0x%llX)", Rva(_ReturnAddress()));
  }
  g_origApply(saves);
}

bool InstallDeskLoad(LogFn log) {
  uint8_t *result = aob::FindUnique(kResult), *desk = aob::FindUnique(kDeskCheck), *poll = aob::FindUnique(kDeskPoll);
  uint8_t* flags = result ? aob::Rel32(result + 0x27, 1) : nullptr;
  // Las cuatro banderas tienen que quedar juntas, y la [5] ser la que mira el menú.
  const bool same = flags && desk && poll && aob::Rel32(result + 0x06, 1) == flags + 4 && aob::Rel32(result + 0x41, 1) == flags + 5 &&
                    aob::Rel32(result + 0x69, 1) == flags + 1 && aob::Rel32(desk + 0x0D) == flags + 5;
  if (!same) {
    if (log) log("Fixes: Load desde el atelier: no se reconoció el resultado de guardar y cargar (resultado %s, menú %s, pregunta %s); "
                 "queda como siempre", result ? "sí" : "no", desk ? "sí" : "no", poll ? "sí" : "no");
    return false;
  }
  if (MH_CreateHook(result, reinterpret_cast<void*>(&HkResult), reinterpret_cast<void**>(&g_origResult)) != MH_OK)
    return false;
  if (MH_EnableHook(result) != MH_OK) {
    MH_RemoveHook(result);
    return false;
  }
  g_flags = flags;
  g_deskPoll = poll + 0x1C;
  if (uint8_t* apply = aob::FindUnique(kApply))
    if (MH_CreateHook(apply, reinterpret_cast<void*>(&HkApply), reinterpret_cast<void**>(&g_origApply)) == MH_OK &&
        MH_EnableHook(apply) != MH_OK)
      MH_RemoveHook(apply);
  if (log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    log("Fixes: Load desde el atelier: ya no se pierde la primera carga (resultado exe+0x%llX, banderas exe+0x%llX)",
        static_cast<unsigned long long>(result - exe), static_cast<unsigned long long>(flags - exe));
  }
  return true;
}

bool __fastcall HkMode(void* mode, float dt) {
  auto* m = static_cast<uint8_t*>(mode);
  const int row = *reinterpret_cast<const int*>(m + 0x6C);
  float& clock = *reinterpret_cast<float*>(m + 0x68);
  void* fade = *reinterpret_cast<void**>(m + 0x60);
  int option = 0;
  if (row != -1 && !m[0x75] && !m[0x84] && (g_modeOption || !m[0x85]) && *reinterpret_cast<void**>(m + 0x40) && fade &&
      clock > 0 && clock < g_modeLimit && !g_fading(fade))
    option = g_modeOption ? g_modeOption(mode, row) : row;
  if (option == 2 && g_flags) g_watchUntil = GetTickCount64() + 30000, g_diag = 0;
  if (option == 1 || option == 2) {
    if (g_log && ++g_modeOpens <= 20)
      g_log("Fixes: %s desde el atelier: la lista se abre a los %.0f ms, al terminar de oscurecer (antes %.1f s fijos)",
            option == 1 ? "Save" : "Load", clock * 1000, g_modeLimit);
    clock = g_modeLimit + 0.01f;
  }
  // Con la lista ya abierta, el menú pregunta su resultado dentro de esta llamada.
  g_deskOption = 0;
  if (g_flags && row != -1 && m[0x75] && *reinterpret_cast<void**>(m + 0x40))
    g_deskOption = g_modeOption ? g_modeOption(mode, row) : row;
  g_deskRow = row;
  const bool r = g_origMode(mode, dt);
  g_deskRow = -1;
  if (g_log && Watching()) {  // cada cambio del menú: sus banderas +74..+7E, +84, renglón, +80 y si tiene lista
    static uint8_t last[24] = {};
    uint8_t now[24] = {};
    memcpy(now, m + 0x74, 11);
    now[11] = m[0x84];
    memcpy(now + 12, m + 0x6C, 4);
    memcpy(now + 16, m + 0x80, 4);
    now[20] = *reinterpret_cast<void**>(m + 0x40) != nullptr;
    if (memcmp(now, last, sizeof now)) {
      memcpy(last, now, sizeof now);
      char f[9];
      Flags(f);
      ++g_diag;
      g_log("Fixes: Load desde el atelier [registro]: menú %p: +74..7E %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X +84 %d "
            "renglón %d +80 %d lista %d opción %d (banderas %s)", mode, now[0], now[1], now[2], now[3], now[4], now[5],
            now[6], now[7], now[8], now[9], now[10], now[11], *reinterpret_cast<int*>(m + 0x6C), *reinterpret_cast<int*>(m + 0x80), now[20],
            g_deskOption, f);
    }
  }
  g_deskOption = 0;
  return r;
}

bool InstallMode(LogFn log, bool firis) {
  uint8_t *update = FindOne(firis ? kModeUpdateFiris : kModeUpdate),
          *clock = FindOne(firis ? kModeClockFiris : kModeClock), *fading = FindOne(kModeFading);
  const size_t limitAt = firis ? kModeClockLimitFiris : kModeClockLimit;
  const auto inside = [&](const uint8_t* p) { return update && p > update && p < update + 0x900; };
  if (inside(clock) && inside(fading)) {
    g_modeLimit =
        *reinterpret_cast<const float*>(clock + limitAt + 4 + *reinterpret_cast<const int32_t*>(clock + limitAt));
    if (firis)
      g_modeOption = reinterpret_cast<ModeOption_t>(clock + kModeOptionFiris + 4 +
                                                    *reinterpret_cast<const int32_t*>(clock + kModeOptionFiris));
    g_fading = reinterpret_cast<Fading_t>(fading + 0x16 + *reinterpret_cast<const int32_t*>(fading + 0x12));
  }
  if (!g_fading || !(g_modeLimit > 0 && g_modeLimit < 10)) {
    if (log) log("Fixes: Save y Load desde el atelier: no se reconoció la espera (menú %s, reloj %s, fundido %s); "
                 "queda como siempre", update ? "sí" : "no", clock ? "sí" : "no", fading ? "sí" : "no");
    return false;
  }
  if (MH_CreateHook(update, reinterpret_cast<void*>(&HkMode), reinterpret_cast<void**>(&g_origMode)) != MH_OK)
    return false;
  if (MH_EnableHook(update) != MH_OK) {
    MH_RemoveHook(update);
    return false;
  }
  if (log)
    log("Fixes: Save y Load desde el atelier: sin la espera fija de %.1f s (menú exe+0x%llX)", g_modeLimit,
        static_cast<unsigned long long>(update - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))));
  return true;
}

// ---- "NowLoading" a la fuerza (Sophie) ----
// Un hilo del juego enseña "NowLoading" si pasa 1 s sin un cuadro nuevo. Pero al
// entrar al campo desde una partida o desde el mapa del mundo, y al entrar al mapa
// del mundo, el juego la enciende él mismo y no sigue hasta que ya se ve, aunque la
// carga dure 65 ms. Aquí esas entradas siguen la regla de las demás: solo se deja al
// hilo vigilando. Es lo de FastLoader (loadingscreen.cpp).

// Forzar(pantalla).
constexpr const char* kForce =
    "48 89 5C 24 08 57 48 83 EC 20 F3 0F 10 0D ?? ?? ?? ?? 48 8B F9 48 83 C1 08 E8 ?? ?? ?? ?? 80 7F ?? 00 75 ?? "
    "0F 57 C9 48 8D 4F 08 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B D0 48 8D 4F 08 E8 ?? ?? ?? ?? B2 01 48 8D 4F 08 "
    "E8 ?? ?? ?? ?? 33 DB 38 5F ?? 75";
// Vigilar(pantalla, sí/no, empezar la cuenta de cero).
constexpr const char* kWatch =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 80 79 ?? 00 41 0F B6 F0 48 8B F9 74 ?? 84 D2 75 ?? 33 DB 38 59 ??";

// Lo mismo en Firis y en Lydie & Suelle (y con el candado de la pantalla en cada cambio).
constexpr const char* kForceLocked =
    "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 40 48 89 6C 24 48 48 89 74 24 50 48 8B F1 48 83 C1 08 "
    "E8 ?? ?? ?? ?? C7 46 ?? 00 00 00 40 48 8D 4E 08 E8 ?? ?? ?? ?? 90 33 FF 40 38 7E ?? 75";
constexpr const char* kWatchLocked =
    "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 40 48 89 74 24 48 41 0F B6 F8 48 8B F1 80 79 ?? 00 "
    "74 ?? 84 D2 0F 85 ?? ?? ?? ?? 33 DB 38 59 ??";

using Force_t = void(__fastcall*)(void* screen);
using Watch_t = void(__fastcall*)(void* screen, bool on, bool restart);
Force_t g_origForce = nullptr;
Watch_t g_watch = nullptr;
int g_forced = 0;

void __fastcall HkForce(void* screen) {
  g_watch(screen, true, true);  // si ya vigilaba, no cambia nada: la cuenta sigue
  if (g_log && ++g_forced <= 20)
    g_log("Fixes: \"NowLoading\" a la fuerza: no se enseña (sale sola si la carga pasa de 1 segundo)");
}

bool InstallForced(LogFn log, bool locked) {
  uint8_t *force = FindOne(locked ? kForceLocked : kForce), *watch = FindOne(locked ? kWatchLocked : kWatch);
  // Las dos miran las mismas banderas: vigilando y dibujando.
  const bool same = force && watch &&
                    (locked ? force[0x40] == watch[0x22] && force[0x8F] == 0x80 && force[0x90] == 0x7E &&
                                 force[0x91] == watch[0x32]
                           : force[0x20] == watch[0x11] && force[0x50] == watch[0x24]);
  if (!same) {
    if (log) log("Fixes: \"NowLoading\" a la fuerza: no se reconoció (forzar %s, vigilar %s); queda como siempre",
                 force ? "sí" : "no", watch ? "sí" : "no");
    return false;
  }
  g_watch = reinterpret_cast<Watch_t>(watch);
  if (MH_CreateHook(force, reinterpret_cast<void*>(&HkForce), reinterpret_cast<void**>(&g_origForce)) != MH_OK)
    return false;
  if (MH_EnableHook(force) != MH_OK) {
    MH_RemoveHook(force);
    return false;
  }
  if (log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    log("Fixes: \"NowLoading\" ya no sale a la fuerza (forzar exe+0x%llX, vigilar exe+0x%llX)",
        static_cast<unsigned long long>(force - exe), static_cast<unsigned long long>(watch - exe));
  }
  return true;
}

bool InstallPanel(LogFn log) {
  g_msgSetAt = FindOne(kMsgSet);
  g_msgShowAt = FindOne(kMsgShow);
  if (!g_msgSetAt || !g_msgShowAt) {
    if (log) log("Fixes: Load Game: falta el patrón del panel de mensajes (poner %s, mostrar %s)",
                 g_msgSetAt ? "sí" : "no", g_msgShowAt ? "sí" : "no");
    return false;
  }
  if (MH_CreateHook(g_msgSetAt, reinterpret_cast<void*>(&HkMsgSet), reinterpret_cast<void**>(&g_origMsgSet)) != MH_OK)
    return false;
  if (MH_CreateHook(g_msgShowAt, reinterpret_cast<void*>(&HkMsgShow), reinterpret_cast<void**>(&g_origMsgShow)) !=
      MH_OK) {
    MH_RemoveHook(g_msgSetAt);
    return false;
  }
  if (MH_EnableHook(g_msgSetAt) != MH_OK || MH_EnableHook(g_msgShowAt) != MH_OK) {
    MH_RemoveHook(g_msgSetAt);
    MH_RemoveHook(g_msgShowAt);
    return false;
  }
  if (log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    log("Fixes: Load Game: panel de mensajes de la lista (poner exe+0x%llX, mostrar exe+0x%llX)",
        static_cast<unsigned long long>(g_msgSetAt - exe), static_cast<unsigned long long>(g_msgShowAt - exe));
  }
  return true;
}

float Timer(void* title) { return *reinterpret_cast<float*>(static_cast<uint8_t*>(title) + g_timerOff); }

// Después de cada cuadro del estado 5: qué ventana tiene el título. Cuando el juego
// la cierra (la lista ya leyó las partidas), queda en el log cuánto se escondió.
void TrackWindow(void* title) {
  void* now = *reinterpret_cast<void**>(static_cast<uint8_t*>(title) + g_windowOff);
  if (g_window && !now && g_log)
    g_log("Fixes: Load Game: lista lista a los %.0f ms; \"Please wait\" no se dibujó en %d cuadros", g_now() - g_state5,
          g_hidden);
  g_window = now;
  if (now) {
    const int phase = *reinterpret_cast<const int*>(static_cast<uint8_t*>(now) + g_phaseOff);
    Flow(phase == 0 || phase == 1);
  } else {
    Flow(g_skipping);  // antes de crear la ventana: sí; ya cerrada: no
  }
}

int64_t __fastcall HkLoadWindow(void* title, float dt) {
  const float timer = Timer(title);
  if (timer == 0.0f) {  // primer cuadro del estado 5 (al entrar, el juego pone el reloj en 0)
    g_skipping = true;
    g_skipped = 0;
    g_hidden = 0;
    g_state5 = g_now();
  }
  if (g_skipping) {
    ++g_skipped;
    const int64_t r = g_origLoadWindow(title, dt > kNoWait ? dt : kNoWait);
    TrackWindow(title);
    return r;
  }
  const int64_t r = g_origLoadWindow(title, dt);
  TrackWindow(title);
  return r;
}

int64_t __fastcall HkOpenList(void* list, void* owner) {
  if (g_skipping) {
    g_skipping = false;
    if (g_log)
      g_log("Fixes: Load Game: empieza a leer las partidas a los %.0f ms (antes 800 ms fijos; %d cuadros adelantados)",
            g_now() - g_state5, g_skipped);
  }
  return g_origOpenList(list, owner);
}

bool __fastcall HkDraw(void* window, void* device) {
  // La ventana de Load Game no se dibuja mientras solo espera: fase 0 (el reloj)
  // y fase 1 (leyendo las partidas, hasta que la lista está lista). Si la lectura
  // falla, la ventana pasa a otra fase con su mensaje y se dibuja como siempre.
  if (window && window == g_window) {
    const int phase = *reinterpret_cast<const int*>(static_cast<uint8_t*>(window) + g_phaseOff);
    if (phase == 0 || phase == 1) {
      ++g_hidden;
      return false;
    }
  }
  return g_origDraw(window, device);
}

template <typename T>
bool Hook(uint8_t* at, T* to, T** orig) {
  if (MH_CreateHook(at, reinterpret_cast<void*>(to), reinterpret_cast<void**>(orig)) != MH_OK) return false;
  return true;
}

}  // namespace

bool Find(LogFn log) {
  uint8_t* press = FindOne(kPress);
  uint8_t* openList = FindOne(kOpenList);
  uint8_t* draw = FindOne(kDrawWindow);
  uint8_t* loadWindow = nullptr;
  int windows = 0;
  for (uint8_t* p : FindEvery(kLoadWindow)) {
    if (!aob::FindIn(p + 0xD0, 0x20, "45 33 C0 48 8B CE E8")) continue;
    ++windows;
    loadWindow = p;
  }
  if (!press || !openList || !draw || windows != 1) {
    if (log)
      log("Fixes: Load Game: falta un patrón (reloj %s, estado 5 %d, abrir lista %s, ventana %s)", press ? "sí" : "no",
          windows, openList ? "sí" : "no", draw ? "sí" : "no");
    return false;
  }
  // El estado 5 usa el mismo reloj que el estado 3 (el de "presiona un botón").
  const uint32_t timer = *reinterpret_cast<const uint32_t*>(press + 0x0A);
  bool sameTimer = false;
  for (const uint8_t* q = loadWindow; q < loadWindow + 0x200 && !sameTimer; ++q)
    sameTimer = *reinterpret_cast<const uint32_t*>(q) == timer;
  if (!sameTimer) {
    if (log) log("Fixes: Load Game: el estado 5 no usa el reloj +0x%X", timer);
    return false;
  }
  // La ventana: mov rcx,[rbx+disp32] en +0x12; su actualización: call en +0x21, que
  // empieza leyendo la fase (mov eax,[rcx+disp8] en +0x12).
  if (loadWindow[0x12] != 0x48 || loadWindow[0x13] != 0x8B || loadWindow[0x14] != 0x89 || loadWindow[0x21] != 0xE8) {
    if (log) log("Fixes: Load Game: no se reconoció la ventana del estado 5");
    return false;
  }
  const uint32_t windowOff = *reinterpret_cast<const uint32_t*>(loadWindow + 0x15);
  const uint8_t* update = loadWindow + 0x26 + *reinterpret_cast<const int32_t*>(loadWindow + 0x22);
  if (update[0x12] != 0x8B || update[0x13] != 0x41 || update[0x15] != 0x48 || update[0x16] != 0x8B ||
      update[0x17] != 0xD9) {
    if (log) log("Fixes: Load Game: no se reconoció la fase de la ventana de carga");
    return false;
  }
  g_windowOff = windowOff;
  g_phaseOff = update[0x14];
  g_timerOff = timer;
  g_loadWindowAt = loadWindow;
  g_openListAt = openList;
  g_drawAt = draw;
  return true;
}

bool Install(LogFn log, NowFn now) {
  if (!g_loadWindowAt) return false;
  g_log = log;
  g_now = now;
  if (!Hook(g_loadWindowAt, &HkLoadWindow, &g_origLoadWindow) ||
      !Hook(g_openListAt, &HkOpenList, &g_origOpenList) || !Hook(g_drawAt, &HkDraw, &g_origDraw)) {
    for (uint8_t* at : {g_loadWindowAt, g_openListAt, g_drawAt}) MH_RemoveHook(at);
    return false;
  }
  for (uint8_t* at : {g_loadWindowAt, g_openListAt, g_drawAt})
    if (MH_EnableHook(at) != MH_OK) {
      for (uint8_t* u : {g_loadWindowAt, g_openListAt, g_drawAt}) MH_RemoveHook(u);
      return false;
    }
  InstallBoxes(log);
  InstallListClear(log);
  if (InstallPanel(log)) g_listWait = InstallListWait(log);
  if (g_listWait) InstallLoadWait(log);
  InstallMode(log, false);
  InstallForced(log, false);
  if (g_log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    g_log("Fixes: Load Game sin espera fija (estado 5 exe+0x%llX, abrir lista exe+0x%llX, ventana exe+0x%llX, "
          "reloj +0x%X, ventana +0x%X, fase +0x%X)",
          static_cast<unsigned long long>(g_loadWindowAt - exe),
          static_cast<unsigned long long>(g_openListAt - exe), static_cast<unsigned long long>(g_drawAt - exe),
          g_timerOff, g_windowOff, g_phaseOff);
  }
  return true;
}

// Firis y Lydie & Suelle: la misma ventana de carga, con la misma espera fija de
// 0.5 s antes de leer las partidas (comprobado en los exes de los tres juegos).
// Aquí el título es otro código, así que el arreglo va en la ventana misma: en
// modo "cargar" (+0x30 = 0), la fase 0 (el reloj de 0.5 s) se acaba en el primer
// cuadro y ni la fase 0 ni la 1 (leyendo partidas) se dibujan. Los otros modos y
// los mensajes de error quedan como siempre.
namespace {

// Actualizar la ventana de carga: fase +0x2C, reloj +0x28 contra 0.5 s, modo +0x30.
constexpr const char* kWinUpdate =
    "48 89 5C 24 08 48 89 74 24 10 57 48 81 EC 80 00 00 00 8B 41 2C 48 8B D9 0F 29 74 24 70 0F 28 F1 "
    "85 C0 75 ?? 0F 28 C1 F3 0F 58 41 28 0F 2F 05 ?? ?? ?? ?? F3 0F 11 41 28 76 ?? 38 41 30";
constexpr int kPhase = 0x2C, kMode = 0x30;

uint8_t *g_winUpdateAt = nullptr, *g_winDrawAt = nullptr;
Update_t g_origWinUpdate = nullptr;
DrawWindow_t g_origWinDraw = nullptr;
int g_winHidden = 0;
bool g_winLogged = false;

int Phase(void* w) { return *reinterpret_cast<const int*>(static_cast<uint8_t*>(w) + kPhase); }
bool LoadMode(void* w) { return *(static_cast<uint8_t*>(w) + kMode) == 0; }

int64_t __fastcall HkWinUpdate(void* w, float dt) {
  if (w && LoadMode(w) && Phase(w) == 0) {
    if (!g_winLogged && g_log) {
      g_winLogged = true;
      g_log("Fixes: Load Game: sin los 0.5 s fijos de \"Please wait\"");
    }
    const int64_t r0 = g_origWinUpdate(w, dt > kNoWait ? dt : kNoWait);
    Flow(Phase(w) == 0 || Phase(w) == 1);
    return r0;
  }
  const bool was = w && LoadMode(w) && Phase(w) == 1;
  const int64_t r = g_origWinUpdate(w, dt);
  if (w && LoadMode(w)) Flow(Phase(w) == 0 || Phase(w) == 1);
  if (was && w && Phase(w) != 1 && g_log) {
    g_log("Fixes: Load Game: partidas leídas; \"Please wait\" no se dibujó en %d cuadros", g_winHidden);
    g_winHidden = 0;
  }
  return r;
}

bool __fastcall HkWinDraw(void* w, void* device) {
  if (w && LoadMode(w)) {
    const int phase = Phase(w);
    if (phase == 0 || phase == 1) {
      ++g_winHidden;
      return false;
    }
  }
  return g_origWinDraw(w, device);
}

}  // namespace

bool InstallFirisWaits(LogFn log) {
  g_log = log;
  const bool mode = InstallMode(log, true) && InstallDeskLoad(log);
  return InstallForced(log, true) && mode;
}

bool InstallLydieWaits(LogFn log) {
  g_log = log;
  return InstallForced(log, true);
}

bool InstallWindowOnly(LogFn log) {
  g_log = log;
  g_winUpdateAt = FindOne(kWinUpdate);
  g_winDrawAt = FindOne(kDrawWindow);
  if (!g_winUpdateAt || !g_winDrawAt) {
    if (log)
      log("Fixes: Load Game: falta un patrón (ventana %s, dibujo %s)", g_winUpdateAt ? "sí" : "no",
          g_winDrawAt ? "sí" : "no");
    return false;
  }
  if (!Hook(g_winUpdateAt, &HkWinUpdate, &g_origWinUpdate) || !Hook(g_winDrawAt, &HkWinDraw, &g_origWinDraw)) {
    MH_RemoveHook(g_winUpdateAt);
    MH_RemoveHook(g_winDrawAt);
    return false;
  }
  if (MH_EnableHook(g_winUpdateAt) != MH_OK || MH_EnableHook(g_winDrawAt) != MH_OK) {
    MH_RemoveHook(g_winUpdateAt);
    MH_RemoveHook(g_winDrawAt);
    return false;
  }
  InstallBoxes(log);
  if (log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    log("Fixes: Load Game sin espera fija (ventana exe+0x%llX, dibujo exe+0x%llX)",
        static_cast<unsigned long long>(g_winUpdateAt - exe), static_cast<unsigned long long>(g_winDrawAt - exe));
  }
  return true;
}

}  // namespace loadwait
