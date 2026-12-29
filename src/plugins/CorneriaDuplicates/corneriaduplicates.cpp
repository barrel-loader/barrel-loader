// Corneria Duplicates — duplicar objetos con la muñeca Corneria (Atelier Firis DX).
// Antes era BarrelFixCorneria.dll; no se deben cargar las dos a la vez.
//
// Sophie y Lydie dejan copiar objetos con Corneria. En Firis la muñeca del
// atelier solo recibe leche a cambio de Milk Points, aunque el código de
// registrar y copiar (ShopStateRegister) quedó en el exe sin usar. Este
// arreglo de diseño reusa la pantalla de la leche del propio juego:
//
//   1. Al hablarle a la muñeca sale una pregunta del juego, con su ventana de
//      mensaje y sus opciones Yes/No (las mismas del Air Drop):
//      "Duplicate items instead of giving milk?"
//   2. No (o cancelar): la pantalla de la leche de siempre.
//   3. Yes: la misma pantalla, pero la lista enseña los objetos sintetizados
//      del contenedor (los que tienen receta y no son objetos clave). El
//      recuadro "Milk so far" enseña los puntos que quedarían después de pagar.
//      Al confirmar, cada objeto elegido se copia idéntico (calidad, rasgos,
//      efectos y usos) al contenedor y se cobran los puntos. No se quita nada.
//      Luego un mensaje de la propia tienda dice qué se copió, cuánto costó y
//      cuántos puntos quedan. Si el contenedor se llena (o ya estaba lleno),
//      se copia lo que cabe, solo se cobra eso y el mensaje lo avisa.
//
// Precio de una copia, en Milk Points:
//   CorneriaCostMultiplier × max(precio del objeto, calidad)
// donde el precio es el mismo que usa la muñeca para cobrar un relleno
// completo (base del objeto según calidad y rasgos). La calidad es el mínimo
// para los objetos con precio 0. Una leche da 10 × su calidad.
//
// Cómo está hecho (todo con patrones AOB, validado al arrancar):
//   - Estado de campo de la muñeca (FMStateShopAutoRep): su modo 0 empuja la
//     escena de la tienda. Se engancha su entrada y su update: la entrada abre
//     la pregunta en lugar de la tienda, el update la atiende y, con la
//     respuesta, llama a la entrada original. La ventana se dibuja cambiando
//     el callback de dibujo de su máquina de estados mientras está abierta.
//     El update también llama a la entrada de la ventana de opciones (lo que
//     el Air Drop hace en su función de entrada; la muñeca no tiene una).
//   - El texto de la pregunta: se usa la fila de SysMess del Air Drop y, al
//     armar el mensaje, se cambia su STRING_ID por 7FFF0000h ("texto ya
//     puesto": el juego no lo busca en la tabla y lo dibuja tal cual) y se le
//     pone el texto en inglés. No se toca ningún archivo.
//   - Pantalla de la leche (ShopStateAutoRep): al armar la lista, el juego
//     pide las leches con ItemContainer::GetItemsById(68). En modo copia ese
//     gancho pide en su lugar cada objeto sintetizado que haya. La vista
//     previa y la confirmación se reemplazan en modo copia: no se llama al
//     código que borra las leches elegidas.
//   - El resultado sale en la ventana de mensajes que ya tiene la tienda, con
//     una función del juego que nadie llama (mostrar un SysMess en ella). El
//     modo de confirmar espera a que se cierre y vuelve a la lista.
#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "aob.h"
#include "barrel.h"

namespace {

constexpr const char* kPlugin = "Corneria Duplicates";
constexpr const wchar_t* kSection = L"CorneriaDuplicates";

const BarrelAPI* g_api = nullptr;

#define LOG(...) g_api->Log(__VA_ARGS__)

std::atomic<bool> g_enabled{true};
std::atomic<int> g_costMult{10};

constexpr int kAirDropSysId = 0x502;    // "Air Drop effect expired. Use another Air Drop?"
constexpr int32_t kLiteralStrId = 0x7FFF0000;  // STRING_ID de texto literal
constexpr int kMaxItemId = 0x297;       // último id de objeto válido
constexpr int kKindImportant = 7;       // ITEM_KIND_IMPORTANT
constexpr int kSlotSize = 0x34;
constexpr int kMaxPoints = 999999;
const char kPromptText[] = "Duplicate items instead of giving milk?";

// --- funciones del juego -----------------------------------------------------
using P_t = void (*)(void*);
using PF_t = void (*)(void*, float);
using PB_t = void (*)(void*, bool);
using PI_t = void (*)(void*, int);
using MsgCtor_t = void* (*)(void*);
using ChoiceCtor_t = void* (*)(void*, int);
using AllocGet_t = void* (*)();
using Alloc_t = void* (*)(void* self, size_t size, const void* params);
using Delete_t = void (*)(void*, size_t);
using ChSet_t = void (*)(void*, const int32_t* ids, int32_t title, bool);
using ChCancel_t = void (*)(void*, bool, int32_t);
using ChSel_t = int (*)(void*);
using Name_t = const char* (*)(int stringId);
using ShopMess_t = void (*)(void* ui, int sysId);
using ShopMessInput_t = bool (*)(void* ui);
using Build_t = uintptr_t (*)(void* buf, const void* row);
using Assign_t = void* (*)(void* dst, const void* src, size_t pos, size_t count);
using Mode_t = uintptr_t (*)(void*);
using ModeF_t = uintptr_t (*)(void*, float);
using GetById_t = int64_t (*)(void* container, int id, void* vec);
using GetObj_t = void* (*)(void*);
using Int_t = int (*)();
using AddPts_t = void (*)(int);
using Price_t = int (*)(const void* slot);
using ItemData_t = const uint8_t* (*)(int id);
using Recipe_t = int (*)(int id);
using Add_t = int (*)(void* container, const void* slot, int count, bool notify);

struct Game {
  // ventanas (las mismas que el Air Drop)
  AllocGet_t allocGet;
  Delete_t del;
  MsgCtor_t msgCtor;
  P_t msgDtor;
  PI_t msgShow;
  PF_t msgUpdate;
  P_t msgClose;
  P_t msgDraw;
  ChoiceCtor_t choiceCtor;
  P_t choiceDtor;
  P_t choiceClear;
  ChSet_t choiceSet;
  ChCancel_t choiceCancel;
  PB_t choiceShow;
  PF_t choiceUpdate;
  PF_t choiceInput;
  ChSel_t choiceSel;
  P_t choiceDraw;
  void** guide;  // puntero global a la barra de ayuda
  P_t guideDraw;
  // texto
  Assign_t assign;
  // pantalla de la leche
  void* container;
  int milkId;
  GetObj_t getList;
  GetObj_t getWin;
  PI_t setNum;
  Int_t points;
  AddPts_t addPoints;
  PI_t changeMode;
  Price_t price;
  ItemData_t itemData;
  Recipe_t recipe;
  Name_t strById;
  ShopMess_t shopMess;            // muestra un SysMess en la ventana de la tienda
  ShopMessInput_t shopMessInput;  // sus botones; true cuando se cerró
} g;

// originales
Mode_t g_origEnter = nullptr;
ModeF_t g_origUpdate = nullptr;
Build_t g_origBuild = nullptr;
Mode_t g_origSetup = nullptr;
ModeF_t g_origPreview = nullptr;
Mode_t g_origConfirm = nullptr;
GetById_t g_origGetById = nullptr;

// Todo corre en el hilo del juego.
void* g_owner = nullptr;   // estado de la muñeca con la pregunta abierta
void* g_msg = nullptr;
void* g_choice = nullptr;
P_t g_origDraw = nullptr;  // callback de dibujo que se reemplazó
bool g_dup = false;        // la pantalla de la leche está en modo copia
void* g_dupOwner = nullptr;
bool g_inSetup = false;
bool g_building = false;      // armando un mensaje con texto propio (g_text)
std::string g_text;
void* g_resultOf = nullptr;   // pantalla con el mensaje del resultado abierto
bool g_resultClosed = false;
int g_resultDelay = 0;        // frames de espera (al abrir y al cerrar)
int g_inputDelay = 0;         // frames sin leer botones tras abrir

template <typename T>
T& At(void* base, size_t off) {
  return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + off);
}

// --- pregunta -----------------------------------------------------------------
void* NewObj(size_t size) {
  void* alloc = g.allocGet();
  if (!alloc) return nullptr;
  struct {
    int32_t tag;
    int32_t pad;
    int64_t zero;
  } params{0x31, 0, 0};
  auto fn = (*static_cast<Alloc_t**>(alloc))[5];
  return fn(alloc, size, &params);
}

void Draw(void* owner) {
  if (g_origDraw) g_origDraw(owner);
  if (owner != g_owner || !g_msg) return;
  g.msgDraw(g_msg);
  g.choiceDraw(g_choice);
  if (*g.guide) g.guideDraw(*g.guide);
}

// restoreDraw = false si el estado de la muñeca ya podría no existir.
void ClosePrompt(bool restoreDraw) {
  if (restoreDraw && g_owner) {
    void* sm = At<void*>(g_owner, 0x18);
    if (sm && At<P_t>(sm, 0x30) == &Draw) At<P_t>(sm, 0x30) = g_origDraw;
  }
  if (g_choice) {
    g.choiceDtor(g_choice);
    g.del(g_choice, 0x78);
  }
  if (g_msg) {
    g.msgClose(g_msg);
    g.msgDtor(g_msg);
    g.del(g_msg, 0x20);
  }
  g_choice = g_msg = nullptr;
  g_owner = nullptr;
  g_origDraw = nullptr;
}

bool OpenPrompt(void* owner) {
  void* sm = At<void*>(owner, 0x18);
  if (!sm || !At<P_t>(sm, 0x30)) return false;
  void* msg = NewObj(0x20);
  if (!msg) return false;
  msg = g.msgCtor(msg);
  void* choice = NewObj(0x78);
  if (!choice) {
    g.msgDtor(msg);
    g.del(msg, 0x20);
    return false;
  }
  choice = g.choiceCtor(choice, 2);
  // Igual que el Air Drop: Yes / No, cancelar permitido.
  g.choiceClear(choice);
  const int32_t ids[3] = {0x2E0020, 0x2E0021, -1};
  g.choiceSet(choice, ids, 0x40003E, true);
  g.choiceCancel(choice, true, -1);
  At<uint8_t>(choice, 0x52) = 0;
  g.choiceShow(choice, false);
  g_text = kPromptText;
  g_building = true;  // HookBuild pone el texto
  g.msgShow(msg, kAirDropSysId);
  g_building = false;
  At<uint8_t>(choice, 0x52) = 1;
  g.choiceShow(choice, true);

  g_owner = owner;
  g_msg = msg;
  g_choice = choice;
  g_origDraw = At<P_t>(sm, 0x30);
  At<P_t>(sm, 0x30) = &Draw;
  g_inputDelay = 2;  // que el botón con el que se habló no conteste
  return true;
}

// Entrada del modo 0 de la muñeca: abre la tienda. El mismo estado sale solo
// al volver al atelier, para la factura de lo que se gastó en el viaje: ahí el
// objeto (+20h) es -1, que es como la propia tienda sabe que toca la factura.
uintptr_t HookEnter(void* owner) {
  if (g_msg) ClosePrompt(false);  // quedó una abierta (no debería pasar)
  g_dup = false;
  g_dupOwner = nullptr;
  g_resultOf = nullptr;
  if (At<int32_t>(owner, 0x20) == -1) return g_origEnter(owner);
  if (!g_enabled.load(std::memory_order_relaxed) || !OpenPrompt(owner)) return g_origEnter(owner);
  return 0;
}

// Update del modo 0 (lo comparte con otro estado de campo).
uintptr_t HookUpdate(void* owner, float dt) {
  if (owner == g_owner && g_msg) {
    if (g_inputDelay > 0)
      --g_inputDelay;
    else
      g.choiceInput(g_choice, dt);  // botones (el Air Drop lo hace en su entrada)
    g.msgUpdate(g_msg, dt);
    g.choiceUpdate(g_choice, dt);
    const int state = At<int32_t>(g_choice, 0x44);  // 0 = eligió, 1 = canceló
    if (state != 0 && state != 1) return 0;
    const bool yes = state == 0 && g.choiceSel(g_choice) == 0;
    const bool no = state == 0 && !yes;
    ClosePrompt(true);
    if (!yes && !no) {  // cancelar: se va sin abrir nada, como al cerrar la tienda
      LOG("Corneria Duplicates: cancelado");
      At<uint8_t>(owner, 0x10) = 1;
      return 0;
    }
    g_dup = yes;
    g_dupOwner = owner;
    LOG("Corneria Duplicates: %s", g_dup ? "duplicar objetos" : "dar leche");
    g_origEnter(owner);
    return 0;
  }
  const uintptr_t r = g_origUpdate(owner, dt);
  if (owner == g_dupOwner && At<uint8_t>(owner, 0x10)) {  // terminó la tienda
    g_dup = false;
    g_dupOwner = nullptr;
  }
  return r;
}

// --- texto ------------------------------------------------------------------------
// Arma el búfer del mensaje desde la fila de SysMess (+24h STRING_ID,
// +28h std::string con el texto).
uintptr_t HookBuild(void* buf, const void* row) {
  const uintptr_t r = g_origBuild(buf, row);
  if (!g_building || !buf) return r;
  At<int32_t>(buf, 0x24) = kLiteralStrId;
  // std::string de MSVC en modo "largo": puntero, tamaño, capacidad.
  struct {
    const char* ptr;
    char pad[8];
    size_t size;
    size_t cap;
  } src{g_text.c_str(), {}, g_text.size(), g_text.size() < 16 ? 16 : g_text.size()};
  g.assign(static_cast<uint8_t*>(buf) + 0x28, &src, 0, SIZE_MAX);
  return r;
}

// --- objetos ------------------------------------------------------------------------
bool IsSynthesized(int id) {
  if (id < 0 || id > kMaxItemId || g.recipe(id) < 0) return false;
  const uint8_t* data = g.itemData(id);
  return data && *reinterpret_cast<const int32_t*>(data + 0x5C) != kKindImportant;
}

int CopyCost(const uint8_t* slot) {
  int base = g.price(slot);
  const float quality = *reinterpret_cast<const float*>(slot + 4);
  if (quality > static_cast<float>(base)) base = static_cast<int>(quality);
  if (base < 1) base = 1;
  const int64_t cost = static_cast<int64_t>(base) * g_costMult.load(std::memory_order_relaxed);
  return cost > kMaxPoints ? kMaxPoints : static_cast<int>(cost);
}

// Lista nativa: vector de ItemRef (32 bytes) en +10h..+18h; +08h casilla,
// +10h elegido.
template <typename F>
void ForSelected(void* list, F&& f) {
  uint8_t* it = At<uint8_t*>(list, 0x10);
  uint8_t* end = At<uint8_t*>(list, 0x18);
  for (; it && it < end; it += 0x20) {
    if (!it[0x10]) continue;
    const uint8_t* slot = *reinterpret_cast<uint8_t**>(it + 8);
    if (slot && !f(slot)) break;
  }
}

void* ShopUi(void* st) { return At<void*>(At<void*>(st, 8), 0x28); }

uintptr_t HookSetup(void* st) {
  if (!g_dup) return g_origSetup(st);
  g_inSetup = true;
  const uintptr_t r = g_origSetup(st);
  g_inSetup = false;
  return r;
}

int64_t HookGetById(void* container, int id, void* vec) {
  if (!(g_inSetup && g_dup && container == g.container && id == g.milkId)) return g_origGetById(container, id, vec);
  // Qué objetos hay en el contenedor (casillas de 34h; id en +2, <0 = vacía).
  bool present[kMaxItemId + 1] = {};
  const int cap = At<int32_t>(container, 0xC);
  const uint8_t* slots = At<uint8_t*>(container, 0x18);
  for (int i = 0; slots && i < cap; ++i) {
    const int16_t item = *reinterpret_cast<const int16_t*>(slots + i * kSlotSize + 2);
    if (item >= 0 && item <= kMaxItemId) present[item] = true;
  }
  for (int item = 0; item <= kMaxItemId; ++item)
    if (present[item] && IsSynthesized(item)) g_origGetById(container, item, vec);
  return (At<uint8_t*>(vec, 8) - At<uint8_t*>(vec, 0)) >> 5;
}

uintptr_t HookPreview(void* st, float dt) {
  const uintptr_t r = g_origPreview(st, dt);
  if (!g_dup) return r;
  void* ui = ShopUi(st);
  int64_t cost = 0;
  ForSelected(g.getList(ui), [&](const uint8_t* slot) {
    cost += CopyCost(slot);
    return true;
  });
  const int pts = g.points();
  const bool ok = cost > 0 && cost <= pts;
  At<int32_t>(st, 0x40) = ok ? static_cast<int32_t>(cost) : 0;  // >0 deja confirmar
  g.setNum(g.getWin(ui), cost <= pts ? pts - static_cast<int>(cost) : 0);
  return r;
}

// --- resultado ------------------------------------------------------------------------
std::string Num(int64_t v) {  // 1234567 -> "1,234,567"
  std::string t = std::to_string(v < 0 ? 0 : v);
  for (int i = static_cast<int>(t.size()) - 3; i > 0; i -= 3) t.insert(static_cast<size_t>(i), ",");
  return t;
}

struct Copied {
  int id;
  int count;
};

// "Ori Bomb x2, Hawkeye Bow and 3 more"
std::string NameList(const std::vector<Copied>& items) {
  std::string out;
  int rest = 0;
  for (size_t i = 0; i < items.size(); ++i) {
    const uint8_t* data = g.itemData(items[i].id);
    const char* name = data ? g.strById(*reinterpret_cast<const int32_t*>(data)) : nullptr;
    std::string one = name && *name ? name : "an item";
    if (items[i].count > 1) one += " x" + std::to_string(items[i].count);
    if (rest || (!out.empty() && out.size() + one.size() > 50)) {  // que quepa en una línea
      rest += items[i].count;
      continue;
    }
    if (!out.empty()) out += i + 1 == items.size() ? " and " : ", ";
    out += one;
  }
  if (rest) out += " and " + std::to_string(rest) + " more";
  return out;
}

// Modo 1 de la pantalla de la leche. Se llama cada frame hasta cambiar de modo:
// el primero copia y cobra, los demás esperan a que se cierre el mensaje.
uintptr_t HookConfirm(void* st) {
  if (!g_dup) return g_origConfirm(st);
  void* ui = ShopUi(st);
  if (g_resultOf == st) {
    if (g_resultDelay > 0) {  // que un mismo botón no conteste dos veces
      --g_resultDelay;
    } else if (g_resultClosed) {
      g_resultOf = nullptr;
      g.changeMode(At<void*>(st, 0x18), 0);  // igual que el juego: rehace la lista
    } else if (g.shopMessInput(ui)) {
      g_resultClosed = true;
      g_resultDelay = 2;
    }
    return 0;
  }

  auto add = (*static_cast<Add_t**>(g.container))[4];
  const int pts = g.points();
  int64_t paid = 0;
  int made = 0, total = 0;
  bool full = false, poor = false;
  std::vector<Copied> items;
  ForSelected(g.getList(ui), [&](const uint8_t* slot) {
    ++total;
    if (full || poor) return true;  // solo se cuentan
    const int cost = CopyCost(slot);
    if (paid + cost > pts) {
      poor = true;
      return true;
    }
    uint8_t copy[kSlotSize];
    std::memcpy(copy, slot, sizeof copy);
    *reinterpret_cast<int16_t*>(copy) = -1;  // número de serie nuevo
    if (add(g.container, copy, 1, false) < 0) {  // sin casilla libre: no escribe nada
      full = true;
      return true;
    }
    paid += cost;
    ++made;
    const int id = *reinterpret_cast<const int16_t*>(copy + 2);
    for (Copied& c : items)
      if (c.id == id) {
        ++c.count;
        return true;
      }
    items.push_back({id, 1});
    return true;
  });
  if (paid) g.addPoints(-static_cast<int>(paid));
  LOG("Corneria Duplicates: %d copias por %lld Milk Points (%d sin copiar%s)", made, static_cast<long long>(paid),
      total - made, full ? ", contenedor lleno" : poor ? ", faltan puntos" : "");

  const char* why = full ? "The container is full." : "Not enough Milk Points.";
  if (made) {
    g_text = "Duplicated " + NameList(items) + ".<CR>Cost: " + Num(paid) + " Milk Points (" + Num(g.points()) + " left).";
    const int left = total - made;
    if (left)
      g_text += std::string("<CR>") + why + " " + std::to_string(left) +
                (left == 1 ? " item was not duplicated." : " items were not duplicated.");
  } else {
    g_text = std::string(why) + "<CR>Nothing was duplicated and no Milk Points were spent.";
  }
  g_building = true;  // HookBuild pone el texto
  g.shopMess(ui, kAirDropSysId);
  g_building = false;
  g_resultOf = st;
  g_resultClosed = false;
  g_resultDelay = 2;
  return 0;
}

// --- patrones ---------------------------------------------------------------------------
// FMStateShopAutoRep::ctor: arma su máquina de estados con el modo 0
// (lea rcx dibujo; lea r8 update; lea rdx entrada).
constexpr const char* kDollCtor =
    "48 89 5C 24 08 57 48 83 EC 30 33 FF C7 41 08 FF FF FF FF 48 8D 05 ?? ?? ?? ?? 89 79 0C 66 89 79 10 "
    "48 8B D9 48 89 01 48 89 79 18 48 89 7C 24 28 C7 41 20 FF FF FF FF C7 44 24 20 31 00 00 00 E8 ?? ?? ?? ?? "
    "4C 8D 44 24 20 BA 90 00 00 00 48 8B C8 4C 8B 08 41 FF 51 28 48 85 C0 74 0D 48 8B D3 48 8B C8 E8 ?? ?? ?? ?? "
    "EB 03 48 8B C7 48 89 43 18 48 8D 0D ?? ?? ?? ?? 48 89 48 30 4C 8D 05 ?? ?? ?? ?? 48 89 78 10 "
    "48 8D 15 ?? ?? ?? ?? 48 89 78 18 45 33 C9 48 89 78 20 48 89 78 28 48 8B 4B 18 E8 ?? ?? ?? ?? "
    "48 8B 4B 18 33 D2 E8";
constexpr char kDollClass[] = ".?AVFMStateShopAutoRep@@";
// Estado del Air Drop: ctor (crea ventana de mensaje 20h y de opciones 78h).
constexpr const char* kAirCtor =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 40 48 8B F9 E8 ?? ?? ?? ?? 33 F6 C7 44 24 20 31 00 00 00 "
    "48 89 77 18 48 8D 05 ?? ?? ?? ?? 48 89 07 48 89 77 20 48 89 77 28 48 89 77 30 48 89 77 38 48 89 77 40 "
    "66 89 77 48 48 89 74 24 28 E8 ?? ?? ?? ?? 4C 8D 44 24 20 BA 90 00 00 00 48 8B C8 4C 8B 08 41 FF 51 28 "
    "48 85 C0 74 0D 48 8B D7 48 8B C8 E8 ?? ?? ?? ?? EB 03 48 8B C6 48 89 47 18 C7 44 24 20 31 00 00 00 "
    "48 89 74 24 28 E8 ?? ?? ?? ?? 4C 8D 44 24 20 BA 20 00 00 00 48 8B C8 4C 8B 08 41 FF 51 28 48 85 C0 "
    "74 0A 48 8B C8 E8 ?? ?? ?? ?? EB 03 48 8B C6 48 89 47 20 C7 44 24 20 31 00 00 00 48 89 74 24 28 "
    "E8 ?? ?? ?? ?? 4C 8D 44 24 20 BA 78 00 00 00 48 8B C8 4C 8B 08 41 FF 51 28 48 85 C0 74 0F "
    "BA 02 00 00 00 48 8B C8 E8 ?? ?? ?? ??";
// Air Drop, al entrar: arma las opciones Yes/No (2E0020h, 2E0021h).
constexpr const char* kAirInit =
    "48 8B 4F 28 C7 44 24 30 20 00 2E 00 C7 44 24 34 21 00 2E 00 C7 44 24 38 FF FF FF FF E8 ?? ?? ?? ?? "
    "48 8B 4F 28 48 8D 54 24 30 41 B1 01 41 B8 3E 00 40 00 E8 ?? ?? ?? ?? 48 8B 4F 28 41 83 C8 FF B2 01 "
    "E8 ?? ?? ?? ?? 48 8B 47 28 33 D2 C6 40 52 00 48 8B 4F 28 E8 ?? ?? ?? ??";
// Air Drop, update de la pregunta.
constexpr const char* kAirUpdate =
    "40 53 48 83 EC 30 80 79 48 00 48 8B D9 0F 29 74 24 20 0F 28 F1 74 6C 48 8B 49 20 E8 ?? ?? ?? ?? "
    "48 8B 4B 28 0F 28 CE E8 ?? ?? ?? ?? 48 8B 4B 28 83 79 44 00 75 2D E8 ?? ?? ?? ?? 85 C0 75 24 "
    "48 8B 4B 20 E8 ?? ?? ?? ??";
// Air Drop, entrada (botones): en la pregunta llama a la de las opciones.
constexpr const char* kAirInput =
    "48 83 EC 28 48 8B 51 18 44 8B 82 88 00 00 00 41 83 E8 01 74 16 41 83 F8 03 75 19 48 8B 49 20 "
    "E8 ?? ?? ?? ?? B0 01 48 83 C4 28 C3 48 8B 49 28 E8";
// Air Drop, dibujo.
constexpr const char* kAirDraw =
    "40 53 48 83 EC 20 48 8B 51 18 48 8B D9 44 8B 82 88 00 00 00 41 83 E8 01 74 14 41 83 F8 03 75 31 "
    "48 8B 49 20 48 83 C4 20 5B E9 ?? ?? ?? ?? 48 8B 49 20 E8 ?? ?? ?? ?? 48 8B 4B 28 E8 ?? ?? ?? ?? "
    "48 8B 0D ?? ?? ?? ?? 48 83 C4 20 5B E9 ?? ?? ?? ??";
// Air Drop, destructor (borra las dos ventanas).
constexpr const char* kAirDtor =
    "48 8B 7B 28 48 85 FF 74 1D 48 8B CF E8 ?? ?? ?? ?? BA 78 00 00 00 48 8B CF E8 ?? ?? ?? ?? "
    "48 C7 43 28 00 00 00 00 48 8B 7B 20 48 85 FF 74 1D 48 8B CF E8 ?? ?? ?? ?? BA 20 00 00 00";
// Air Drop, muestra la pregunta: mov rcx,[r14+20h]; mov edx,502h; call ShowSysMess.
constexpr const char* kAirShow = "49 8B 4E 20 BA 02 05 00 00 E8 ?? ?? ?? ?? 49 8B 46 28 B2 01 C6 40 52 01 49 8B 4E 28";
// ShowSysMess: arma el mensaje (llama a la fila de SysMess) y pone el texto.
constexpr const char* kShowSysMess =
    "40 53 48 83 EC 70 48 8B D9 48 C7 44 24 60 0F 00 00 00 48 8D 4C 24 20 48 C7 44 24 58 00 00 00 00 "
    "C6 44 24 48 00 E8 ?? ?? ?? ?? 48 8B 0B 33 D2 E8 ?? ?? ?? ?? 48 8B 0B 48 8D 54 24 20 41 B0 01 E8 ?? ?? ?? ??";
// Mensaje de la tienda (ventana +90h de su interfaz): mostrar un SysMess (el
// juego no la llama nunca) y sus botones (la usa ShopStateMessage).
constexpr const char* kShopMess =
    "40 53 48 83 EC 70 48 8B D9 48 C7 44 24 60 0F 00 00 00 48 8D 4C 24 20 48 C7 44 24 58 00 00 00 00 "
    "C6 44 24 48 00 E8 ?? ?? ?? ?? 48 8B CB E8 ?? ?? ?? ?? 48 8B C8 33 D2 E8 ?? ?? ?? ?? 48 8B CB";
constexpr const char* kShopMessInput =
    "40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? 80 BB A0 00 00 00 00 74 24 "
    "48 8B CB E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? 83 F8 06 75 0F C6 83 A0 00 00 00 00";
// Nombre de un objeto: itemData(id), mov ecx,[rax], texto por STRING_ID.
constexpr const char* kItemName = "E8 ?? ?? ?? ?? 8B 08 E8 ?? ?? ?? ?? 4C 8B C0 48 8D 4C 24 20 BA 69 00 40 00";
// ShopStateAutoRep, modos de la pantalla de la leche.
constexpr const char* kSetup =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 8B 41 28 4C 8D 41 28 48 89 41 30 48 8B F9 "
    "48 8B 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? BA ?? 00 00 00 FF 50 60 48 8B 47 08 48 8B 48 28 E8 ?? ?? ?? ??";
constexpr const char* kPreview =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 50 48 8B 41 08 48 8B F9 0F 29 74 24 40 0F 28 F1 "
    "48 8B 48 28 E8 ?? ?? ?? ?? 0F 28 CE 48 8B C8 48 8B F0 E8 ?? ?? ?? ?? 48 8B CE E8 ?? ?? ?? ?? "
    "85 C0 74 0A 83 F8 01 75 19 8D 50 01 EB 0B 83 7F 40 00 7E 0E BA 01 00 00 00 48 8B 4F 18 E8 ?? ?? ?? ?? "
    "0F 57 C0 48 8D 54 24 20 33 DB 48 8B CE F3 0F 7F 44 24 20 48 89 5C 24 30 E8 ?? ?? ?? ?? "
    "48 8B 44 24 20 4C 8B 44 24 28 89 5F 40 49 3B C0 74 19 66 90 48 8B 48 08 48 83 C0 20 "
    "F3 0F 2C 51 04 03 DA 89 5F 40 49 3B C0 75 E9 8B 47 40 8D 0C 80 03 C9 89 4F 40 E8 ?? ?? ?? ?? "
    "8B D8 03 5F 40 E8 ?? ?? ?? ?? 3B D8 7E 07 E8 ?? ?? ?? ?? 8B D8 48 8B 4F 08 48 8B 49 28 "
    "E8 ?? ?? ?? ?? 48 8B C8 8B D3 E8 ?? ?? ?? ??";
constexpr const char* kConfirm =
    "40 53 48 83 EC 20 48 8B 41 08 48 8B D9 48 8B 48 28 E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? "
    "8B 4B 40 E8 ?? ?? ?? ?? 48 8B 4B 18 33 D2 E8 ?? ?? ?? ??";
// ItemContainer::GetItemsById (su caja, la de materiales y la de importantes).
constexpr const char* kGetById =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 49 8B F0 8B FA 48 8B D9 E8 ?? ?? ?? ?? "
    "48 8B 43 40 48 8D 4B 40 4C 8B C6 8B D7 FF 50 60 48 8B 43 20 48 8D 4B 20 4C 8B C6 8B D7 FF 50 60";
// Precio del objeto (el del relleno de la muñeca).
constexpr const char* kPrice = "40 53 48 83 EC 20 83 CA FF 48 8B D9 E8 ?? ?? ?? ?? 85 C0 7E 10";
// Índice de receta de un objeto (-1 = sin receta).
constexpr const char* kRecipe =
    "48 89 5C 24 08 57 48 83 EC 20 48 8B 15 ?? ?? ?? ?? 33 DB 8B F9 48 85 D2 75 0C E8 ?? ?? ?? ?? "
    "48 8B 15 ?? ?? ?? ?? 48 8B 42 48 48 8B 52 50 48 3B C2 74 11 39 38 74 1B FF C3 48 05 B4 01 00 00";

uintptr_t Rva(const void* p) {
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

// Destino de un call/jmp rel32 en `base + off`; nullptr si no hay E8/E9 ahí.
uint8_t* CallAt(uint8_t* base, size_t off) {
  if (!base || (base[off] != 0xE8 && base[off] != 0xE9)) return nullptr;
  return aob::Rel32(base + off + 1);
}

uint8_t* Find(const char* name, const char* pattern) {
  size_t count = 0;
  uint8_t* p = aob::FindUnique(pattern, &count);
  if (!p) LOG("Corneria Duplicates: no se encontró %s (%zu coincidencias)", name, count);
  return p;
}

bool Hook(void* target, void* detour, void** orig, const char* name) {
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st != MH_OK) {
    LOG("Corneria Duplicates: no se pudo enganchar %s (%s)", name, MH_StatusToString(st));
    MH_RemoveHook(target);
    return false;
  }
  return true;
}

bool Install() {
  uint8_t* dollCtor = Find("el estado de la muñeca", kDollCtor);
  uint8_t* airCtor = Find("el ctor del Air Drop", kAirCtor);
  uint8_t* airInit = Find("las opciones del Air Drop", kAirInit);
  uint8_t* airUpdate = Find("el update del Air Drop", kAirUpdate);
  uint8_t* airInput = Find("la entrada del Air Drop", kAirInput);
  uint8_t* airDraw = Find("el dibujo del Air Drop", kAirDraw);
  uint8_t* airDtor = Find("el dtor del Air Drop", kAirDtor);
  uint8_t* airShow = Find("la pregunta del Air Drop", kAirShow);
  uint8_t* showMess = Find("ShowSysMess", kShowSysMess);
  uint8_t* shopMess = Find("el mensaje de la tienda", kShopMess);
  uint8_t* shopMessInput = Find("los botones del mensaje de la tienda", kShopMessInput);
  uint8_t* itemName = Find("el nombre de los objetos", kItemName);
  uint8_t* setup = Find("la lista de la leche", kSetup);
  uint8_t* preview = Find("la vista previa de la leche", kPreview);
  uint8_t* confirm = Find("la confirmación de la leche", kConfirm);
  uint8_t* getById = Find("GetItemsById", kGetById);
  uint8_t* price = Find("el precio", kPrice);
  uint8_t* recipe = Find("el índice de receta", kRecipe);
  if (!dollCtor || !airCtor || !airInit || !airUpdate || !airInput || !airDraw || !airDtor || !airShow || !showMess ||
      !shopMess || !shopMessInput || !itemName || !setup || !preview || !confirm || !getById || !price || !recipe)
    return false;

  // El vtable que pone el ctor debe ser el de FMStateShopAutoRep (RTTI): hay
  // otro estado (FMStateGimmickContainer) con un ctor casi igual.
  {
    const auto base = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    const uint8_t* end = base + nt->OptionalHeader.SizeOfImage;
    const auto inImage = [&](const uint8_t* p, size_t n) { return p >= base && p + n <= end; };
    const uint8_t* vtable = aob::Rel32(dollCtor + 0x16);
    const uint8_t* col = inImage(vtable - 8, 8) ? *reinterpret_cast<const uint8_t* const*>(vtable - 8) : nullptr;
    const char* name = nullptr;
    if (inImage(col, 0x10) && *reinterpret_cast<const uint32_t*>(col) == 1) {
      const uint8_t* td = base + *reinterpret_cast<const uint32_t*>(col + 0xC);
      if (inImage(td + 0x10, sizeof kDollClass)) name = reinterpret_cast<const char*>(td + 0x10);
    }
    if (!name || std::memcmp(name, kDollClass, sizeof kDollClass) != 0) {
      LOG("Corneria Duplicates: el estado encontrado no es FMStateShopAutoRep, no se hace nada");
      return false;
    }
  }
  uint8_t* enter = aob::Rel32(dollCtor + 0x8A);
  uint8_t* update = aob::Rel32(dollCtor + 0x7F);
  // mov edx,[rbx+20h]: el objeto con el que se habló, -1 en la factura automática.
  if (std::memcmp(enter + 0x22, "\x8B\x53\x20", 3) != 0) {
    LOG("Corneria Duplicates: la entrada de la muñeca no es como se espera, no se hace nada");
    return false;
  }

  g.allocGet = reinterpret_cast<AllocGet_t>(CallAt(airCtor, 0x4C));
  g.msgCtor = reinterpret_cast<MsgCtor_t>(CallAt(airCtor, 0xAC));
  g.choiceCtor = reinterpret_cast<ChoiceCtor_t>(CallAt(airCtor, 0xED));
  g.choiceClear = reinterpret_cast<P_t>(CallAt(airInit, 0x1C));
  g.choiceSet = reinterpret_cast<ChSet_t>(CallAt(airInit, 0x33));
  g.choiceCancel = reinterpret_cast<ChCancel_t>(CallAt(airInit, 0x42));
  g.choiceShow = reinterpret_cast<PB_t>(CallAt(airInit, 0x55));
  g.msgUpdate = reinterpret_cast<PF_t>(CallAt(airUpdate, 0x1B));
  g.choiceUpdate = reinterpret_cast<PF_t>(CallAt(airUpdate, 0x27));
  g.choiceSel = reinterpret_cast<ChSel_t>(CallAt(airUpdate, 0x36));
  g.msgClose = reinterpret_cast<P_t>(CallAt(airUpdate, 0x43));
  g.choiceInput = reinterpret_cast<PF_t>(CallAt(airInput, 0x2F));
  g.msgDraw = reinterpret_cast<P_t>(CallAt(airDraw, 0x32));
  g.choiceDraw = reinterpret_cast<P_t>(CallAt(airDraw, 0x3B));
  g.guide = reinterpret_cast<void**>(aob::Rel32(airDraw + 0x43));
  g.guideDraw = reinterpret_cast<P_t>(CallAt(airDraw, 0x4C));
  g.choiceDtor = reinterpret_cast<P_t>(CallAt(airDtor, 0x0C));
  g.del = reinterpret_cast<Delete_t>(CallAt(airDtor, 0x19));
  g.msgDtor = reinterpret_cast<P_t>(CallAt(airDtor, 0x32));
  g.msgShow = reinterpret_cast<PI_t>(CallAt(airShow, 0x09));
  if (g.msgShow != reinterpret_cast<PI_t>(showMess)) {
    LOG("Corneria Duplicates: el Air Drop no llama a ShowSysMess como se espera, no se hace nada");
    return false;
  }
  uint8_t* mkBuf = CallAt(showMess, 0x25);
  uint8_t* row = CallAt(mkBuf, 0x0B);
  uint8_t* build = mkBuf && mkBuf[0x1B] == 0xE9 ? CallAt(mkBuf, 0x1B) : nullptr;
  uint8_t* setText = CallAt(showMess, 0x3F);
  uint8_t* str = setText ? CallAt(setText, 0x5F) : nullptr;
  uint8_t* strMgr = str ? CallAt(str, 0x36) : nullptr;
  g.assign = reinterpret_cast<Assign_t>(strMgr ? CallAt(strMgr, 0x11A) : nullptr);
  // Comprobaciones de que son las funciones esperadas.
  if (!row || !build || !g.choiceInput || !setText || setText[0x53] != 0x81 || std::memcmp(setText + 0x55, "\x00\x00\xFF\x7F", 4) != 0 || !str ||
      !strMgr || !g.assign || !aob::FindIn(strMgr + 0x110, 0x10, "49 83 C9 FF 45 33 C0 48 8B CF E8")) {
    LOG("Corneria Duplicates: la carga de textos no es como se espera, no se hace nada");
    return false;
  }

  g.container = aob::Rel32(setup + 0x28);
  g.milkId = setup[0x2D];
  g.getList = reinterpret_cast<GetObj_t>(CallAt(setup, 0x3C));
  g.points = reinterpret_cast<Int_t>(CallAt(preview, 0xB2));
  g.getWin = reinterpret_cast<GetObj_t>(CallAt(preview, 0xD4));
  g.setNum = reinterpret_cast<PI_t>(CallAt(preview, 0xDE));
  g.addPoints = reinterpret_cast<AddPts_t>(CallAt(confirm, 0x21));
  g.changeMode = reinterpret_cast<PI_t>(CallAt(confirm, 0x2C));
  g.price = reinterpret_cast<Price_t>(price);
  uint8_t* priceInner = CallAt(price, 0x0C);
  g.itemData = reinterpret_cast<ItemData_t>(priceInner ? CallAt(priceInner, 0x27) : nullptr);
  g.recipe = reinterpret_cast<Recipe_t>(recipe);
  g.strById = reinterpret_cast<Name_t>(CallAt(itemName, 0x07));
  g.shopMess = reinterpret_cast<ShopMess_t>(shopMess);
  g.shopMessInput = reinterpret_cast<ShopMessInput_t>(shopMessInput);
  // Las dos usan la misma ventana, y el mensaje se arma con lo que engancha HookBuild.
  if (!g.strById || reinterpret_cast<ItemData_t>(CallAt(itemName, 0)) != g.itemData ||
      CallAt(shopMess, 0x25) != mkBuf || !CallAt(shopMess, 0x2D) ||
      CallAt(shopMess, 0x2D) != CallAt(shopMessInput, 0x09)) {
    LOG("Corneria Duplicates: el mensaje de la tienda no es como se espera, no se hace nada");
    return false;
  }
  if (g.milkId != 68 || g.getList != reinterpret_cast<GetObj_t>(CallAt(preview, 0x22)) || !g.itemData ||
      !aob::FindIn(reinterpret_cast<uint8_t*>(g.addPoints), 0x10, "8B 05 ?? ?? ?? ?? 03 C1 3D 3F 42 0F 00")) {
    LOG("Corneria Duplicates: la pantalla de la leche no es como se espera, no se hace nada");
    return false;
  }

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("Corneria Duplicates: MH_Initialize falló (%s), no se hace nada", MH_StatusToString(mh));
    return false;
  }
  // Primero lo que no cambia nada por sí solo; la entrada de la muñeca al final.
  if (!Hook(build, &HookBuild, reinterpret_cast<void**>(&g_origBuild), "el armado del mensaje") ||
      !Hook(getById, &HookGetById, reinterpret_cast<void**>(&g_origGetById), "GetItemsById") ||
      !Hook(setup, &HookSetup, reinterpret_cast<void**>(&g_origSetup), "la lista de la leche") ||
      !Hook(preview, &HookPreview, reinterpret_cast<void**>(&g_origPreview), "la vista previa") ||
      !Hook(confirm, &HookConfirm, reinterpret_cast<void**>(&g_origConfirm), "la confirmación") ||
      !Hook(update, &HookUpdate, reinterpret_cast<void**>(&g_origUpdate), "el update de la muñeca") ||
      !Hook(enter, &HookEnter, reinterpret_cast<void**>(&g_origEnter), "la entrada de la muñeca"))
    return false;  // los que sí quedaron no hacen nada sin la entrada

  LOG("Corneria Duplicates: lista, %s, copia = x%d (muñeca exe+0x%llX, leche exe+0x%llX, contenedor exe+0x%llX)",
      g_enabled.load() ? "ON" : "OFF", g_costMult.load(), static_cast<unsigned long long>(Rva(enter)),
      static_cast<unsigned long long>(Rva(setup)), static_cast<unsigned long long>(Rva(g.container)));
  return true;
}

void OnEnabled(int32_t v, void*) {
  g_enabled.store(v != 0, std::memory_order_relaxed);
  LOG("Corneria Duplicates: %s", v ? "ON" : "OFF");
}

void OnCost(int32_t v, void*) { g_costMult.store(v < 1 ? 1 : v > 100 ? 100 : v, std::memory_order_relaxed); }

// Valor del ini. Si no está en la sección nueva, se busca en las de antes del
// cambio de nombre, para no perder lo que ya estaba guardado.
int ReadIni(const wchar_t* key, int def, const std::wstring& ini) {
  for (const wchar_t* section : {kSection, L"BarrelFixCorneria", L"BarrelFix"}) {
    wchar_t value[16];
    if (GetPrivateProfileStringW(section, key, L"", value, 16, ini.c_str()))
      return static_cast<int>(GetPrivateProfileIntW(section, key, def, ini.c_str()));
  }
  return def;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1) return;
  g_api = api;
  if (BarrelHasPluginDescription(api))
    api->SetPluginDescription(kPlugin,
                              "Lets the Corneria doll in your atelier duplicate the items you synthesized, "
                              "like in the rest of the trilogy. Copies are paid with Milk Points.");
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  g_enabled.store(ReadIni(L"CorneriaDuplicate", 1, ini) != 0);
  OnCost(ReadIni(L"CorneriaCostMultiplier", 10, ini), nullptr);
  // Se engancha aunque esté apagado, para poder prenderlo desde el menú.
  if (!Install()) {
    LOG("Corneria Duplicates: no disponible (¿no es Firis?)");
    return;
  }
  if (!BarrelHasOptions(api)) return;
  BarrelOption o{};
  o.size = sizeof o;
  o.plugin = kPlugin;
  o.section = kSection;
  o.type = BARREL_OPTION_BOOL;
  o.label = "Corneria duplication";
  o.help = "Talking to the Corneria doll asks first if you want to duplicate items for Milk Points.";
  o.key = L"CorneriaDuplicate";
  o.value = g_enabled.load();
  o.onChange = &OnEnabled;
  api->AddOption(&o);
  o.type = BARREL_OPTION_INT;
  o.label = "Copy cost";
  o.help = "Milk Points per copy = this x the item's price (or its quality, if higher).";
  o.key = L"CorneriaCostMultiplier";
  o.value = g_costMult.load();
  o.minValue = 1;
  o.maxValue = 100;
  o.step = 1;
  o.onChange = &OnCost;
  api->AddOption(&o);
}
