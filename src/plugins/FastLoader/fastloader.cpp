// FastLoader — arranque rápido para Atelier Sophie DX, Atelier Firis DX y
// Atelier Lydie & Suelle DX.
//
// Cada cosa se prende/apaga en BarrelLoader.ini, sección [FastLoader]:
//   SkipLogos   — saltar las pantallas de logos (Koei Tecmo, Gust, …).
//   SkipOpening — saltar el video del opening al arrancar.
//   AutoLoadLastSave — cargar sola la última partida cargada o guardada
//                      (ver autoload.cpp y autoload_sophie.cpp).
//   SkipForcedLoading — solo Sophie: no enseñar "Now Loading" a la fuerza
//                       (ver loadingscreen.cpp).
//
// Todo se localiza con patrones AOB (nunca direcciones fijas) y se valida el
// código encontrado antes de engancharlo; si algo no cuadra, esa función se
// desactiva y el juego sigue su flujo normal.
//
// Cómo funciona el arranque del juego (exe 1.0 DX, ver README):
//   SequenceBoot::update(dt) es una máquina de estados en [this+0x30]:
//     0..2  esperar al sistema y cargar SYSTEMDATA.pcsave
//     3     elegir el primer logo según plataforma
//     4..12 tres pantallas con fade in / espera / fade out
//     13    terminado: el juego crea la secuencia del título (y su opening)
//   En Sophie son 12: el 2 ya crea el primer logo y pasa al 3 o al 6, y el
//   terminado es el 12.
//   (ver en namespace logos por qué además hay que frenar la transición)
//   Movie (modo de juego que reproduce los .wmv) tiene un reproductor en
//   [this+0x68] con isPlaying()/stop(); saltar con botón llama a stop().
#include <windows.h>

#include <MinHook.h>

#include <initializer_list>
#include <string>

#include "aob.h"
#include "common.h"

namespace fl {

const BarrelAPI* g_api = nullptr;
std::wstring g_ini;

int IniInt(const wchar_t* key, int def) { return GetPrivateProfileIntW(L"FastLoader", key, def, g_ini.c_str()); }

uintptr_t Rva(const void* p) {
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

bool Hook(void* target, void* detour, void** orig, const char* what) {
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st != MH_OK) {
    LOG("FastLoader: no se pudo enganchar %s (%s)", what, MH_StatusToString(st));
    return false;
  }
  return true;
}

}  // namespace fl

namespace {

using namespace fl;

// ---------------------------------------------------------------------------
// SkipLogos
// ---------------------------------------------------------------------------
namespace logos {

// Ojo, por qué no basta con saltar al estado 13: al terminar SequenceBoot, el
// juego espera en un ciclo Sleep(1) (sin procesar mensajes de Windows) a que el
// hilo de carga marque [main+0x71]. Ese hilo, al final, espera al hilo
// "CreateKeyPad", que crea los dispositivos de DirectInput sobre la ventana y
// necesita que el hilo principal procese mensajes. Con los logos normales la
// carga siempre termina antes; si los saltamos, el hilo principal entra a ese
// ciclo antes de tiempo y el juego se queda trabado en "cargando" para siempre.
// Por eso también se engancha la función de la transición boot -> título y no
// se le deja correr hasta que [main+0x71] esté puesto.

constexpr int kStateFirstLogo = 3;
constexpr int kStateDone = 13;
// Atelier Sophie: el estado 2 espera al sistema, crea el primer logo y, en el
// mismo cuadro, pasa al 3 o al 6 según la región.
constexpr int kSophieWaiting = 2;
constexpr int kSophieFirstLogo[] = {3, 6};
constexpr int kSophieDone = 12;

using Update_t = void(__fastcall*)(void* self, float dt);
using BootToTitle_t = void(__fastcall*)(void* main);
Update_t g_orig = nullptr;
BootToTitle_t g_origB2T = nullptr;
uint8_t g_stateOff = 0;
uint8_t g_loadDoneOff = 0;
bool g_done = false;
bool g_waitLogged = false;
double g_skippedAt = 0;

void __fastcall Update(void* self, float dt) {
  if (!g_done) {
    int* state = reinterpret_cast<int*>(static_cast<uint8_t*>(self) + g_stateOff);
    if (*state == kStateFirstLogo) {
      *state = kStateDone;
      g_done = true;
      g_skippedAt = g_api->NowMs();
      LOG("FastLoader: logos saltados (SYSTEMDATA ya cargado, %.0f ms desde el arranque)", g_skippedAt);
    }
  }
  g_orig(self, dt);
}

// El logo nace transparente y aparece con el tiempo: contando cero segundos
// desde el cuadro en que se crea, no se ve mientras termina la carga.
void __fastcall UpdateSophie(void* self, float dt) {
  int* state = reinterpret_cast<int*>(static_cast<uint8_t*>(self) + g_stateOff);
  g_orig(self, g_done || *state == kSophieWaiting ? 0.0f : dt);
  if (g_done || (*state != kSophieFirstLogo[0] && *state != kSophieFirstLogo[1])) return;
  *state = kSophieDone;
  g_done = true;
  g_skippedAt = g_api->NowMs();
  LOG("FastLoader: logos saltados (SYSTEMDATA ya cargado, %.0f ms desde el arranque)", g_skippedAt);
}

void __fastcall BootToTitle(void* main) {
  if (g_done && !static_cast<uint8_t*>(main)[g_loadDoneOff]) return;  // aún cargando: seguir con el bucle normal
  if (g_done && !g_waitLogged) {
    g_waitLogged = true;
    LOG("FastLoader: carga en segundo plano terminada %.0f ms después de saltar los logos", g_api->NowMs() - g_skippedAt);
  }
  g_origB2T(main);
}

void Install() {
  // Inicio de SequenceBoot::update. Comprueba [rcx+38] (cargador de SYSTEMDATA)
  // y el estado 2; luego viene el switch de 13 casos (12 en Sophie). Mismo
  // código en los tres juegos, con otro prólogo.
  const bool sophie = BarrelGame(g_api) == BARREL_GAME_SOPHIE;
  static const char* const kBootUpdate[] = {
      // Firis
      "48 89 5C 24 18 55 56 57 41 56 41 57 48 8B EC 48 81 EC 80 00 00 00 0F 28 C1 0F 29 74 24 70 "
      "F3 0F 58 41 ?? 45 33 F6 0F 28 F1 48 8B D9 F3 0F 11 41 ?? 4C 39 71 ?? 75 ?? 83 79 ?? 02 75",
      // Lydie & Suelle
      "48 8B C4 48 89 58 08 48 89 68 18 56 57 41 56 48 81 EC 90 00 00 00 0F 28 C1 0F 29 70 D8 "
      "F3 0F 58 41 ?? 33 ED 0F 28 F1 48 8B D9 F3 0F 11 41 ?? 48 39 69 ?? 75 ?? 83 79 ?? 02 75",
      // Sophie
      "40 55 53 56 57 41 56 41 57 48 8D 6C 24 D1 48 81 EC 88 00 00 00 0F 28 C1 0F 29 74 24 70 "
      "F3 0F 58 41 ?? 45 33 F6 0F 28 F1 48 8B D9 F3 0F 11 41 ?? 4C 39 71 ?? 75 ?? 83 79 ?? 02 75",
  };
  uint8_t* fn = nullptr;
  for (const char* pat : kBootUpdate)
    if ((fn = aob::FindUnique(pat))) break;
  // Transición boot -> título: si el boot está en el estado 13 y [main+381],
  // crea el icono de carga y espera [main+71] con Sleep(1). En Sophie: 12,
  // [main+359] y [main+69].
  uint8_t* b2t = aob::FindUnique(
      sophie ? "40 53 48 83 EC 30 80 3D ?? ?? ?? ?? 00 48 8B D9 0F 85 ?? ?? ?? ?? 48 89 7C 24 48 48 8B B9 ?? ?? ?? ?? "
               "48 8B CF E8 ?? ?? ?? ?? 83 78 ?? 0C 0F 85 ?? ?? ?? ?? 80 BB ?? ?? ?? ?? 00"
             : "40 53 48 83 EC 30 80 3D ?? ?? ?? ?? 00 48 8B D9 0F 85 ?? ?? ?? ?? 48 89 7C 24 50 48 8B B9 ?? ?? ?? ?? "
               "48 8B CF E8 ?? ?? ?? ?? 83 78 ?? 0D 0F 85 ?? ?? ?? ?? 80 BB ?? ?? ?? ?? 00");
  if (!fn || !b2t) {
    LOG("FastLoader: SkipLogos: no se encontró SequenceBoot::update (%p) o la transición al título (%p), se dejan "
        "los logos",
        fn, b2t);
    return;
  }
  // movsxd rax, [rbx+estado] ; mov edi, 3 ; cmp eax, 0Ch ; ja default
  uint8_t* sw = aob::FindIn(fn, 0x100,
                            sophie ? "48 63 43 ?? BF 03 00 00 00 83 F8 0B 0F 87" : "48 63 43 ?? BF 03 00 00 00 83 F8 0C 0F 87");
  // cmp [rbx+71], dil ; jne ; (nop) ; ... ; call [Sleep]
  uint8_t* wait = aob::FindIn(b2t, 0x100,
                              sophie ? "40 38 7B ?? 75 ?? 66 0F 1F 84 00 00 00 00 00 48 8B 05 ?? ?? ?? ?? 40 38 78 ?? 75 ?? "
                                       "B9 01 00 00 00 FF 15"
                                     : "40 38 7B ?? 75 ?? 0F 1F 40 00 48 8B 05 ?? ?? ?? ?? 40 38 78 ?? 75 ?? "
                                       "B9 01 00 00 00 FF 15");
  // cmp dword [rcx+estado], 2
  uint8_t* st2 = aob::FindIn(fn, 0x60, "83 79 ?? 02 75");
  if (!sw || !st2 || sw[3] != st2[2] || sw[3] != b2t[0x2C] || !wait) {
    LOG("FastLoader: SkipLogos: el arranque no tiene la forma esperada, se dejan los logos");
    return;
  }
  g_stateOff = sw[3];
  g_loadDoneOff = wait[3];
  // Primero el freno; sin él, saltar los logos puede trabar el juego.
  if (!Hook(b2t, reinterpret_cast<void*>(&BootToTitle), reinterpret_cast<void**>(&g_origB2T), "boot->título"))
    return;
  if (Hook(fn, reinterpret_cast<void*>(sophie ? &UpdateSophie : &Update), reinterpret_cast<void**>(&g_orig),
           "SequenceBoot::update"))
    LOG("FastLoader: SkipLogos activo (SequenceBoot::update en exe+0x%llX, estado +0x%X; boot->título en exe+0x%llX, "
        "espera +0x%X)",
        static_cast<unsigned long long>(Rva(fn)), g_stateOff, static_cast<unsigned long long>(Rva(b2t)),
        g_loadDoneOff);
}

}  // namespace logos

// ---------------------------------------------------------------------------
// SkipOpening
// ---------------------------------------------------------------------------
namespace opening {

// Índices en la tabla de videos del juego. Firis: opening, ending, teaser,
// opening2, ending2. Lydie & Suelle: opening, ending, teaser, teaser. Sophie:
// opening, ending, teaser y el opening otra vez para la galería.
constexpr int kMovieOpening = 0;
constexpr int kMovieOpening2 = 3;  // solo Firis
int g_opening2 = kMovieOpening2;

using Update_t = bool(__fastcall*)(void* self, float dt);
using PlayerFn_t = bool(__fastcall*)(void* player);

Update_t g_orig = nullptr;
PlayerFn_t g_isPlaying = nullptr;
PlayerFn_t g_stop = nullptr;  // devuelve void en realidad; el valor no se usa
uint32_t g_playerOff = 0;
uint32_t g_idOff = 0;
bool g_handled = false;  // solo el primer video del arranque

bool __fastcall Update(void* self, float dt) {
  if (!g_handled) {
    auto* me = static_cast<uint8_t*>(self);
    void* player = *reinterpret_cast<void**>(me + g_playerOff);
    const int id = *reinterpret_cast<int*>(me + g_idOff);
    if (id != kMovieOpening && id != g_opening2) {
      g_handled = true;
      LOG("FastLoader: el primer video no es el opening (id %d), no se toca", id);
    } else if (player && g_isPlaying(player)) {
      g_handled = true;
      g_stop(player);  // lo mismo que hace el juego al saltarlo con un botón
      LOG("FastLoader: opening saltado (video %d, %.0f ms desde el arranque)", id, g_api->NowMs());
    }
  }
  return g_orig(self, dt);
}

uint8_t* FindFirst(std::initializer_list<const char*> patterns) {
  for (const char* p : patterns)
    if (uint8_t* r = aob::FindUnique(p)) return r;
  return nullptr;
}

void Install() {
  // Movie::update: [rcx+80] animación, [rbx+68] reproductor -> update(dt); si
  // terminó, cambia de modo (vfunc +F0). Primero Firis, luego Lydie & Suelle.
  uint8_t* upd = FindFirst({
      "40 53 48 83 EC 30 48 8B D9 0F 29 74 24 20 48 8B 89 ?? ?? ?? ?? 0F 28 F1 E8 ?? ?? ?? ?? "
      "48 8B 4B ?? 48 85 C9 74 ?? 0F 28 CE E8 ?? ?? ?? ?? 84 C0 75 ?? 48 8B 03 48 8B CB FF 90",
      "40 53 48 83 EC 40 48 8B D9 0F 29 74 24 30 48 8B 89 ?? ?? ?? ?? 0F 28 F1 E8 ?? ?? ?? ?? "
      "48 8B 4B ?? 48 85 C9 74 ?? 0F 28 CE E8 ?? ?? ?? ?? 84 C0 75 ?? 80 7B ?? 01 75",
  });
  // Movie::input: si reproductor->isPlaying() y (botón o bandera) y saltable -> reproductor->stop().
  uint8_t* inp = FindFirst({
      "40 53 48 83 EC 20 48 8B D9 48 8B 49 ?? E8 ?? ?? ?? ?? 84 C0 74 ?? BA 01 00 00 00 4C 8D 05 ?? ?? ?? ?? "
      "8D 4A 0A E8 ?? ?? ?? ?? 84 C0 75 ?? 38 05 ?? ?? ?? ?? 74 ?? 80 7B ?? 00 74 ?? 48 8B 4B ?? E8",
      "40 53 48 83 EC 30 48 8B D9 48 8B 49 ?? E8 ?? ?? ?? ?? 84 C0 74 ?? BA 01 00 00 00 C6 44 24 20 01 "
      "41 B1 01 4C 8D 05 ?? ?? ?? ?? 8D 4A 0A E8 ?? ?? ?? ?? 84 C0 75 ?? 38 05 ?? ?? ?? ?? 74 ?? 80 7B ?? 00 74 ?? "
      "48 8B 4B ?? E8",
  });
  // Movie::onEnter: reproductor->play([this+id], 0). Lydie usa rdi en vez de
  // rbx; en Sophie sigue otra llamada.
  uint8_t* ent = FindFirst({"8B 53 ?? 45 33 C0 48 8B 4B ?? E8 ?? ?? ?? ?? 48 63 43",
                            "8B 57 ?? 45 33 C0 48 8B 4F ?? E8 ?? ?? ?? ?? 48 63 47",
                            "8B 53 ?? 45 33 C0 48 8B 4B ?? E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 84 C0 74 09"});
  // Dentro de input: "si saltable -> reproductor->stop()".
  uint8_t* stop = inp ? aob::FindIn(inp, 0x60, "80 7B ?? 00 74 ?? 48 8B 4B ?? E8") : nullptr;
  if (!upd || !inp || !ent || !stop) {
    LOG("FastLoader: SkipOpening: no se encontró Movie (update=%p input=%p enter=%p stop=%p), se deja el opening",
        upd, inp, ent, stop);
    return;
  }
  const uint8_t playerOff = upd[0x20];
  if (inp[0x0C] != playerOff || stop[9] != playerOff || ent[9] != playerOff) {
    LOG("FastLoader: SkipOpening: Movie no tiene la forma esperada, se deja el opening");
    return;
  }
  g_playerOff = playerOff;
  g_idOff = ent[2];
  g_isPlaying = reinterpret_cast<PlayerFn_t>(aob::Rel32(inp + 0x0E));
  g_stop = reinterpret_cast<PlayerFn_t>(aob::Rel32(stop + 0x0B));
  g_opening2 = BarrelGame(g_api) == BARREL_GAME_FIRIS ? kMovieOpening2 : kMovieOpening;
  if (Hook(upd, reinterpret_cast<void*>(&Update), reinterpret_cast<void**>(&g_orig), "Movie::update"))
    LOG("FastLoader: SkipOpening activo (Movie::update en exe+0x%llX, reproductor +0x%X, video +0x%X)",
        static_cast<unsigned long long>(Rva(upd)), g_playerOff, g_idOff);
}

}  // namespace opening

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  using namespace fl;
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  if (BarrelHasPluginDescription(api))
    api->SetPluginDescription("FastLoader",
                              "Faster startup: skips the logos and the opening movie, and can load your last save on its own.");
  g_ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";

  const bool skipLogos = IniInt(L"SkipLogos", 1) != 0;
  const bool skipOpening = IniInt(L"SkipOpening", 1) != 0;
  const bool autoLoad = IniInt(L"AutoLoadLastSave", 1) != 0;
  LOG("FastLoader: config SkipLogos=%d SkipOpening=%d AutoLoadLastSave=%d", skipLogos, skipOpening, autoLoad);
  const bool sophie = BarrelGame(api) == BARREL_GAME_SOPHIE;
  const bool skipLoading = sophie && IniInt(L"SkipForcedLoading", 1) != 0;
  if (BarrelHasOptions(api)) {
    // Todo pasa al arrancar el juego: se guarda y vale la próxima vez.
    struct Item {
      const char* label;
      const char* help;
      const wchar_t* key;
      bool value;
    };
    const Item items[] = {
        {"Skip logos", "Skip the Koei Tecmo / Gust logos at startup.", L"SkipLogos", skipLogos},
        {"Skip opening", "Skip the opening movie at startup.", L"SkipOpening", skipOpening},
        {"Load last save", "Go straight into your last save (hold Ctrl to skip).", L"AutoLoadLastSave", autoLoad},
    };
    for (const Item& it : items) {
      BarrelOption o{};
      o.size = sizeof o;
      o.type = BARREL_OPTION_BOOL;
      o.flags = BARREL_OPTION_RESTART;
      o.plugin = "FastLoader";
      o.section = L"FastLoader";
      o.label = it.label;
      o.help = it.help;
      o.key = it.key;
      o.value = it.value;
      api->AddOption(&o);
    }
    if (sophie) {
      BarrelOption o{};
      o.size = sizeof o;
      o.type = BARREL_OPTION_BOOL;
      o.plugin = "FastLoader";
      o.section = L"FastLoader";
      o.label = "Skip forced loading";
      o.help = "Show Now Loading only when a load takes more than a second.";
      o.key = L"SkipForcedLoading";
      o.value = skipLoading;
      o.onChange = [](int32_t v, void*) { loading::SetSkip(v != 0); };
      api->AddOption(&o);
    }
  }

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("FastLoader: MH_Initialize falló (%s), no se hace nada", MH_StatusToString(mh));
    return;
  }
  if (skipLogos) logos::Install();
  if (skipOpening) opening::Install();
  // El registro del último slot va siempre, para que al activar
  // AutoLoadLastSave ya se sepa cuál cargar.
  autoload::InstallTracking();
  if (autoLoad) autoload::Install();
  if (sophie) loading::Install(skipLoading);
}
