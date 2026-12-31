#include "ui.h"

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <xinput.h>

#include <MinHook.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <atomic>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include "barrel.h"
#include "diag.h"
#include "game.h"
#include "input.h"
#include "keywords.h"
#include "log.h"
#include "mods.h"
#include "options.h"
#include "plugins.h"
#include "render.h"

namespace barrel::ui {
namespace {

using render::Color;
using render::Rect;

// --- Medidas de la pantalla de Opciones del juego (uil_a18_system_option.xml) ---
constexpr float kTexToVirtual = 720.0f / 1080.0f;     // las texturas de UI son de 1080p
constexpr float kRowY = 153, kRowStep = 42.09f;
constexpr int kRowsVisible = 12;
constexpr float kRowW = 387, kRowH = 39;
// Ayuda de abajo: ancho de la hoja (sin salirse del pergamino) y renglones.
constexpr float kHelpW = kRowW + 20, kHelpSize = 16, kHelpMinSize = 12, kHelpLineH = 18;
constexpr int kHelpMaxLines = 3;

// --- Panel del mod a la derecha, como la ayuda de la Enciclopedia
// (uil_a18_library06.xml, node_help): foto con marco y cuadro de texto. ---
constexpr float kPanelX = 708, kPanelY = 112;
constexpr float kPhotoW = 505, kPhotoH = 290;               // marco
constexpr float kPicX = 6, kPicY = 5, kPicW = 494, kPicH = 279;  // la imagen dentro (16:9)
constexpr float kNoteX = -14, kNoteY = kPhotoH + 12, kNoteW = 543, kNoteH = 158;
constexpr float kNoteTextX = 38, kNoteTextY = 22, kNoteTextW = 470;
constexpr float kNoteSize = 20, kNoteMinSize = 15, kNoteLineH = 31;
constexpr float kVersionSize = 16;
constexpr int kNoteMaxLines = 4;
constexpr Color kCream{0.97f, 0.93f, 0.84f, 1};
// Recortes que cambian de juego. Los XML de Lydie & Suelle son de 4K
// (resolution_hd="2160") pero sus texturas de PC vienen a la mitad: mismas
// medidas que Firis dividiendo entre 2.
struct Slice {  // recorte de 9 cortes: márgenes izquierda, arriba, derecha, abajo
  Rect uv;
  float l, t, r, b;
};
struct Skin {
  // La libreta (kNotebook) va a la izquierda, para que a la derecha quepa el
  // panel del mod. titleX es el centro de la hoja; rowX, donde empieza el texto.
  Rect notebookUv;
  float notebookX, notebookY, titleX, rowX;
  Slice highlight;        // barra de selección (kWindow2)
  Rect arrowLUv, arrowRUv;
  Slice photo;            // marco de la vista previa (kLibrary)
  Slice note;             // cuadro de la descripción (kWindow0)
  Slice paper;            // hoja de la lista desplegable (kWindow0)
  Slice track, thumb;     // barra de desplazamiento (kWindow0)
  Rect check;             // palomita del valor actual (kWindow0)
  float noteUp = 0;       // cuánto sube el texto de la descripción
};
constexpr Skin kFirisSkin{
    {5, 0, 1088, 1127}, -20, -4, -20 + 1088 * kTexToVirtual / 2, 237,  // gen_a18_bg_accessory03 (como Opciones, 210 px a la izquierda)
    {{471, 4, 292, 58}, 33, 15, 219, 15},      // gen_a18_win03_hl (textura 2)
    {370, 4, 32, 56}, {330, 4, 32, 56},        // gen_a18_system01_dk_l/r
    {{580, 376, 172, 140}, 17, 13, 17, 19},    // gen_a18_library01_pb
    {{208, 200, 542, 236}, 85, 103, 286, 83},  // gen_a18_win01_w04
    {{0, 402, 192, 193}, 64, 65, 64, 64},      // gen_a18_win01_w03
    {{719, 456, 42, 253}, 0, 119, 42, 120},    // gen_a18_win01_scr01_u
    {{696, 490, 15, 139}, 0, 55, 15, 50},      // gen_a18_win01_scr01_o
    {571, 131, 80, 64}};                       // gen_a18_win01_checkicon01
constexpr Skin kLydieSkin{
    {5, 0, 1088, 1127}, -20, -4, -20 + 1088 * kTexToVirtual / 2, 237,  // gen_a19_bg_accessory03
    {{472.5f, 200.5f, 292, 59}, 33, 15.5f, 219, 15},  // gen_a19_win02_hl (textura 1)
    {378.5f, 4, 32, 56}, {338.5f, 4, 32, 56},  // gen_a19_system01_dk_l/r
    {{580, 376, 172, 140}, 17, 13, 17, 19},    // gen_a19_library01_pb
    {{203, 499, 542, 236}, 85, 103, 286, 83},  // gen_a19_win01_w04
    {{6, 408, 192, 193}, 64, 65, 64, 64},      // gen_a19_win01_w03
    {{719, 103, 42, 239}, 0, 112, 42, 113},    // gen_a19_win01_scr01_u
    {{695.5f, 103, 15, 139}, 0, 55, 15, 50},   // gen_a19_win01_scr01_o
    {466.5f, 106, 65, 59},                     // gen_a19_win01_checkicon01
    6};                                        // la hoja trae renglones: la letra va arriba de ellos
// Sophie: el libro abierto de sus menús (uil_a17_bg01.xml), a toda la
// pantalla: la lista va en la hoja izquierda y el panel en la derecha.
constexpr Skin kSophieSkin{
    {0, 0, 2020, 1282}, -36, -51, 320, 136,    // etc_a17_bg_0001
    {{416, 0, 292, 58}, 33, 15, 179, 15},      // gen_a17_win01_hl (textura 0)
    {386, 151, 32, 48}, {386, 199, 32, 48},    // gen_a17_system01_dk_l/r
    {{568, 0, 166, 132}, 14, 11, 14, 13},      // gen_a17_library01_pb, sin el borde vacío
    {{0, 608, 640, 155}, 126, 44, 151, 56},    // gen_a17_win01_bookserif01
    {{0, 415, 192, 193}, 64, 65, 64, 64},      // gen_a17_win01_w03
    {{726, 0, 42, 253}, 0, 90, 42, 97},        // gen_a17_win01_scr01_u
    {{738, 611, 15, 139}, 0, 55, 15, 50},      // gen_a17_win01_scr01_o
    {640, 671, 80, 64}};                       // gen_a17_win01_checkicon02
const Skin* g_skin = &kFirisSkin;
constexpr float kArrowLX = 186, kArrowRX = 353, kValueX = 279;
constexpr float kFontSize = 20;
constexpr float kLabelW = 182, kValueW = 138;  // lo que cabe antes de las flechas y entre ellas
// Texto debajo de una opción (BarrelOption::choiceNotes, SetOptionNote).
constexpr float kGroupSize = 18, kGroupIndent = 10;  // título de sección y sangría de sus opciones
constexpr float kSubSize = 16, kSubMinSize = 12, kSubLineH = 18, kSubX = 12, kSubW = kRowW - 40;
// Lista desplegable: una hoja a la derecha, encima del panel del mod.
constexpr float kDropX = 690, kDropY = 40, kDropW = 572, kDropH = 640;
constexpr float kDropInX = kDropX + 34, kDropInW = kDropW - 68 - 28;  // sin la barra
constexpr float kDropRowsY = kDropY + 84, kDropRowH = 27, kDropSize = 18, kDropNoteSize = 15;
constexpr int kDropRows = 19;
constexpr float kBarX = kDropX + kDropW - 56, kBarY = kDropRowsY - 6, kBarW = 28, kBarH = kDropRowH * kDropRows + 12;
constexpr Color kBrown{53 / 255.f, 19 / 255.f, 0, 1};  // TEXTCOLOR_BROWN
constexpr Color kFaded{53 / 255.f, 19 / 255.f, 0, 0.45f};
constexpr Color kSoft{53 / 255.f, 19 / 255.f, 0, 0.75f};
constexpr Color kMain{0.04f, 0.31f, 0.58f, 1};  // "Barrel Loader" en la lista: el principal
constexpr Color kWarn{0.72f, 0.05f, 0.03f, 1};  // notas que empiezan con <CLRE>

std::wstring g_gameDir;
std::atomic<bool> g_open{false};
bool g_blockUntilRelease = false;
HWND g_hwnd = nullptr;

int g_menuKey = VK_F10;
int g_menuKeyId = -1;

// Lo que abre y cierra el menú con el mando (padcombo.h).
constexpr const char* kPadLabels[] = {"Off", "Select + Start", "L3 + R3"};
constexpr const wchar_t* kPadValues[] = {L"Off", L"SelectStart", L"L3R3"};
constexpr const char* kPadNotes[] = {
    "",
    "Nintendo: - and +. PlayStation: Share and Options. Xbox: View and Menu.",
    "Press both sticks in.",
};
constexpr uint16_t kPadMasks[] = {0, XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START,
                                  XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB};
int g_pad = 1;
bool g_keyWasDown = false;

// Estado del menú (hilo de render).
int g_sel = 0, g_scroll = 0;
bool g_capturing = false;
int g_rowsVisible = kRowsVisible;  // una menos si la ayuda ocupa varios renglones
std::string g_note;
ULONGLONG g_noteUntil = 0;

// --- Vistas: lista de mods (con búsqueda y páginas) y opciones de un mod ---
enum View { kList, kMod, kPage };  // kPage: ver itempage.h
enum RowKind { kRowSearch, kRowMod, kRowEmpty, kRowPager, kRowGroup, kRowOption, kRowNote, kRowPage, kRowSave, kRowBack, kRowClose };
struct Row {
  RowKind kind;
  int index = -1;  // kRowMod: índice en Mods(); kRowGroup, kRowOption y kRowNote: id de la opción; kRowPage: en g_pages
  int slot = 0;    // renglón de la libreta
};
// Lista: renglón 0 = búsqueda, 1..9 = mods, 10 = páginas, 11 = cerrar.
// Un mod: sus opciones desde el 0. El título va en la hoja doblada de arriba.
constexpr int kModsPerPage = 9;
constexpr float kTitleY = 26, kTitleSize = 44, kTitleMaxW = 440;
constexpr const char* kSelf = "Barrel Loader";

View g_view = kList;
std::vector<BarrelItemPage> g_pages;  // las registran los plugins al iniciar
int g_mod = 0;          // mod abierto (índice en Mods())
int g_listPage = 0;
std::string g_search;
int g_panelMod = -1;  // último mod señalado en la lista (índice en Mods())
// Dónde estaba el menú al cerrarse, para abrirlo ahí mismo (mientras viva el
// juego). El mod va por nombre: su índice cambia si se registra otro plugin.
struct Place {
  View view = kList;
  std::string mod;  // el abierto o el señalado en la lista; vacío = ninguno
  Row row{kRowClose};
  int scroll = 0;
  bool searching = false;
} g_last;

bool Selectable(RowKind k) { return k != kRowSearch && k != kRowEmpty && k != kRowNote && k != kRowGroup; }

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  return s;
}

// Nombre para mostrar: los que vienen pegados salen separados ("TwinFollow" ->
// "Twin Follow", "NoHUD" -> "No HUD", "FaceNPC" -> "Face NPC"). Los que ya traen
// espacio se quedan igual. Solo para dibujar: fotos, ini y opciones siguen con
// el nombre de siempre.
std::string Spaced(const std::string& s) {
  // El reloj viene de Atelier Lydie & Suelle: el nombre lleva a las dos.
  if (s == "LydieTime") return "Lydie & Suelle Time";
  if (s.find(' ') != std::string::npos) return s;
  std::string r;
  for (size_t i = 0; i < s.size(); ++i) {
    const auto c = static_cast<unsigned char>(s[i]);
    if (i > 0 && isupper(c)) {
      const auto prev = static_cast<unsigned char>(s[i - 1]);
      const bool nextLower = i + 1 < s.size() && islower(static_cast<unsigned char>(s[i + 1]));
      if (islower(prev) || (isupper(prev) && nextLower)) r += ' ';
    }
    r += s[i];
  }
  return r;
}

// Barrel Loader primero; luego, en orden alfabético, todo plugin cargado o
// que registró opciones. Los espacios no cuentan: "Modern Features" (opciones)
// y ModernFeatures.dll son el mismo.
// Orden de la lista: Barrel Loader, los Fixes del juego, Graphics, Controller
// (los de base, que reemplazan al launcher) y lo demás por nombre.
int Rank(const std::string& mod) {
  if (mod == kSelf) return 0;
  if (mod == "Sophie Fixes" || mod == "Journey Fixes" || mod == "Gallery Fixes") return 1;
  if (mod == "Graphics") return 2;
  if (mod == "Controller") return 3;
  return 4;
}

std::vector<std::string> Mods() {
  std::vector<std::string> m;
  auto add = [&](const std::string& n) {
    auto key = [](std::string s) {
      s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
      return Lower(s);
    };
    for (const auto& x : m)
      if (key(x) == key(n)) return;
    m.push_back(n);
  };
  for (const auto& o : options::All()) add(o.plugin);
  for (const auto& p : plugins::Loaded()) add(p);
  std::sort(m.begin(), m.end(), [](const std::string& a, const std::string& b) {
    if (Rank(a) != Rank(b)) return Rank(a) < Rank(b);
    return Lower(a) < Lower(b);
  });
  return m;
}

std::vector<std::string> Words(const std::string& query) {
  std::vector<std::string> words;
  std::string w;
  for (char c : query + " ") {
    if (c != ' ') w += c;
    else if (!w.empty()) words.push_back(w), w.clear();
  }
  return words;
}

// " max fps ": en minúsculas y con los signos como espacios. Buscar " " + palabra
// encuentra solo donde empieza una ("aa" no sale por "Isaac").
std::string PlainWords(const std::string& text) {
  std::string t = " ";
  for (char c : Lower(text)) t += isalnum(static_cast<unsigned char>(c)) || (c & 0x80) ? c : ' ';
  return t + " ";
}

bool HasWords(const std::string& hay, const std::vector<std::string>& words) {
  for (const auto& w : words)
    if (hay.find(" " + w) == std::string::npos) return false;
  return !words.empty();
}

std::string KeywordsOf(const std::string& name) {
  for (const auto& k : kKeywords)
    if (Lower(k.of) == Lower(name)) return k.words;
  return {};
}

// Lo que encuentra la búsqueda: primero los mods por su nombre, luego los que
// tienen una opción que se llama así, luego por palabra clave y al final por la
// ayuda. "option" es la opción que coincidió, para enseñarla en la fila; vacía
// si fue el mod.
struct Hit {
  int mod;
  int rank;
  std::string option;
};

std::vector<Hit> FindHits(const std::vector<std::string>& mods) {
  std::vector<Hit> r;
  const std::string q = Lower(g_search);
  const auto words = Words(PlainWords(q));
  // Con una sola letra casi todo coincide: solo nombres de mods.
  const bool inside = q.size() >= 2;
  for (int i = 0; i < static_cast<int>(mods.size()); ++i) {
    Hit hit{i, 4, {}};
    auto consider = [&](int rank, const std::string& hay, const std::string& option) {
      if (rank < hit.rank && HasWords(hay, words)) hit.rank = rank, hit.option = option;
    };
    if (q.empty() || Lower(mods[i]).find(q) != std::string::npos ||
        Lower(Spaced(mods[i])).find(q) != std::string::npos) {
      hit.rank = 0;
    } else if (inside) {
      const std::string own = mods[i] + " " + KeywordsOf(mods[i]);
      consider(2, PlainWords(own), {});
      auto look = [&](const std::string& label, const std::string& group, const std::string& help) {
        const std::string named = group + " " + label, keyed = named + " " + KeywordsOf(label);
        consider(1, PlainWords(named), label);
        consider(2, PlainWords(keyed), label);
        consider(3, PlainWords(own + " " + keyed + " " + help), label);
      };
      for (const auto& o : options::All())
        if (Lower(o.plugin) == Lower(mods[i])) look(o.label, o.group, o.help);
      for (const auto& p : g_pages)
        if (Lower(p.plugin) == Lower(mods[i])) look(p.label, {}, p.help ? p.help : "");
    }
    if (hit.rank < 4) r.push_back(std::move(hit));
  }
  std::stable_sort(r.begin(), r.end(), [](const Hit& a, const Hit& b) { return a.rank < b.rank; });
  return r;
}

// El menú la pide varias veces por cuadro: se guarda la última.
const std::vector<Hit>& Hits(const std::vector<std::string>& mods) {
  static std::vector<Hit> hits;
  static std::vector<std::string> forMods;
  static std::string forSearch;
  static size_t forOptions = ~size_t{0}, forPages = 0;
  if (forOptions != options::All().size() || forPages != g_pages.size() || forSearch != g_search || forMods != mods) {
    hits = FindHits(mods);
    forMods = mods, forSearch = g_search, forOptions = options::All().size(), forPages = g_pages.size();
  }
  return hits;
}

std::vector<int> Filtered(const std::vector<std::string>& mods) {
  std::vector<int> r;
  for (const Hit& h : Hits(mods)) r.push_back(h.mod);
  return r;
}

// La opción por la que salió este mod en la búsqueda, o vacía.
std::string HitOption(const std::vector<std::string>& mods, int mod) {
  for (const Hit& h : Hits(mods))
    if (h.mod == mod) return h.option;
  return {};
}

int PageCount(int n) { return std::max(1, (n + kModsPerPage - 1) / kModsPerPage); }

std::vector<int> OptionsOf(const std::string& mod) {
  std::vector<int> r;
  const auto& all = options::All();
  for (int i = 0; i < static_cast<int>(all.size()); ++i)
    if (Lower(all[i].plugin) == Lower(mod)) r.push_back(i);
  return r;
}

std::vector<Row> Rows(const std::vector<std::string>& mods) {
  std::vector<Row> r;
  if (g_view == kList) {
    const auto f = Filtered(mods);
    const int pages = PageCount(static_cast<int>(f.size()));
    if (g_listPage >= pages) g_listPage = pages - 1;
    r.push_back({kRowSearch, -1, 0});
    const int first = g_listPage * kModsPerPage;
    for (int k = 0; k < kModsPerPage && first + k < static_cast<int>(f.size()); ++k)
      r.push_back({kRowMod, f[first + k], 1 + k});
    if (f.empty()) r.push_back({kRowEmpty, -1, 1});
    if (pages > 1) r.push_back({kRowPager, -1, kModsPerPage + 1});
    r.push_back({kRowClose, -1, kModsPerPage + 2});
  } else {
    const auto opts = g_mod < static_cast<int>(mods.size()) ? OptionsOf(mods[g_mod]) : std::vector<int>{};
    int slot = 0;
    std::string group;
    for (int id : opts) {
      const std::string& g = options::All()[id].group;
      if (!g.empty() && g != group) r.push_back({kRowGroup, id, slot++});
      group = g;
      r.push_back({kRowOption, id, slot++});
      if (options::HasNote(id)) r.push_back({kRowNote, id, slot++});
    }
    bool pages = false;
    for (int i = 0; i < static_cast<int>(g_pages.size()) && g_mod < static_cast<int>(mods.size()); ++i)
      if (Lower(g_pages[i].plugin) == Lower(mods[g_mod])) r.push_back({kRowPage, i, slot++}), pages = true;
    if (opts.empty() && !pages) r.push_back({kRowEmpty, -1, slot++});
    if (!opts.empty()) r.push_back({kRowSave, -1, slot++});
    r.push_back({kRowBack, -1, slot++});
  }
  return r;
}

int FirstSelectable(const std::vector<Row>& rows) {
  for (int i = 0; i < static_cast<int>(rows.size()); ++i)
    if (Selectable(rows[i].kind)) return i;
  return 0;
}

void Note(const std::string& s) {
  g_note = s;
  g_noteUntil = GetTickCount64() + 2500;
}

// toMod: en la página del mod de antes (se pudo llegar a otro con Q y E).
void ShowList(bool toMod) {
  g_view = kList;
  g_scroll = 0;
  input::SetTextMode(true);
  const auto mods = Mods();
  if (toMod) {
    const auto f = Filtered(mods);
    const auto it = std::find(f.begin(), f.end(), g_mod);
    if (it != f.end()) g_listPage = static_cast<int>(it - f.begin()) / kModsPerPage;
  }
  const auto rows = Rows(mods);
  g_sel = FirstSelectable(rows);
  // Volver con el mod de antes seleccionado.
  for (int i = 0; i < static_cast<int>(rows.size()); ++i)
    if (rows[i].kind == kRowMod && rows[i].index == g_mod) g_sel = i;
}

void ShowMod(int mod) {
  g_view = kMod;
  g_mod = mod;
  g_scroll = 0;
  g_capturing = false;
  input::SetTextMode(false);
  g_sel = FirstSelectable(Rows(Mods()));
}

void OpenPage(int page);  // itempage.h
void UpdatePage(const input::State& in);
void DrawPage(const input::State& in);

// Para buscar: en minúsculas, y otra vez sin signos, porque solo se pueden
// escribir letras, números y espacios ("ev0123" también encuentra "EV_0123").
std::string SearchText(const std::string& text) {
  const std::string t = Lower(text);
  std::string plain;
  for (char c : t)
    if (c == ' ' || isalnum(static_cast<unsigned char>(c)) || (c & 0x80)) plain += c;
  return t + "\n" + plain;
}

// --- Lista desplegable de una opción CHOICE ---
struct Drop {
  bool open = false;
  int id = -1;
  std::string query;
  std::vector<std::string> hay;  // valor + texto, en minúsculas, con y sin signos
  std::vector<int> items;        // valores que pasan la búsqueda
  int sel = 0, top = 0;          // posiciones en items
  bool dragging = false;
} g_drop;

// Con dos valores no hace falta: Enter lo cambia.
bool HasList(const options::Option& o) { return o.type == BARREL_OPTION_CHOICE && o.maxValue >= 2; }

void DropClampTop() {
  g_drop.top = std::clamp(g_drop.top, 0, std::max(0, static_cast<int>(g_drop.items.size()) - kDropRows));
}

void DropShowSel() {
  if (g_drop.sel < g_drop.top) g_drop.top = g_drop.sel;
  if (g_drop.sel >= g_drop.top + kDropRows) g_drop.top = g_drop.sel - kDropRows + 1;
  DropClampTop();
}

// Todas las palabras tienen que estar, en cualquier orden. Se queda en el
// valor que tenía la opción si sigue en la lista.
void DropFilter() {
  const auto words = Words(g_drop.query);
  g_drop.items.clear();
  g_drop.sel = 0;
  const int now = options::All()[g_drop.id].value;
  for (int i = 0; i < static_cast<int>(g_drop.hay.size()); ++i) {
    if (!std::all_of(words.begin(), words.end(),
                     [&](const std::string& x) { return g_drop.hay[i].find(x) != std::string::npos; }))
      continue;
    if (i == now) g_drop.sel = static_cast<int>(g_drop.items.size());
    g_drop.items.push_back(i);
  }
  g_drop.top = g_drop.sel - kDropRows / 2;
  DropClampTop();
}

// Una nota que empieza con <CLRE> es un aviso y va en rojo, toda. Son las marcas
// que el juego usa en sus textos; <CLNR> (color normal) se acepta y no se enseña.
struct NoteLook {
  std::string text;
  Color color;
};

NoteLook ParseNote(const std::string& raw) {
  NoteLook n{raw, raw.starts_with("<CLRE>") ? kWarn : kSoft};
  for (const char* tag : {"<CLRE>", "<CLNR>"}) {
    for (size_t at; (at = n.text.find(tag)) != std::string::npos;) n.text.erase(at, std::strlen(tag));
  }
  return n;
}

void OpenDrop(int id) {
  const auto& o = options::All()[id];
  g_drop = {};
  g_drop.open = true;
  g_drop.id = id;
  g_drop.hay.reserve(o.choiceLabels.size());
  for (size_t i = 0; i < o.choiceLabels.size(); ++i) {
    std::string t = o.choiceLabels[i];
    if (i < o.choiceNotes.size()) t += " " + ParseNote(o.choiceNotes[i]).text;
    g_drop.hay.push_back(SearchText(t));
  }
  DropFilter();
  input::SetTextMode(true);
}

void CloseDrop() {
  g_drop = {};
  input::SetTextMode(false);
}

void RememberPlace() {
  const auto mods = Mods();
  const auto rows = Rows(mods);
  g_last = {};
  g_last.view = g_view;
  g_last.scroll = g_scroll;
  g_last.searching = !g_search.empty();
  if (g_sel < static_cast<int>(rows.size())) g_last.row = rows[g_sel];
  const int mod = g_view != kList ? g_mod : g_last.row.kind == kRowMod ? g_last.row.index : -1;
  if (mod >= 0 && mod < static_cast<int>(mods.size())) g_last.mod = mods[mod];
}

void RestorePlace() {
  const auto mods = Mods();
  const auto it = std::find(mods.begin(), mods.end(), g_last.mod);
  const bool found = !g_last.mod.empty() && it != mods.end();
  if (found) g_mod = static_cast<int>(it - mods.begin());
  if (g_last.view == kList || !found) {
    // La búsqueda no se guarda: sin ella, la página que se veía ya es otra.
    if (g_last.searching) g_listPage = 0;
    ShowList(found);
    return;
  }
  ShowMod(g_mod);
  g_scroll = g_last.scroll;
  const auto rows = Rows(mods);
  for (int i = 0; i < static_cast<int>(rows.size()); ++i)
    if (rows[i].kind == g_last.row.kind && rows[i].index == g_last.row.index) g_sel = i;
  if (g_last.view == kPage && rows[g_sel].kind == kRowPage) OpenPage(rows[g_sel].index);
}

void DoClose(const char* why) {
  if (!g_open.load()) return;
  RememberPlace();
  g_drop = {};
  g_open.store(false);
  g_capturing = false;
  input::SetTextMode(false);
  g_blockUntilRelease = true;  // el juego sigue sin ver la tecla con la que se cerró
  if (options::Dirty())
    log::Write("menú: cerrado (%s); sin guardar: %s", why, options::DirtyList().c_str());
  else
    log::Write("menú: cerrado (%s)", why);
}

void DoOpen() {
  if (g_open.load()) return;
  g_search.clear();
  RestorePlace();  // modo texto antes de ResetEdges: las letras no navegan
  input::ResetEdges(g_hwnd);
  input::SetBlocking(true);
  g_open.store(true);
  g_capturing = false;
  g_note.clear();
  log::Write("menú: abierto");
}

void Step(const options::Option& o, int id, int dir, bool wrap) {
  int v = o.value + dir * o.step;
  if (o.type == BARREL_OPTION_KEY) return;
  if (v > o.maxValue) v = wrap ? o.minValue : o.maxValue;
  if (v < o.minValue) v = wrap ? o.maxValue : o.minValue;
  options::Change(id, v);
}

// La selección se queda donde estaba: en la fila de páginas (o Close) si ahí
// estaba, o en el mismo renglón de mod (el último, si la página trae menos).
// Así, cambiar de página con el ratón encima de "Page" no salta a otra fila.
void ChangeListPage(int dir, int pages) {
  if (pages <= 1) return;
  const auto mods = Mods();
  auto rows = Rows(mods);
  const Row was = g_sel < static_cast<int>(rows.size()) ? rows[g_sel] : Row{kRowMod, -1, 1};
  g_listPage = (g_listPage + dir + pages) % pages;
  rows = Rows(mods);
  int pick = -1;
  for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
    if (rows[i].kind != was.kind) continue;
    if (was.kind != kRowMod || rows[i].slot <= was.slot) pick = i;  // mod: el mismo renglón o el último
    if (was.kind != kRowMod) break;
  }
  g_sel = pick >= 0 ? pick : FirstSelectable(rows);
}

void ChangeMod(int dir, int count) {
  if (count <= 1) return;
  ShowMod((g_mod + dir + count) % count);
}

void Back() {
  if (g_view == kMod) {
    ShowList(true);
  } else if (!g_search.empty()) {
    g_search.clear();
    g_listPage = 0;
    g_sel = FirstSelectable(Rows(Mods()));
  } else {
    DoClose("botón Atrás");
  }
}

void Activate(const Row& r, int pages) {
  switch (r.kind) {
    case kRowMod:
      ShowMod(r.index);
      break;
    case kRowPager:
      ChangeListPage(1, pages);
      break;
    case kRowOption: {
      const auto& o = options::All()[r.index];
      if (!options::IsEnabled(r.index)) break;  // en gris
      if (o.type == BARREL_OPTION_KEY) g_capturing = true;
      else if (HasList(o)) OpenDrop(r.index);
      else Step(o, r.index, 1, true);
      break;
    }
    case kRowPage:
      OpenPage(r.index);
      break;
    case kRowSave: {
      const int n = options::Save();
      Note(n ? "Saved to BarrelLoader.ini" : "Nothing to save");
      break;
    }
    case kRowBack:
      ShowList(true);
      break;
    case kRowClose:
      DoClose("fila Close");
      break;
    default:
      break;
  }
}

float RowY(int slot) { return kRowY + kRowStep * slot; }
// Renglón en pantalla; fuera de 0..g_rowsVisible-1 no se ve.
int SlotOf(const Row& r) { return g_view == kMod ? r.slot - g_scroll : r.slot; }
bool Visible(int slot) { return slot >= 0 && slot < g_rowsVisible; }

void MoveSel(const std::vector<Row>& rows, int dir) {
  const int n = static_cast<int>(rows.size());
  for (int k = 0; k < n; ++k) {
    g_sel = (g_sel + dir + n) % n;
    if (Selectable(rows[g_sel].kind)) return;
  }
}

// Posición en la lista bajo el ratón, o -1.
int DropHover(float mx, float my) {
  if (mx < kDropInX - 8 || mx >= kBarX - 4 || my < kDropRowsY - 3) return -1;
  const int i = static_cast<int>((my - (kDropRowsY - 3)) / kDropRowH);
  return i < kDropRows && g_drop.top + i < static_cast<int>(g_drop.items.size()) ? g_drop.top + i : -1;
}

void UpdateDrop(const input::State& in) {
  const int id = g_drop.id;
  if (!options::IsEnabled(id)) {  // quedó en gris con la lista abierta
    CloseDrop();
    return;
  }
  if (in.typed[0] || in.erase) {
    if (in.erase && !g_drop.query.empty()) g_drop.query.pop_back();
    if (g_drop.query.size() < 32) g_drop.query += in.typed;
    DropFilter();
    return;
  }
  const int n = static_cast<int>(g_drop.items.size());
  float mx = -1, my = -1;
  int hover = -1;
  if (in.mouseX >= 0) {
    render::ToVirtual(in.mouseX, in.mouseY, &mx, &my);
    hover = DropHover(mx, my);
  }
  const bool click = (in.pressed & input::kClick) != 0;

  // Barra de desplazamiento.
  if (!(in.down & input::kClick)) g_drop.dragging = false;
  if (click && n > kDropRows && mx >= kBarX - 4 && mx < kBarX + kBarW + 4 && my >= kBarY && my < kBarY + kBarH)
    g_drop.dragging = true;
  if (g_drop.dragging) {
    const float f = std::clamp((my - kBarY - 30) / (kBarH - 60), 0.0f, 1.0f);
    g_drop.top = static_cast<int>(f * static_cast<float>(n - kDropRows) + 0.5f);
    DropClampTop();
    g_drop.sel = std::clamp(g_drop.sel, g_drop.top, std::min(n, g_drop.top + kDropRows) - 1);
    return;
  }

  if (in.wheel) {  // mueve la hoja, como en cualquier lista; la selección se queda a la vista
    g_drop.top -= in.wheel * 3;
    DropClampTop();
    if (n) g_drop.sel = std::clamp(g_drop.sel, g_drop.top, std::min(n, g_drop.top + kDropRows) - 1);
    hover = DropHover(mx, my);
  }
  if (hover >= 0 && in.mouseMoved) g_drop.sel = hover;

  int move = 0;
  if (in.pressed & input::kUp) move = -1;
  if (in.pressed & input::kDown) move = 1;
  if (in.pressed & (input::kPrevPage | input::kLeft)) move = -(kDropRows - 1);
  if (in.pressed & (input::kNextPage | input::kRight)) move = kDropRows - 1;
  if (in.anyKey == VK_HOME) move = -n;
  if (in.anyKey == VK_END) move = n;
  if (move && n) {
    // De uno en uno da la vuelta; las páginas se detienen en la orilla.
    if (move == 1 || move == -1) g_drop.sel = (g_drop.sel + move + n) % n;
    else g_drop.sel = std::clamp(g_drop.sel + move, 0, n - 1);
    DropShowSel();
  }

  if ((in.pressed & input::kAccept) || (click && hover >= 0)) {
    const int at = click && hover >= 0 ? hover : g_drop.sel;
    if (at < n) {
      const int value = g_drop.items[at];
      CloseDrop();
      options::Change(id, value);
    }
  } else if (in.pressed & input::kBack) {
    if (g_drop.query.empty()) {
      CloseDrop();
    } else {
      g_drop.query.clear();
      DropFilter();
    }
  } else if (click && (mx < kDropX || mx > kDropX + kDropW || my < kDropY || my > kDropY + kDropH)) {
    CloseDrop();  // clic afuera
  }
}

void UpdateMenu(const input::State& in) {
  if (g_view == kPage) {
    UpdatePage(in);
    return;
  }
  if (g_drop.open) {
    UpdateDrop(in);
    return;
  }
  const auto mods = Mods();
  auto rows = Rows(mods);
  const int n = static_cast<int>(rows.size());
  if (g_sel >= n || !Selectable(rows[g_sel].kind)) g_sel = FirstSelectable(rows);
  const int pages = PageCount(static_cast<int>(Filtered(mods).size()));

  if (g_capturing) {
    const int id = rows[g_sel].index;
    if (in.anyKey == VK_ESCAPE || (in.pressed & input::kBack) || rows[g_sel].kind != kRowOption ||
        !options::IsEnabled(id)) {
      g_capturing = false;
    } else if (in.anyKey) {
      options::Change(id, in.anyKey);
      g_capturing = false;
    }
    return;
  }

  // Búsqueda (solo en la lista).
  if (g_view == kList && (in.typed[0] || in.erase)) {
    if (in.erase && !g_search.empty()) g_search.pop_back();
    if (g_search.size() < 24) g_search += in.typed;
    g_listPage = 0;
    rows = Rows(mods);
    g_sel = FirstSelectable(rows);
    return;
  }

  // Ratón: la fila bajo el cursor.
  float mx = -1, my = -1;
  int hover = -1;
  if (in.mouseX >= 0) {
    render::ToVirtual(in.mouseX, in.mouseY, &mx, &my);
    for (int i = 0; i < n; ++i) {
      const int slot = SlotOf(rows[i]);
      if (!Visible(slot) || !Selectable(rows[i].kind)) continue;
      const float y = RowY(slot);
      if (mx >= g_skin->rowX - 10 && mx < g_skin->rowX - 10 + kRowW && my >= y - 8 && my < y - 8 + kRowStep) hover = i;
    }
    if (hover >= 0 && in.mouseMoved) g_sel = hover;
  }

  if (in.pressed & input::kUp) MoveSel(rows, -1);
  if (in.pressed & input::kDown) MoveSel(rows, 1);
  if (in.wheel) {
    if (g_view == kList) ChangeListPage(in.wheel > 0 ? -1 : 1, pages);
    else MoveSel(rows, in.wheel > 0 ? -1 : 1);
  }
  if (in.pressed & (input::kPrevPage | input::kNextPage)) {
    const int dir = (in.pressed & input::kPrevPage) ? -1 : 1;
    if (g_view == kList) ChangeListPage(dir, pages);
    else ChangeMod(dir, static_cast<int>(mods.size()));
    return;
  }

  rows = Rows(mods);
  if (g_sel >= static_cast<int>(rows.size())) g_sel = FirstSelectable(rows);
  int dir = (in.pressed & input::kRight) ? 1 : (in.pressed & input::kLeft) ? -1 : 0;
  bool accept = (in.pressed & input::kAccept) != 0;
  if ((in.pressed & input::kClick) && hover >= 0) {
    g_sel = hover;
    // Las flechas solo cuentan en las filas que las dibujan; en un mod el clic
    // siempre entra, sin importar en qué parte de la fila caiga.
    const Row& hr = rows[hover];
    const bool arrows = hr.kind == kRowPager ||
                        (hr.kind == kRowOption && options::All()[hr.index].type != BARREL_OPTION_KEY &&
                         options::IsEnabled(hr.index));
    const float rel = mx - g_skin->rowX;
    if (arrows && rel >= kArrowLX - 6 && rel < kArrowLX + 30) dir = -1;
    else if (arrows && rel >= kArrowRX - 6 && rel < kArrowRX + 30) dir = 1;
    else accept = true;
  }
  const Row cur = rows[g_sel];
  if (dir) {
    if (cur.kind == kRowOption) {
      const auto& o = options::All()[cur.index];
      Step(o, cur.index, dir, o.type != BARREL_OPTION_INT);
    } else if (g_view == kList) {
      ChangeListPage(dir, pages);  // como en otros menús de mods: izquierda/derecha cambian de página
    }
  } else if (accept) {
    Activate(cur, pages);
  } else if (in.pressed & input::kBack) {
    Back();
  }

  // Que la selección se vea (vista de un mod).
  if (g_view == kMod && g_open.load()) {
    rows = Rows(Mods());
    if (g_sel < static_cast<int>(rows.size())) {
      const int slot = rows[g_sel].slot;
      const size_t next = static_cast<size_t>(g_sel) + 1;
      const int last = next < rows.size() && rows[next].kind == kRowNote ? slot + 1 : slot;  // con su texto
      if (last >= g_scroll + g_rowsVisible) g_scroll = last - g_rowsVisible + 1;
      const int first = g_sel > 0 && rows[g_sel - 1].kind == kRowGroup ? slot - 1 : slot;  // con su título
      if (first < g_scroll) g_scroll = first;
    }
  }
}

// Parte el texto en renglones de a lo más maxW (por palabras; respeta los
// saltos de línea que ya traiga).
// Una palabra más ancha que maxW queda sola en su renglón.
std::vector<std::string> Wrap(const std::string& text, float size, float maxW) {
  std::vector<std::string> lines;
  size_t p = 0;
  while (p <= text.size()) {
    size_t e = text.find('\n', p);
    if (e == std::string::npos) e = text.size();
    std::string line, word;
    for (size_t i = p; i <= e; ++i) {
      if (i < e && text[i] != ' ') {
        word += text[i];
        continue;
      }
      if (word.empty()) continue;
      const std::string tryLine = line.empty() ? word : line + " " + word;
      if (!line.empty() && render::TextWidth(tryLine.c_str(), size) > maxW) {
        lines.push_back(line);
        line = word;
      } else {
        line = tryLine;
      }
      word.clear();
    }
    lines.push_back(line);
    p = e + 1;
  }
  return lines;
}

void Slice9(render::Tex t, Rect dst, const Slice& s, Color c = render::kWhiteColor) {
  render::NineSlice(t, dst, s.uv, s.l, s.t, s.r, s.b, c);
}

// Una línea que no se pasa de maxW: achica la letra hasta minSize y, si ni
// así cabe, corta con "...".
void FitText(const std::string& text, float x, float y, float size, float minSize, float maxW, Color c,
             int align = 0) {
  float w = render::TextWidth(text.c_str(), size);
  if (w <= maxW) {
    render::Text(text.c_str(), x, y, size, c, align);
    return;
  }
  const float fit = std::max(minSize, size * maxW / w);
  const float dy = (size - fit) / 2;
  std::string t = text;
  if (render::TextWidth(t.c_str(), fit) > maxW + 0.5f) {
    while (!t.empty() && render::TextWidth((t + "...").c_str(), fit) > maxW) {
      while (!t.empty() && (t.back() & 0xC0) == 0x80) t.pop_back();  // UTF-8: el carácter completo
      if (!t.empty()) t.pop_back();
    }
    while (!t.empty() && t.back() == ' ') t.pop_back();
    t += "...";
  }
  render::Text(t.c_str(), x, y + dy, fit, c, align);
}

void DrawArrows(float y, bool active) {
  const Color c = active ? render::kWhiteColor : Color{1, 1, 1, 0.55f};
  const float w = g_skin->arrowLUv.w * kTexToVirtual, h = g_skin->arrowLUv.h * kTexToVirtual;
  const float ay = y - 4 + (56 * kTexToVirtual - h) / 2;  // centradas en el renglón
  render::Quad(render::kSystem, {g_skin->rowX + kArrowLX, ay, w, h}, g_skin->arrowLUv, c);
  render::Quad(render::kSystem, {g_skin->rowX + kArrowRX, ay, w, h}, g_skin->arrowRUv, c);
}

#include "itempage.h"

// Vista previa: barrel\plugins\previews\<mod>.png (o .jpg); si no está, la
// de plugins\previews\ (la carpeta de antes). Se puede cambiar con el juego
// abierto.
int PreviewFor(const std::string& mod) {
  static std::unordered_map<std::string, std::array<int, 4>> ids;  // mod -> png, jpg (nueva, vieja)
  auto it = ids.find(mod);
  if (it == ids.end()) {
    const std::wstring name(mod.begin(), mod.end());
    const std::wstring a = g_gameDir + L"barrel\\plugins\\previews\\" + name;
    const std::wstring b = g_gameDir + L"plugins\\previews\\" + name;
    it = ids.emplace(mod, std::array<int, 4>{render::ImageFor(a + L".png"), render::ImageFor(a + L".jpg"),
                                             render::ImageFor(b + L".png"), render::ImageFor(b + L".jpg")})
             .first;
  }
  float w, h;
  for (int id : it->second)
    if (render::ImageSize(id, &w, &h)) return id;
  return -1;
}

// La foto de una opción: previews\<mod>\<opción>.png, con '-' en lugar de lo
// que Windows no deja en un nombre de archivo.
int PreviewForOption(const std::string& mod, const std::string& label) {
  std::string name = label;
  for (char& c : name)
    if (static_cast<unsigned char>(c) < 0x20 || strchr("<>:\"/\\|?*", c)) c = '-';
  return PreviewFor(mod + "\\" + name);
}

// El texto de una opción va bajo la foto solo si la foto es la de ella (o si la
// fila es un Barrel Mod, con su propia descripción); si no, abajo como todos.
bool TextInPanel(const std::string& mod, int option) {
  const auto& o = options::All()[option];
  if (PreviewForOption(mod, o.label) >= 0) return !o.help.empty() || !options::OptionDescription(option).empty();
  return mod == "Barrel Mods" && !options::OptionDescription(option).empty();
}

// La del mod; en Barrel Mods, la del mod de esa fila.
std::string VersionOf(const std::string& mod, int option) {
  if (mod == kSelf) return BARREL_VERSION;
  if (mod == "Barrel Mods") return option >= 0 ? mods::Version(options::All()[option].label) : std::string();
  return plugins::Version(mod);
}

// Panel derecho: foto (o el nombre, si no hay) y qué hace el mod. Con una
// opción elegida (`option` >= 0) que trae su foto, la foto y el texto de ella;
// sin foto propia se quedan los del mod.
void DrawPanel(const std::string& mod, int option = -1) {
  const float px = kPanelX, py = kPanelY;
  Slice9(render::kLibrary, {px, py, kPhotoW, kPhotoH}, g_skin->photo);
  const Rect pic{px + kPicX, py + kPicY, kPicW, kPicH};
  std::string text, name = Spaced(mod);
  int img = -1;
  if (option >= 0) {
    const auto& o = options::All()[option];
    img = PreviewForOption(mod, o.label);
    if (TextInPanel(mod, option)) {
      text = options::OptionDescription(option);
      if (text.empty()) text = o.help;
    }
    if (!text.empty()) name = o.label;
  }
  if (img < 0) img = PreviewFor(mod);
  float iw = 0, ih = 0;
  if (img >= 0 && render::ImageSize(img, &iw, &ih)) {
    // Cabe entera sin deformarse; lo que sobra queda oscuro.
    render::Fill(pic, {0.08f, 0.05f, 0.03f, 1});
    const float k = std::min(pic.w / iw, pic.h / ih);
    const float w = iw * k, h = ih * k;
    render::Image(img, {pic.x + (pic.w - w) / 2, pic.y + (pic.h - h) / 2, w, h});
  } else {
    render::Fill(pic, {0.24f, 0.16f, 0.10f, 1});
    float size = 40;
    if (const float w = render::TextWidth(name.c_str(), size); w > pic.w - 60) size *= (pic.w - 60) / w;
    render::Text(name.c_str(), pic.x + pic.w / 2, pic.y + (pic.h - size) / 2, size, kCream, 1);
  }

  const float nx = px + kNoteX, ny = py + kNoteY;
  Slice9(render::kWindow0, {nx, ny, kNoteW, kNoteH}, g_skin->note);
  if (text.empty()) text = options::Description(mod);
  Color c = kBrown;
  if (text.empty()) {
    text = "No description yet.";
    c = kFaded;
  }
  // La versión, chica, en la esquina de abajo; el texto le deja su lugar.
  std::string version = VersionOf(mod, option);
  if (!version.empty()) version = "v" + version;
  const float corner = g_skin == &kSophieSkin ? 36.0f : 0.0f;  // su adorno de la esquina
  const float room = version.empty() ? 0 : render::TextWidth(version.c_str(), kVersionSize) + 14 + corner;
  float size = kNoteSize;
  std::vector<std::string> lines;
  for (;;) {
    lines = Wrap(text, size, kNoteTextW);
    const bool fits = lines.size() < kNoteMaxLines ||
                      (lines.size() == kNoteMaxLines &&
                       render::TextWidth(lines.back().c_str(), size) <= kNoteTextW - room);
    if (fits || size <= kNoteMinSize) break;
    size -= 1;
  }
  if (!version.empty())
    render::Text(version.c_str(), nx + kNoteTextX + kNoteTextW - corner,
                 ny + kNoteTextY - g_skin->noteUp + kNoteLineH * (kNoteMaxLines - 1) + (kNoteSize - kVersionSize),
                 kVersionSize, kFaded, 2);
  const float lineH = kNoteLineH * size / kNoteSize;
  for (size_t i = 0; i < lines.size() && i < kNoteMaxLines + 2; ++i)
    render::Text(lines[i].c_str(), nx + kNoteTextX, ny + kNoteTextY - g_skin->noteUp + lineH * i, size, c);
}

void DrawDrop() {
  const auto& o = options::All()[g_drop.id];
  const int n = static_cast<int>(g_drop.items.size());
  Slice9(render::kWindow0, {kDropX, kDropY, kDropW, kDropH}, g_skin->paper);

  // Arriba: qué opción es, la búsqueda y cuántos hay.
  const float inner = kDropW - 68;
  FitText(o.label, kDropInX, kDropY + 20, 22, 15, inner - 130, kBrown);
  char count[32];
  if (g_drop.query.empty()) snprintf(count, sizeof count, "%zu", o.choiceLabels.size());
  else snprintf(count, sizeof count, "%d / %zu", n, o.choiceLabels.size());
  render::Text(count, kDropInX + inner, kDropY + 24, 16, kFaded, 2);
  if (g_drop.query.empty())
    render::Text("Type to search", kDropInX, kDropY + 52, 16, kFaded);
  else
    render::Text(("Search: " + g_drop.query + "_").c_str(), kDropInX, kDropY + 52, 16, kBrown);
  render::Fill({kDropInX, kDropY + 75, inner, 1}, kFaded);

  // Con textos, dos columnas: el valor y su texto.
  const bool notes = !o.choiceNotes.empty();
  float labelW = kDropInW - 22;
  if (notes) {
    float widest = 0;
    for (int i = g_drop.top; i < std::min(n, g_drop.top + kDropRows); ++i)
      widest = std::max(widest, render::TextWidth(o.choiceLabels[g_drop.items[i]].c_str(), kDropSize));
    labelW = std::clamp(widest, 90.0f, 190.0f);
  }
  const float labelX = kDropInX + 22, noteX = labelX + labelW + 14;
  for (int i = g_drop.top; i < std::min(n, g_drop.top + kDropRows); ++i) {
    const int v = g_drop.items[i];
    const float y = kDropRowsY + kDropRowH * static_cast<float>(i - g_drop.top);
    if (i == g_drop.sel)
      Slice9(render::kWindow2, {kDropInX - 8, y - 5, kDropInW + 12, kDropRowH + 4}, g_skin->highlight);
    if (v == o.value) render::Quad(render::kWindow0, {kDropInX - 4, y + 1, 23, 19}, g_skin->check);
    FitText(o.choiceLabels[v], labelX, y, kDropSize, 13, labelW, o.choiceWarn[v] ? kWarn : kBrown);
    if (notes && v < static_cast<int>(o.choiceNotes.size())) {
      const NoteLook note = ParseNote(o.choiceNotes[v]);
      FitText(note.text, noteX, y + 2, kDropNoteSize, 12, kDropInX + kDropInW - noteX, note.color);
    }
  }
  if (!n) render::Text("Nothing matches.", labelX, kDropRowsY, kDropSize, kFaded);

  if (n > kDropRows) {
    Slice9(render::kWindow0, {kBarX, kBarY, kBarW, kBarH}, g_skin->track);
    const float room = kBarH - 44;  // sin los adornos de las puntas
    const float h = std::max(36.0f, room * kDropRows / static_cast<float>(n));
    const float at = static_cast<float>(g_drop.top) / static_cast<float>(n - kDropRows);
    Slice9(render::kWindow0, {kBarX + (kBarW - 10) / 2, kBarY + 22 + (room - h) * at, 10, h}, g_skin->thumb);
  }
}

void DrawCursor(const input::State& in) {
  if (in.mouseX < 0) return;
  float mx, my;
  render::ToVirtual(in.mouseX, in.mouseY, &mx, &my);
  render::Quad(render::kCursor, {mx, my, 32 * kTexToVirtual, 32 * kTexToVirtual}, {0, 0, 32, 32});
}

void DrawMenu(const input::State& in) {
  if (g_view == kPage) {
    DrawPage(in);
    DrawCursor(in);
    return;
  }
  const auto mods = Mods();
  const auto rows = Rows(mods);
  const auto filtered = Filtered(mods);
  const int pages = PageCount(static_cast<int>(filtered.size()));
  const int n = static_cast<int>(rows.size());

  render::Fill({render::VirtualLeft(), 0, render::VirtualWidth(), 720}, {0, 0, 0, 0.45f});
  render::Quad(render::kNotebook,
               {g_skin->notebookX, g_skin->notebookY, g_skin->notebookUv.w * kTexToVirtual,
                g_skin->notebookUv.h * kTexToVirtual},
               g_skin->notebookUv);
  // Título grande en la hoja doblada de arriba, con una línea chica abajo.
  const char* title = kSelf;
  std::string shownTitle;  // el nombre separado del mod abierto; `title` apunta aquí
  char sub[48];
  if (g_view == kList) {
    snprintf(sub, sizeof sub, "%zu mods", mods.size());
  } else {
    shownTitle = g_mod < static_cast<int>(mods.size()) ? Spaced(mods[g_mod]) : "?";
    title = shownTitle.c_str();
    const bool list = g_sel < n && rows[g_sel].kind == kRowOption && options::IsEnabled(rows[g_sel].index) &&
                      HasList(options::All()[rows[g_sel].index]);
    snprintf(sub, sizeof sub, "%s", g_drop.open ? "Enter: choose    Esc: back" : list ? "Enter: open the list" : kSelf);
  }
  float size = kTitleSize;
  if (const float w = render::TextWidth(title, size); w > kTitleMaxW) size *= kTitleMaxW / w;
  render::Text(title, g_skin->titleX, kTitleY + (kTitleSize - size) / 2, size,
               g_view == kMod && g_mod == 0 && !mods.empty() ? kMain : kBrown, 1);
  render::Text(sub, g_skin->titleX, kTitleY + kTitleSize + 10, 16, kFaded, 1);

  for (int i = 0; i < n; ++i) {
    const Row& r = rows[i];
    const int slot = SlotOf(r);
    if (!Visible(slot)) continue;
    const float y = RowY(slot);
    const bool sel = i == g_sel;
    if (sel && Selectable(r.kind))
      Slice9(render::kWindow2, {g_skin->rowX - 10, y - 7, kRowW, kRowH}, g_skin->highlight);
    switch (r.kind) {
      case kRowSearch:
        render::Text("Search", g_skin->rowX, y + 1, kFontSize, kFaded);
        if (g_search.empty())
          render::Text("mod or setting", g_skin->rowX + kValueX, y + 1, kFontSize, kFaded, 1);
        else
          render::Text((g_search + "_").c_str(), g_skin->rowX + kValueX, y + 1, kFontSize, kBrown, 1);
        break;
      case kRowMod: {
        const std::string shown = Spaced(mods[r.index]);
        render::Text(shown.c_str(), g_skin->rowX, y + 1, kFontSize, mods[r.index] == kSelf ? kMain : kBrown);
        if (const std::string found = HitOption(mods, r.index); !found.empty()) {
          const float used = render::TextWidth(shown.c_str(), kFontSize) + 20;
          FitText(found, g_skin->rowX + kRowW - 24, y + 1, kFontSize, 14, kRowW - 24 - used, kFaded, 2);
          break;
        }
        const size_t no = OptionsOf(mods[r.index]).size();
        char buf[32];
        if (no) snprintf(buf, sizeof buf, "%zu setting%s", no, no == 1 ? "" : "s");
        else snprintf(buf, sizeof buf, "-");
        render::Text(buf, g_skin->rowX + kRowW - 24, y + 1, kFontSize, kFaded, 2);
        break;
      }
      case kRowEmpty:
        render::Text(g_view == kList ? "Nothing found." : "This mod has no settings here.", g_skin->rowX, y + 1,
                     kFontSize, kFaded);
        break;
      case kRowPager: {
        char buf[32];
        snprintf(buf, sizeof buf, "Page %d / %d", g_listPage + 1, pages);
        render::Text(buf, g_skin->rowX + kValueX, y + 1, kFontSize, kBrown, 1);
        DrawArrows(y, sel);
        break;
      }
      case kRowGroup: {  // título de sección, con una raya hasta la orilla
        const char* t = options::All()[r.index].group.c_str();
        const float x = g_skin->rowX + render::TextWidth(t, kGroupSize) + 10, right = g_skin->rowX + kRowW - 24;
        render::Text(t, g_skin->rowX, y + 2, kGroupSize, kSoft);
        if (x < right) render::Fill({x, y + 2 + kGroupSize * 0.6f, right - x, 1.5f}, {kSoft.r, kSoft.g, kSoft.b, 0.35f});
        break;
      }
      case kRowOption: {
        const auto& o = options::All()[r.index];
        const float indent = o.group.empty() ? 0 : kGroupIndent;
        const bool on = options::IsEnabled(r.index);  // en gris: sin flechas, no se puede cambiar
        const bool arrows = on && o.type != BARREL_OPTION_KEY;
        FitText(o.label, g_skin->rowX + indent, y + 1, kFontSize, 14, kLabelW - indent, on ? kBrown : kFaded);
        const std::string v = (sel && g_capturing) ? "Press a key" : options::ValueText(o);
        const Color vc = !on ? kFaded : (!(sel && g_capturing) && options::ValueWarn(o)) ? kWarn : kBrown;
        FitText(v, g_skin->rowX + kValueX, y + 1, kFontSize, 13, arrows ? kValueW : kValueW + 50, vc, 1);
        if (arrows) DrawArrows(y, sel);
        if (on && HasList(o))  // flechita abajo del valor: se abre la lista
          render::QuadTurned(render::kSystem, {g_skin->rowX + kValueX - 11, y + 21, 22, 11}, g_skin->arrowRUv,
                             sel ? render::kWhiteColor : Color{1, 1, 1, 0.55f});
        break;
      }
      case kRowNote: {
        // Hasta dos renglones, sin flechas ni selección.
        const NoteLook note = ParseNote(options::NoteText(r.index));
        if (note.text.empty()) break;
        float size2 = kSubSize;
        std::vector<std::string> sublines;
        for (;;) {
          sublines = Wrap(note.text, size2, kSubW);
          if (sublines.size() <= 2 || size2 <= kSubMinSize) break;
          size2 -= 1;
        }
        if (sublines.size() > 2) {  // ni así: lo que sobra va en el segundo, cortado con "..."
          for (size_t k = 2; k < sublines.size(); ++k) sublines[1] += " " + sublines[k];
          sublines.resize(2);
        }
        for (size_t k = 0; k < sublines.size(); ++k)
          FitText(sublines[k], g_skin->rowX + kSubX, y - 6 + kSubLineH * static_cast<float>(k), size2, size2, kSubW,
                  note.color);
        break;
      }
      case kRowPage:
        render::Text(g_pages[r.index].label, g_skin->rowX, y + 1, kFontSize, kMain);
        render::Text("Open", g_skin->rowX + kValueX, y + 1, kFontSize, kFaded, 1);
        break;
      case kRowSave:
        render::Text(options::Dirty() ? "Save *" : "Save", g_skin->rowX, y + 1, kFontSize,
                     options::Dirty() ? kBrown : kFaded);
        break;
      case kRowBack:
        render::Text("Back", g_skin->rowX, y + 1, kFontSize, kBrown);
        break;
      case kRowClose:
        render::Text("Close", g_skin->rowX, y + 1, kFontSize, kBrown);
        break;
    }
  }

  // Ayuda de la fila elegida, como la barra de ayuda del juego.
  std::string help;
  Color helpColor = kBrown;
  const Row cur = g_sel < n ? rows[g_sel] : Row{kRowEmpty};
  if (GetTickCount64() < g_noteUntil) {
    help = g_note;
  } else if (cur.kind == kRowOption) {
    const auto& o = options::All()[cur.index];
    // Si ya sale bajo su foto, abajo no se repite. Si no, la ayuda y lo que
    // agregue su descripción, juntas.
    if (g_mod < 0 || g_mod >= static_cast<int>(mods.size()) || !TextInPanel(mods[g_mod], cur.index)) {
      help = o.help;
      const std::string more = options::OptionDescription(cur.index);
      if (!more.empty() && more != help) help += (help.empty() ? "" : " ") + more;
    }
    if (o.flags & BARREL_OPTION_RESTART) help += help.empty() ? "Applies after restarting the game." : " (restart)";
  } else if (cur.kind == kRowPage) {
    help = g_pages[cur.index].help;
  } else if (cur.kind == kRowSave) {
    help = "Write the changes to BarrelLoader.ini.";
  } else if (cur.kind == kRowMod) {
    help = "Type to search. Left / right: change page.";
    helpColor = kFaded;
  } else if (cur.kind == kRowPager) {
    help = "Left / right, Q / E, mouse wheel: change page.";
  } else if (cur.kind == kRowBack) {
    help = "Q / E, LB / RB: previous / next mod.";
  }
  // Varios renglones crecen hacia arriba desde el de siempre; si no caben en
  // kHelpMaxLines, la letra se achica. En la lista, un renglón (abajo está Close).
  const size_t maxLines = g_view == kList ? 1 : kHelpMaxLines;
  float helpSize = kHelpSize;
  std::vector<std::string> lines;
  if (!help.empty()) {
    for (;;) {
      lines = Wrap(help, helpSize, kHelpW);
      if (lines.size() <= maxLines || helpSize <= kHelpMinSize) break;
      helpSize -= 1;
    }
    const float bottom = RowY(kRowsVisible) - 2;
    const int count = static_cast<int>(lines.size());
    for (int i = 0; i < count; ++i)
      render::Text(lines[i].c_str(), g_skin->rowX - 10, bottom - kHelpLineH * (count - 1 - i), helpSize, helpColor);
  }
  g_rowsVisible = (g_view == kMod && lines.size() > 1) ? kRowsVisible - 1 : kRowsVisible;

  // Panel del mod: el abierto, o en la lista el último mod señalado. En Page,
  // Close o Search se queda el que estaba (no parpadea al pasar por ellas); si
  // ese mod ya no está en la página (otra página, búsqueda), el primero de ella.
  int panel = -1;
  if (g_view == kMod) {
    panel = g_mod;
  } else {
    if (cur.kind == kRowMod) g_panelMod = cur.index;
    bool onPage = false;
    int first = -1;
    for (const Row& r : rows) {
      if (r.kind != kRowMod) continue;
      if (first < 0) first = r.index;
      onPage = onPage || r.index == g_panelMod;
    }
    panel = onPage ? g_panelMod : first;
  }
  if (g_drop.open) DrawDrop();
  else if (panel >= 0 && panel < static_cast<int>(mods.size())) 
    DrawPanel(mods[panel], g_view == kMod && cur.kind == kRowOption ? cur.index : -1);

  DrawCursor(in);  // el del juego
}

// ---------------------------------------------------------------------------
// Present
// ---------------------------------------------------------------------------

using Present_t = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Present1_t = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
Present_t oPresent = nullptr;
Present1_t oPresent1 = nullptr;
bool g_loggedFirst = false;

void OnFrame(IDXGISwapChain* sc) {
  if (!g_hwnd) {
    DXGI_SWAP_CHAIN_DESC d{};
    if (FAILED(sc->GetDesc(&d)) || !d.OutputWindow) return;
    g_hwnd = d.OutputWindow;
    input::AttachWindow(g_hwnd);
    render::LoadAssetsAsync(g_gameDir);
  }
  if (!g_loggedFirst) {
    g_loggedFirst = true;
    log::Write("menú: primer Present del juego");
  }

  const bool keyDown = GetForegroundWindow() == g_hwnd && input::KeyDown(g_menuKey);
  const bool keyPressed = keyDown && !g_keyWasDown;
  g_keyWasDown = keyDown;
  const bool padPressed = input::TakePadCombo() && GetForegroundWindow() == g_hwnd;

  if ((keyPressed || padPressed) && !g_open.load()) {
    DoOpen();
    return;  // que la tecla no cuente también como "cerrar"
  } else if (keyPressed && g_open.load() && !g_capturing) {
    DoClose("tecla del menú");
  }

  if (!g_open.load()) {
    if (g_blockUntilRelease && !input::AnythingHeld() && !keyDown) {
      g_blockUntilRelease = false;
      input::SetBlocking(false);
    }
    return;
  }
  ClipCursor(nullptr);  // el juego encierra el cursor para la cámara

  DXGI_SWAP_CHAIN_DESC d{};
  sc->GetDesc(&d);
  const input::State in = input::Poll(g_hwnd, d.BufferDesc.Width, d.BufferDesc.Height);
  if ((in.pressed & input::kPadCombo) && !g_capturing) {
    DoClose("mando");
    return;
  }
  UpdateMenu(in);
  if (!g_open.load()) return;
  if (render::Begin(sc)) {
    DrawMenu(in);
    render::End();
  }
}

HRESULT STDMETHODCALLTYPE HkPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
  if (!(flags & DXGI_PRESENT_TEST)) OnFrame(sc);
  return oPresent(sc, sync, flags);
}

HRESULT STDMETHODCALLTYPE HkPresent1(IDXGISwapChain1* sc, UINT sync, UINT flags, const DXGI_PRESENT_PARAMETERS* p) {
  if (!(flags & DXGI_PRESENT_TEST)) OnFrame(sc);
  return oPresent1(sc, sync, flags, p);
}

void DiagPresent(void* sc) { OnFrame(static_cast<IDXGISwapChain*>(sc)); }

// Si diag ya mide Present (misma instancia de MinHook), diag llama al menú.
bool Hook(void* target, void* detour, void** orig, const char* what) {
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st == MH_ERROR_ALREADY_CREATED && diag::Enabled()) {
    diag::MenuHooks h{};
    h.present = &DiagPresent;
    diag::SetMenuHooks(h);
    log::Write("menú: %s ya lo engancha diag; diag le pasa los cuadros al menú", what);
    return true;
  }
  if (st != MH_OK) log::Write("menú: no se pudo enganchar %s (%s)", what, MH_StatusToString(st));
  return st == MH_OK;
}

// Un dispositivo y swapchain de prueba en una ventana oculta, solo para
// llegar a la vtable de IDXGISwapChain.
DWORD WINAPI HookThread(LPVOID) {
  wchar_t sys[MAX_PATH];
  GetSystemDirectoryW(sys, MAX_PATH);
  HMODULE d3d = LoadLibraryW((std::wstring(sys) + L"\\d3d11.dll").c_str());
  auto create = d3d ? reinterpret_cast<PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN>(
                          GetProcAddress(d3d, "D3D11CreateDeviceAndSwapChain"))
                    : nullptr;
  WNDCLASSEXW wc{sizeof wc};
  wc.lpfnWndProc = DefWindowProcW;
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.lpszClassName = L"BarrelLoaderDummy";
  RegisterClassExW(&wc);
  HWND w = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPED, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance,
                           nullptr);
  DXGI_SWAP_CHAIN_DESC sd{};
  sd.BufferCount = 1;
  sd.BufferDesc.Width = sd.BufferDesc.Height = 64;
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = w;
  sd.SampleDesc.Count = 1;
  sd.Windowed = TRUE;
  IDXGISwapChain* sc = nullptr;
  ID3D11Device* dev = nullptr;
  ID3D11DeviceContext* ctx = nullptr;
  const HRESULT hr = create && w ? create(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
                                          D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx)
                                 : E_FAIL;
  if (SUCCEEDED(hr) && sc) {
    void** vt = *reinterpret_cast<void***>(sc);
    const bool ok = Hook(vt[8], reinterpret_cast<void*>(&HkPresent), reinterpret_cast<void**>(&oPresent),
                         "IDXGISwapChain::Present");
    IDXGISwapChain1* sc1 = nullptr;
    if (SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain1), reinterpret_cast<void**>(&sc1))) && sc1) {
      void** vt1 = *reinterpret_cast<void***>(sc1);
      if (vt1[22] != vt[8])
        Hook(vt1[22], reinterpret_cast<void*>(&HkPresent1), reinterpret_cast<void**>(&oPresent1),
             "IDXGISwapChain1::Present1");
      sc1->Release();
    }
    log::Write("menú: Present %s", ok ? "enganchado" : "NO enganchado (el menú no se verá)");
  } else {
    log::Write("menú: no se pudo crear el swapchain de prueba (hr=0x%08lX); el menú no se verá", hr);
  }
  if (ctx) ctx->Release();
  if (sc) sc->Release();
  if (dev) dev->Release();
  if (w) DestroyWindow(w);
  UnregisterClassW(wc.lpszClassName, wc.hInstance);
  return 0;
}

// Opciones del propio menú.
void OnMenuKey(int32_t v, void*) { g_menuKey = v; }
void OnPad(int32_t v, void*) { input::SetPadCombo(kPadMasks[v]); }

}  // namespace

void Init(const std::wstring& gameDir, const std::wstring& iniPath) {
  g_gameDir = gameDir;
  if (game::Id() == BARREL_GAME_LYDIE) g_skin = &kLydieSkin;
  if (game::Id() == BARREL_GAME_SOPHIE) g_skin = &kSophieSkin;
  wchar_t buf[64] = {};
  GetPrivateProfileStringW(L"Menu", L"Key", L"F10", buf, 64, iniPath.c_str());
  if (const int vk = options::ParseKey(buf)) g_menuKey = vk;

  BarrelOption o{};
  o.size = sizeof o;
  o.plugin = "Barrel Loader";
  o.section = L"Menu";
  o.type = BARREL_OPTION_KEY;
  o.label = "Menu key";
  o.help = "Opens this menu.";
  o.key = L"Key";
  o.value = g_menuKey;
  o.onChange = &OnMenuKey;
  g_menuKeyId = options::Add(&o);

  GetPrivateProfileStringW(L"Menu", L"Pad", kPadValues[g_pad], buf, 64, iniPath.c_str());
  for (int i = 0; i < static_cast<int>(std::size(kPadValues)); ++i)
    if (_wcsicmp(buf, kPadValues[i]) == 0) g_pad = i;
  input::SetPadCombo(kPadMasks[g_pad]);
  o = {};
  o.size = sizeof o;
  o.plugin = kSelf;
  o.section = L"Menu";
  o.type = BARREL_OPTION_CHOICE;
  o.label = "Open with controller";
  o.help = "Opens or closes this menu.";
  o.key = L"Pad";
  o.value = g_pad;
  o.choiceLabels = kPadLabels;
  o.choiceValues = kPadValues;
  o.choiceNotes = kPadNotes;
  o.choiceCount = static_cast<uint32_t>(std::size(kPadLabels));
  o.onChange = &OnPad;
  options::Add(&o);
  options::SetDescription(kSelf, "Loads Barrel Plugins and Barrel Mods, and lets you change "
                                 "their settings while you play.");

  input::InstallHooks();
  // Se espera a que quede enganchado Present antes de cargar los plugins: si un
  // plugin engancha Present al mismo tiempo desde otro hilo, uno pisa al otro
  // (en Lydie, Controller dejaba al menú sin cuadros y F10 no abría).
  if (HANDLE t = CreateThread(nullptr, 0, &HookThread, nullptr, 0, nullptr)) {
    if (WaitForSingleObject(t, 5000) != WAIT_OBJECT_0) log::Write("menú: Present tarda; se cargan los plugins sin esperar");
    CloseHandle(t);
  }
}

bool IsOpen() { return g_open.load(); }

bool AddItemPage(const BarrelItemPage* p) {
  if (!p || p->size < sizeof(BarrelItemPage) || !p->plugin || !p->label || !p->help || !p->categories ||
      !p->categoryCount || !p->items || !p->traits || !p->traitFits || !p->maxAmount || !p->blocked || !p->add ||
      !p->result)
    return false;
  g_pages.push_back(*p);
  return true;
}

#ifdef BARREL_MENU_PREVIEW  // tests/menu_preview.cpp
void PreviewsForTest(const std::wstring& dir) { g_gameDir = dir; }  // ya cargadas las texturas
void OpenForTest() { DoOpen(); }
void CloseForTest() { DoClose("prueba"); }
// "lista 3 Mod_19" (página y mod señalado) o "EventSelector / Action".
std::string PlaceForTest() {
  if (!g_open.load()) return "cerrado";
  const auto mods = Mods();
  const auto rows = Rows(mods);
  const Row r = rows[g_sel];
  if (g_view == kList)
    return "lista " + std::to_string(g_listPage + 1) + " " + (r.kind == kRowMod ? mods[r.index] : "fila " + std::to_string(r.kind));
  if (g_view == kPage) {
    const auto& s = g_page;
    int n, m;
    const BarrelPick *p = Picks(Page().items, &n), *t = Picks(Page().traits, &m);
    std::string at = std::string(s.focus == kOnItems ? "lista" : s.focus == kOnTraits ? "rasgos" : "ficha") + " " +
                     std::to_string(s.field) + " " + (s.item >= 0 ? p[s.item].name : "-") + " x" +
                     std::to_string(s.amount) + " q" + std::to_string(s.quality);
    for (int k : s.trait) at += k < 0 ? " -" : std::string(" ") + t[k].name;
    return at;
  }
  return mods[g_mod] + " / " + (r.kind == kRowOption ? options::All()[r.index].label : "fila " + std::to_string(r.kind));
}
#endif

}  // namespace barrel::ui
