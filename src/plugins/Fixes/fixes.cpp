// Sophie Fixes, Journey Fixes y Gallery Fixes: el plugin esencial de cada
// juego. Solo corrige fallas del juego; las comodidades van en Improvements y
// lo que Gust dejó sin usar en Beta Features.
//
// Los nombres son los que Gust les dio a sus versiones alpha: "Atelier Sophie
// α", "Journey α" (Firis) y "Gallery α" (Lydie & Suelle).
//
// El mismo código se compila tres veces (FIXES_NAME y FIXES_GAME, ver
// CMakeLists.txt). En otro juego no hace nada.
#include "artmap.h"
#include "bigtalk.h"
#include "chainbuttons.h"
#include "earlychars.h"
#include "feature.h"
#include "gathercursor.h"
#include "itemuse.h"
#include "mapcursor.h"
#include "menumouse.h"
#include "bigread.h"
#include "filesearch.h"
#include "nopopin.h"
#include "photomode.h"
#include "physicsrate.h"
#include "quitwait.h"
#include "screenmouse.h"
#include "textwidth.h"
#include "titlescreen.h"
#include "unpackthreads.h"
#include "voicewait.h"
#include "loadwait.h"

extern "C" void ControllerInit(const BarrelAPI* api);
extern "C" void MouseCameraInit(const BarrelAPI* api);
extern "C" void NoGpuWaitInit(const BarrelAPI* api);

namespace {

using namespace bundle;

constexpr Part kParts[] = {
    {&ControllerInit, kTrilogy, nullptr, nullptr, nullptr},
    {&MouseCameraInit, kTrilogy, nullptr, nullptr, nullptr},
    {&NoGpuWaitInit, kTrilogy, nullptr, nullptr, nullptr},
};

constexpr Feature kFeatures[] = {
    {kTrilogy, L"MenuMouseFix", "Menu mouse fix",
     "A still mouse no longer takes the selection.", "Move the mouse to select with it again.",
     [](bool on) { return menumouse::Find() && menumouse::Install(on, g_real->Log); }, &menumouse::Enable},
    {kFiris, L"ChainButtons", "Chain finisher buttons",
     "The first and fourth characters now show the right controller button.",
     nullptr, [](bool on) { return chainbuttons::Find() && chainbuttons::Install(on, g_real->Log); },
     &chainbuttons::Enable},
    {kFiris, L"BigTalk", "Talk to big characters",
     "Lets you talk to the cows.", "Their lines were already in the game.",
     [](bool on) { return bigtalk::Find() && bigtalk::Install(on, g_real->Log); }, &bigtalk::Enable},
    {kLydie, L"ItemUseControl", "Move after using items",
     "No more waiting after using an item on something in the field.", nullptr,
     [](bool on) { return itemuse::Find() && itemuse::Install(on, g_real->Log); }, &itemuse::Enable},
    {kSophie, L"WorldMapCursorFix", "World map cursor fix",
     "Cursor speed no longer depends on the FPS.", nullptr,
     [](bool on) { return mapcursor::Install(g_real->Log, on); }, &mapcursor::Enable},
    {kSophie, L"TitleScreen", "Title screen fix",
     "The logo is no longer stretched.",
     "Restart the game to see the change.",
     [](bool on) { return titlescreen::Find() && titlescreen::Install(on, g_real->Log); }, &titlescreen::Enable},
    {kSophie, L"NoPopIn", "Character pop-in fix",
     "People, enemies and objects appear all at once.", "They stay hidden until the last one loads.",
     [](bool on) { return nopopin::Find() && nopopin::Install(on, g_real->Log, g_real->gameDir); }, &nopopin::Enable},
    {kFiris, L"FileSearch", "Quick file search",
     "Shorter freezes when new people arrive.",
     "The game looks only in the folder it needs, not through all its files.",
     [](bool on) { return filesearch::Find() && filesearch::Install(on, g_real->Log, g_real->diagnostics); },
     &filesearch::Enable},
    {kLydie, L"EarlyCharacters", "Early character loading",
     "Areas load faster from your second visit.", "Characters load at the same time as the map, not after it.",
     [](bool on) { return earlychars::Find() && earlychars::Install(on, g_real->Log, g_real->gameDir); },
     &earlychars::Enable},
    // Después de NoPopIn: en Sophie se encadena a su gancho.
    {kFiris | kLydie | kSophie, L"UnpackThreads", "Multi-core loading",
     "Areas load faster.", "Several processor cores unpack the files instead of one.",
     [](bool on) {
       if (!unpackthreads::Find() ||
           !unpackthreads::Install(on, g_real->Log, g_real->diagnostics, &nopopin::ChainRead))
         return false;
       // Los mapas que vienen sin comprimir (Firis y Lydie).
       if (bigread::Find()) bigread::Install(on, g_real->Log, g_real->gameDir);
       return true;
     },
     [](bool on) { unpackthreads::Enable(on), bigread::Enable(on); }},
};

// Las letras en inglés: una sola opción, con el arreglo puesto de fábrica. En el orden de textwidth::Style.
constexpr const char* kTextLabels[] = {"Original", "Compact", "Firis", "Lydie & Suelle"};
constexpr const wchar_t* kTextValues[] = {L"original", L"compact", L"firis", L"lydie"};
constexpr const char* kTextNotes[] = {
    "Stretched tall.",
    "The smallest.",
    "Big menus and names.",
    "Big menus, smaller names and item panels.",
};

void TextStyle() {
  if (g_real->game != BARREL_GAME_SOPHIE) return;
  wchar_t saved[16] = L"";
  const std::wstring ini = std::wstring(g_real->gameDir) + L"BarrelLoader.ini";
  GetPrivateProfileStringW(L"BarrelFix", L"TextStyle", L"", saved, 16, ini.c_str());
  int style = textwidth::kLikeLydie;
  for (int i = 0; i < 4; ++i)
    if (!_wcsicmp(saved, kTextValues[i])) style = i;
  const MH_STATUS mh = MH_Initialize();
  if ((mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) || !textwidth::Find() ||
      !textwidth::Install(style, g_real->Log)) {
    g_real->Log(FIXES_NAME ": \"Text style\": no se reconoció esa parte del juego; queda como siempre");
    return;
  }
  const uint32_t choices = textwidth::HasSizes() ? 4 : 2;
  if (style >= static_cast<int>(choices)) textwidth::SetStyle(style = textwidth::kCompact);
  g_real->Log(FIXES_NAME ": \"Text style\": %ls", kTextValues[style]);
  BarrelOption o{};
  o.size = sizeof o;
  o.type = BARREL_OPTION_CHOICE;
  o.plugin = FIXES_NAME;
  o.label = "Text style";
  o.help = "Shape and size of the English letters.";
  o.section = L"BarrelFix";
  o.key = L"TextStyle";
  o.value = style;
  o.choiceLabels = kTextLabels;
  o.choiceValues = kTextValues;
  o.choiceNotes = kTextNotes;
  o.choiceCount = choices;
  o.onChange = [](int32_t v, void*) { textwidth::SetStyle(v); };
  const int id = g_real->AddOption(&o);
  if (id >= 0 && BarrelHasOptionDescription(g_real))
    g_real->SetOptionDescription(id,
                                 "Open the menu or area again to see the change.");
}

// El ratón en las pantallas que el juego dejó solo para teclas y mando. Es un
// error del juego: se corrige siempre, sin opción. Nada que ver con "Menu mouse
// fix", que solo evita que un ratón quieto jale la selección.
void ScreenMouse() {
  if (g_real->game != BARREL_GAME_LYDIE) return;
  const MH_STATUS mh = MH_Initialize();
  if ((mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) || !screenmouse::Find()) {
    g_real->Log(FIXES_NAME ": ratón en el Dressing Room: no se reconoció esa parte del juego; queda como siempre");
    return;
  }
  screenmouse::Install(g_real->Log);  // escribe en el log si quedó o si no se pudo enganchar
}

// El juego se detiene 100 ms al cambiar de voz (cada grito al atacar en el
// campo). Es un error del juego: se corrige siempre, sin opción.
void VoiceWait() {
  if (g_real->game != BARREL_GAME_LYDIE) return;
  const MH_STATUS mh = MH_Initialize();
  if ((mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) || !voicewait::Find()) {
    g_real->Log(FIXES_NAME ": voces: no se reconoció esa parte del juego; queda como siempre");
    return;
  }
  voicewait::Install(g_real->Log);  // escribe en el log si quedó o si no se pudo enganchar
}

// La ropa y el pelo calculan un paso por cuadro: a más FPS se mueven distinto.
// Se dejan como a 30, sin opción. Sophie no los calcula: ahí son animación.
void PhysicsRate() {
  if (g_real->game != BARREL_GAME_FIRIS && g_real->game != BARREL_GAME_LYDIE) return;
  const MH_STATUS mh = MH_Initialize();
  if ((mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) || !physicsrate::Find()) {
    g_real->Log(FIXES_NAME ": ropa y pelo: no se reconoció esa parte del juego; queda como siempre");
    return;
  }
  physicsrate::Install(g_real->Log);  // escribe en el log si quedó o si no se pudo enganchar
}

// END GAME en el título: el juego se queda trabado un minuto y medio antes de
// cerrarse. Se corrige siempre, sin opción.
void QuitWait() {
  if (g_real->game != BARREL_GAME_LYDIE) return;
  const MH_STATUS mh = MH_Initialize();
  if ((mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) || !quitwait::Find() || !quitwait::Install(g_real->Log))
    g_real->Log(FIXES_NAME ": cerrar el juego: no se reconoció esa parte del juego; queda como siempre");
}

// "Load Game" en el título: el juego enseña "Please wait…" 0.5 s fijos sin
// estar haciendo nada. Es un error del juego: se corrige siempre, sin opción.
void LoadGameWait() {
  if (g_real->game != BARREL_GAME_SOPHIE && g_real->game != BARREL_GAME_FIRIS && g_real->game != BARREL_GAME_LYDIE)
    return;
  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) return;
  const bool ok = g_real->game == BARREL_GAME_SOPHIE
                      ? loadwait::Find(g_real->Log) && loadwait::Install(g_real->Log, g_real->NowMs)
                      : loadwait::InstallWindowOnly(g_real->Log);
  if (!ok)
    g_real->Log(FIXES_NAME ": Load Game: no se reconoció esa parte del juego; queda como siempre");
  if (g_real->game == BARREL_GAME_FIRIS) loadwait::InstallFirisWaits(g_real->Log);
  if (g_real->game == BARREL_GAME_LYDIE) loadwait::InstallLydieWaits(g_real->Log);
}

// Sophie: al abrir el modo Fotos el juego carga a todo el grupo de uno en uno. Se
// corrige siempre, sin opción.
void PhotoMode() {
  if (g_real->game != BARREL_GAME_SOPHIE) return;
  const MH_STATUS mh = MH_Initialize();
  if ((mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) || !photomode::Find()) {
    g_real->Log(FIXES_NAME ": modo Fotos: no se reconoció esa parte del juego; queda como siempre");
    return;
  }
  photomode::Install(g_real->Log);  // escribe en el log si quedó o si no se pudo enganchar
}

// Sophie: el cursor salía cada vez que se recoge algo. Se corrige siempre, sin opción.
void GatherCursor() {
  if (g_real->game != BARREL_GAME_SOPHIE) return;
  const MH_STATUS mh = MH_Initialize();
  if ((mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) || !gathercursor::Find() ||
      !gathercursor::Install(g_real->Log))
    g_real->Log(FIXES_NAME ": cursor al recoger: no se reconoció esa parte del juego; queda como siempre");
}

// Un dato mal escrito en los archivos del juego: se corrige siempre, sin opción.
void PaintingMap() {
  if (g_real->game != BARREL_GAME_LYDIE) return;
  const MH_STATUS mh = MH_Initialize();
  const bool ok = (mh == MH_OK || mh == MH_ERROR_ALREADY_INITIALIZED) && artmap::Find() && artmap::Install(g_real->Log);
  g_real->Log(ok ? FIXES_NAME ": mapa de cuadros: corregido el tamaño de la pintura"
                 : FIXES_NAME ": mapa de cuadros: no se reconoció esa parte del juego; queda como siempre");
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!Begin(api, FIXES_NAME,
             "Problems of the PC version, without changing how the game plays."))
    return;
  if (api->game != FIXES_GAME) {
    api->Log(FIXES_NAME ": este plugin no es para este juego; no se hace nada");
    return;
  }
  RunAll(kParts);
  RunFeatures(kFeatures);
  TextStyle();
  ScreenMouse();
  VoiceWait();
  QuitWait();
  PaintingMap();
  LoadGameWait();
  PhotoMode();
  PhysicsRate();
  GatherCursor();
}
