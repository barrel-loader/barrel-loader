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
#include "feature.h"
#include "itemuse.h"
#include "mapcursor.h"
#include "menumouse.h"
#include "bigread.h"
#include "filesearch.h"
#include "nopopin.h"
#include "textwidth.h"
#include "titlescreen.h"
#include "unpackthreads.h"

extern "C" void ControllerInit(const BarrelAPI* api);
extern "C" void MouseCameraInit(const BarrelAPI* api);
extern "C" void NoGpuWaitInit(const BarrelAPI* api);

namespace {

using namespace bundle;

constexpr Part kParts[] = {
    {&ControllerInit, kTrilogy, nullptr, nullptr, nullptr},
    {&MouseCameraInit, kTrilogy, nullptr, nullptr, nullptr},
    {&NoGpuWaitInit, kFiris | kLydie, nullptr, nullptr, nullptr},
};

constexpr Feature kFeatures[] = {
    {kTrilogy, L"MenuMouseFix", "Menu mouse fix",
     "The selection no longer jumps back to a still mouse while you use keys, a controller or the wheel.",
     "In menus, a still mouse no longer takes the selection while you move with keys, a controller or the wheel. Move "
     "the mouse and it selects again.",
     [](bool on) { return menumouse::Find() && menumouse::Install(on, g_real->Log); }, &menumouse::Enable},
    {kFiris, L"ChainButtons", "Chain finisher buttons",
     "With a controller, the first and fourth characters of a chain finisher show the button that really picks them.",
     nullptr, [](bool on) { return chainbuttons::Find() && chainbuttons::Install(on, g_real->Log); },
     &chainbuttons::Enable},
    {kFiris, L"BigTalk", "Talk to big characters",
     "Lets you talk to the cows, like in Lydie & Suelle. Their lines were already in the game.", nullptr,
     [](bool on) { return bigtalk::Find() && bigtalk::Install(on, g_real->Log); }, &bigtalk::Enable},
    {kLydie, L"ItemUseControl", "Move after using items",
     "After using an item on a rock or other field object, you can move right away, like in Firis.", nullptr,
     [](bool on) { return itemuse::Find() && itemuse::Install(on, g_real->Log); }, &itemuse::Enable},
    {kSophie, L"WorldMapCursorFix", "World map cursor fix",
     "The world map cursor moves at the same speed at any FPS (as at 60).", nullptr,
     [](bool on) { return mapcursor::Install(g_real->Log, on); }, &mapcursor::Enable},
    {kSophie, L"TitleScreen", "Title screen fix",
     "The logo is no longer stretched.",
     "The logo is no longer stretched. Restart the game to see the change.",
     [](bool on) { return titlescreen::Find() && titlescreen::Install(on, g_real->Log); }, &titlescreen::Enable},
    {kSophie, L"NoPopIn", "Character pop-in fix",
     "People, enemies and objects appear all together, not one by one.",
     "The game shows an area before its people, enemies and objects finish loading, so they pop in one by one. This "
     "keeps the ones that are ready hidden until the rest arrive and then shows them all in the same frame, also "
     "after a scene. The screen never stays black any longer.",
     [](bool on) { return nopopin::Find() && nopopin::Install(on, g_real->Log, g_real->gameDir); }, &nopopin::Enable},
    {kFiris, L"FileSearch", "Quick file search",
     "Areas load faster and new people arrive with less of a hitch, for example at 6 in the morning.",
     "For every person, enemy and plant it prepares, the game reads through the names of all its files to find the "
     "right ones. This makes it look only in the folder it needs. It finds exactly the same files.",
     [](bool on) { return filesearch::Find() && filesearch::Install(on, g_real->Log, g_real->diagnostics); },
     &filesearch::Enable},
    // Después de NoPopIn: en Sophie se encadena a su gancho.
    {kFiris | kSophie, L"UnpackThreads", "Multi-core loading",
     "Areas load faster: their files are unpacked by several processor cores instead of one.",
     "The game unpacks each file with a single processor core while the others wait. This shares that work between "
     "several cores, only while loading. The files come out exactly the same. It counts from the next area you enter.",
     [](bool on) {
       if (!unpackthreads::Find() ||
           !unpackthreads::Install(on, g_real->Log, g_real->diagnostics, &nopopin::ChainRead))
         return false;
       // Los mapas que vienen sin comprimir (solo Firis).
       if (bigread::Find()) bigread::Install(on, g_real->Log, g_real->gameDir);
       return true;
     },
     [](bool on) { unpackthreads::Enable(on), bigread::Enable(on); }},
};

// Las letras en inglés: una sola opción, con el arreglo puesto de fábrica. En el orden de textwidth::Style.
constexpr const char* kTextLabels[] = {"Original", "Compact", "Firis", "Lydie & Suelle"};
constexpr const wchar_t* kTextValues[] = {L"original", L"compact", L"firis", L"lydie"};
constexpr const char* kTextNotes[] = {
    "Stretched tall, as the game draws them.",
    "Normal letters, the smallest of the three.",
    "Normal letters. Menus and names as big as in Atelier Firis.",
    "Normal letters. Menus as big as in Atelier Lydie & Suelle, with smaller names and item panels.",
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
  o.help = "The game stretches its English letters. Pick how you want them.";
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
                                 "The game squeezes English letters but keeps their full height, so they look stretched tall. "
                                 "This gives them back their shape, in the size you like. Messages never take more lines. "
                                 "Open the menu or area again to see the change.");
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
             "Fixes what is broken in the PC version: stutter, controllers, the mouse camera and more. "
             "It does not change how the game plays."))
    return;
  if (api->game != FIXES_GAME) {
    api->Log(FIXES_NAME ": este plugin no es para este juego; no se hace nada");
    return;
  }
  RunAll(kParts);
  RunFeatures(kFeatures);
  TextStyle();
  PaintingMap();
}
