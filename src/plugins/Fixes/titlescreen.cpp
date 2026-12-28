// El logo de la pantalla de título de Atelier Sophie DX sale estirado a lo alto.
//
// La imagen mide 1091x408, pero el layout (uil_title02.xml) la dibuja a 735x306,
// la medida de la versión japonesa, que lleva un logo más angosto. Sin deformarse
// son 735x275. Se corrige cuando el juego lee esos dos atributos, y se baja la
// mitad de la diferencia para que quede centrado donde estaba. Solo en inglés.
#include "titlescreen.h"

#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstring>

#include "aob.h"

namespace titlescreen {
namespace {

// const char* Attribute(nodo, nombre, valor): el atributo, o null si no está.
constexpr const char* kAttribute =
    "48 89 5C 24 08 57 48 83 EC 20 49 8B D8 E8 ?? ?? ?? ?? 48 8B F8 48 85 C0 75 0D 33 C0 48 8B 5C 24 30 "
    "48 83 C4 20 5F C3 48 85 DB 74 4F 48 8D 48 20 E8";
// La llamada que lee size_wh: lea rdx,["size_wh"] / movss [rdi+10],xmm7 / xor r8d,r8d
constexpr const char* kSizeRead = "48 8D 15 ?? ?? ?? ?? F3 0F 11 7F 10 45 33 C0 F3 0F 10 37 49 8B CE F3 0F 10 7F 04 E8";
// cmp dword [idioma], 2 / sete al / ret
constexpr const char* kEnglish = "83 3D ?? ?? ?? ?? 02 0F 94 C0 C3";

using AttributeFn = const char* (*)(void* node, const char* name, const char* value);

uint8_t* g_attribute = nullptr;
bool (*g_english)() = nullptr;
AttributeFn g_origAttribute = nullptr;
std::atomic<bool> g_on{false};
LogFn g_log = nullptr;

const char* HkAttribute(void* node, const char* name, const char* value) {
  const char* got = g_origAttribute(node, name, value);
  if (!got || value || !g_on.load(std::memory_order_relaxed)) return got;
  const char* fixed = nullptr;
  if (got[0] == '7' && !std::strcmp(got, "735.00, 306.00, 0.00") && !std::strcmp(name, "size_wh"))
    fixed = "735.00, 275.00, 0.00";
  else if (got[0] == '3' && !std::strcmp(got, "350.00, 35.00, 0.00") && !std::strcmp(name, "pos"))
    fixed = "350.00, 50.50, 0.00";
  if (!fixed) return got;
  const char* style = g_origAttribute(node, "style", nullptr);
  if (!style || std::strcmp(style, "gen_a17_title01_logo") != 0 || !g_english()) return got;
  if (g_log) g_log("Fixes: logo del título, %s: %s -> %s", name, got, fixed);
  return fixed;
}

}  // namespace

bool Find() {
  uint8_t* attribute = aob::FindUnique(kAttribute);
  uint8_t* read = aob::FindUnique(kSizeRead);
  uint8_t* english = aob::FindUnique(kEnglish);
  if (!attribute || !read || !english) return false;
  if (std::strcmp(reinterpret_cast<const char*>(aob::Rel32(read + 3)), "size_wh") != 0 ||
      aob::Rel32(read + 28) != attribute)
    return false;
  g_attribute = attribute;
  g_english = reinterpret_cast<bool (*)()>(english);
  return true;
}

bool Install(bool on, LogFn log) {
  if (!g_attribute) return false;
  g_log = log;
  g_on = on;
  if (MH_CreateHook(g_attribute, reinterpret_cast<void*>(&HkAttribute), reinterpret_cast<void**>(&g_origAttribute)) !=
          MH_OK ||
      MH_EnableHook(g_attribute) != MH_OK)
    return false;
  return true;
}

void Enable(bool on) { g_on = on; }

}  // namespace titlescreen
