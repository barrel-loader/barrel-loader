// AutoLoadLastSave en Atelier Sophie DX: la misma idea que en Firis (ver
// autoload.cpp), con otro título y otra forma de leer las partidas.
//
// El título (Title, 17 estados en [title+0x818]) también nace en negro:
//   2  lanza el video del opening
//   3  "presiona un botón": al entrar aclara la pantalla y pone música y voz
//   4  el menú
//   5  a los 0.3 s crea la ventana de carga; 0.5 s después esta abre la lista de
//      partidas y luego pregunta cada cuadro en qué quedó
//   9  volver al menú: aclara la pantalla y pone la música
// FastLoader, al entrar al 3, deja el cursor en "Cargar partida" y pasa directo
// al 5 con la pantalla negra, sin esas dos esperas.
//
// La lista es otro modo de juego encima del título, y trabaja con un objeto de la
// ventana (CSaveLoadWin). Al elegir una partida pone su slot en [objeto+0x18] y
// llama UserLoad(objeto): un hilo lee el archivo, lo descomprime en el búfer que
// preparó el título y deja el resultado en banderas globales. La lista, además,
// deja su aviso de "cargando" un segundo como mínimo. Aquí, en el momento de
// abrir la lista, se pone el slot y se llama UserLoad con ese mismo objeto; la
// ventana lee el resultado igual que si se hubiera elegido a mano.
//
// Nunca escribe partidas. Si algo no cuadra o la lectura falla, sale el título
// normal.
#include <windows.h>

#include <MinHook.h>

#include "aob.h"
#include "common.h"

namespace fl::autoload::sophie {
namespace {

constexpr int kMenuLoadGame = 1;           // opción "Cargar partida" del menú
constexpr unsigned kFadeFromBlack = 3;     // modo de fade: de negro a la imagen
constexpr int kPollOpened = 1;             // resultado de la ventana de carga: partida abierta
constexpr float kNoWait = 1.0f;            // segundos que se le cuentan al estado 5 para que no espere
constexpr double kLeaveTimeoutMs = 20000;  // tiempo máximo para que el juego salga del título

template <typename T>
T& At(void* base, uint32_t off) {
  return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + off);
}
uint32_t U32(const uint8_t* p) { return *reinterpret_cast<const uint32_t*>(p); }

// ---- registro --------------------------------------------------------------

using Slot_t = int64_t(__fastcall*)(void* list);
uint8_t* g_load = nullptr;  // UserLoad
Slot_t g_origUserLoad = nullptr;
Slot_t g_origUserSave = nullptr;
volatile uint8_t* g_busy = nullptr;  // bandera global: el hilo sigue leyendo
uint32_t g_slotOff = 0;

int64_t __fastcall UserLoad(void* list) {
  const int slot = At<int>(list, g_slotOff);
  LOG("FastLoader: el juego carga el slot %d (anotado como última partida)", slot);
  Record(slot, L"Load");
  return g_origUserLoad(list);
}

int64_t __fastcall UserSave(void* list) {
  const int slot = At<int>(list, g_slotOff);
  LOG("FastLoader: el juego guarda en el slot %d (anotado como última partida)", slot);
  Record(slot, L"Save");
  return g_origUserSave(list);
}

// ---- cargada automática ----------------------------------------------------

enum class Phase {
  Idle,     // esperando al título
  Hidden,   // título saltado; leyendo y abriendo la partida con la pantalla negra
  Loaded,   // partida abierta; el juego está saliendo del título
  Done,
};
Phase g_phase = Phase::Idle;
int g_target = -1;
void* g_title = nullptr;
bool g_reading = false;
double g_readAt = 0;
double g_loadedAt = 0;
double g_blockMenuUntil = 0;

using TitleUpdate_t = int64_t(__fastcall*)(void* title, float dt);
using TitleEnter_t = void(__fastcall*)(void* title);
using SetupMenu_t = void(__fastcall*)(void* title, int cursor);
using ChangeState_t = void(__fastcall*)(void* stateMachine, unsigned state);
using Fade_t = void(__fastcall*)(void* fade, unsigned mode, float seconds);
using OpenList_t = int64_t(__fastcall*)(void* list, void* owner);
using Poll_t = int(__fastcall*)(void* loader);
using DrawWindow_t = bool(__fastcall*)(void* window, void* device);

TitleEnter_t g_origEnterPress = nullptr;   // estado 3, al entrar
TitleUpdate_t g_origPress = nullptr;       // estado 3
TitleUpdate_t g_origMenu = nullptr;        // estado 4
TitleUpdate_t g_origLoadWindow = nullptr;  // estado 5
TitleEnter_t g_origEnterReturn = nullptr;  // estado 9, al entrar
OpenList_t g_origOpenList = nullptr;
Poll_t g_origPoll = nullptr;
DrawWindow_t g_origDrawWindow = nullptr;
SetupMenu_t g_setupMenu = nullptr;
ChangeState_t g_changeState = nullptr;
Fade_t g_fade = nullptr;
const float* g_fadeSeconds = nullptr;
uint32_t g_cursorOff = 0, g_smOff = 0, g_hasSavesOff = 0, g_fadeOff = 0;
unsigned g_loadWindowState = 0;

void Finish(const char* why) {
  if (g_phase != Phase::Done) LOG("FastLoader: cargada automática terminada: %s", why);
  g_phase = Phase::Done;
}

// Hace visible el título (el mismo fade que usa el juego al llegar a él).
void ShowTitle() {
  if (g_title) g_fade(At<void*>(g_title, g_fadeOff), kFadeFromBlack, *g_fadeSeconds);
}

// ¿Cargar la última partida en este título? Deja el slot en g_target; si no
// toca cargar, anota por qué y ya no se intenta.
bool WantAutoload(void* title) {
  if (GetAsyncKeyState(VK_CONTROL) & 0x8000) {
    Finish("Ctrl apretado, esta vez no se carga nada");
  } else if (!At<uint8_t>(title, g_hasSavesOff)) {
    Finish("no hay partidas guardadas");
  } else if ((g_target = PickSlot()) < 0) {
    Finish("no hay ninguna partida que cargar");
  } else if (!CanReadSlot(g_target)) {
    // Con un archivo que no se deja abrir, la lectura de Sophie truena.
    LOG("FastLoader: el archivo del slot %d está vacío o lo tiene ocupado otro programa", g_target);
    Finish("la partida no se puede leer ahora");
  } else {
    return true;
  }
  return false;
}

// Estado 3 del título, al entrar: fade a la imagen, música, voz.
void __fastcall EnterPress(void* title) {
  if (g_phase == Phase::Loaded) Finish("listo");  // el juego ya había salido de aquel título; este es otro
  g_blockMenuUntil = 0;
  if (g_phase == Phase::Idle && WantAutoload(title)) {
    // Deja el menú listo en "Cargar partida" (por si hay que volver a él) y
    // pasa al estado que abre la ventana de carga, sin mostrar nada.
    g_setupMenu(title, kMenuLoadGame);
    if (At<int>(title, g_cursorOff) == kMenuLoadGame) {
      g_title = title;
      g_phase = Phase::Hidden;
      LOG("FastLoader: título saltado; cargando el slot %d", g_target);
      g_changeState(At<void*>(title, g_smOff), g_loadWindowState);
      return;
    }
    Finish("el menú no tiene \"Cargar partida\", se deja normal");
  }
  g_origEnterPress(title);
}

// Estado 3 del título: espera un botón. Mientras se carga, no se toca.
int64_t __fastcall Press(void* title, float dt) {
  if (g_phase == Phase::Hidden && title == g_title) return 0;
  return g_origPress(title, dt);
}

// Estado 5 del título: crea la ventana de carga y la actualiza. Sus dos esperas
// son para que se vea el fade del menú; con la pantalla ya en negro, sobran.
int64_t __fastcall LoadWindow(void* title, float dt) {
  const bool waiting = g_phase == Phase::Hidden && title == g_title && !g_reading;
  return g_origLoadWindow(title, waiting ? kNoWait : dt);
}

// La ventana de carga dibuja su aviso encima del negro: mientras se lee, nada.
bool __fastcall DrawWindow(void* window, void* device) {
  if (g_phase == Phase::Hidden) return false;
  return g_origDrawWindow(window, device);
}

// La ventana de carga va a abrir la lista de partidas: en su lugar se lee el
// slot directo. El búfer ya quedó preparado, el mismo que usaría la lista.
int64_t __fastcall OpenList(void* list, void* owner) {
  if (g_phase != Phase::Hidden || g_reading) return g_origOpenList(list, owner);
  At<int>(list, g_slotOff) = g_target;
  g_reading = true;
  g_readAt = g_api->NowMs();
  g_origUserLoad(list);
  return 0;
}

// La ventana de carga consulta esto cada cuadro; al ver la lectura buena, abre
// la partida ahí mismo y arranca el juego.
int __fastcall Poll(void* loader) {
  const bool ours = g_phase == Phase::Hidden && g_reading;
  if (ours && *g_busy) return 0;  // la lista tampoco sigue hasta que el hilo termina
  const int r = g_origPoll(loader);
  if (!ours || !r) return r;
  const double now = g_api->NowMs();
  if (r == kPollOpened) {
    g_phase = Phase::Loaded;
    g_loadedAt = now;
    LOG("FastLoader: slot %d leído y abierto en %.0f ms, entrando al juego (%.0f ms desde el arranque)", g_target,
        now - g_readAt, now);
  } else if (r < 0) {
    LOG("FastLoader: el juego no pudo abrir el slot %d (error %d)", g_target, r);
    Finish("la partida no se pudo abrir, se muestra el título");
    ShowTitle();  // para que se vea el aviso de error del juego
  } else {
    // La ventana se cierra sola y el estado 9 enseña el título.
    LOG("FastLoader: no se pudo leer el slot %d", g_target);
    Finish("la lectura falló, se muestra el título");
  }
  return r;
}

// Estado 9 del título, al entrar: fade a la imagen y música. Tras una carga
// buena el juego ya está saliendo del título, así que no se hace.
void __fastcall EnterReturn(void* title) {
  if (g_phase == Phase::Loaded && title == g_title && g_api->NowMs() - g_loadedAt < kLeaveTimeoutMs) {
    g_blockMenuUntil = g_loadedAt + kLeaveTimeoutMs;
    Finish("listo");
    return;
  }
  // La ventana se cerró sin que se supiera el resultado: soltar el título.
  if (g_phase == Phase::Hidden) Finish("la ventana de carga se cerró sin abrir la partida, se muestra el título");
  g_origEnterReturn(title);
}

// Estado 4 del título (menú). Mientras el juego sale del título no acepta
// botones; si por algo no sale, se muestra el título normal.
int64_t __fastcall Menu(void* title, float dt) {
  if (title == g_title && g_blockMenuUntil > 0) {
    if (g_api->NowMs() < g_blockMenuUntil) return 0;
    g_blockMenuUntil = 0;
    LOG("FastLoader: el juego no salió del título tras cargar; se muestra el menú");
    ShowTitle();
  }
  return g_origMenu(title, dt);
}

// El estado 6 abre la misma ventana para otra lista: de los dos, el que la crea
// con tipo 0 (xor r8d,r8d / mov rcx,rsi / call).
uint8_t* FindLoadWindow() {
  uint8_t* found = nullptr;
  for (uint8_t* p : aob::FindAll(
           "48 89 5C 24 10 57 48 83 EC 40 48 8B D9 0F 29 74 24 30 48 8B 89 ?? ?? ?? ?? 0F 28 F1 48 85 C9 74 ?? "
           "E8 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B BB ?? ?? ?? ?? 48 85 FF 74 ?? 48 8B CF E8 ?? ?? ?? ?? "
           "BA 38 00 00 00 48 8B CF E8 ?? ?? ?? ?? 33 FF 48 89 BB ?? ?? ?? ?? 48 8B 8B ?? ?? ?? ?? BA 09 00 00 00 E8")) {
    if (!aob::FindIn(p + 0xD0, 0x20, "45 33 C0 48 8B CE E8")) continue;
    if (found) return nullptr;
    found = p;
  }
  return found;
}

}  // namespace

void InstallTracking() {
  // UserLoad(objeto): ocupado = 1; [app+6A] = 1; leído = 0; falló = 0; si había un
  // hilo lo espera y lo suelta; crea "SaveLoadSteam_ExecuteUserLoad" y lo arranca.
  uint8_t* load = aob::FindUnique(
      "48 89 5C 24 08 57 48 83 EC 40 48 8B 05 ?? ?? ?? ?? 48 8B F9 C6 05 ?? ?? ?? ?? 01 C6 40 ?? 01 "
      "C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 48 8B 49 08 48 85 C9 74 05 E8 ?? ?? ?? ?? 48 8D 4F 08 E8 ?? ?? ?? ?? "
      "48 8B 0D ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 48 89 44 24 30 48 8D 15");
  // UserSave(objeto): igual, con una bandera más.
  uint8_t* save = aob::FindUnique(
      "48 89 5C 24 08 57 48 83 EC 40 48 8B 05 ?? ?? ?? ?? 48 8B F9 C6 05 ?? ?? ?? ?? 01 C6 40 ?? 01 "
      "C6 05 ?? ?? ?? ?? 01 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 48 8B 49 08 48 85 C9 74 05 E8 ?? ?? ?? ?? "
      "48 8D 4F 08 E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 48 89 44 24 30 48 8D 15");
  // El slot, en el hilo de cada una: Load@PlatformSteam(slot, búfer, tamaño) y Save(…).
  const uint8_t* loadSlot =
      load ? aob::FindIn(aob::Rel32(load + 0x5A), 0x90, "8B 53 ?? 41 B9 ?? ?? ?? 00 4C 8B C6 40 88 7C 24 20") : nullptr;
  const uint8_t* saveSlot = save ? aob::FindIn(aob::Rel32(save + 0x61), 0x100, "8B 55 ?? 88 5C 24 28 4C 8B 01") : nullptr;
  if (!loadSlot || !saveSlot || loadSlot[2] != saveSlot[2] || loadSlot[2] > 0x3C) {
    LOG("FastLoader: no se encontró UserLoad (%p/%p) / UserSave (%p/%p); no se puede anotar la última partida", load,
        loadSlot, save, saveSlot);
    return;
  }
  g_slotOff = loadSlot[2];
  g_busy = aob::Rel32(load + 0x16, 1);
  const bool a = Hook(load, reinterpret_cast<void*>(&UserLoad), reinterpret_cast<void**>(&g_origUserLoad), "UserLoad");
  const bool b = Hook(save, reinterpret_cast<void*>(&UserSave), reinterpret_cast<void**>(&g_origUserSave), "UserSave");
  if (a) g_load = load;
  if (a && b)
    LOG("FastLoader: registro de la última partida activo (Sophie: UserLoad exe+0x%llX, UserSave exe+0x%llX, slot "
        "+0x%X)",
        static_cast<unsigned long long>(Rva(load)), static_cast<unsigned long long>(Rva(save)), g_slotOff);
}

void Install() {
  // Título, estado 3: suma dt al temporizador y revisa los botones; al apretar:
  //   setupMenu(this, [this+cursor]); playSe(0x10F); cambiar al estado 4.
  uint8_t* press = aob::FindUnique(
      "40 53 48 83 EC 20 F3 0F 58 89 ?? ?? ?? ?? 48 8B D9 4C 8D 05 ?? ?? ?? ?? BA 01 00 00 00 "
      "F3 0F 11 89 ?? ?? ?? ?? 33 C9 E8");
  uint8_t* pressTail =
      press ? aob::FindIn(press, 0x140,
                          "8B 93 ?? ?? ?? ?? 48 8B CB E8 ?? ?? ?? ?? B9 0F 01 00 00 E8 ?? ?? ?? ?? 48 8B 8B ?? ?? ?? ?? "
                          "BA 04 00 00 00 89 83 ?? ?? ?? ?? E8")
            : nullptr;
  // Título, entrada al estado 3: textos, temporizador = 0, cursor = (hay
  // partidas) ? 1 : 0, y si no se viene del menú: fade(modo 3, 0.3 s), música…
  uint8_t* enterPress = aob::FindUnique(
      "48 89 5C 24 08 57 48 83 EC 30 48 8B D9 B2 01 48 8B 89 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 8B ?? ?? ?? ?? 33 D2 "
      "E8 ?? ?? ?? ?? 33 FF 8B C7 89 BB ?? ?? ?? ?? 38 83 ?? ?? ?? ?? 0F 95 C0 89 83 ?? ?? ?? ?? 48 8B 83 ?? ?? ?? ?? "
      "83 B8 ?? ?? ?? ?? 04 74 ?? F3 0F 10 15 ?? ?? ?? ?? 8D 57 03 48 8B 8B ?? ?? ?? ?? E8");
  // Título, estado 4 (menú).
  uint8_t* menu = aob::FindUnique(
      "40 56 48 83 EC 20 F3 0F 10 91 ?? ?? ?? ?? 0F 57 C0 0F 2F D0 48 8B F1 76 ?? 48 81 C1 ?? ?? ?? ?? E8 ?? ?? ?? ?? "
      "48 8B 96 ?? ?? ?? ?? 48 8B CE 8B 86");
  // Título, entrada al estado 9 (volver al menú): según el cursor, fade y música.
  uint8_t* enterReturn = aob::FindUnique(
      "40 53 48 83 EC 30 8B 81 ?? ?? ?? ?? 48 8B D9 85 C0 0F 8E ?? ?? ?? ?? 83 F8 03 7E ?? 83 F8 05 0F 8F ?? ?? ?? ?? "
      "F3 0F 10 15 ?? ?? ?? ?? BA 03 00 00 00 48 8B 89 ?? ?? ?? ?? E8");
  // Título, al decidir "Cargar partida" en el menú: cambiar al estado 5.
  uint8_t* decide = aob::FindUnique(
      "48 8B 8B ?? ?? ?? ?? BA 05 00 00 00 48 89 B4 24 78 02 00 00 E8 ?? ?? ?? ?? 33 FF C7 84 24 70 02 00 00 01 00 00 00 "
      "C7 84 24 74 02 00 00 03 00 00 00");
  uint8_t* loadWindow = FindLoadWindow();
  // Ventana de carga -> abrir la lista: ocupado = 1; [app+6A] = 1; leído = 0;
  // falló = 0; pone el modo de juego de la lista encima del título.
  uint8_t* openList = aob::FindUnique(
      "48 89 5C 24 08 57 48 81 EC 40 01 00 00 48 8B 05 ?? ?? ?? ?? 48 8B D9 C6 05 ?? ?? ?? ?? 01 48 8D 4C 24 20 "
      "48 8B FA C6 40 ?? 01 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 E8");
  // Resultado de la ventana de carga: 5, 2, 4…; si la bandera de lectura está
  // puesta, la borra y abre la partida.
  uint8_t* poll = aob::FindUnique(
      "48 83 EC 28 80 3D ?? ?? ?? ?? 00 74 ?? C6 05 ?? ?? ?? ?? 00 B8 05 00 00 00 C6 05 ?? ?? ?? ?? 00 48 83 C4 28 C3 "
      "80 3D ?? ?? ?? ?? 00 74 ?? C6 05 ?? ?? ?? ?? 00 B8 02 00 00 00");
  uint8_t* pollOpen =
      poll ? aob::FindIn(poll, 0x90, "80 3D ?? ?? ?? ?? 00 74 ?? 33 D2 C6 05 ?? ?? ?? ?? 00 E8 ?? ?? ?? ?? 85 C0 78")
           : nullptr;
  uint8_t* drawWindow = aob::FindUnique(
      "40 53 48 83 EC 20 48 8B D9 48 85 D2 74 1B 48 8B 49 10 E8 ?? ?? ?? ?? 48 8B 4B 20 E8 ?? ?? ?? ?? "
      "48 8B 4B 18 E8 ?? ?? ?? ?? 32 C0 48 83 C4 20 5B C3");
  if (!press || !pressTail || !enterPress || !menu || !enterReturn || !decide || !loadWindow || !openList || !poll ||
      !pollOpen || !drawWindow || !g_load) {
    LOG("FastLoader: AutoLoadLastSave (Sophie): falta algún patrón (press=%p/%p enter=%p menu=%p return=%p decide=%p "
        "window=%p list=%p poll=%p/%p draw=%p userLoad=%p), se deja el título normal",
        press, pressTail, enterPress, menu, enterReturn, decide, loadWindow, openList, poll, pollOpen, drawWindow,
        g_load);
    return;
  }

  g_cursorOff = U32(pressTail + 0x02);
  g_setupMenu = reinterpret_cast<SetupMenu_t>(aob::Rel32(pressTail + 0x0A));
  g_smOff = U32(pressTail + 0x1B);
  g_changeState = reinterpret_cast<ChangeState_t>(aob::Rel32(pressTail + 0x2B));
  g_hasSavesOff = U32(enterPress + 0x35);
  g_fadeSeconds = reinterpret_cast<const float*>(aob::Rel32(enterPress + 0x56));
  g_fadeOff = U32(enterPress + 0x60);
  g_fade = reinterpret_cast<Fade_t>(aob::Rel32(enterPress + 0x65));
  g_loadWindowState = U32(decide + 0x08);
  const uint32_t timerOff = U32(enterPress + 0x2F);
  const uint8_t* change = reinterpret_cast<uint8_t*>(g_changeState);

  const bool ok =
      // cursor, temporizador y máquina de estados, siempre en el mismo lugar
      U32(enterPress + 0x3E) == g_cursorOff && U32(enterReturn + 0x08) == g_cursorOff &&
      U32(press + 0x0A) == timerOff && U32(loadWindow + 0x91) == timerOff &&
      U32(enterPress + 0x45) == g_smOff && U32(loadWindow + 0x5B) == g_smOff && U32(decide + 0x03) == g_smOff &&
      aob::Rel32(loadWindow + 0x65) == change && aob::Rel32(decide + 0x15) == change &&
      // el mismo fade
      U32(enterReturn + 0x35) == g_fadeOff &&
      aob::Rel32(enterReturn + 0x3A) == reinterpret_cast<uint8_t*>(g_fade) &&
      *g_fadeSeconds > 0.0f && *g_fadeSeconds < 5.0f &&
      // las banderas de la lectura: ocupado, leído y falló, iguales en la lista, en UserLoad y en la consulta
      aob::Rel32(openList + 0x19, 1) == g_busy &&
      aob::Rel32(openList + 0x2C, 1) == aob::Rel32(g_load + 0x21, 1) &&
      aob::Rel32(openList + 0x33, 1) == aob::Rel32(g_load + 0x28, 1) &&
      aob::Rel32(pollOpen + 0x02, 1) == aob::Rel32(g_load + 0x21, 1);
  if (!ok) {
    LOG("FastLoader: AutoLoadLastSave (Sophie): el título o la ventana de carga no tienen la forma esperada, se deja "
        "normal");
    return;
  }

  struct H {
    void* target;
    void* detour;
    void** orig;
    const char* what;
  } hooks[] = {
      {enterPress, reinterpret_cast<void*>(&EnterPress), reinterpret_cast<void**>(&g_origEnterPress),
       "Title (entrar a presiona un botón)"},
      {press, reinterpret_cast<void*>(&Press), reinterpret_cast<void**>(&g_origPress), "Title (presiona un botón)"},
      {menu, reinterpret_cast<void*>(&Menu), reinterpret_cast<void**>(&g_origMenu), "Title (menú)"},
      {enterReturn, reinterpret_cast<void*>(&EnterReturn), reinterpret_cast<void**>(&g_origEnterReturn),
       "Title (volver al menú)"},
      {loadWindow, reinterpret_cast<void*>(&LoadWindow), reinterpret_cast<void**>(&g_origLoadWindow),
       "Title (ventana de carga)"},
      {openList, reinterpret_cast<void*>(&OpenList), reinterpret_cast<void**>(&g_origOpenList),
       "ventana de carga (abrir lista)"},
      {poll, reinterpret_cast<void*>(&Poll), reinterpret_cast<void**>(&g_origPoll), "ventana de carga (resultado)"},
      {drawWindow, reinterpret_cast<void*>(&DrawWindow), reinterpret_cast<void**>(&g_origDrawWindow),
       "ventana de carga (dibujar)"},
  };
  for (const H& h : hooks) {
    if (!Hook(h.target, h.detour, h.orig, h.what)) {
      // Si quedó a medias, mejor desactivar todo lo que sí se enganchó.
      for (const H& u : hooks) MH_DisableHook(u.target);
      g_phase = Phase::Done;
      return;
    }
  }
  LOG("FastLoader: AutoLoadLastSave activo (Sophie: título exe+0x%llX, ventana de carga exe+0x%llX)",
      static_cast<unsigned long long>(Rva(enterPress)), static_cast<unsigned long long>(Rva(openList)));
}

}  // namespace fl::autoload::sophie
