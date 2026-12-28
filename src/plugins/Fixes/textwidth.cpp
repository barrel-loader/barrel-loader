// Letras estiradas en inglés (solo Atelier Sophie DX).
//
// Al crear un texto, el juego lee font_width_scale del layout; si no viene (casi
// nunca viene) y el idioma es inglés, usa 0.7: las letras salen al 70 % de su ancho
// pero con su altura completa, y por eso se ven largas. En japonés no toca nada.
// Firis y Lydie & Suelle ya no lo hacen.
//
// Aquí el alto y el ancho siempre llevan la misma proporción. Hay tres tamaños:
//
//   Compact  el ancho de siempre (0.7); solo baja la altura.
//   Firis    menús y nombres a 32/36, la letra de Firis en inglés contra la de Sophie.
//   Lydie    menús casi iguales a los de Firis; nombres y paneles de objetos más chicos.
//
// Los mensajes (textos con renglones de largo fijo) usan 0.7 en los tres: así ninguno
// ocupa un renglón más, y es casi la letra que tienen en Firis y la misma que en Lydie.
//
// Una letra más grande tiene que caber. El layout trae en cada texto un ejemplo en
// japonés que llena su lugar (あいうえおかきくけこ = diez letras anchas); si el texto de
// verdad no cabe ahí, su letra se encoge hasta caber, pero nunca a menos de 0.7.
//
// Cada letra se encoge hacia el centro de las mayúsculas, para que el texto siga
// a la mitad de su renglón. El alto del texto que el juego usa para acomodar otras
// cosas (los globos de diálogo) se deja en el que daba antes.
#include "textwidth.h"

#include <windows.h>

#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>

#include "aob.h"

namespace textwidth {
namespace {

// Arma un texto: (texto, alineación). Inicio completo hasta la revisión de +0x98.
constexpr const char* kBuild =
    "48 8B C4 55 56 41 56 48 8D 68 D8 48 81 EC 10 01 00 00 48 83 B9 98 00 00 00 00 44 8B F2 48 8B F1 0F 84";
// Reparte los renglones: la llama kBuild. Guarda 0 en +0xC4 y pregunta si es inglés.
constexpr const char* kLayout =
    "48 89 6C 24 18 48 89 74 24 20 57 41 54 41 55 41 56 41 57 48 81 EC 80 00 00 00 33 C0 0F 29 7C 24 60 "
    "44 0F 29 44 24 50 4C 8B EA 44 0F 29 4C 24 40 48 8B F9 45 0F 57 C9 89 81 C4 00 00 00 44 0F B7 F8 44 8B F0 "
    "0F B7 F0 44 8B E0 40 32 ED E8";
constexpr size_t kLayoutEnglish = 0x4E;  // disp32 de esa llamada
// Mide el texto ya armado y guarda ancho y alto en +0xC0 y +0xC4.
constexpr const char* kBounds =
    "40 53 48 83 EC 70 48 8B 81 98 00 00 00 48 8B D9 0F 29 74 24 60 0F 57 F6 0F 29 7C 24 50 0F 28 FE";
// Borde de arriba y de abajo de cada letra, dentro de kBuild (rdi = letra + 0x2C):
//   mulss xmm4,[rdi-1C]   y   mulss xmm0,[rdi-14]
constexpr const char* kTopRead = "F3 0F 59 67 E4";
constexpr const char* kBottomRead = "F3 0F 59 47 EC";

// Crea un texto con lo que dice su nodo del layout: (this, ?, nodo). Empieza leyendo un atributo.
constexpr const char* kCreate =
    "48 8B C4 48 89 58 10 55 56 57 41 55 41 56 48 8D 68 A1 48 81 EC F0 00 00 00 0F 29 70 C8 49 8B F0 0F 29 78 B8 "
    "48 8B D9 44 0F 29 40 A8 44 0F 29 48 98 44 0F 29 50 88 E8 ?? ?? ?? ?? 0F B6 BB A0 01 00 00 48 8D 15 ?? ?? ?? ?? "
    "45 33 C0 48 8B CE E8";
constexpr size_t kCreateAttribute = 0x50;  // disp32 de esa lectura
//   lea rdx,["font_width_scale"] / mov rcx,rsi / call atributo ... mov rcx,[rbx+198]
constexpr const char* kScaleRead = "45 33 C0 48 8D 15 ?? ?? ?? ?? 48 8B CE E8 ?? ?? ?? ?? 48 85 C0 74 11";
constexpr const char* kTextRead = "48 8B 8B 98 01 00 00";

constexpr float kGame = 0.7f;                    // el ancho que pone el juego en inglés
constexpr float kFirisLetter = 32.0f / 36.0f;    // letra de Firis en inglés / letra de Sophie
constexpr float kLydieLetter = 0.895f;           // lo mismo para Lydie & Suelle, medido en pantalla

using CreateFn = uintptr_t (*)(uint8_t* self, void* a, void* node, void* b);
using AttributeFn = const char* (*)(void* node, const char* name, const char* value);
using BuildFn = void (*)(uint8_t* text, int align);
using BoundsFn = void (*)(uint8_t* text);
using EnglishFn = bool (*)();

uint8_t* g_build = nullptr;
uint8_t* g_bounds = nullptr;
uint8_t* g_create = nullptr;
CreateFn g_origCreate = nullptr;
AttributeFn g_attribute = nullptr;
BuildFn g_orig = nullptr;
BoundsFn g_origBounds = nullptr;
EnglishFn g_english = nullptr;
std::atomic<int> g_style{kOriginal};
std::atomic<bool> g_logged{false};
LogFn g_log = nullptr;

template <typename T>
T At(const uint8_t* p, size_t off) {
  T v;
  std::memcpy(&v, p + off, sizeof v);
  return v;
}

template <typename T>
void Put(uint8_t* p, size_t off, T v) {
  std::memcpy(p + off, &v, sizeof v);
}

// Una letra ya convertida: código, borde de arriba y borde de abajo.
constexpr size_t kGlyph = 0x30, kChar = 0, kTop = 0x10, kBottom = 0x18, kAdvance = 0x20, kLine = 0x2C;
constexpr float kEm = 36.0f;  // lo que mide una letra ancha en la fuente

// El lugar de cada texto va escondido en los últimos bits de su 0.7: el juego copia ese
// número con el texto, así que el dato lo acompaña. Cambia el ancho menos de 0.02 %.
constexpr uint32_t kGameBits = 0x3F333333;  // 0.7f
constexpr uint32_t kRoomMask = 0x3FF;       // en dieciseisavos de letra ancha; 0 = no se sabe
constexpr uint32_t kNoLimit = kRoomMask;    // cabe a cualquier tamaño
constexpr uint32_t kSpeaker = 0x400;        // el nombre de quien habla
constexpr uint32_t kTagEnd = 0x800;

struct Room {
  const char* what;
  float em;  // letras anchas que caben; 0 = se queda a 0.7
};

// Ejemplos que no dicen cuánto lugar hay. Medidos en los layouts, hasta la orilla del
// cuadro o hasta el texto de al lado.
constexpr Room kBySample[] = {
    // Nombres y títulos: el ejemplo es más corto que su lugar.
    {"シャリー", 9.0f}, {"シャリーB", 9.0f}, {"オットー", 7.5f}, {"ロジーヌ", 6.5f}, {"アトリエ", 8.0f},
    {"ストリート", 10.0f}, {"熟練の錬金術師", 11.0f}, {"セーブデータ", 9.5f}, {"所持金：", 6.5f},
    {"錬金レベル：", 6.5f}, {"プレイ時間：", 6.5f}, {"うに袋の調合", 15.0f}, {"あああああ", 20.0f},
    {"あいうえおかきく", 9.5f}, {"あいうえおかき", 12.0f}, {"★う", 10.0f}, {"★る", 10.0f},
    // Ejemplos en inglés que el juego cambia por otro texto.
    {"Berg Medicine", 10.0f}, {"Red", 11.5f}, {"No Setting", 11.5f}, {"None", 10.5f}, {"Blessed Forest", 10.0f},
    {"new_text0123456789+-/%", 10.0f}, {"(Neutralizer)", 5.0f},
    // Letreros en inglés pegados a otra cosa.
    {"Setting Complete", 7.5f}, {"Redo", 6.5f}, {"Adv Exp", 3.6f}, {"Adv pt", 3.0f}, {"Total", 2.2f}, {"Hour", 2.15f},
    {"Defeated Enemy Symbol", 10.8f}, {"Will become \"morning\".", 9.5f}, {"Not enough materials.", 9.2f},
    {"EXP Gain", 4.3f}, {"sec", 0.0f}, {"Time", 0.0f}, {"Consumed LP", 0.0f}, {"After Modifying:", 0.0f},
    {"Comparison:", 0.0f}, {"Body Name:", 0.0f}, {"Category Value", 0.0f}, {"Equipment Cost", 0.0f},
    {"Gained by completing one.", 0.0f},
    {"Synthesis Time:", 0.0f}, {"11", 0.0f}, {"Hours", 0.0f},  // "Synthesis Time: 11 Hours", todo seguido
};
// Los que se conocen por el nombre de su nodo, traigan el ejemplo que traigan.
constexpr Room kByName[] = {
    {"option_text", 6.4f}, {"switch_text", 6.5f}, {"cmd_name_text", 7.0f}, {"place", 12.0f}, {"text_timelabel_s", 5.4f},
    // El calendario: "3 Days 12 Hours", todo seguido.
    {"day_count", 0.0f},   {"text_day", 0.0f},    {"time_count", 0.0f},    {"text_time", 0.0f},
};
// Los que no traen ejemplo.
constexpr Room kEmpty[] = {
    {"item_name", 9.1f},  {"text_quality_name", 5.0f}, {"text_kouka1", 9.1f}, {"text_effect_name1", 9.1f},
    {"text_11", 10.5f},   {"text", 6.4f},              {"text_name", 10.0f},  {"text_submenu", 10.0f},
    {"InfoMusicNameText", 19.0f},
};

template <size_t N>
const Room* Look(const Room (&list)[N], const char* what) {
  for (const Room& r : list)
    if (!std::strcmp(r.what, what)) return &r;
  return nullptr;
}

// Lo que mide el ejemplo de un layout, en letras anchas. 0 = no está en japonés.
// `gap` es lo que suma el espacio entre letras, en la misma medida.
float SampleWidth(const char* s, float gap) {
  bool japanese = false;
  float widest = 0.0f, line = 0.0f;
  while (*s) {
    if (*s == '<') {  // <CR> = otro renglón, <IM00> = un botón; los demás no ocupan
      const char* end = std::strchr(s, '>');
      if (!end) break;
      if (!std::strncmp(s, "<CR>", 4)) {
        widest = (std::max)(widest, line);
        line = 0.0f;
      } else if (!std::strncmp(s, "<IM", 3)) {
        line += 1.0f + gap;
      }
      s = end + 1;
      continue;
    }
    const auto lead = static_cast<uint8_t>(*s++);
    uint32_t c = lead < 0x80 ? lead : lead < 0xE0 ? lead & 0x1Fu : lead < 0xF0 ? lead & 0x0Fu : lead & 0x07u;
    while ((static_cast<uint8_t>(*s) & 0xC0) == 0x80) c = c << 6 | (static_cast<uint8_t>(*s++) & 0x3Fu);
    japanese |= (c >= 0x2460 && c <= 0x2473) || (c >= 0x3041 && c <= 0x30FF) || (c >= 0x4E00 && c <= 0x9FFF);
    line += (c < 0x80 ? 0.55f : 1.0f) + gap;
  }
  return japanese ? (std::max)(widest, line) : 0.0f;
}

// Cuántas letras anchas caben en el lugar de un texto recién creado.
uint32_t RoomOf(const char* name, const char* sample, float gap) {
  // La lista de botones del modo foto ("<IM08>：Toggle Item"): casi no cabe, y se ve mejor toda igual.
  if (!std::strncmp(sample, "<IM", 3) && std::strstr(sample, "：")) return 0;
  const Room* known = Look(kByName, name);
  if (!known) known = *sample ? Look(kBySample, sample) : Look(kEmpty, name);
  float em = known ? known->em : *sample ? SampleWidth(sample, gap) : 0.0f;
  if (!known && *sample && em == 0.0f) return kNoLimit;  // números y letreros en inglés: ya se revisó que caben
  return (std::min)(static_cast<uint32_t>((std::max)(em, 0.0f) * 16.0f), kNoLimit - 1);
}

// Lo que mide un texto en letras anchas, sin apretar: su renglón más largo.
float NaturalWidth(const uint8_t* first, const uint8_t* last, float size, float gap) {
  float widest = 0.0f, line = 0.0f;
  uint16_t row = At<uint16_t>(first, kLine);
  for (const uint8_t* g = first; g != last; g += kGlyph) {
    if (At<uint16_t>(g, kLine) != row) {
      row = At<uint16_t>(g, kLine);
      line = 0.0f;
    }
    line += At<float>(g, kAdvance) * size + gap;
    widest = (std::max)(widest, line);
  }
  return widest / (kEm * size);
}

// El tamaño de la letra de este texto, contra la de Sophie en japonés.
float Scale(const uint8_t* text, const uint8_t* first, const uint8_t* last, uint32_t tag, int style) {
  const float size = At<float>(text, 0xA4), gap = At<float>(text, 0xAC);
  const uint32_t room = tag & kRoomMask;
  // Los mensajes, y los que no se sabe cuánto lugar tienen.
  if (style == kCompact || !room || size <= 0.0f || At<int32_t>(text, 0xB4) > 0 || At<float>(text, 0xD8) > 0.0f)
    return kGame;
  float scale = kFirisLetter;
  if (style == kLikeLydie) {
    scale = kLydieLetter;
    const float font = kEm * size;  // font_size del layout
    if (tag & kSpeaker)
      scale *= (font > 26.0f ? 21.0f : 22.0f) / font;  // Lydie: 28 -> 21 y 24 -> 22
    else if (gap <= -1.5f)
      scale *= 21.5f / 24.0f;  // los paneles de objetos, que van apretados: 24 -> 21.5
  }
  if (room == kNoLimit || scale <= kGame) return scale;
  const float natural = NaturalWidth(first, last, size, gap);
  const float fits = natural > 0.0f ? static_cast<float>(room) / 16.0f / natural : scale;
  return (std::max)(kGame, (std::min)(scale, fits));
}

// El último texto corregido de este hilo, con el alto que daba el juego.
struct Last {
  const uint8_t* text = nullptr;
  float height = 0.0f;
};
thread_local Last t_last;

// Centro de las mayúsculas en la fuente de este texto. Los números miden casi lo
// mismo. Sin ninguna, se saca de una minúscula sin rabo (se apoya en el mismo
// renglón; una mayúscula mide 33 de alto) o de la primera letra.
float Middle(const uint8_t* first, const uint8_t* last) {
  const uint8_t* small = nullptr;
  for (const uint8_t* g = first; g != last; g += kGlyph) {
    const uint32_t c = At<uint32_t>(g, kChar);
    if ((c >= 'A' && c <= 'Z' && c != 'Q') || (c >= '0' && c <= '9'))
      return (At<float>(g, kTop) + At<float>(g, kBottom)) * 0.5f;
    if (!small && c < 0x80 && std::strchr("abcdefhiklmnorstuvwxz", static_cast<int>(c)) && c) small = g;
  }
  if (small) return At<float>(small, kBottom) - 16.5f;
  return (At<float>(first, kTop) + At<float>(first, kBottom)) * 0.5f;
}

void Hook(uint8_t* text, int align) {
  t_last.text = nullptr;
  uint8_t* first = text ? At<uint8_t*>(text, 0x80) : nullptr;
  uint8_t* last = text ? At<uint8_t*>(text, 0x88) : nullptr;
  const uint32_t tag = text ? At<uint32_t>(text, 0xA8) - kGameBits : kTagEnd;
  const int style = g_style.load(std::memory_order_relaxed);
  if (style == kOriginal || !first || last <= first || (last - first) % kGlyph ||
      !At<void*>(text, 0x98) || tag >= kTagEnd || !g_english()) {
    g_orig(text, align);
    return;
  }

  // Primero como lo hace el juego, para saber cuánto mide.
  const std::vector<uint8_t> before(first, last);
  g_orig(text, align);
  g_origBounds(text);
  const Last measured{text, At<float>(text, 0xC4)};

  // Y otra vez desde el mismo punto, con la letra a su tamaño: el mismo a lo ancho y a lo alto.
  std::memcpy(first, before.data(), before.size());
  const float scale = Scale(text, first, last, tag, style);
  const float middle = Middle(first, last);
  for (uint8_t* g = first; g != last; g += kGlyph) {
    Put(g, kTop, middle + (At<float>(g, kTop) - middle) * scale);
    Put(g, kBottom, middle + (At<float>(g, kBottom) - middle) * scale);
  }
  Put(text, 0xA8, scale);
  g_orig(text, align);
  Put(text, 0xA8, kGameBits + tag);
  for (size_t i = 0; i < before.size(); i += kGlyph) {
    std::memcpy(first + i + kTop, before.data() + i + kTop, 4);
    std::memcpy(first + i + kBottom, before.data() + i + kBottom, 4);
  }
  t_last = measured;
  if (!g_logged.exchange(true) && g_log) g_log("Fixes: primer texto en inglés con su forma normal");
}

// El juego mide el texto justo después de armarlo.
void BoundsHook(uint8_t* text) {
  g_origBounds(text);
  if (text && t_last.text == text) Put(text, 0xC4, t_last.height);
  t_last.text = nullptr;
}

// Al crear un texto se apunta cuánto lugar tiene. Se hace siempre, también con la letra
// original, para que al cambiarla valga en los textos que ya existen.
uintptr_t CreateHook(uint8_t* self, void* a, void* node, void* b) {
  const uintptr_t result = g_origCreate(self, a, node, b);
  uint8_t* text = self ? At<uint8_t*>(self, 0x198) : nullptr;
  // 0.7 justo = el juego está en inglés y el layout no pidió otro ancho.
  if (!node || !text || At<uint32_t>(text, 0xA8) != kGameBits) return result;
  const char* name = g_attribute(node, "name", nullptr);
  const char* sample = g_attribute(node, "text", nullptr);
  const char* align = g_attribute(node, "align", nullptr);
  if (!name) name = "";
  const float size = At<float>(text, 0xA4);
  uint32_t tag = RoomOf(name, sample ? sample : "", size > 0.0f ? At<float>(text, 0xAC) / (kEm * size) : 0.0f);
  // name_text centrado: quien habla. En la lista de la tienda se llama igual, pero va a la izquierda.
  if (!std::strcmp(name, "name_text") && align && !std::strcmp(align, "center")) tag |= kSpeaker;
  Put(text, 0xA8, kGameBits + tag);
  return result;
}

// La función que crea los textos, y su lector de atributos.
bool FindCreate() {
  uint8_t* create = aob::FindUnique(kCreate);
  if (!create || !aob::FindIn(create, 0x300, kTextRead)) return false;
  uint8_t* attribute = aob::Rel32(create + kCreateAttribute);
  uint8_t* read = aob::FindIn(create, 0x300, kScaleRead);
  if (!read || aob::Rel32(read + 14) != attribute ||
      std::strcmp(reinterpret_cast<const char*>(aob::Rel32(read + 6)), "font_width_scale") != 0)
    return false;
  g_create = create;
  g_attribute = reinterpret_cast<AttributeFn>(attribute);
  return true;
}

}  // namespace

bool Find() {
  uint8_t* build = aob::FindUnique(kBuild);
  uint8_t* layout = aob::FindUnique(kLayout);
  uint8_t* bounds = aob::FindUnique(kBounds);
  if (!build || !layout || !bounds) return false;
  // kBuild tiene que llamar a kLayout y leer los bordes de las letras donde se espera.
  bool calls = false;
  for (uint8_t* p = build; p < build + 0x100 && !calls; ++p) calls = *p == 0xE8 && aob::Rel32(p + 1) == layout;
  uint8_t* english = aob::Rel32(layout + kLayoutEnglish);
  // cmp dword [idioma], 2 / sete al / ret
  if (!calls || !aob::FindIn(build, 0x5C0, kTopRead) || !aob::FindIn(build, 0x5C0, kBottomRead) ||
      english[0] != 0x83 || english[1] != 0x3D || english[6] != 2 || english[7] != 0x0F || english[8] != 0x94 ||
      english[10] != 0xC3)
    return false;
  g_build = build;
  g_bounds = bounds;
  g_english = reinterpret_cast<EnglishFn>(english);
  FindCreate();  // sin ella solo queda el tamaño compacto
  return true;
}

bool Install(int style, LogFn log) {
  if (!g_build) return false;
  g_log = log;
  g_style = style;
  if (MH_CreateHook(g_build, reinterpret_cast<void*>(&Hook), reinterpret_cast<void**>(&g_orig)) != MH_OK ||
      MH_CreateHook(g_bounds, reinterpret_cast<void*>(&BoundsHook), reinterpret_cast<void**>(&g_origBounds)) != MH_OK ||
      MH_EnableHook(g_bounds) != MH_OK || MH_EnableHook(g_build) != MH_OK)
    return false;
  if (g_create &&
      (MH_CreateHook(g_create, reinterpret_cast<void*>(&CreateHook), reinterpret_cast<void**>(&g_origCreate)) != MH_OK ||
       MH_EnableHook(g_create) != MH_OK))
    g_create = nullptr;
  if (!g_create && g_log) g_log("Fixes: no se encontró cómo crea los textos; solo queda la letra compacta");
  if (g_log)
    g_log("Fixes: altura de las letras en exe+0x%llX",
          static_cast<unsigned long long>(g_build - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))));
  return true;
}

bool HasSizes() { return g_create != nullptr; }

void SetStyle(int style) { g_style = style; }

}  // namespace textwidth
