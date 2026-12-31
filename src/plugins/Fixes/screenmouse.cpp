// El ratón en las pantallas donde el juego no lo prende.
//
// Dressing Room de Lydie & Suelle ("Change Outfits",
// Saves/ui/a19_system/uil_a19_system_fashion.xml).
//
// Cómo funciona el ratón en los menús del juego: cada zona que acepta el
// ratón (un nodo con mouse_event) va amarrada a un control (PadCon). El cursor
// solo sale si hay una zona amarrada a un control que se actualizó en ese
// cuadro; al pasar encima, el juego le escribe al control el renglón de la zona
// y el control mueve la selección ahí; el clic izquierdo cuenta como "elegir"
// solo si estás encima de una de esas zonas; la rueda y el botón derecho los
// lee el mismo control.
//
// En el Dressing Room, el <menu> de la lista (UIMenu) le crea solo a cada
// renglón su zona ("mouse_area", del tamaño del resaltado), como en los demás
// menús, y cada cuadro le pone su número de renglón. Pero la amarra a su propio
// control, y esta pantalla nunca lo actualiza: lee las teclas y el mando con
// otro control que es suyo (el de la secuencia, +0x20) y al menú solo le dice
// dónde dibujar el cursor. Por eso el cursor nunca sale y pasar encima o hacer
// clic no hacen nada.
//
// El juego trae la función para amarrar todas las zonas de un pedazo de la
// pantalla a otro control (UIMousePadConSetTraverser; ningún menú de Lydie la
// usa). Aquí se llama con el menú de la lista y el control de la pantalla,
// cada cuadro mientras la lista está activa (el juego crea los renglones de
// nuevo cada vez que la llena). La pantalla tiene dos listas en el mismo menú:
// la de personajes y, al escoger uno, la de sus trajes. Cada una corre en su
// propio paso de la secuencia, así que se engancha cada paso. Escoger un traje
// lo pone ahí mismo, sin confirmación. Todo lo demás es lo del juego: el cursor sale,
// pasar encima mueve la selección, el clic izquierdo elige, la rueda recorre la
// lista y el derecho regresa. El menú de opciones hace lo mismo con su
// propio control (UIMouseValueSetTraverser).
//
// Al salir, el juego borra el control de la pantalla y luego la lista en la
// misma pasada, sin que corra ningún cuadro en medio, y nada guarda ese
// control para después: amarrarlo ahí es tan seguro como en el menú de
// opciones.
//
// Es un error del juego, no un gusto: va siempre prendido, sin opción.
//
// Todo se encuentra por patrones de bytes al arrancar.
#include "screenmouse.h"

#include <windows.h>

#include <MinHook.h>

#include <cstdint>

#include "aob.h"

namespace {

using Log_t = void (*)(const char*, ...);
Log_t g_log = nullptr;
#define LOG(...) g_log(__VA_ARGS__)

// La lista del Dressing Room, una vez por cuadro mientras está activa (el
// estado de la lista de la secuencia de GameModeCostume). rcx = la secuencia,
// xmm1 = dt. Revisa una acción (0x400092) y luego actualiza el control de la
// pantalla ([rbx+20h], vt+8); si se movió, copia su renglón al menú:
//   mov rdx,[rbx+20h] ; mov rcx,[rbx+10h] ; mov eax,[rdx+34h] ; ... ; mov rcx,[rcx+8] ; call UIMenu::SetCursor
// [secuencia+10h] es el menú de la pantalla y su +8 el UIMenu de la lista.
const char kListUpdate[] =
    "40 53 48 83 EC 30 48 8B D9 0F 29 74 24 20 48 8B 49 18 0F 28 F1 80 B9 D8 01 00 00 00 74 ?? E8 ?? ?? ?? ?? EB ?? "
    "E8 ?? ?? ?? ?? BA 01 00 00 00 41 B1 01 41 B8 92 00 40 00 8D 4A 02 E8 ?? ?? ?? ?? 84 C0 74 ?? 33 C9 E8 ?? ?? ?? ?? "
    "BA 06 00 00 00 EB ?? 48 8B 4B 20 0F 28 CE 48 8B 01 FF 50 08 85 C0 74 ?? 83 E8 01 74 ?? 83 F8 01 75 ?? "
    "48 8B 53 20 48 8B 4B 10 8B 42 34 89 83 C8 01 00 00 8B 52 34 48 8B 49 08 E8";
constexpr size_t kSeqPadCon = 0x20;  // el control de la pantalla
constexpr size_t kSeqMenu = 0x10;    // el menú de la pantalla
constexpr size_t kMenuList = 0x08;   // su UIMenu (la lista)

// La lista de trajes, después de escoger un personaje: el mismo menú y el mismo
// control ([rdi+20h]), con la misma revisión de 0x400092 al principio. rcx = la
// secuencia, xmm1 = dt. Elegir pone el traje y se queda en la lista; regresar
// va a la de personajes; al moverse prueba el traje en la modelo.
const char kCostumeUpdate[] =
    "40 57 48 83 EC 30 48 8B F9 0F 29 74 24 20 48 8B 49 18 0F 28 F1 80 B9 D8 01 00 00 00 74 ?? E8 ?? ?? ?? ?? EB ?? "
    "E8 ?? ?? ?? ?? BA 01 00 00 00 41 B1 01 41 B8 92 00 40 00 8D 4A 02 E8 ?? ?? ?? ?? 84 C0 74 ?? 33 C9 E8 ?? ?? ?? ?? "
    "48 8B 0F BA 06 00 00 00 E8 ?? ?? ?? ?? 33 C0 0F 28 74 24 20 48 83 C4 30 5F C3 "
    "48 8B 4F 20 0F 28 CE 48 8B 01 FF 50 08 85 C0 0F 84 ?? ?? ?? ?? 83 E8 01 0F 84 ?? ?? ?? ?? 83 F8 01 0F 85";

// Amarrar las zonas de ratón de un nodo y sus hijos a un control:
// (nodo, control). Hay dos funciones iguales; la que se busca arma el
// recorrido sin nombre (todas las zonas) y la otra, con nombre.
const char kSetPadCon[] =
    "48 83 EC 58 48 89 7C 24 50 48 8B F9 48 8D 4C 24 20 E8 ?? ?? ?? ?? 48 8B 44 24 20 48 8D 4C 24 20 48 8B D7 "
    "FF 50 08 83 F8 02 74 ?? 48 89 5C 24 60";
constexpr size_t kSetPadConCall = 18;  // rel32 del call al constructor
// Constructor del recorrido sin nombre: guarda el control en +8 y deja el nombre vacío.
const char kPadConSetCtor[] =
    "48 89 51 08 48 8D 05 ?? ?? ?? ?? 48 89 01 48 8B C1 48 C7 41 28 0F 00 00 00 48 C7 41 20 00 00 00 00 C6 41 10 00 C3";

using ListUpdate_t = int (*)(void* seq, float dt);
using SetPadCon_t = void (*)(void* node, void* padCon);

uint8_t* g_list = nullptr;     // lista de personajes
uint8_t* g_costume = nullptr;  // lista de trajes
SetPadCon_t g_setPadCon = nullptr;
ListUpdate_t g_origList = nullptr;
ListUpdate_t g_origCostume = nullptr;

void* Ptr(void* p, size_t off) { return *reinterpret_cast<void**>(static_cast<uint8_t*>(p) + off); }

// Amarra los renglones del menú de la pantalla al control que sí lee.
void Bind(void* seq) {
  void* padCon = Ptr(seq, kSeqPadCon);
  void* screen = Ptr(seq, kSeqMenu);
  void* list = screen ? Ptr(screen, kMenuList) : nullptr;
  if (padCon && list) g_setPadCon(list, padCon);
}

int HkListUpdate(void* seq, float dt) {
  Bind(seq);
  return g_origList(seq, dt);
}

int HkCostumeUpdate(void* seq, float dt) {
  Bind(seq);
  return g_origCostume(seq, dt);
}

bool Hook(uint8_t* target, void* detour, ListUpdate_t* orig) {
  if (MH_CreateHook(target, detour, reinterpret_cast<void**>(orig)) == MH_OK && MH_EnableHook(target) == MH_OK)
    return true;
  MH_RemoveHook(target);
  return false;
}

SetPadCon_t FindSetPadCon() {
  SetPadCon_t found = nullptr;
  for (uint8_t* p : aob::FindAll(kSetPadCon)) {
    uint8_t* ctor = aob::Rel32(p + kSetPadConCall);
    if (aob::FindIn(ctor, 40, kPadConSetCtor) != ctor) continue;
    if (found) return nullptr;  // dos iguales: no se adivina
    found = reinterpret_cast<SetPadCon_t>(p);
  }
  return found;
}

}  // namespace

namespace screenmouse {

bool Find() {
  g_list = aob::FindUnique(kListUpdate);
  g_costume = aob::FindUnique(kCostumeUpdate);
  g_setPadCon = FindSetPadCon();
  return g_list && g_setPadCon;
}

bool Install(void (*log)(const char*, ...)) {
  g_log = log;
  if (!Hook(g_list, reinterpret_cast<void*>(&HkListUpdate), &g_origList)) {
    LOG("Fixes: ratón en el Dressing Room: no se pudo enganchar; queda como siempre");
    return false;
  }
  const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  LOG("Fixes: ratón en el Dressing Room (lista +%llX, amarrar zonas +%llX)",
      static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_list) - base),
      static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_setPadCon) - base));
  if (!g_costume)
    LOG("Fixes: ratón en el Dressing Room: no se reconoció la lista de trajes; ahí queda como siempre");
  else if (!Hook(g_costume, reinterpret_cast<void*>(&HkCostumeUpdate), &g_origCostume))
    LOG("Fixes: ratón en el Dressing Room: no se pudo enganchar la lista de trajes; ahí queda como siempre");
  else
    LOG("Fixes: ratón en el Dressing Room: lista de trajes +%llX",
        static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_costume) - base));
  return true;
}

}  // namespace screenmouse
