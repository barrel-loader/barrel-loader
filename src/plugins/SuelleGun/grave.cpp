// La tumba de la mamá de las gemelas: el tiro que le pega se regresa, y perder es en serio.
//
// Está en el cementerio de la colina (FIELDMAP_S14_T_HILL). Para el juego es una
// tumba más: usa el mismo modelo que otras dos (graveyard-010) y nada la nombra.
// Aquí se reconoce por su lugar.
//   - Dónde pega el tiro: el juego solo hace sólidos los objetos que tiene a menos
//     de 5 m algo que se mueva (de lejos su rayo atraviesa las lápidas), sus cajas de
//     choque son más grandes que la piedra (la losa mide 44 cm y su caja 115) y las
//     bardas no tienen. Por eso la línea de la mira se prueba contra las medidas de
//     las lápidas, puestas aquí como cajas. Van todas: pegarle a la de al lado, o que
//     una se atraviese, no cuenta como pegarle a la suya.
//   - La derrota: la de batalla, que deja dos números en el exe (0x2EBE10: cómo
//     perdiste y cuánto te quitan). En ese mismo cuadro FMStateNormal (lugar 4) los
//     ve y abre FMStateAnnihilation: pantalla blanca, se pierde el 60 % de la canasta,
//     pasan seis horas y regresa al taller, donde sale el aviso del juego.
// Las direcciones son solo referencia; todo sale de patrones.
#include "grave.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <utility>

#include "aob.h"
#include "barrel.h"

namespace sg::grave {
namespace {

Game g;
#define LOG(...) g.api->Log(__VA_ARGS__)

// ---------------------------------------------------------------------------
// El cementerio (cm)
// ---------------------------------------------------------------------------

struct Box {
  float x0, x1, y0, y1, z0, z1;
};
struct Shape {
  Box solid[2];  // con lo que topa el rayo del juego
  Box stone[7];  // lo que se ve
};
// Por tipo (el número de su modelo, graveyard-0xx), desde el centro de su base.
// La 1 es la escultura: su choque sí tiene la forma, así que se le deja al juego.
const Shape kShapes[] = {
    {},
    {{},
     {{-315, 315, 0, 105, -140, 140},
      {-140, 140, 0, 105, -305, 287},
      {-268, 278, 105, 178, -119, 119},
      {-119, 119, 105, 178, -266, 217},
      {-32, 78, 178, 485, -118, -21}}},
    {{{-32, 32, 0, 189, -19, 19}}, {{-32, 32, 0, 12, -19, 19}, {-26, 26, 12, 104, -15, 15}, {-16, 16, 104, 112, -15, 15}}},
    {{{-33, 33, 0, 198, -20, 20}}, {{-33, 33, 0, 86, -20, 20}}},
    {{{-47, 47, -3, 176, -28, 28}},
     {{-47, 47, 0, 22, -28, 28},
      {-41, 41, 22, 32, -24, 24},
      {-35, 35, 32, 124, -20, 20},
      {-35, 16, 124, 144, -20, 20},
      {-35, -4, 144, 166, -20, 20}}},
    {{{-66, 66, -2, 164, -40, 40}}, {{-65, 65, 0, 22, -39, 39}, {-42, 42, 22, 44, -32, 32}, {-34, 34, 44, 163, -18, 18}}},
    {{{-56, 56, -4, 223, -20, 20}},
     {{-54, 54, 0, 104, -18, 18}, {-38, 46, 104, 114, -16, 16}, {-24, 35, 114, 124, -16, 16}}},
    {{{-60, 66, -5, 226, -185, 112}},
     {{-60, 66, 0, 43, -185, 111},
      {-55, 61, 43, 184, -179, -135},
      {-42, 48, 184, 194, -179, -135},
      {-27, 33, 194, 208, -178, -135},
      {-9, 15, 208, 226, -177, -135}}},
    {{{-65, 65, 0, 228, -43, 43}}, {{-65, 65, 0, 14, -42, 42}, {-49, 49, 14, 44, -38, 38}, {-36, 36, 44, 227, -28, 28}}},
    {},
    {{{-68, 68, -1, 248, -35, 35}, {-78, 70, -2, 116, 17, 330}},
     {{-70, 67, 0, 44, -35, 326},
      {-67, 67, 44, 84, -35, 35},
      {-60, 60, 84, 94, -30, 30},
      {-54, 54, 94, 164, -29, 29},
      {-39, 39, 164, 194, -29, 29},
      {-32, 32, 194, 234, -24, 24},
      {-25, 25, 234, 248, -17, 17}}},
    {{{-78, 78, 0, 400, -43, 43}},
     {{-77, 77, 0, 14, -42, 42},
      {-66, 66, 14, 124, -37, 37},
      {-55, 55, 124, 194, -27, 27},
      {-38, 38, 194, 274, -19, 19},
      {-24, 24, 274, 344, -12, 12},
      {-59, 59, 344, 366, -12, 12},
      {-36, 36, 366, 394, -12, 12}}},
    {{{-100, 100, 0, 400, -50, 50}},
     {{-100, 100, 0, 34, -50, 50},
      {-83, 83, 34, 74, -46, 46},
      {-64, 64, 74, 214, -29, 29},
      {-48, 48, 214, 244, -25, 25},
      {-30, 30, 244, 310, -13, 13},
      {-68, 68, 310, 352, -10, 10},
      {-20, 20, 352, 398, -8, 8}}},
    {{{-66, 66, -12, 173, -281, 40}}, {{-65, 65, 0, 24, -280, 39}, {-51, 59, 24, 34, -280, 34}, {-35, 37, 34, 173, -20, 24}}},
    {{{-58, 67, -5, 127, -251, 1}}, {{-55, 62, 0, 46, -250, 0}}},
    {{{-78, 78, 0, 200, -43, 43}, {-59, 65, -4, 126, -340, -22}},
     {{-77, 77, 0, 14, -338, 42},
      {-67, 65, 14, 38, -338, 38},
      {-67, 65, 38, 124, -37, 41},
      {-59, 58, 124, 144, -31, 31},
      {-53, 51, 144, 196, -25, 25}}},
};

struct Grave {
  int type;
  float x, z, yaw;  // giro en grados
};
// La primera es la de su mamá: la del centro, entre la escultura y el camino.
const Grave kGraves[] = {
    {10, 20151.6f, 16212.0f, -48}, {1, 20766.7f, 16010.9f, -70.1f}, {2, 18017.6f, 17121.8f, -88},
    {2, 19424.5f, 18049.8f, -144}, {3, 18077.4f, 15647.5f, -16},    {3, 19282.2f, 16827.2f, -92},
    {3, 19933.0f, 17368.0f, -44},  {4, 18095.3f, 15867.9f, 36},     {4, 17669.3f, 17137.1f, 140},
    {4, 20020.9f, 17921.8f, -92},  {5, 18717.8f, 16829.8f, 120},    {5, 20118.6f, 16833.0f, -120},
    {5, 19169.3f, 16901.1f, -132}, {5, 19315.2f, 18119.6f, -180},   {6, 18556.4f, 14679.6f, -88},
    {6, 18551.2f, 15201.8f, 148},  {6, 20317.7f, 16188.2f, 148},    {6, 19009.4f, 17577.7f, 152},
    {6, 19071.8f, 18103.2f, -76},  {7, 19352.0f, 14422.6f, -116},   {7, 20381.7f, 15333.5f, 92},
    {7, 20085.4f, 16547.9f, -44},  {7, 19056.0f, 16638.4f, 116.1f}, {7, 20032.0f, 17629.7f, -140},
    {7, 18781.9f, 17953.9f, -144}, {8, 20403.2f, 15491.1f, 72},     {8, 20375.2f, 17001.0f, -100},
    {8, 18672.5f, 17017.0f, -112}, {10, 20151.1f, 15519.4f, -160},  {10, 19516.5f, 17865.7f, 56},
    {11, 20508.3f, 16536.6f, -48}, {11, 18853.4f, 17085.2f, -76},   {12, 18630.3f, 15855.8f, 48},
    {12, 20611.3f, 16757.8f, -80}, {12, 18664.7f, 17723.2f, -108},  {13, 19464.7f, 15299.6f, 48},
    {13, 18843.1f, 16872.9f, -68}, {13, 18695.8f, 17416.6f, -112},  {14, 18625.7f, 15020.0f, -164},
    {14, 20151.2f, 15029.0f, 124}, {14, 19006.0f, 15518.7f, -36},   {14, 18934.8f, 15950.4f, -136},
    {14, 19225.0f, 16045.4f, 28},  {14, 18765.7f, 16089.9f, -16},   {14, 20346.0f, 16276.9f, 176},
    {14, 19938.1f, 16721.7f, 160}, {14, 19798.4f, 17377.9f, -160},  {14, 19062.1f, 17414.2f, -136},
    {14, 19060.9f, 17668.3f, 136}, {14, 19170.0f, 17778.5f, 164},   {14, 20008.5f, 17995.9f, 124},
    {15, 18582.4f, 15418.8f, -92}, {15, 19402.9f, 15452.9f, 44},    {15, 19971.5f, 16049.8f, 136},
    {15, 20219.0f, 16698.5f, -132}, {15, 19730.1f, 17691.6f, -112},
};
constexpr int kMotherGrave = 0;
constexpr float kFloor = 3000;  // todo el cementerio está a esta altura

// Bardas de piedra, ya en su lugar (la altura, desde el piso), y los arcos de la entrada y de en medio.
const Box kWalls[] = {
    {18388, 18474, 0, 72, 14609, 14801}, {18388, 18478, 0, 75, 14942, 16249}, {18395, 18460, 75, 95, 15835, 16031},
    {18386, 18476, 0, 72, 16640, 17808}, {18386, 18457, 0, 260, 16161, 16249}, {18384, 18455, 0, 260, 16640, 16724},
    {18387, 18453, 260, 400, 16230, 16660},
    {18462, 18996, 0, 92, 15639, 15725}, {18999, 19589, 0, 70, 15648, 15721}, {19881, 20660, 0, 48, 15627, 15713},
    {19881, 20144, 48, 92, 15629, 15707}, {20274, 20657, 48, 94, 15637, 15715}, {19515, 19574, 0, 260, 15654, 15715},
    {19885, 19943, 0, 260, 15644, 15703}, {19530, 19930, 270, 400, 15649, 15706},
};

// Lo que rodean la barda y el barranco.
const float kYard[][2] = {
    {18430, 14570}, {18880, 14130}, {19400, 14130}, {20150, 14850}, {20520, 15200}, {20760, 15640},
    {21000, 15800}, {21120, 16010}, {21000, 16230}, {20870, 16400}, {20760, 17130}, {20350, 17440},
    {20330, 17950}, {20010, 18340}, {19830, 18400}, {19130, 18400}, {18430, 17830},
};

bool InYard(V3 p) {
  if (std::fabs(p.y - kFloor) > 500) return false;
  bool in = false;
  for (size_t i = 0, j = std::size(kYard) - 1; i < std::size(kYard); j = i++) {
    const float *a = kYard[i], *b = kYard[j];
    if ((a[1] > p.z) != (b[1] > p.z) && p.x < a[0] + (b[0] - a[0]) * (p.z - a[1]) / (b[1] - a[1])) in = !in;
  }
  return in;
}

// Una línea desde el punto de vista de una lápida.
struct Line {
  V3 from, dir;
};
Line Seen(const Grave& s, V3 from, V3 dir) {
  const float a = s.yaw * kPi / 180, c = std::cos(a), n = std::sin(a);
  const auto turn = [&](V3 v) { return V3{c * v.x - n * v.z, v.y, n * v.x + c * v.z}; };
  return {turn(from - V3{s.x, kFloor, s.z}), turn(dir)};
}

// Entre qué distancias va la línea por dentro de la caja. False si no la toca.
bool Cross(const Box& b, const Line& l, float* in, float* out) {
  if (b.x0 >= b.x1) return false;  // renglón vacío
  const float from[] = {l.from.x, l.from.y, l.from.z}, dir[] = {l.dir.x, l.dir.y, l.dir.z};
  const float lo[] = {b.x0, b.y0, b.z0}, hi[] = {b.x1, b.y1, b.z1};
  *in = 0;  // empezar adentro ya es tocarla
  *out = 1e9f;
  for (int i = 0; i < 3; ++i) {
    if (std::fabs(dir[i]) < 1e-6f) {
      if (from[i] < lo[i] || from[i] > hi[i]) return false;
      continue;
    }
    float a = (lo[i] - from[i]) / dir[i], z = (hi[i] - from[i]) / dir[i];
    if (a > z) std::swap(a, z);
    *in = std::max(*in, a);
    *out = std::min(*out, z);
  }
  return *in <= *out;
}

// La primera piedra en la línea antes de `*dist`, y la deja ahí. Regresa su número,
// kWall si fue una barda, o kNothing. `outside`: no cuentan las que ya la envuelven.
constexpr int kNothing = -1, kWall = -2;
int FirstStone(V3 from, V3 dir, float* dist, bool outside) {
  int who = kNothing;
  float in, out;
  const auto test = [&](const Box& b, const Line& l, int id) {
    if (Cross(b, l, &in, &out) && in < *dist && !(outside && in <= 0)) *dist = in, who = id;
  };
  for (int i = 0; i < static_cast<int>(std::size(kGraves)); ++i) {
    const Line l = Seen(kGraves[i], from, dir);
    for (const Box& b : kShapes[kGraves[i].type].stone) test(b, l, i);
  }
  const Line l{from - V3{0, kFloor, 0}, dir};
  for (const Box& b : kWalls) test(b, l, kWall);
  return who;
}

// Si ese punto es de la caja de choque de una tumba, cuánto falta para salir de ella; si no, -1.
float LeaveSolid(V3 at, V3 dir) {
  float most = -1, in, out;
  for (const Grave& s : kGraves) {
    const Line l = Seen(s, at, dir);
    for (Box b : kShapes[s.type].solid) {
      if (b.x0 >= b.x1) continue;
      b = {b.x0 - 4, b.x1 + 4, b.y0 - 4, b.y1 + 4, b.z0 - 4, b.z1 + 4};
      if (Cross(b, l, &in, &out) && in <= 0) most = std::max(most, out);
    }
  }
  return most;
}

// El rayo del juego, sin contar las cajas de choque de las tumbas.
float GameRay(V3 from, V3 dir, float range) {
  const float floor = dir.y < 0 ? (from.y - kFloor) / -dir.y : range;
  float at = 0;
  for (int i = 0; i < 12 && at < range; ++i) {
    const float d = g.ray(from + dir * at, dir, range - at);
    if (d < 0) return -1;
    at += d;
    const float out = LeaveSolid(from + dir * at, dir);
    if (out < 0) return at;
    if (at + out > floor) return std::max(at, floor);  // sale por abajo: es el piso
    at += out + 1;
  }
  return -1;
}

// ---------------------------------------------------------------------------
// El juego
// ---------------------------------------------------------------------------

uint8_t* const* g_field = nullptr;  // administrador del mapa
uint32_t g_mapOff = 0;              // su número de mapa
int *g_class = nullptr, *g_loss = nullptr;
int g_before[2] = {-1, -1};
using PlayVoice_t = int (*)(int id, int channel);
PlayVoice_t g_playVoice = nullptr;
constexpr int kKoVoice = 13060;  // la de Suelle al quedar fuera de combate

bool OnHill() {
  const uint8_t* m = g_field ? *g_field : nullptr;
  return m && Rd<int>(m, g_mapOff) == g.hill;
}

bool Find() {
  // Al final de FMStateNormal, lugar 4: qué mapa es, si es de pueblo... (0x2CE7AB).
  uint8_t* end = aob::FindUnique(
      "48 8B CF E8 ?? ?? ?? ?? 8B C8 E8 ?? ?? ?? ?? 84 C0 74 04 33 C9 EB 02 B1 01");
  if (!end) return false;
  const uint8_t* number = aob::Rel32(end + 4);  // mov eax, [rcx+campo]; ret
  if (number[0] != 0x8B || number[1] != 0x81 || number[6] != 0xC3) return false;
  g_mapOff = Rd<uint32_t>(number, 2);
  // Esa función empieza así, y lo primero que llama es f(): mov rax, [rip+d]; ret.
  uint8_t* start = nullptr;
  for (uint8_t* p = end - 0x400; (p = aob::FindIn(p, static_cast<size_t>(end - p), "57 48 83 EC 40 0F 29 74 24 30 0F 28 F1 E8"));
       ++p)
    start = p;  // la más cercana antes del final
  const uint8_t* field = start ? aob::Rel32(start + 14) : nullptr;
  if (!field || field[0] != 0x48 || field[1] != 0x8B || field[2] != 0x05 || field[7] != 0xC3) return false;
  // Ahí pregunta si perdiste: cmp [clase], 1; setbe al; ret.
  int* cls = nullptr;
  for (uint8_t* p = start; p < end && !cls; ++p) {
    if (*p != 0xE8) continue;
    const uint8_t* f = aob::Rel32(p + 1);
    if (f < g.text || f + 11 > g.text + g.textSize) continue;
    if (f[0] == 0x83 && f[1] == 0x3D && std::memcmp(f + 6, "\x01\x0F\x96\xC0\xC3", 5) == 0)
      cls = reinterpret_cast<int*>(aob::Rel32(f + 2, 1));
  }
  // La que deja la derrota: mov [clase], ecx; mov [pérdida], edx; ret.
  for (uint8_t *p = g.text, *last = g.text + g.textSize - 13; cls && p <= last && !g_loss; ++p)
    if (p[0] == 0x89 && p[1] == 0x0D && p[6] == 0x89 && p[7] == 0x15 && p[12] == 0xC3 &&
        reinterpret_cast<int*>(aob::Rel32(p + 2)) == cls)
      g_loss = reinterpret_cast<int*>(aob::Rel32(p + 8));
  g_field = reinterpret_cast<uint8_t* const*>(aob::Rel32(field + 3));
  g_class = cls;
  return g_class && g_loss;
}

}  // namespace

bool Init(const Game& game) {
  g = game;
  if (!g.text || g.hill < 0 || !g.ray || !Find()) {
    g_class = nullptr;
    return false;
  }
  // PlayVoice(número, canal). TwinFollow cambia sus primeros bytes, pero carga después.
  if (uint8_t* p = aob::FindUnique("48 89 5C 24 08 57 48 83 EC 40 8B D9 8B FA 48 8D 4C 24 20 E8 ?? ?? ?? ?? 89 5C 24 20 81 FB "
                                   "07 52 00 00 0F 87"))
    g_playVoice = reinterpret_cast<PlayVoice_t>(p);
  LOG("SuelleGun: tumba: mapa %d (+0x%X), derrota %d/%d, voz %s", g.hill, g_mapOff, *g_class, *g_loss,
      g_playVoice ? "si" : "no");
  return true;
}

Shot Judge(int mode, V3 her, V3 from, V3 dir, float range) {
  if (mode == kOriginal || !g_class || !OnHill()) return {};
  Shot s;
  s.judged = true;
  const float wall = GameRay(from, dir, range);
  s.dist = wall >= 0 ? wall : range;
  const int stone = FirstStone(from, dir, &s.dist, false);
  s.hit = wall >= 0 || stone != kNothing;
  if (mode == kMother)
    s.deadly = stone == kMotherGrave;
  else
    s.deadly = InYard(her) || stone >= 0 || (s.hit && InYard(from + dir * s.dist));
  return s;
}

float Clear(V3 from, V3 dir, float len) {
  if (!g_class || !OnHill()) return -1;
  float dist = len;
  return FirstStone(from, dir, &dist, true) != kNothing ? dist : -1;
}

void Cry() {
  if (g_playVoice) g_playVoice(kKoVoice, 0);
}

void Defeat() {
  g_before[0] = *g_class;
  g_before[1] = *g_loss;
  *g_class = 0;
  *g_loss = 0;
}
bool Taken() { return *g_class != 0; }
void TakeBack() {
  if (Taken()) return;
  *g_class = g_before[0];
  *g_loss = g_before[1];
}

}  // namespace sg::grave
