// Vencer de un tiro a los enemigos débiles, sin entrar a batalla.
//
// El juego trae el camino, apagado: FMStateEncount, el estado que arranca una
// batalla, tiene una marca (+0xB1; los guiones la llaman s32IsDeathAttack) con la
// que en vez de la batalla sortea el botín, desvanece al enemigo y lo quita del
// mapa. Nadie la pone, y el paso que entregaba el botín quedó vacío. Aquí se pone
// al entrar al estado, y lo que falta se da al terminar con funciones del juego:
//   - Objetos: FMStateGetItem, el de recolectar. Los mete a la canasta, enseña el
//     aviso y, si está llena, pregunta cuáles dejar.
//   - Experiencia y dinero: la cuenta es la de la batalla (BtlCharaMonster lugar 8
//     y 0x956C0/0x95BB0) y se reparte como en su pantalla de resultados
//     (0x3B5500), sin sus bonos, que fuera de batalla son los de la última.
//   - Vencidos: el aviso a logros y encargos y el de la enciclopedia (lugar 54 de
//     BtlCharaMonster).
// Las direcciones son solo referencia; todo sale de patrones y de RTTI.
#include "defeat.h"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <iterator>
#include <type_traits>

#include "aob.h"
#include "barrel.h"

namespace sg::defeat {
namespace {

template <class T>
T Rd(const void* p, size_t off) {
  T v;
  std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof v);
  return v;
}
template <class T>
void Wr(void* p, size_t off, T v) {
  std::memcpy(static_cast<uint8_t*>(p) + off, &v, sizeof v);
}

// std::vector del juego. La memoria es de su asignador: aquí solo se vacía.
struct Vec {
  uint8_t *begin = nullptr, *end = nullptr, *cap = nullptr;
};

Game g;
#define LOG(...) g.api->Log(__VA_ARGS__)

// --- Estados ---
using StateEnter_t = uintptr_t (*)(uint8_t* self, void*, void*, void*);
using StateUpdate_t = uintptr_t (*)(uint8_t* self, float dt);
using StartEncount_t = void (*)(void* states, int tag, int group, int first, int kind);
using StartGetItem_t = void (*)(void* states, Vec* items, Vec* got, uint8_t* gotAny, uint8_t* full, uint8_t quiet);
StateEnter_t g_origEnter = nullptr;
StateUpdate_t g_origUpdate = nullptr;
StartEncount_t g_startEncount = nullptr;
StartGetItem_t g_startGetItem = nullptr;
uint8_t* const* g_states = nullptr;
bool (*g_removeEnemy)(void* mgr, int tag, int how) = nullptr;

constexpr size_t kStDone = 0x10, kStTag = 0x18, kStDeath = 0xB1, kStLoot = 0xB8;
constexpr size_t kLootSize = 0x34, kItemSize = 0x26;
constexpr size_t kEnModel = 0x10, kEnBrain = 0x18, kEnKind = 0x1A4, kMdTag = 0x5F4;
constexpr size_t kVtEnemyNoFight = 23, kVtBrainGroup = 20;

// --- Grupos (renglón de 17 enteros) y monstruos ---
constexpr int kGroupId = 0, kGroupType = 2, kGroupMin = 3, kGroupMax = 4, kGroupMonsters = 5, kGroupExtra = 12;
const int* (*g_groupRow)(int group) = nullptr;
int* (*g_groupEvent)(int* out, int groupId, bool mark) = nullptr;
int (*g_random)(int lo, int hi) = nullptr;
int (*g_monLevel)(int id, int phase) = nullptr;
int (*g_monKind)(int id) = nullptr;
using Stat_t = int (*)(int id, int phase, int level);
using Factor_t = float (*)(int difficulty);
Stat_t g_stat[4] = {};      // vida, ataque, defensa, velocidad
Factor_t g_factor[4] = {};  // lo que les hace la dificultad
Factor_t g_expFactor = nullptr, g_moneyFactor = nullptr;
const int* g_difficulty = nullptr;
constexpr int kBonusMonster = 0x87, kBonusExp = 20000;

// --- Equipo ---
constexpr size_t kChLevel = 4;
void (*g_joined)(Vec* out) = nullptr;
int (*g_charIndex)(const uint8_t* chr) = nullptr;
bool (*g_inParty)(int index) = nullptr;
void (*g_giveExp)(uint8_t* chr, int amount) = nullptr;
bool (*g_canLevelUp)(uint8_t* chr) = nullptr;
int (*g_levelUp)(uint8_t* chr, void*, bool) = nullptr;
void (*g_refill)(uint8_t* chr) = nullptr;
void (*g_giveMoney)(int amount, bool sound) = nullptr;
uint8_t* (*g_achievements)() = nullptr;
bool (*g_setSeen)(int monster, int howMuch, bool force) = nullptr;
constexpr size_t kVtDefeated = 3;

// --- Lo que está pasando ---
bool g_starting = false;
uint8_t* g_state = nullptr;  // el FMStateEncount del tiro
double g_since = 0, g_lastUpdate = -1e9;
bool g_removed = false;

struct Reward {
  bool ready = false;
  int exp = 0, money = 0, count = 0;
  int monsters[8] = {};
  uint8_t items[32][kItemSize] = {};
  int itemCount = 0;
};
Reward g_reward;

template <class F>
bool Call(F*& out, const uint8_t* at) {  // at: el E8
  if (at[0] != 0xE8) return false;
  out = reinterpret_cast<F*>(aob::Rel32(at + 1));
  return true;
}

int Level(int id, const int* row) { return std::clamp(g_monLevel(id, 0) + row[kGroupExtra], 1, 200); }

const int* GroupOf(uint8_t* enemy) {
  uint8_t* brain = Rd<uint8_t*>(enemy, kEnBrain);
  if (!brain) return nullptr;
  return g_groupRow(reinterpret_cast<int (*)(uint8_t*)>(Rd<void**>(brain, 0)[kVtBrainGroup])(brain));
}

// El nivel promedio de quienes pelean.
int PartyLevel() {
  static Vec team;
  team.end = team.begin;
  g_joined(&team);
  int sum = 0, n = 0;
  for (uint8_t* p = team.begin; p < team.end; p += sizeof(void*)) {
    const uint8_t* chr = Rd<const uint8_t*>(p, 0);
    if (!g_inParty(g_charIndex(chr))) continue;
    sum += Rd<int>(chr, kChLevel);
    ++n;
  }
  return n ? sum / n : 0;
}

// Lo que da uno en batalla, sin los bonos de batalla.
void AddMonster(int id, const int* row) {
  const int level = Level(id, row), difficulty = *g_difficulty;
  int sum = 100;
  for (int i = 0; i < 4; ++i)
    sum += static_cast<int>(g_factor[i](difficulty) * static_cast<float>(g_stat[i](id, 0, level)));
  const float k = g_monKind(id) == 4 ? 1.2f : 1.0f;
  const int base = static_cast<int>(static_cast<float>(sum * level) / 200.0f * k + 0.5f);
  int exp = static_cast<int>(g_expFactor(difficulty) * static_cast<float>(base));
  if (id == kBonusMonster) exp += kBonusExp;
  g_reward.exp += std::max(exp, 1);
  const int money = static_cast<int>(static_cast<float>(base) * 0.5f + 0.5f);
  g_reward.money += static_cast<int>(g_moneyFactor(difficulty) * static_cast<float>(money));
  if (g_reward.count < static_cast<int>(std::size(g_reward.monsters))) g_reward.monsters[g_reward.count++] = id;
}

void TakeLoot(const uint8_t* self) {
  const auto* b = Rd<const uint8_t*>(self, kStLoot);
  const auto* e = Rd<const uint8_t*>(self, kStLoot + 8);
  for (; b && b + kLootSize <= e && g_reward.itemCount < static_cast<int>(std::size(g_reward.items)); b += kLootSize)
    std::memcpy(g_reward.items[g_reward.itemCount++], b, kItemSize);
}

// Al desvanecer al enemigo, ese camino también le quita a la jugadora sus listas de
// accesorios (los objetos de exploración que lleva puestos) y de efectos fijos, pero
// no los despega de su modelo. Al cambiar de área el juego los destruye y reusa el
// modelo, que sigue apuntándolos: se cae. Con las dos listas vacías mientras corre,
// no tiene nada que quitar; después se regresan.
size_t g_list[2] = {};  // en el modelo: std::vector de punteros

class KeepHeld {
 public:
  KeepHeld() {
    uint8_t* player = *g.player;
    model_ = player ? Rd<uint8_t*>(player, kEnModel) : nullptr;
    for (int i = 0; model_ && i < 2; ++i) {
      begin_[i] = Rd<uint8_t*>(model_, g_list[i]);
      end_[i] = Rd<uint8_t*>(model_, g_list[i] + 8);
      Wr(model_, g_list[i] + 8, begin_[i]);
    }
  }
  ~KeepHeld() {
    for (int i = 0; model_ && i < 2; ++i)
      if (Rd<uint8_t*>(model_, g_list[i]) == begin_[i] && Rd<uint8_t*>(model_, g_list[i] + 8) == begin_[i])
        Wr(model_, g_list[i] + 8, end_[i]);
  }
  KeepHeld(const KeepHeld&) = delete;
  KeepHeld& operator=(const KeepHeld&) = delete;

 private:
  uint8_t* model_ = nullptr;
  uint8_t* begin_[2] = {};
  uint8_t* end_[2] = {};
};

uintptr_t HkEnter(uint8_t* self, void* b, void* c, void* d) {
  if (g_starting) {
    self[kStDeath] = 1;  // antes: el primer paso ya la lee
    g_state = self;
    g_removed = false;
    g_since = g_lastUpdate = g.api->NowMs();
  } else if (self == g_state) {
    g_state = nullptr;  // otro, en la misma memoria
  }
  return g_origEnter(self, b, c, d);
}

uintptr_t HkUpdate(uint8_t* self, float dt) {
  if (self != g_state) return g_origUpdate(self, dt);
  uintptr_t r;
  {
    const KeepHeld keep;
    r = g_origUpdate(self, dt);
  }
  const double now = g.api->NowMs();
  g_lastUpdate = now;
  // Este camino nunca corrió en el juego final: que no se quede esperando. Sin
  // enemigo, su propio paso sigue solo.
  if (!g_removed && now - g_since > 4000) {
    g_removed = true;
    if (g_removeEnemy(*g.npcMgr, Rd<int>(self, kStTag), 2)) LOG("SuelleGun: el enemigo no se desvanecia; se quita");
  }
  if (!self[kStDone] && now - g_since > 8000) {
    self[kStDone] = 1;
    LOG("SuelleGun: el golpe final no terminaba; se cierra");
  }
  if (self[kStDone]) {
    TakeLoot(self);
    g_reward.ready = true;
    g_state = nullptr;
  }
  return r;
}

bool Find() {
  // Donde el juego arranca la batalla al pegarle a un enemigo:
  //   estados = f(); FMStateEncount(estados, quién, grupo, primer golpe, tipo).
  uint8_t* start = aob::FindIn(g.hitCheck, 0x300, "E8 ?? ?? ?? ?? 48 8B C8 44 89 6C 24 20 44 8B CB 45 8B C4 41 8B D6 E8");
  if (!start) return false;
  const uint8_t* states = aob::Rel32(start + 1);  // mov rax, [rip+d]; ret
  if (states[0] != 0x48 || states[1] != 0x8B || states[2] != 0x05 || states[7] != 0xC3) return false;
  g_states = reinterpret_cast<uint8_t* const*>(aob::Rel32(states + 3));
  g_startEncount = reinterpret_cast<StartEncount_t>(aob::Rel32(start + 23));

  // Sus pasos: el del golpe, el del botín (y su marca) y el que lo desvanece.
  uint8_t* hit = aob::FindUnique("48 8B F1 8B 49 1C E8 ?? ?? ?? ?? BF 03 00 00 00 48 8D 58 14 8B 0B 83 F9 FF");
  uint8_t* mark = aob::FindUnique("80 B9 B1 00 00 00 00 48 8B F1 0F 85");
  uint8_t* roll = aob::FindUnique("8B 53 10 8B 4B 0C E8 ?? ?? ?? ?? 4C 8B 4C 24 40 48 8D 7B 14");
  uint8_t* fade = aob::FindUnique(
      "8B 53 18 48 8B C8 41 B8 02 00 00 00 E8 ?? ?? ?? ?? 48 8B 83 C0 00 00 00 48 8B 4B 28 48 39 83 B8 00 00 00");
  if (!hit || !mark || !roll || !fade || !Call(g_groupRow, hit + 6) || !Call(g_random, roll + 6) ||
      !Call(g_removeEnemy, fade + 12))
    return false;
  uint8_t* event = aob::FindIn(mark - 0xA00, 0xA00, "41 B0 01 48 8D 4C 24 30 8B 10 E8 ?? ?? ?? ?? 8B 18 83 FB FF 75");
  if (!event || !Call(g_groupEvent, event + 10)) return false;
  uint8_t* item = aob::FindUnique("48 8B C8 C6 44 24 28 00 4C 8B CF 48 89 5C 24 20 4C 8B C6 48 8D 54 24 30 E8");
  if (!item) return false;
  g_startGetItem = reinterpret_cast<StartGetItem_t>(aob::Rel32(item + 25));

  // Las listas que ese camino le vacía a la jugadora (ver KeepHeld).
  uint8_t* drop = aob::FindUnique("48 8B CB E8 ?? ?? ?? ?? F3 0F 10 1D ?? ?? ?? ?? 41 83 C8 FF 33 D2 C6 44 24 28 00");
  if (!drop) return false;
  drop = aob::Rel32(drop + 4);
  if (drop[9] != 0xE8 || drop[0x20] != 0xE9) return false;
  const uint8_t* worn = aob::Rel32(drop + 10);
  const uint8_t* fixed = aob::Rel32(drop + 0x21);
  if (worn[0x2B] != 0xE8) return false;
  worn = aob::Rel32(worn + 0x2C);  // mov rax, [rcx + fin de la lista]
  if (worn[0xA] != 0x48 || worn[0xB] != 0x8B || worn[0xC] != 0x81 || fixed[0xF] != 0x48 || fixed[0x10] != 0x8B ||
      fixed[0x11] != 0x99)
    return false;
  g_list[0] = Rd<uint32_t>(worn, 0xD) - 8;
  g_list[1] = Rd<uint32_t>(fixed, 0x12);

  // Nivel y atributos, de donde la batalla arma al monstruo.
  const auto* make = static_cast<const uint8_t*>(g.monster[8]);
  const auto* dies = static_cast<const uint8_t*>(g.monster[54]);
  if (!Call(g_monLevel, make + 0x19)) return false;
  constexpr int kStatAt[4] = {0x67, 0xD7, 0xF1, 0x10B}, kFactorAt[4] = {0x1EC, 0x22C, 0x24C, 0x26C};
  for (int i = 0; i < 4; ++i) {
    std::remove_pointer_t<Stat_t>* stat = nullptr;
    std::remove_pointer_t<Factor_t>* factor = nullptr;
    if (!Call(stat, make + kStatAt[i]) || !Call(factor, make + kFactorAt[i])) return false;
    g_stat[i] = stat;
    g_factor[i] = factor;
  }
  if (make[0x1E4] != 0x8B || make[0x1E5] != 0x1D) return false;
  g_difficulty = reinterpret_cast<const int*>(aob::Rel32(make + 0x1E6));
  if (!Call(g_achievements, dies + 0x1E) || !Call(g_setSeen, dies + 0x61)) return false;

  // Experiencia y dinero que da cada uno.
  uint8_t* exp = aob::FindUnique("44 03 F0 83 C7 64 44 03 F7 E8 ?? ?? ?? ?? 83 E8 01");
  uint8_t* give = aob::FindUnique("41 81 7E 58 87 00 00 00");
  std::remove_pointer_t<Factor_t>*ef = nullptr, *mf = nullptr;
  if (!exp || !give || !Call(g_monKind, exp + 9) || !Call(ef, give - 5) || !Call(mf, give + 0x6E)) return false;
  g_expFactor = ef;
  g_moneyFactor = mf;

  // Los resultados de la batalla.
  uint8_t* team = aob::FindUnique("48 8D 4C 24 30 F3 0F 7F 44 24 30 E8 ?? ?? ?? ?? 48 8B 5C 24 30 49 8B F4");
  uint8_t* share = aob::FindUnique("41 8B 54 AE 48 41 03 54 AE 28 E8 ?? ?? ?? ?? 85 ED 74");
  uint8_t* level = aob::FindUnique(
      "84 C0 74 15 45 33 C0 33 D2 48 8B CF E8 ?? ?? ?? ?? 48 8B CF E8 ?? ?? ?? ?? 48 83 C3 08");
  uint8_t* money = aob::FindUnique("41 8B 4E 68 33 D2 E8 ?? ?? ?? ?? 33 C9");
  return team && share && level && money && Call(g_joined, team + 11) && Call(g_charIndex, share - 0x1E) &&
         Call(g_inParty, share - 0x17) && Call(g_giveExp, share + 10) && Call(g_canLevelUp, level - 5) &&
         Call(g_levelUp, level + 12) && Call(g_refill, level + 20) && Call(g_giveMoney, money + 6);
}

}  // namespace

bool Init(const Game& game) {
  g = game;
  if (!g.hitCheck || !g.encount || !g.monster || !g.npcMgr || !g.player || !Find()) {
    g_startEncount = nullptr;
    return false;
  }
  g_origEnter = reinterpret_cast<StateEnter_t>(g.encount[1]);
  g_origUpdate = reinterpret_cast<StateUpdate_t>(g.encount[4]);
  if (g.setSlot(g.encount + 1, reinterpret_cast<void*>(&HkEnter)) &&
      g.setSlot(g.encount + 4, reinterpret_cast<void*>(&HkUpdate)))
    return true;
  g_startEncount = nullptr;
  return false;
}

bool Weak(uint8_t* enemy, int levels) {
  g_state = nullptr;  // si FMStateNormal corre, el anterior ya no existe
  if (!g_startEncount || levels <= 0) return false;
  const int* row = GroupOf(enemy);
  if (!row || row[kGroupType] != 0) return false;  // fuertes, jefes y de evento
  if (reinterpret_cast<bool (*)(uint8_t*)>(Rd<void**>(enemy, 0)[kVtEnemyNoFight])(enemy)) return false;
  int strongest = 0;
  for (int i = 0; i < 3; ++i)
    if (const int id = row[kGroupMonsters + 2 * i]; id >= 0) strongest = std::max(strongest, Level(id, row));
  const int party = PartyLevel();
  if (!strongest || party - strongest < levels) return false;
  int event = -1;
  g_groupEvent(&event, row[kGroupId], false);
  if (event != -1) return false;  // vencerlos abre un evento: que sea con batalla
  LOG("SuelleGun: grupo %d, nivel %d contra %d: cae de un tiro", row[kGroupId], strongest, party);
  return true;
}

bool Start(uint8_t* enemy) {
  uint8_t* states = g_startEncount ? *g_states : nullptr;
  const int* row = states ? GroupOf(enemy) : nullptr;
  const uint8_t* model = Rd<const uint8_t*>(enemy, kEnModel);
  if (!row || !model) return false;
  g_reward = {};
  int left = g_random(row[kGroupMin], row[kGroupMax]);
  for (int i = 0; i < 3; ++i)
    for (int n = row[kGroupMonsters + 2 * i + 1]; row[kGroupMonsters + 2 * i] >= 0 && n > 0 && left > 0; --n, --left)
      AddMonster(row[kGroupMonsters + 2 * i], row);
  g_starting = true;
  g_startEncount(states, Rd<int>(model, kMdTag), row[kGroupId], 1, Rd<int>(enemy, kEnKind));
  g_starting = false;
  return true;
}

bool Deliver() {
  if (!g_reward.ready) return false;
  g_reward.ready = false;
  static Vec team;
  team.end = team.begin;
  g_joined(&team);
  int ups = 0;
  for (uint8_t* p = team.begin; p < team.end; p += sizeof(void*)) {
    uint8_t* chr = Rd<uint8_t*>(p, 0);
    g_giveExp(chr, g_reward.exp);
    if (!g_canLevelUp(chr)) continue;
    g_levelUp(chr, nullptr, false);
    ++ups;
    if (!g_inParty(g_charIndex(chr))) g_refill(chr);  // como en resultados
  }
  g_giveMoney(g_reward.money, false);
  uint8_t* achievements = g_achievements();
  for (int i = 0; i < g_reward.count; ++i) {
    if (achievements)
      reinterpret_cast<void (*)(uint8_t*, int)>(Rd<void**>(achievements, 0)[kVtDefeated])(achievements,
                                                                                         g_reward.monsters[i]);
    g_setSeen(g_reward.monsters[i], 10, false);
  }
  LOG("SuelleGun: %d vencidos: %d de experiencia, %d de dinero, %d objetos; %d suben de nivel", g_reward.count,
      g_reward.exp, g_reward.money, g_reward.itemCount, ups);
  uint8_t* states = *g_states;
  if (!g_reward.itemCount || !states) return false;
  // Se quedan apuntados hasta que cierre su estado; la lista la copia.
  static Vec got;
  static uint8_t gotAny, full;
  got.end = got.begin;
  gotAny = full = 0;
  uint8_t* first = g_reward.items[0];
  Vec items{first, first + g_reward.itemCount * kItemSize, first + sizeof g_reward.items};
  g_startGetItem(states, &items, &got, &gotAny, &full, 0);
  return true;
}

bool Starting() { return g_starting; }
bool Active(double now) { return g_state && now - g_lastUpdate < 500; }

}  // namespace sg::defeat
