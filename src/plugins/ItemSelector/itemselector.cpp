// ItemSelector (Atelier Firis DX): agrega cualquier objeto a la canasta desde el
// menú F10, con la cantidad, la calidad y los rasgos que quieras. Es una
// herramienta de pruebas. Salen todos los objetos y rasgos, también los que
// quedaron sin usar, con su etiqueta.
//
// No arma objetos a mano: usa las funciones del juego, en su hilo y en el
// orden en que él las usa al dar un objeto:
//   crear(slot, id)            valores de fábrica: rasgos propios, tamaño, usos
//   calidad (+4, float)        como en los regalos de los personajes
//   ponerRasgo(slot, i, rasgo) también lo apunta en la enciclopedia
//   efectosBase(slot)          los de una síntesis sin mejorar nada
//   terminar(slot)             recalcula usos y forma
//   bolsa->Add(slot, 1, aviso)  serie, enciclopedia, misiones y objetos clave
// La enciclopedia solo cuenta lo de un objeto fabricable si ya lo sintetizaste;
// los agregados se marcan aparte para que lo cuente sin regalar la receta.
// La bolsa es la que el juego usa al recoger algo y la que enseñan sus menús:
// el contenedor dentro del atelier, la canasta afuera.
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <mutex>
#include <string>
#include <vector>

#include <MinHook.h>

#include "aob.h"
#include "barrel.h"

namespace {

// ---------------------------------------------------------------------------
// Tabla (tools/gen_itemselector.py)
// ---------------------------------------------------------------------------

enum Kind : uint8_t {
  kMaterial, kMix, kAttack, kHeal, kSupport, kField, kMachine, kWeapon, kArmor, kAccessory, kImportant, kBook,
};
constexpr const char* kKindNames[] = {"Material", "Synthesis", "Attack", "Healing", "Support", "Exploration",
                                      "Machine", "Weapon", "Armor", "Accessory", "Key item", "Book"};
enum Mark : uint8_t { kListed, kHidden, kCut, kEmpty };
struct ItemRow {
  int32_t name, note;
  Kind kind;
  int16_t level, image;
  Mark mark;
  int8_t heads[4];  // quién habla en el texto (LibraryItem icon0 a icon3), -1 = nadie
};
struct TextRow {
  int32_t name, note;
};
#include "items_firis.inc"

constexpr int kItemCount = static_cast<int>(std::size(kItems));
constexpr int kTraitCount = static_cast<int>(std::size(kTraits));
constexpr int kEffectCount = static_cast<int>(std::size(kEffects));

constexpr const char* kCategories[] = {"All", "Materials", "Synthesis", "Equipment", "Key Items", "Unused"};
uint32_t CategoriesOf(const ItemRow& r) {
  uint32_t c = 1;  // All
  switch (r.kind) {
    case kMaterial: c |= 2; break;
    case kWeapon: case kArmor: case kAccessory: c |= 8; break;
    case kImportant: case kBook: c |= 16; break;
    default: c |= 4;
  }
  if (r.mark == kCut || r.mark == kEmpty) c |= 32;
  return c;
}

// ---------------------------------------------------------------------------
// El juego
// ---------------------------------------------------------------------------

struct Slot {  // un objeto en la canasta o el contenedor
  int16_t serial, id;
  float quality;
  int16_t traits[3];
  int16_t effects[4];
  uint8_t rest[0x34 - 0x16];
};
static_assert(sizeof(Slot) == 0x34);

struct Bag {  // la canasta y el contenedor
  void** vt;
  int32_t type, slots;  // slots: cuántos caben
  uint8_t pad[0x10];
  uint8_t keyBox[0x20];  // los objetos clave van a otra bolsa, con la misma forma
};
static_assert(offsetof(Bag, slots) == 0xC && offsetof(Bag, keyBox) == 0x20);

constexpr const char* kCreate = "48 8D 4D AF E8 ?? ?? ?? ?? F3 0F 10 46 0C 0F 2F C7";  // los regalos
constexpr const char* kSetTrait =
    "48 8D 4D AF 8B D3 41 81 F8 DC 02 00 00 76 04 41 83 C8 FF E8 ?? ?? ?? ??";
constexpr const char* kBaseEffects =
    "40 53 48 83 EC 20 48 8B D9 0F BF 49 02 E8 ?? ?? ?? ?? 48 85 C0 74 30 33 D2 48 8D 4B 0E 48 83 C0 64 "
    "44 8D 42 04 80 38 00 75 0D 44 8B 48 04 83 FA 04 73 04 66 44 89 09";
constexpr const char* kFinish =
    "40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 8B CB 88 43 26 E8 ?? ?? ?? ?? 48 8B CB E8 ?? ?? ?? ?? "
    "0F B6 43 27 02 43 26 88 43 25 48 83 C4 20 5B C3";
constexpr const char* kTraitFits =
    "40 55 48 83 EC 20 8B EA 81 F9 DC 02 00 00 0F 87 ?? ?? 00 00 81 FA 97 02 00 00 0F 87 ?? ?? 00 00";
// itemData(id), mov ecx,[rax], texto(id de texto).
constexpr const char* kItemName = "E8 ?? ?? ?? ?? 8B 08 E8 ?? ?? ?? ?? 4C 8B C0 48 8D 4C 24 20 BA 69 00 40 00";
// Recoger algo: contenedor->Add() o canasta->Add().
constexpr const char* kGather =
    "48 8B 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? FF 50 20 EB 15 48 8B 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? "
    "FF 50 20 85 C0 78";
// Lo que pregunta antes para elegir: ¿estamos en el atelier?
constexpr const char* kGatherWhere = "48 8B D9 E8 ?? ?? ?? ?? 48 8B 4B 28 0F B6 E8 48 2B 4B 20";
// La página de un objeto en la enciclopedia: receta(objeto), estado del objeto y estado de la receta.
constexpr const char* kLibraryPage =
    "8B C8 E8 ?? ?? ?? ?? 83 78 30 FF 0F 44 EB 8B 8E A0 00 00 00 41 B7 01 45 0F B6 E7 C6 84 24 80 00 00 00 00 "
    "E8 ?? ?? ?? ?? 33 FF 8B D8 83 FD FF 74 50 8B CD E8 ?? ?? ?? ?? 83 F8 0A 7D 72 45 32 E4";
constexpr const char* kLibraryRecipeOf = "8B 8E A0 00 00 00 48 89 84 24 88 00 00 00 E8 ?? ?? ?? ?? 8B E8 83 F8 FF";
constexpr const char* kLibraryRow = "8B 96 A0 00 00 00 E8 ?? ?? ?? ?? 4C 8B C0 EB 03 45 33 C0";
constexpr int kAddSlot = 4;     // vtable de las bolsas
constexpr int kUpdateSlot = 3;  // vtable de FMStateNormal

Slot* (*g_create)(Slot*, int) = nullptr;
void (*g_setTrait)(Slot*, int, int) = nullptr;
void (*g_baseEffects)(Slot*) = nullptr;
void (*g_finish)(Slot*) = nullptr;
bool (*g_traitFits)(int trait, int item) = nullptr;
const int32_t* (*g_itemData)(int) = nullptr;
const char* (*g_text)(int) = nullptr;
bool (*g_inAtelier)() = nullptr;
int (*g_recipeOf)(int item) = nullptr;
int32_t *g_itemState = nullptr, *g_recipeState = nullptr;
uint8_t *g_recipeGetter = nullptr, *g_rowGetter = nullptr;
Bag *g_basket = nullptr, *g_container = nullptr;
void **g_basketVt = nullptr, **g_containerVt = nullptr;
using Add_t = int (*)(Bag*, const Slot*, int, bool);
using StateUpdate_t = void* (*)(void*, float);
StateUpdate_t g_origUpdate = nullptr;

const BarrelAPI* g_api = nullptr;
constexpr char kName[] = "ItemSelector";
#define LOG(...) g_api->Log(__VA_ARGS__)

uint8_t* ExeBase() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

bool Section(const char* name, uint8_t** start, size_t* size) {
  uint8_t* base = ExeBase();
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  IMAGE_SECTION_HEADER* secs = IMAGE_FIRST_SECTION(nt);
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i)
    if (std::strncmp(reinterpret_cast<const char*>(secs[i].Name), name, 8) == 0) {
      *start = base + secs[i].VirtualAddress;
      *size = secs[i].Misc.VirtualSize;
      return true;
    }
  return false;
}

// vtable de una clase por su RTTI (misma búsqueda que EventSelector).
void** FindVtable(const char* mangled) {
  uint8_t* base = ExeBase();
  uint8_t *data, *rdata;
  size_t dataSize, rdataSize;
  if (!Section(".data", &data, &dataSize) || !Section(".rdata", &rdata, &rdataSize)) return nullptr;
  const size_t len = std::strlen(mangled) + 1;
  uint8_t* td = nullptr;
  for (size_t i = 0; i + len <= dataSize && !td; ++i)
    if (std::memcmp(data + i, mangled, len) == 0) td = data + i - 0x10;
  if (!td) return nullptr;
  for (size_t i = 0; i + 24 <= rdataSize; i += 4) {
    uint32_t col[6];
    std::memcpy(col, rdata + i, sizeof col);
    if (col[0] != 1 || col[1] != 0 || col[3] != static_cast<uint32_t>(td - base) ||
        col[5] != static_cast<uint32_t>(rdata + i - base))
      continue;
    const uint64_t va = reinterpret_cast<uint64_t>(rdata + i);
    for (size_t j = 0; j + 16 <= rdataSize; j += 8)
      if (std::memcmp(rdata + j, &va, 8) == 0) return reinterpret_cast<void**>(rdata + j + 8);
  }
  return nullptr;
}

uint8_t* Find(const char* what, const char* pattern) {
  size_t n = 0;
  uint8_t* p = aob::FindUnique(pattern, &n);
  if (!p) LOG("ItemSelector: no encontré %s (%zu coincidencias)", what, n);
  return p;
}

template <typename F>
void Set(F& f, uint8_t* p) {
  f = reinterpret_cast<F>(p);
}

// movsxd rax, ecx; lea rcx, [tabla]; mov eax, [rcx+rax*4]; ret
bool IsGetter(const uint8_t* p) {
  constexpr uint8_t kStart[] = {0x48, 0x63, 0xC1, 0x48, 0x8D, 0x0D}, kEnd[] = {0x8B, 0x04, 0x81, 0xC3};
  return !std::memcmp(p, kStart, sizeof kStart) && !std::memcmp(p + 10, kEnd, sizeof kEnd);
}

bool FindGame() {
  uint8_t* create = Find("cómo se crea un objeto", kCreate);
  uint8_t* trait = Find("cómo se le pone un rasgo", kSetTrait);
  uint8_t* base = Find("los efectos de fábrica", kBaseEffects);
  uint8_t* finish = Find("el final de la creación", kFinish);
  uint8_t* fits = Find("qué rasgos acepta un objeto", kTraitFits);
  uint8_t* name = Find("los datos de los objetos", kItemName);
  uint8_t* gather = Find("la canasta", kGather);
  uint8_t* where = Find("si estamos en el atelier", kGatherWhere);
  uint8_t* page = Find("la enciclopedia", kLibraryPage);
  uint8_t* recipe = Find("la receta de un objeto", kLibraryRecipeOf);
  uint8_t* row = Find("los textos de la enciclopedia", kLibraryRow);
  if (!where || !create || !trait || !base || !finish || !fits || !name || !gather) return false;
  // Sin la enciclopedia se puede agregar igual.
  if (page && recipe && row) {
    uint8_t* itemGetter = aob::Rel32(page + 36);
    g_recipeGetter = aob::Rel32(page + 52);
    if (IsGetter(itemGetter) && IsGetter(g_recipeGetter)) {
      Set(g_itemState, aob::Rel32(itemGetter + 6));
      Set(g_recipeState, aob::Rel32(g_recipeGetter + 6));
      Set(g_recipeOf, aob::Rel32(recipe + 15));
      g_rowGetter = aob::Rel32(row + 7);
    } else {
      LOG("ItemSelector: la enciclopedia no es como la esperaba");
    }
  }
  Set(g_create, aob::Rel32(create + 5));
  Set(g_setTrait, aob::Rel32(trait + 20));
  Set(g_baseEffects, base);
  Set(g_finish, finish);
  Set(g_traitFits, fits);
  Set(g_itemData, aob::Rel32(name + 1));
  Set(g_text, aob::Rel32(name + 8));
  Set(g_inAtelier, aob::Rel32(where + 4));
  g_container = reinterpret_cast<Bag*>(aob::Rel32(gather + 10));
  g_basket = reinterpret_cast<Bag*>(aob::Rel32(gather + 29));
  g_basketVt = FindVtable(".?AVItemBasket@@");
  g_containerVt = FindVtable(".?AVItemContainer@@");
  if (!g_basketVt || !g_containerVt) LOG("ItemSelector: no encontré las clases ItemBasket e ItemContainer");
  return g_basketVt && g_containerVt;
}

// Donde el juego pondría algo ahora mismo, o nullptr si todavía no está lista.
Bag* CurrentBag() {
  const bool home = g_inAtelier();
  Bag* b = home ? g_container : g_basket;
  return b->vt == (home ? g_containerVt : g_basketVt) && b->slots > 0 ? b : nullptr;
}

// ---------------------------------------------------------------------------
// Listas para el menú
// ---------------------------------------------------------------------------

struct Lists {
  std::vector<std::string> pool;  // con todo reservado: los c_str() no se mueven
  std::vector<BarrelPick> items, traits;
  std::vector<int> itemIds, traitIds;  // posición en la lista -> número del juego
  std::vector<int> traitAt;            // número del juego -> posición en la lista
};
std::atomic<Lists*> g_lists{nullptr};

// Un texto del juego sin sus marcas (<CLGR>, <CLNR>...). <CR> es un renglón nuevo, o `cr`.
std::string Text(int id, char cr = ' ') {
  const char* s = id > 0 ? g_text(id) : nullptr;
  std::string out;
  for (; s && *s; ++s) {
    const char* end = *s == '<' ? std::strchr(s, '>') : nullptr;
    if (end && end - s < 12) {
      if (!std::strncmp(s, "<CR>", 4) && !out.empty() && out.back() != cr) out += cr;
      s = end;
    } else {
      out += *s == '\n' || *s == '\r' ? ' ' : *s;
    }
  }
  return out;
}

// Qué cabeza va en cada renglón. Como el juego: en inglés, los renglones que
// abren comillas toman la siguiente; en los otros idiomas, cada quien la suya.
void PutHeads(const std::string& talk, const int8_t (&from)[4], int32_t (&to)[4]) {
  const bool quotes = !talk.empty() && talk[0] == '"';
  int next = 0;
  size_t p = 0;
  for (int32_t& h : to) {
    h = -1;
    if (p >= talk.size()) continue;
    if (!quotes) {
      h = from[&h - to];
    } else if (talk[p] == '"') {
      while (next < 4 && from[next] < 0) ++next;
      if (next < 4) h = from[next++];
    }
    p = std::min(talk.find('\n', p), talk.size() - 1) + 1;
  }
}

// Solo en el hilo del juego: la tabla de textos no es de solo lectura.
Lists* BuildLists() {
  for (int i = 0; i < kItemCount; ++i) {
    const int32_t* d = g_itemData(i);
    // Un hueco (0 en la tabla) trae -1 en el juego.
    if (!d || std::max(*d, 0) != kItems[i].name) {
      LOG("ItemSelector: el objeto %d no es el que esperaba (texto %d, esperaba %d); no se usa", i, d ? *d : -1,
          kItems[i].name);
      return nullptr;
    }
  }
  auto* l = new Lists;
  l->pool.reserve(static_cast<size_t>(kItemCount + kTraitCount) * 4);
  auto keep = [&](std::string s) { return l->pool.emplace_back(std::move(s)).c_str(); };

  l->traitAt.assign(kTraitCount, -1);
  for (const bool named : {true, false})  // los huecos, al final
    for (int i = 0; i < kTraitCount; ++i) {
      if ((kTraits[i].name != 0) != named) continue;
      BarrelPick p{};
      p.name = keep(named ? Text(kTraits[i].name) : "Empty trait " + std::to_string(i));
      p.kind = "";
      p.talk = "";
      for (int32_t& h : p.heads) h = -1;
      p.text = named ? keep(Text(kTraits[i].note)) : "";
      p.tag = named ? "" : "EMPTY";
      p.tagWhy = named ? "" : "A trait number with no name or data in the game.";
      p.icon = -1;
      for (int32_t& t : p.traits) t = -1;
      l->traitAt[i] = static_cast<int>(l->traits.size());
      l->traits.push_back(p);
      l->traitIds.push_back(i);
    }

  for (const bool named : {true, false})
    for (int i = 0; i < kItemCount; ++i) {
      const ItemRow& r = kItems[i];
      if ((r.mark != kEmpty) != named) continue;
      Slot s{};
      g_create(&s, i);
      g_baseEffects(&s);
      std::string text;
      for (const int16_t e : s.effects) {
        if (e < 0 || e >= kEffectCount || !kEffects[e].name) continue;
        const std::string what = Text(kEffects[e].note);
        text += (text.empty() ? "" : "\n") + Text(kEffects[e].name) + (what.empty() ? "" : ": " + what);
      }
      BarrelPick p{};
      p.name = keep(named ? Text(r.name) : "Empty slot " + std::to_string(i));
      p.kind = keep(kKindNames[r.kind] + (r.level > 0 ? ", Lv " + std::to_string(r.level) : std::string()));
      std::string talk = Text(r.note, '\n');
      PutHeads(talk, r.heads, p.heads);
      p.talk = keep(std::move(talk));
      p.text = keep(std::move(text));
      p.tag = r.mark == kListed ? "" : r.mark == kHidden ? "HIDDEN" : r.mark == kCut ? "UNUSED" : "EMPTY";
      p.tagWhy = r.mark == kListed   ? ""
                 : r.mark == kHidden ? "The game's encyclopedia never lists it."
                 : r.mark == kCut    ? "Cut content: nothing in the game gives it to you."
                                     : "An item number with no name, picture or text. It may not work.";
      p.categories = CategoriesOf(r);
      p.icon = r.image;
      for (int k = 0; k < 3; ++k)
        p.traits[k] = s.traits[k] >= 0 && s.traits[k] < kTraitCount ? l->traitAt[s.traits[k]] : -1;
      l->items.push_back(p);
      l->itemIds.push_back(i);
    }
  LOG("ItemSelector: %zu objetos y %zu rasgos en la lista", l->items.size(), l->traits.size());
  return l;
}

// ---------------------------------------------------------------------------
// Dar el objeto (hilo del juego)
// ---------------------------------------------------------------------------

std::atomic<bool> g_enabled{false};
std::atomic<bool> g_wrongGame{false};   // la lista del juego no es la de la tabla
std::atomic<ULONGLONG> g_lastTick{0};  // el juego está en marcha: caminando con una partida cargada
std::mutex g_mutex;                    // protege lo que sigue
bool g_pending = false;
BarrelItemRequest g_request{};
std::string g_result;

// La enciclopedia. El juego guarda en la partida cómo va cada receta:
//   0 sin conocer, 3 aprendida, 5 ya vista, 10 sintetizada
// y a un objeto con receta le pone ???? mientras no llegue a 10, aunque lo
// traigas. Un 10 regalaría la receta, así que se usan dos valores que el juego
// no usa y toma como lo que ya era: 2 (sin conocer) y 4 (aprendida). Solo la
// enciclopedia los ve como sintetizados.
constexpr int32_t kLearned = 3, kMade = 10, kShown = 2, kShownLearned = 4;

void Unlock(int id) {
  if (!g_recipeState) return;
  const int r = g_recipeOf(id);
  if (r < 0 || r > 0x18C) return;  // como el juego al guardarlo
  int32_t& s = g_recipeState[r];
  if (s < kLearned) s = kShown;
  else if (s < kMade) s = kShownLearned;
}

int (*g_origRecipeGetter)(int) = nullptr;
int HkRecipeGetter(int recipe) {
  const int s = g_origRecipeGetter(recipe);
  return s == kShown || s == kShownLearned ? kMade : s;
}

// Los textos de cada objeto; nullptr para los que la enciclopedia esconde.
// Los escondidos que ya tuviste también salen.
struct LibraryRow {
  int32_t note, heads[4];
  bool permit;
};
static_assert(sizeof(LibraryRow) == 0x18);
struct LibraryRows {
  LibraryRow *begin, *end;
};
const LibraryRow* (*g_origRowGetter)(const LibraryRows*, int) = nullptr;
const LibraryRow* HkRowGetter(const LibraryRows* rows, int id) {
  const LibraryRow* r = g_origRowGetter(rows, id);
  if (r || id < 0 || id >= kItemCount || id >= rows->end - rows->begin) return r;
  const bool hidden = kItems[id].mark == kHidden || kItems[id].mark == kCut;
  return hidden && g_itemState[id] >= kMade ? rows->begin + id : nullptr;
}

void HookLibrary() {
  static bool tried = false;
  if (tried || !g_recipeState) return;
  tried = true;
  MH_Initialize();
  auto hook = [](uint8_t* at, void* to, void** orig) {
    return MH_CreateHook(at, to, orig) == MH_OK && MH_EnableHook(at) == MH_OK;
  };
  if (!hook(g_recipeGetter, reinterpret_cast<void*>(&HkRecipeGetter), reinterpret_cast<void**>(&g_origRecipeGetter)) ||
      !hook(g_rowGetter, reinterpret_cast<void*>(&HkRowGetter), reinterpret_cast<void**>(&g_origRowGetter)))
    LOG("ItemSelector: no pude enganchar la enciclopedia; lo agregado puede salir como ????");
}

std::string Give(const Lists& l, const BarrelItemRequest& r) {
  Bag* bag = CurrentBag();
  if (!bag) return "Your items are not ready yet.";
  const std::string where = bag == g_container ? "container" : "basket";
  const int id = l.itemIds[r.item];
  Slot s{};
  g_create(&s, id);
  s.quality = static_cast<float>(r.quality);
  for (int k = 0; k < 3; ++k) {
    const int t = r.traits[k] < 0 ? -1 : l.traitIds[r.traits[k]];
    if (t != s.traits[k]) g_setTrait(&s, k, t);
  }
  g_baseEffects(&s);
  g_finish(&s);
  // De uno en uno: con n > 1 el juego llena los lugares que siguen sin ver si
  // están libres. Devuelve -1 cuando ya no cabe.
  const Add_t add = reinterpret_cast<Add_t>(bag->vt[kAddSlot]);
  int n = 0;
  while (n < r.amount && add(bag, &s, 1, false) >= 0) ++n;
  if (n) Unlock(id);
  const std::string name = l.items[r.item].name;
  LOG("ItemSelector: %d de %d de %s (objeto %d, calidad %d) a %s", n, r.amount, name.c_str(), id, r.quality, where.c_str());
  if (n == r.amount) return "Added " + std::to_string(n) + " " + name + " to your " + where + ".";
  if (!n) return "Nothing added: your " + where + " is full.";
  return "Added " + std::to_string(n) + " of " + std::to_string(r.amount) + ": your " + where + " is full.";
}

void Tick() {
  if (!g_enabled.load()) return;
  static bool tried = false;
  if (!tried) {
    tried = true;
    g_lists.store(BuildLists());
    g_wrongGame.store(!g_lists.load());
  }
  const Lists* l = g_lists.load();
  if (!l) return;
  g_lastTick.store(GetTickCount64());
  std::lock_guard lock(g_mutex);
  if (!g_pending) return;
  g_pending = false;
  g_result = Give(*l, g_request);
}

void* HookUpdate(void* self, float dt) {
  void* r = g_origUpdate(self, dt);
  Tick();
  return r;
}

bool InstallHook() {
  if (g_origUpdate) return true;
  HookLibrary();
  void** vt = FindVtable(".?AVFMStateNormal@@");
  DWORD old;
  if (!vt || !VirtualProtect(vt + kUpdateSlot, sizeof(void*), PAGE_READWRITE, &old)) {
    LOG("ItemSelector: no pude enganchar FMStateNormal; no se pueden agregar objetos");
    return false;
  }
  // Si otro plugin (MapSelector, EventSelector) ya cambió el slot, se encadena.
  g_origUpdate = reinterpret_cast<StateUpdate_t>(vt[kUpdateSlot]);
  vt[kUpdateSlot] = reinterpret_cast<void*>(&HookUpdate);
  VirtualProtect(vt + kUpdateSlot, sizeof(void*), old, &old);
  LOG("ItemSelector: listo (canasta exe+0x%llX)",
      static_cast<unsigned long long>(reinterpret_cast<uint8_t*>(g_basket) - ExeBase()));
  return true;
}

// ---------------------------------------------------------------------------
// La página (hilo de render)
// ---------------------------------------------------------------------------

const BarrelPick* Items(uint32_t* count) {
  const Lists* l = g_lists.load();
  *count = l ? static_cast<uint32_t>(l->items.size()) : 0;
  return l ? l->items.data() : nullptr;
}

const BarrelPick* Traits(uint32_t* count) {
  const Lists* l = g_lists.load();
  *count = l ? static_cast<uint32_t>(l->traits.size()) : 0;
  return l ? l->traits.data() : nullptr;
}

bool Fits(int32_t item, int32_t trait) {
  const Lists* l = g_lists.load();
  return l && g_traitFits(l->traitIds[trait], l->itemIds[item]);
}

// Lo que cabe en la bolsa a la que va: no hay otro límite.
int32_t MaxAmount(int32_t item) {
  const Lists* l = g_lists.load();
  const Bag* bag = l ? CurrentBag() : nullptr;
  if (!bag) return 1;
  int32_t n = bag->slots;
  // Igual que Add: los que traen la categoría 0x22 van a la bolsa de objetos clave.
  const int32_t* cat = g_itemData(l->itemIds[item]) + 0x9C / 4;
  if (std::find(cat, cat + 4, 0x22) != cat + 4) std::memcpy(&n, bag->keyBox + 0xC, sizeof n);
  return std::max(n, 1);
}

const char* Blocked() {
  if (!g_enabled.load()) return "Turn on Enabled first.";
  if (g_wrongGame.load()) return "This game version has a different item list. See BarrelLoader.log.";
  if (GetTickCount64() - g_lastTick.load() > 1000) return "Load your save and walk around to use this.";
  return nullptr;
}

void Request(const BarrelItemRequest* r) {
  std::lock_guard lock(g_mutex);
  g_request = *r;
  g_pending = true;
  g_result.clear();
}

bool Result(char* text, uint32_t size) {
  std::lock_guard lock(g_mutex);
  if (g_result.empty()) return false;
  snprintf(text, size, "%s", g_result.c_str());
  g_result.clear();
  return true;
}

void OnEnabled(int32_t v, void*) {
  g_enabled.store(v != 0 && InstallHook());
  std::lock_guard lock(g_mutex);
  g_pending = false;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || BarrelGame(api) != BARREL_GAME_FIRIS || !BarrelHasPluginDescription(api)) return;
  g_api = api;
  api->SetPluginDescription(kName,
                            "Add any item to your basket (or your container, inside the atelier), with the quality and traits you want. A testing tool: "
                            "the items stay if you save your game.");
  if (!BarrelHasItemPage(api)) {
    LOG("ItemSelector: necesita un Barrel Loader más nuevo");
    return;
  }
  if (!FindGame()) return;

  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  g_enabled.store(GetPrivateProfileIntW(L"ItemSelector", L"Enabled", 1, ini.c_str()) != 0 && InstallHook());

  BarrelOption o{};
  o.size = sizeof o;
  o.type = BARREL_OPTION_BOOL;
  o.plugin = kName;
  o.section = L"ItemSelector";
  o.key = L"Enabled";
  o.label = "Enabled";
  o.help = "Added items are kept if you save your game.";
  o.value = g_enabled.load() ? 1 : 0;
  o.onChange = &OnEnabled;
  api->AddOption(&o);

  BarrelItemPage p{};
  p.size = sizeof p;
  p.plugin = kName;
  p.label = "Add items";
  p.help = "Pick any item, its quality and traits, and add it to your basket or container.";
  p.categories = kCategories;
  p.categoryCount = static_cast<uint32_t>(std::size(kCategories));
  p.icon = "\\Data\\x64\\ui\\a18_item_l_%03d.g1t";
  p.iconW = p.iconH = 288;  // uis_a18_item_l.xml
  p.heads = "\\Data\\x64\\ui\\a18_icon.g1t";  // estilo gen_a18_icon01_02on
  p.headX = 4, p.headY = 204, p.headSize = 80, p.headStep = 84, p.headsPerRow = 9;
  p.quality = 50;
  p.maxQuality = 999;
  p.items = &Items;
  p.traits = &Traits;
  p.traitFits = &Fits;
  p.maxAmount = &MaxAmount;
  p.blocked = &Blocked;
  p.add = &Request;
  p.result = &Result;
  api->AddItemPage(&p);
}
