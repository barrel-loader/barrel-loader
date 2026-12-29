// AutoLoadLastSave — entrar directo a la última partida, sin ver el título.
//
// Nunca escribe partidas: lee el slot con la misma función del juego que usa
// la lista de "Cargar partida" (UserLoad, PlatformSteam), solo que sin abrir
// la lista. Si algo no cuadra, el título aparece normal.
//
// 1) Registro: se enganchan UserLoad(ctx, slot) y UserSave(ctx, slot) y se
//    anota el slot en FastLoader_LastSave.ini junto al exe.
// 2) El título (Title, máquina de 18 estados en [title+0x870]) nace con la
//    pantalla en negro (fade en modo 2, "a negro", en [title+0x860]):
//      0..3  SYSTEMDATA y recursos; la pantalla sigue negra.
//      4     "presiona un botón". Al entrar hace el fade a la imagen (modo 3)
//            y pone la música y la voz del título.
//      6     a los 0.3 s abre la ventana de carga, que a los 0.5 s abre la
//            lista de partidas y espera el resultado. Si la partida se abrió,
//            el juego arranca y el título pasa al estado 10.
//      10    volver al menú: fade a la imagen y música (si no hay).
//    FastLoader, al entrar al estado 4, no hace nada de eso: deja el cursor
//    en "Cargar partida" y pasa directo al estado 6, con la pantalla negra.
// 3) Cuando la ventana de carga va a abrir la lista, FastLoader en su lugar
//    llama UserLoad(slot) directamente (lectura síncrona; el juego marca en
//    una bandera global si salió bien). La ventana lee ese resultado igual
//    que si hubieras elegido el slot en la lista, y el juego abre la partida.
// 4) Si se abrió bien, el estado 10 se salta (sin fade ni música: el título
//    ya se va a cerrar). Si algo falló, el título aparece normal con el menú.
// Mantén Ctrl apretado al arrancar para no cargar nada esa vez.
//
// Lydie & Suelle: la misma idea con otro título (FMStateTitle, 16 estados en
// [title+0x20], uno por cuadro). Cambia esto:
//   4   espera a que acabe el opening y él mismo empieza el fade a la imagen,
//       un cuadro antes de entrar al 5. Por eso FastLoader pone el negro desde
//       el primer cuadro del título (aquí no nace así) y lo repone en el 4.
//   5   "presiona un botón" (música y voz al entrar).
//   10  ventana de carga; mientras, el título no se actualiza ni se dibuja
//       ([title+0xF1]). Espera a que no haya un fade a medias, así que el
//       negro tiene que ser instantáneo: un fade con duración no avanzaría.
//   12  volver del menú: fade y música al entrar, y luego pasa al 5. Tras una
//       carga buena se queda quieto ahí hasta que el juego cierra el título.
//   "Abrir la partida" no es una función aparte: se mira el resultado de la
//   función que la ventana consulta cada cuadro (1 = abierta, < 0 = error).
#include <windows.h>

#include <MinHook.h>
#include <knownfolders.h>
#include <shlobj.h>

#include <cstdio>

#include "aob.h"
#include "common.h"

namespace fl::autoload {
namespace {

constexpr unsigned kTitleStateOpenLoad = 6;  // estado de Title que abre la ventana de carga
constexpr int kMenuLoadGame = 1;             // opción "Cargar partida" del menú
constexpr unsigned kFadeFromBlack = 3;       // modos de fade: 2 = a negro, 3 = de negro a la imagen
constexpr unsigned kFadeToBlack = 2;
constexpr int kPollOpened = 1;               // resultado de la ventana de carga: partida abierta
constexpr double kLeaveTimeoutMs = 20000;    // tiempo máximo para que el juego salga del título

std::wstring g_record;  // FastLoader_LastSave.ini

template <typename T>
T& At(void* base, uint32_t off) {
  return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + off);
}

// ---- registro --------------------------------------------------------------

using SlotFn_t = int64_t(__fastcall*)(void* ctx, int slot);
SlotFn_t g_userLoad = nullptr;  // la función del juego (sin enganchar)
SlotFn_t g_origUserLoad = nullptr;
SlotFn_t g_origUserSave = nullptr;
volatile uint8_t* g_loadOk = nullptr;  // bandera global que UserLoad pone en 1 si leyó bien

}  // namespace

void Record(int slot, const wchar_t* action) {
  if (slot < 0 || slot > 99) return;
  wchar_t num[16], when[64];
  swprintf_s(num, L"%d", slot);
  SYSTEMTIME t;
  GetLocalTime(&t);
  swprintf_s(when, L"%04u-%02u-%02u %02u:%02u:%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
  WritePrivateProfileStringW(L"LastSave", L"Slot", num, g_record.c_str());
  WritePrivateProfileStringW(L"LastSave", L"Action", action, g_record.c_str());
  WritePrivateProfileStringW(L"LastSave", L"Time", when, g_record.c_str());
}

namespace {

int64_t __fastcall UserLoad(void* ctx, int slot) {
  LOG("FastLoader: el juego carga el slot %d (anotado como última partida)", slot);
  Record(slot, L"Load");
  return g_origUserLoad(ctx, slot);
}

int64_t __fastcall UserSave(void* ctx, int slot) {
  LOG("FastLoader: el juego guarda en el slot %d (anotado como última partida)", slot);
  Record(slot, L"Save");
  return g_origUserSave(ctx, slot);
}

// ---- qué slot cargar -------------------------------------------------------

// Documentos\KoeiTecmo\<juego>\SAVEDATA\ (vacío si no existe).
std::wstring SaveDir() {
  std::wstring dir;
  if (BarrelHasGame(g_api)) {
    if (g_api->userDir && *g_api->userDir) dir = std::wstring(g_api->userDir) + L"SAVEDATA\\";
  } else {  // loader viejo: solo existía para Firis
    PWSTR docs = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs)) && docs)
      dir = std::wstring(docs) + L"\\KoeiTecmo\\Atelier Firis DX\\SAVEDATA\\";
    CoTaskMemFree(docs);
  }
  const DWORD a = dir.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(dir.c_str());
  if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) dir.clear();
  return dir;
}

std::wstring SlotFile(const std::wstring& dir, int slot) {
  wchar_t name[64];
  swprintf_s(name, L"SAVE DATA%02d.pcsave", slot);
  return dir + name;
}

bool SlotFileExists(const std::wstring& dir, int slot) {
  return GetFileAttributesW(SlotFile(dir, slot).c_str()) != INVALID_FILE_ATTRIBUTES;
}

// Slot del "SAVE DATAnn.pcsave" con fecha más nueva, o -1.
int NewestSlot(const std::wstring& dir) {
  WIN32_FIND_DATAW fd;
  HANDLE h = FindFirstFileW((dir + L"SAVE DATA*.pcsave").c_str(), &fd);
  if (h == INVALID_HANDLE_VALUE) return -1;
  int best = -1;
  FILETIME bestTime{};
  do {
    int slot = -1;
    wchar_t tail[16] = {};
    if (swscanf_s(fd.cFileName, L"SAVE DATA%2d%15ls", &slot, tail, static_cast<unsigned>(_countof(tail))) != 2 ||
        _wcsicmp(tail, L".pcsave") != 0 || slot < 0 || slot > 99)
      continue;
    if (best < 0 || CompareFileTime(&fd.ftLastWriteTime, &bestTime) > 0) {
      best = slot;
      bestTime = fd.ftLastWriteTime;
    }
  } while (FindNextFileW(h, &fd));
  FindClose(h);
  return best;
}

}  // namespace

// El slot anotado si su archivo sigue ahí; si no, la partida más nueva.
int PickSlot() {
  const int rec = GetPrivateProfileIntW(L"LastSave", L"Slot", -1, g_record.c_str());
  const bool recOk = rec >= 0 && rec <= 99;
  const std::wstring dir = SaveDir();
  if (dir.empty()) {
    // No se puede revisar la carpeta: se confía en el registro (si la lectura
    // falla, el título aparece normal).
    if (recOk) LOG("FastLoader: no se encontró la carpeta SAVEDATA; se usa el slot anotado (%d)", rec);
    return recOk ? rec : -1;
  }
  if (recOk && SlotFileExists(dir, rec)) return rec;
  const int newest = NewestSlot(dir);
  if (newest >= 0) {
    if (recOk)
      LOG("FastLoader: el slot anotado (%d) ya no existe; se usa la partida más reciente (slot %d)", rec, newest);
    else
      LOG("FastLoader: no hay registro de la última partida; se usa la más reciente (slot %d)", newest);
  }
  return newest;
}

bool CanReadSlot(int slot) {
  const std::wstring dir = SaveDir();
  if (dir.empty()) return true;  // no se puede revisar; lo dirá el juego
  // Como lo abre el juego: otros pueden leerlo a la vez, pero no escribirlo.
  HANDLE f = CreateFileW(SlotFile(dir, slot).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  if (f == INVALID_HANDLE_VALUE) return false;
  LARGE_INTEGER size{};
  const bool ok = GetFileSizeEx(f, &size) && size.QuadPart > 0;
  CloseHandle(f);
  return ok;
}

namespace {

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
double g_loadedAt = 0;
double g_blockMenuUntil = 0;

using TitleUpdate_t = int64_t(__fastcall*)(void* title, float dt);
using TitleEnter_t = void(__fastcall*)(void* title);
using SetupMenu_t = void(__fastcall*)(void* title, int cursor);
using ChangeState_t = void(__fastcall*)(void* stateMachine, unsigned state);
using Fade_t = void(__fastcall*)(void* fade, unsigned mode, float seconds);
using OpenLoad_t = int64_t(__fastcall*)(uint8_t* saveLoad);
using BufAlloc_t = void(__fastcall*)(void* buf, uint32_t size);
using Deserialize_t = int(__fastcall*)(void* p);

TitleEnter_t g_origEnterPress = nullptr;  // estado 4, al entrar
TitleUpdate_t g_origPress = nullptr;      // estado 4
TitleUpdate_t g_origMenu = nullptr;       // estado 5
TitleEnter_t g_origEnterReturn = nullptr; // estado 10, al entrar
OpenLoad_t g_origOpenLoad = nullptr;
Deserialize_t g_origDeserialize = nullptr;
SetupMenu_t g_setupMenu = nullptr;
ChangeState_t g_changeState = nullptr;
Fade_t g_fade = nullptr;
const float* g_fadeSeconds = nullptr;
BufAlloc_t g_bufAlloc = nullptr;
uint32_t g_bufSize = 0;  // tamaño del búfer de lectura, el que usa el juego
uint32_t g_cursorOff = 0, g_smOff = 0, g_hasSavesOff = 0, g_fadeOff = 0, g_bufOff = 0;
uint8_t g_ctxOff = 0;

void Finish(const char* why) {
  if (g_phase != Phase::Done) LOG("FastLoader: cargada automática terminada: %s", why);
  g_phase = Phase::Done;
}

void OnOpened() {
  g_phase = Phase::Loaded;
  g_loadedAt = g_api->NowMs();
  LOG("FastLoader: partida abierta, entrando al juego (%.0f ms desde el arranque)", g_loadedAt);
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
  } else {
    return true;
  }
  return false;
}

// Estado 4 del título, al entrar: fade a la imagen, música, voz.
void __fastcall EnterPress(void* title) {
  if (g_phase == Phase::Idle && WantAutoload(title)) {
    // Deja el menú listo en "Cargar partida" (por si hay que volver a él) y
    // pasa al estado que abre la ventana de carga, sin mostrar nada.
    g_setupMenu(title, kMenuLoadGame);
    if (At<int>(title, g_cursorOff) != kMenuLoadGame) {
      Finish("el menú no tiene \"Cargar partida\", se deja normal");
    } else {
      g_title = title;
      g_changeState(At<void*>(title, g_smOff), kTitleStateOpenLoad);
      g_phase = Phase::Hidden;
      LOG("FastLoader: título saltado; cargando el slot %d...", g_target);
      return;
    }
  }
  g_origEnterPress(title);
}

// Estado 4 del título: espera un botón. Mientras se carga, no se toca.
int64_t __fastcall Press(void* title, float dt) {
  if (g_phase == Phase::Hidden && title == g_title) return 0;
  return g_origPress(title, dt);
}

// La ventana de carga va a abrir la lista de partidas: en su lugar se lee el
// slot directo. Mismo búfer y mismo contexto que le pasaría a la lista.
int64_t __fastcall OpenLoad(uint8_t* saveLoad) {
  if (g_phase != Phase::Hidden) return g_origOpenLoad(saveLoad);
  *g_loadOk = 0;
  void** ctx = reinterpret_cast<void**>(saveLoad + g_ctxOff);
  *ctx = saveLoad + g_bufOff;
  g_bufAlloc(saveLoad + g_bufOff, g_bufSize);
  const double t0 = g_api->NowMs();
  (g_origUserLoad ? g_origUserLoad : g_userLoad)(ctx, g_target);
  if (*g_loadOk) {
    LOG("FastLoader: slot %d leído en %.0f ms; el juego lo está abriendo", g_target, g_api->NowMs() - t0);
  } else {
    // La ventana verá el fallo y volverá al título (estado 10, que sí hace el fade).
    LOG("FastLoader: no se pudo leer el slot %d", g_target);
    Finish("la lectura falló, se muestra el título");
  }
  return 0;
}

// El juego abre la partida leída (la ventana lo llama al ver la lectura buena).
int __fastcall Deserialize(void* p) {
  const int r = g_origDeserialize(p);
  if (g_phase == Phase::Hidden) {
    if (r >= 0) {
      OnOpened();
    } else {
      LOG("FastLoader: el juego no pudo abrir el slot %d (error %d)", g_target, r);
      Finish("la partida no se pudo abrir, se muestra el título");
      ShowTitle();  // para que se vea el aviso de error del juego
    }
  }
  return r;
}

// Estado 10 del título, al entrar: fade a la imagen y música. Tras una carga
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

// Estado 5 del título (menú). Mientras el juego sale del título no acepta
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

// ---- Lydie & Suelle --------------------------------------------------------

TitleUpdate_t g_origTitleUpdate = nullptr;  // FMStateTitle::update
TitleUpdate_t g_origWaitMovie = nullptr;    // estado 4
Deserialize_t g_origPoll = nullptr;         // resultado de la ventana de carga
void* g_blackTitle = nullptr;
unsigned g_openLoadState = 0;               // estado que abre la ventana de carga (10)
uint32_t g_windowKindOff = 0;               // qué ventana abre ese estado; 0 = cargar partida
uint8_t g_fadeModeOff = 0;                  // modo actual, en el objeto del fade
bool g_readDone = false;

void Black(void* title) { g_fade(At<void*>(title, g_fadeOff), kFadeToBlack, 0.0f); }

// Pone la pantalla en negro desde el primer cuadro del título del arranque.
int64_t __fastcall TitleUpdateLydie(void* title, float dt) {
  if (g_phase == Phase::Idle && title != g_blackTitle && At<void*>(title, g_fadeOff)) {
    g_blackTitle = title;
    Black(title);
  }
  return g_origTitleUpdate(title, dt);
}

// Estado 4: espera el fin del opening y empieza el fade a la imagen. Se vuelve
// a negro antes de que se dibuje; EnterPressLydie decide en el siguiente cuadro.
int64_t __fastcall WaitMovieLydie(void* title, float dt) {
  const int64_t r = g_origWaitMovie(title, dt);
  if (g_phase == Phase::Idle && At<unsigned>(At<void*>(title, g_fadeOff), g_fadeModeOff) == kFadeFromBlack)
    Black(title);
  return r;
}

// Estado 5 ("presiona un botón"), al entrar.
void __fastcall EnterPressLydie(void* title) {
  if (g_phase == Phase::Idle) {
    g_title = title;
    if (WantAutoload(title)) {
      At<uint8_t>(title, g_windowKindOff) = 0;  // lo mismo que hace el menú al elegir "Cargar partida"
      g_changeState(At<void*>(title, g_smOff), g_openLoadState);
      g_phase = Phase::Hidden;
      LOG("FastLoader: título saltado; cargando el slot %d...", g_target);
      return;
    }
    ShowTitle();  // el fade que WaitMovieLydie había parado
  }
  g_origEnterPress(title);
}

int64_t __fastcall OpenLoadLydie(uint8_t* saveLoad) {
  const bool ours = g_phase == Phase::Hidden;
  const int64_t r = OpenLoad(saveLoad);
  g_readDone = ours && g_phase == Phase::Hidden;
  return r;
}

// La ventana de carga consulta esto cada cuadro; al ver la lectura buena, abre
// la partida ahí mismo. Si falla, la ventana enseña su aviso (el título no se
// está dibujando) y al cerrarlo el estado 12 hace el fade: aquí no hay que
// tocarlo.
int __fastcall PollLydie(void* saveLoad) {
  const int r = g_origPoll(saveLoad);
  if (g_phase == Phase::Hidden && g_readDone) {
    if (r == kPollOpened) {
      OnOpened();
    } else if (r < 0) {
      LOG("FastLoader: el juego no pudo abrir el slot %d (error %d)", g_target, r);
      Finish("la partida no se pudo abrir, se vuelve al título");
    }
  }
  return r;
}

// ---- enganchar -------------------------------------------------------------

struct HookDef {
  void* target;
  void* detour;
  void** orig;
  const char* what;
};

template <size_t N>
bool HookAll(const HookDef (&hooks)[N]) {
  for (const HookDef& h : hooks) {
    if (!Hook(h.target, h.detour, h.orig, h.what)) {
      // Si quedó a medias, mejor desactivar todo lo que sí se enganchó.
      for (const HookDef& u : hooks) MH_DisableHook(u.target);
      g_phase = Phase::Done;
      return false;
    }
  }
  return true;
}

uint32_t U32(const uint8_t* p) { return *reinterpret_cast<const uint32_t*>(p); }

// Ventana de carga -> abrir la lista: bandera = 0; [this+8] = this+búfer;
//   preparar búfer; abrir la lista con (this+8). Igual en los dos juegos, con
//   otro tamaño de búfer (Firis 0x12C000, Lydie 0xBB800).
uint8_t* FindOpenLoad(bool lydie) {
  // Firis va con su tamaño exacto (0x12C000): así está probado en la 1.02 de Steam.
  if (!lydie)
    return aob::FindUnique(
        "48 89 5C 24 08 57 48 83 EC 20 48 8B F9 C6 05 ?? ?? ?? ?? 00 48 81 C1 ?? ?? ?? ?? BA 00 C0 12 00 48 89 4F 08 "
        "E8 ?? ?? ?? ?? 48 8B 17 48 8D 4F 08 E8");
  return aob::FindUnique(
      "48 89 5C 24 08 57 48 83 EC 20 48 8B F9 C6 05 ?? ?? ?? ?? 00 48 81 C1 ?? ?? ?? ?? BA ?? ?? ?? 00 48 89 4F 08 "
      "E8 ?? ?? ?? ?? 48 8B 17 48 8D 4F 08 E8");
}

bool ReadOpenLoad(const uint8_t* openLoad, bool lydie) {
  g_bufOff = U32(openLoad + 0x17);
  g_bufSize = U32(openLoad + 0x1C);
  g_ctxOff = openLoad[0x23];
  g_bufAlloc = reinterpret_cast<BufAlloc_t>(aob::Rel32(openLoad + 0x25));
  // En Lydie el tamaño sale del código: UserLoad pide su búfer temporal del
  // mismo tamaño (mov ecx, tamaño ; call).
  const uint8_t* size = aob::FindIn(reinterpret_cast<uint8_t*>(g_userLoad), 0x60, "B9 ?? ?? ?? 00 E8");
  return aob::Rel32(openLoad + 0x0F, 1) == g_loadOk &&    // misma bandera que UserLoad
         openLoad[0x2F] == g_ctxOff && g_ctxOff == 8 &&  // mismo contexto
         g_bufOff >= 0x10 && g_bufOff < 0x1000 &&
         (!lydie || (size && U32(size + 1) == g_bufSize));
}

void InstallLydie() {
  // FMStateTitle::update: máquina de estados; si [title+F1] == 0, lo demás y el fade.
  uint8_t* update = aob::FindUnique(
      "40 53 48 83 EC 30 48 8B D9 0F 29 74 24 20 48 8B 49 ?? 0F 28 F1 E8 ?? ?? ?? ?? 80 BB ?? ?? ?? ?? 00 75 ?? "
      "48 8B 83 ?? ?? ?? ?? 0F 28 CE 48 8B 48 ?? 48 8B 01 FF 50 ?? 48 8B 4B ?? 48 85 C9 74 ?? 0F 28 CE E8 ?? ?? ?? ?? "
      "48 8B 8B ?? ?? ?? ?? 48 85 C9 74 ?? 0F 28 CE E8");
  // Estado 4: si ya no hay video, fade(modo 3, 0.3 s) y cambiar al estado 5.
  uint8_t* wait = aob::FindUnique(
      "40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 83 F8 FF 74 ?? F3 0F 10 15 ?? ?? ?? ?? BA 03 00 00 00 "
      "48 8B 8B ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 4B ?? BA 05 00 00 00 E8 ?? ?? ?? ?? 33 C0");
  // Entrada al estado 5: textos, temporizador = 0 y, si no se viene del 7
  // (menú), música y voz.
  uint8_t* enterPress = aob::FindUnique(
      "40 53 48 83 EC 20 48 8B D9 48 8D 15 ?? ?? ?? ?? 48 8B 49 ?? 41 83 C8 FF E8 ?? ?? ?? ?? 48 8B C8 B2 01 "
      "E8 ?? ?? ?? ?? 48 8B 4B ?? B2 01 E8 ?? ?? ?? ?? 48 8B 4B ?? 33 D2 E8 ?? ?? ?? ?? 48 8B 8B ?? ?? ?? ?? "
      "41 83 C9 FF 45 33 C0 41 8D 51 03 E8 ?? ?? ?? ?? 48 8B 43 ?? C7 83 ?? ?? ?? ?? 00 00 00 00 "
      "83 B8 ?? ?? ?? ?? 07 74");
  // Estado 5: temporizador += dt; si pasó mucho, estado 13 (demo); si se apretó algo, estado 7 (menú).
  uint8_t* press = aob::FindUnique(
      "40 53 48 83 EC 20 F3 0F 58 89 ?? ?? ?? ?? 48 8B D9 0F 2F 0D ?? ?? ?? ?? F3 0F 11 89 ?? ?? ?? ?? 76 ?? "
      "F3 0F 10 05 ?? ?? ?? ?? 83 CA FF E8 ?? ?? ?? ?? 83 C9 FF E8 ?? ?? ?? ?? 48 8B 4B ?? BA 0D 00 00 00 E8");
  // Entrada al estado 12: fade(modo 3, 0.3 s) y la música del título si no es la que suena.
  uint8_t* enterReturn = aob::FindUnique(
      "40 53 48 83 EC 30 F3 0F 10 15 ?? ?? ?? ?? 48 8B D9 48 8B 89 ?? ?? ?? ?? BA 03 00 00 00 E8 ?? ?? ?? ?? "
      "83 C9 FF E8 ?? ?? ?? ?? 44 0F B6 83 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 42 8B 0C 81 3B C1 74");
  // Estado 12: si ya no hay otro modo encima, cambiar al estado 5 (o al 4).
  uint8_t* returning = aob::FindUnique(
      "40 53 48 83 EC 20 48 8B D9 48 8B 89 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 93 ?? ?? ?? ?? 48 8B C8 45 33 C0 "
      "E8 ?? ?? ?? ?? 48 85 C0 75 ?? 83 BB ?? ?? ?? ?? 16 8D 50 05 48 8B 4B ?? 75 03 8D 50 04 E8");
  // Entrada al estado 10: crea la ventana de carga con el tipo [title+F7].
  uint8_t* enterOpen = aob::FindUnique(
      "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 33 F6 C7 44 24 20 31 00 00 00 48 89 74 24 28 48 8B D9 "
      "E8 ?? ?? ?? ?? 4C 8D 44 24 20 48 8B C8 8D 56 38 4C 8B 08 41 FF 51 28 48 8B F8 48 85 C0 74 ?? "
      "48 8B 8B ?? ?? ?? ?? E8 ?? ?? ?? ?? 44 0F B6 83");
  // Estado 8 (decidir en el menú), opción "Cargar partida": [title+F7] = 0; estado 10.
  uint8_t* decide = aob::FindUnique(
      "C6 83 ?? ?? ?? ?? 00 BA 0A 00 00 00 EB 05 BA 09 00 00 00 48 8B 4B ?? E8");
  // Entrada al estado 1: [title+F6] = hay partidas.
  uint8_t* hasSaves = aob::FindUnique("80 3D ?? ?? ?? ?? 00 0F 95 C0 88 83 ?? ?? ?? ?? 80 3D ?? ?? ?? ?? 00 74");
  // Resultado de la ventana de carga: 5, 2, 4…; si la bandera de lectura está
  // puesta, la borra y abre la partida.
  uint8_t* poll = aob::FindUnique(
      "48 83 EC 28 80 3D ?? ?? ?? ?? 00 74 ?? C6 05 ?? ?? ?? ?? 00 B8 05 00 00 00 C6 05 ?? ?? ?? ?? 00 48 83 C4 28 C3 "
      "80 3D ?? ?? ?? ?? 00 74 ?? C6 05 ?? ?? ?? ?? 00 B8 02 00 00 00");
  uint8_t* pollOpen =
      poll ? aob::FindIn(poll, 0x90, "80 3D ?? ?? ?? ?? 00 74 ?? 33 D2 C6 05 ?? ?? ?? ?? 00 E8 ?? ?? ?? ?? 85 C0 78")
           : nullptr;
  uint8_t* openLoad = FindOpenLoad(true);
  if (!update || !wait || !enterPress || !press || !enterReturn || !returning || !enterOpen || !decide || !hasSaves ||
      !poll || !pollOpen || !openLoad || !g_userLoad) {
    LOG("FastLoader: AutoLoadLastSave (Lydie): falta algún patrón (update=%p wait=%p enterPress=%p press=%p "
        "enterReturn=%p returning=%p enterOpen=%p decide=%p hasSaves=%p poll=%p/%p open=%p userLoad=%p), se deja el "
        "título normal",
        update, wait, enterPress, press, enterReturn, returning, enterOpen, decide, hasSaves, poll, pollOpen, openLoad,
        g_userLoad);
    return;
  }

  g_smOff = update[0x11];
  g_fadeOff = U32(update + 0x4B);
  g_fadeSeconds = reinterpret_cast<const float*>(aob::Rel32(wait + 0x17));
  g_fade = reinterpret_cast<Fade_t>(aob::Rel32(wait + 0x28));
  g_changeState = reinterpret_cast<ChangeState_t>(aob::Rel32(wait + 0x36));
  g_hasSavesOff = U32(hasSaves + 0x0C);
  g_windowKindOff = U32(decide + 0x02);
  g_openLoadState = U32(decide + 0x08);
  // fade(this, modo, s): mov [rcx+modo], esi ; lea r8, … ; mov byte [rcx+activo], 1
  const uint8_t* mode = aob::FindIn(reinterpret_cast<uint8_t*>(g_fade), 0x40, "89 71 ?? 4C 8D 40 ?? C6 41 ?? 01");

  auto change = [](const uint8_t* rel) { return aob::Rel32(rel) == reinterpret_cast<uint8_t*>(g_changeState); };
  const bool ok = ReadOpenLoad(openLoad, true) && mode &&
                  // la máquina de estados, siempre en el mismo lugar y con la misma función
                  wait[0x2F] == g_smOff && enterPress[0x57] == g_smOff && press[0x3D] == g_smOff &&
                  returning[0x38] == g_smOff && decide[0x16] == g_smOff && change(press + 0x44) &&
                  change(returning + 0x3F) && change(decide + 0x18) &&
                  // el mismo fade
                  U32(wait + 0x23) == g_fadeOff && U32(enterReturn + 0x14) == g_fadeOff &&
                  aob::Rel32(enterReturn + 0x1E) == reinterpret_cast<uint8_t*>(g_fade) &&
                  U32(enterPress + 0x5A) == U32(press + 0x0A) &&  // temporizador
                  U32(enterOpen + 0x50) == g_windowKindOff &&     // tipo de ventana
                  aob::Rel32(pollOpen + 0x02, 1) == g_loadOk && aob::Rel32(pollOpen + 0x0D, 1) == g_loadOk &&
                  *g_fadeSeconds > 0.0f && *g_fadeSeconds < 5.0f;
  if (!ok) {
    LOG("FastLoader: AutoLoadLastSave (Lydie): el título o la ventana de carga no tienen la forma esperada, se deja "
        "normal");
    return;
  }
  g_fadeModeOff = mode[2];

  const HookDef hooks[] = {
      {update, reinterpret_cast<void*>(&TitleUpdateLydie), reinterpret_cast<void**>(&g_origTitleUpdate),
       "FMStateTitle::update"},
      {wait, reinterpret_cast<void*>(&WaitMovieLydie), reinterpret_cast<void**>(&g_origWaitMovie),
       "FMStateTitle (fin del opening)"},
      {enterPress, reinterpret_cast<void*>(&EnterPressLydie), reinterpret_cast<void**>(&g_origEnterPress),
       "FMStateTitle (entrar a presiona un botón)"},
      {press, reinterpret_cast<void*>(&Press), reinterpret_cast<void**>(&g_origPress),
       "FMStateTitle (presiona un botón)"},
      {enterReturn, reinterpret_cast<void*>(&EnterReturn), reinterpret_cast<void**>(&g_origEnterReturn),
       "FMStateTitle (entrar a volver del menú)"},
      {returning, reinterpret_cast<void*>(&Menu), reinterpret_cast<void**>(&g_origMenu),
       "FMStateTitle (volver del menú)"},
      {openLoad, reinterpret_cast<void*>(&OpenLoadLydie), reinterpret_cast<void**>(&g_origOpenLoad),
       "ventana de carga (abrir lista)"},
      {poll, reinterpret_cast<void*>(&PollLydie), reinterpret_cast<void**>(&g_origPoll),
       "ventana de carga (resultado)"},
  };
  if (HookAll(hooks))
    LOG("FastLoader: AutoLoadLastSave activo (Lydie: título exe+0x%llX, ventana de carga exe+0x%llX)",
        static_cast<unsigned long long>(Rva(update)), static_cast<unsigned long long>(Rva(openLoad)));
}

}  // namespace

void InstallTracking() {
  g_record = std::wstring(g_api->gameDir) + L"FastLoader_LastSave.ini";
  if (BarrelGame(g_api) == BARREL_GAME_SOPHIE) {
    sophie::InstallTracking();
    return;
  }
  uint8_t* load = aob::FindUnique(
      "48 89 5C 24 10 48 89 6C 24 18 56 57 41 56 48 83 EC 50 33 DB C6 05 ?? ?? ?? ?? 00 48 89 5C 24 38 8B F2 "
      "4C 8B F1");
  uint8_t* save = aob::FindUnique(
      "48 89 5C 24 10 48 89 6C 24 20 56 57 41 56 48 83 EC 40 C6 05 ?? ?? ?? ?? 00 4C 8B F1 C6 05 ?? ?? ?? ?? 00 "
      "33 DB C6 05 ?? ?? ?? ?? 01 8B EA");
  if (load) {
    g_userLoad = reinterpret_cast<SlotFn_t>(load);
    g_loadOk = aob::Rel32(load + 0x16, 1);  // mov byte [bandera], 0
  }
  if (!load || !save) {
    LOG("FastLoader: no se encontró UserLoad (%p) / UserSave (%p); no se puede anotar la última partida", load, save);
    return;
  }
  const bool a = Hook(load, reinterpret_cast<void*>(&UserLoad), reinterpret_cast<void**>(&g_origUserLoad), "UserLoad");
  const bool b = Hook(save, reinterpret_cast<void*>(&UserSave), reinterpret_cast<void**>(&g_origUserSave), "UserSave");
  if (a && b) LOG("FastLoader: registro de la última partida activo (%ls)", g_record.c_str());
}

void Install() {
  if (BarrelGame(g_api) == BARREL_GAME_LYDIE) {
    InstallLydie();
    return;
  }
  if (BarrelGame(g_api) == BARREL_GAME_SOPHIE) {
    sophie::Install();
    return;
  }
  // Título, estado 4: suma dt al temporizador y revisa 8 botones; al apretar:
  //   setupMenu(this, [this+cursor]); playSe(0xE); cambiar estado 5.
  uint8_t* press = aob::FindUnique(
      "40 53 48 83 EC 20 F3 0F 58 89 ?? ?? ?? ?? 48 8B D9 4C 8D 05 ?? ?? ?? ?? BA 01 00 00 00 "
      "F3 0F 11 89 ?? ?? ?? ?? 33 C9 E8");
  uint8_t* pressTail =
      press ? aob::FindIn(press, 0x140,
                          "8B 93 ?? ?? ?? ?? 48 8B CB E8 ?? ?? ?? ?? B9 0E 00 00 00 E8 ?? ?? ?? ?? 48 8B 8B ?? ?? ?? ?? "
                          "BA 05 00 00 00 89 83 ?? ?? ?? ?? E8")
            : nullptr;
  // Título, entrada al estado 4: textos, temporizador = 0, cursor = (hay
  // partidas) ? 1 : 0, y si no se viene del menú: fade(modo 3, 0.3 s), música…
  uint8_t* enterPress = aob::FindUnique(
      "40 53 48 83 EC 40 48 8B D9 B2 01 48 8B 89 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 8B ?? ?? ?? ?? 33 D2 E8 ?? ?? ?? ?? "
      "33 C0 38 83 ?? ?? ?? ?? 89 83 ?? ?? ?? ?? 0F 95 C0 89 83 ?? ?? ?? ?? 48 8B 83 ?? ?? ?? ?? 83 B8 ?? ?? ?? ?? 05 "
      "74 ?? F3 0F 10 15 ?? ?? ?? ?? BA 03 00 00 00 48 8B 8B ?? ?? ?? ?? E8");
  // Título, estado 5 (menú).
  uint8_t* menu = aob::FindUnique(
      "40 56 48 83 EC 20 F3 0F 10 91 ?? ?? ?? ?? 0F 57 C0 0F 2F D0 48 8B F1 76 ?? 48 81 C1 ?? ?? ?? ?? E8 ?? ?? ?? ?? "
      "48 8B 96 ?? ?? ?? ?? 48 8B CE 8B 86");
  // Título, entrada al estado 10 (volver al menú): según el cursor, fade y música.
  uint8_t* enterReturn = aob::FindUnique(
      "40 53 48 83 EC 40 8B 81 ?? ?? ?? ?? 48 8B D9 85 C0 0F 8E ?? ?? ?? ?? 83 F8 03 0F 8E ?? ?? ?? ?? 83 F8 05 "
      "0F 8F ?? ?? ?? ?? F3 0F 10 15");
  uint8_t* openLoad = FindOpenLoad(false);
  // Abrir la partida leída (si falla, el juego avisa con un MessageBox "load").
  uint8_t* deserialize = aob::FindUnique(
      "40 53 48 83 EC 40 33 D2 E8 ?? ?? ?? ?? 8B D8 85 C0 79 ?? 44 8B C0 48 8D 15 ?? ?? ?? ?? 48 8D 4C 24 20 E8");
  if (!press || !pressTail || !enterPress || !menu || !enterReturn || !openLoad || !deserialize || !g_userLoad) {
    LOG("FastLoader: AutoLoadLastSave: falta algún patrón (press=%p/%p enter=%p menu=%p return=%p open=%p "
        "deserialize=%p userLoad=%p), se deja el título normal",
        press, pressTail, enterPress, menu, enterReturn, openLoad, deserialize, g_userLoad);
    return;
  }

  g_cursorOff = U32(pressTail + 0x02);
  g_setupMenu = reinterpret_cast<SetupMenu_t>(aob::Rel32(pressTail + 0x0A));
  g_smOff = U32(pressTail + 0x1B);
  g_changeState = reinterpret_cast<ChangeState_t>(aob::Rel32(pressTail + 0x2B));
  g_hasSavesOff = U32(enterPress + 0x29);
  g_fadeSeconds = reinterpret_cast<const float*>(aob::Rel32(enterPress + 0x50));
  g_fadeOff = U32(enterPress + 0x5C);
  g_fade = reinterpret_cast<Fade_t>(aob::Rel32(enterPress + 0x61));

  const bool ok = U32(enterPress + 0x38) == g_cursorOff && U32(enterPress + 0x3F) == g_smOff &&
                  U32(enterPress + 0x2F) == U32(press + 0x0A) &&       // temporizador
                  U32(enterReturn + 0x08) == g_cursorOff &&            // estado 10 mira el mismo cursor
                  ReadOpenLoad(openLoad, false) &&
                  *g_fadeSeconds > 0.0f && *g_fadeSeconds < 5.0f;
  if (!ok) {
    LOG("FastLoader: AutoLoadLastSave: el título o la ventana de carga no tienen la forma esperada, se deja normal");
    return;
  }

  const HookDef hooks[] = {
      {enterPress, reinterpret_cast<void*>(&EnterPress), reinterpret_cast<void**>(&g_origEnterPress),
       "Title (entrar a presiona un botón)"},
      {press, reinterpret_cast<void*>(&Press), reinterpret_cast<void**>(&g_origPress), "Title (presiona un botón)"},
      {menu, reinterpret_cast<void*>(&Menu), reinterpret_cast<void**>(&g_origMenu), "Title (menú)"},
      {enterReturn, reinterpret_cast<void*>(&EnterReturn), reinterpret_cast<void**>(&g_origEnterReturn),
       "Title (volver al menú)"},
      {openLoad, reinterpret_cast<void*>(&OpenLoad), reinterpret_cast<void**>(&g_origOpenLoad),
       "ventana de carga (abrir lista)"},
      {deserialize, reinterpret_cast<void*>(&Deserialize), reinterpret_cast<void**>(&g_origDeserialize),
       "abrir partida"},
  };
  if (!HookAll(hooks)) return;
  LOG("FastLoader: AutoLoadLastSave activo (título exe+0x%llX, ventana de carga exe+0x%llX)",
      static_cast<unsigned long long>(Rva(enterPress)), static_cast<unsigned long long>(Rva(openLoad)));
}

}  // namespace fl::autoload
