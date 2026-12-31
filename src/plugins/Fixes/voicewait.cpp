// El tirón de 100 ms (8 FPS) al atacar en el campo de Lydie & Suelle.
//
// Las voces tienen 4 canales y cada uno carga su archivo siempre en la misma
// memoria. Si se pide una voz en un canal que todavía suena, el juego apaga la
// anterior con un desvanecido de 100 ms y se queda en un ciclo de Sleep(1) hasta
// que se calla; apenas entonces carga la nueva. Todo eso pasa dentro de un cuadro.
// En el campo cada ataque grita en el canal 0, así que atacar seguido congela el
// juego en cada golpe.
//
// Aquí se hace lo mismo sin detener el juego: se pide el desvanecido, se apunta la
// voz nueva y, cuando el canal se calla, se le pide al juego como siempre. El
// sonido queda igual: la nueva ya empezaba después del desvanecido.
//
// Mientras tanto:
//   - El canal ya dice el número de la voz nueva y sigue "sonando", como lo vería
//     quien espera a que termine una frase.
//   - Si el juego calla el canal, le quita el número, y eso también cancela la voz
//     apuntada. Si pide otra voz, esa toma su lugar.
//   - Si el juego pone pausa, la voz nueva empieza en pausa, igual que cuando la
//     pausa llega mientras carga.
//
// No se engancha el apagado (StopVoice) ni PlayVoice: esos los usa TwinFollow.
//
// Todo se encuentra por patrones de bytes al arrancar.
#include "voicewait.h"

#include <windows.h>

#include <MinHook.h>

#include <cstdint>
#include <cstring>

#include "aob.h"

namespace {

using Log_t = void (*)(const char*, ...);
Log_t g_log = nullptr;
#define LOG(...) g_log(__VA_ARGS__)

constexpr int kChannels = 4;
constexpr uint32_t kFadeMs = 100;  // el del juego

// El final de PlayVoice(id, canal): lea r8,[rsp+20h] ; mov edx,edi ; lea rcx,gestor ; call PlayOn
const char kPlayVoiceTail[] =
    "4C 8D 44 24 20 8B D7 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 44 24 20 48 8B 5C 24 50 48 83 C4 40 5F C3";
// PlayOn(gestor, canal, datos): Start(gestor, canal, id) y, si pudo, copia el volumen y lo demás al canal.
const char kPlayOn[] =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 83 39 00 49 8B F0 8B DA 48 8B F9 74 ?? 48 8B 0D ?? ?? ?? ?? "
    "48 85 C9 74 ?? 48 8B 49 18 E8 ?? ?? ?? ?? 84 C0 75 ?? 83 FB 03 77 ?? 44 8B 06 8B D3 48 8B CF E8";
constexpr size_t kPlayOnStart = 0x43;
// Dentro de Start: ¿suena? ; si sí, StopVoice(gestor, canal, 100)
const char kStartStop[] = "E8 ?? ?? ?? ?? 84 C0 74 ?? 41 B8 64 00 00 00 8B D3 48 8B CE E8";
constexpr size_t kStartStopCall = 20;
// Dentro de StopVoice: quitar la marca de sonando y las de pausa ; Pause(lib, máscara, 0, 0) ; ¿está cargando?
const char kStopPause[] =
    "81 66 30 1B FF FF FF 8B CF 48 89 6C 24 60 45 33 C9 BD 01 00 00 00 45 33 C0 D3 E5 48 8B 4B 08 8B D5 48 8B 49 20 E8";
// Fade(lib, máscara, ms, 0) ; Commit([[gestor]+18h], 10000h)
const char kStopFade[] =
    "48 8B 4B 08 83 E5 0F 45 33 C9 45 8B C6 8B D5 48 8B 49 20 E8 ?? ?? ?? ?? 48 8B 0B BA 00 00 01 00 48 8B 49 18 E8";
constexpr size_t kStopFadeCall = 19, kStopCommitCall = 36;
// Una vez por cuadro: Update(gestor, dt). Aquí el juego arranca las voces que acabaron de cargar.
const char kUpdate[] =
    "40 55 41 56 48 8D 6C 24 E8 48 81 EC 18 01 00 00 48 83 39 00 4C 8B F1 0F 84 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? "
    "48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 49 18 E8";

// El gestor y sus canales.
constexpr size_t kReady = 0x00, kLibrary = 0x08, kSlots = 0x1550, kSlotSize = 0x68;
constexpr size_t kSlotId = 0x20, kSlotFlags = 0x30;
constexpr uint32_t kLoading = 0x02, kSounding = 0x04, kPaused = 0x20, kAskPause = 0x40, kAskResume = 0x80;

// Lo que PlayVoice le pasa a PlayOn.
struct Voice {
  int32_t id;
  uint32_t rest[4];  // volumen, tono y lo demás: se guarda tal cual
};

using PlayOn_t = void (*)(uint8_t* mgr, int channel, const Voice* voice);
using Update_t = void (*)(uint8_t* mgr, float dt);
using Playing_t = bool (*)(uint8_t* mgr, int channel);
using Lib_t = int (*)(void* lib, uint32_t mask, uint32_t value, uint32_t zero);
using Commit_t = int (*)(void* lib, uint32_t what);

uint8_t *g_mgr = nullptr, *g_playAt = nullptr, *g_updateAt = nullptr;
Playing_t g_playing = nullptr;
Lib_t g_pause = nullptr, g_fade = nullptr;
Commit_t g_commit = nullptr;
PlayOn_t g_origPlay = nullptr;
Update_t g_origUpdate = nullptr;

struct Pending {
  bool on;
  uint64_t since;
  Voice voice;
};
Pending g_pending[kChannels] = {};
SRWLOCK g_lock = SRWLOCK_INIT;
uint32_t g_count = 0;

template <class T>
T& At(uint8_t* p, size_t off) { return *reinterpret_cast<T*>(p + off); }
uint8_t* Slot(uint8_t* mgr, int channel) { return mgr + kSlots + channel * kSlotSize; }

// ¿Sigue esperando esa voz? Callar el canal le quita el número; otra voz ya lo estaría cargando.
bool Waiting(uint8_t* slot, const Pending& p) {
  return p.on && At<int32_t>(slot, kSlotId) == p.voice.id && !(At<uint32_t>(slot, kSlotFlags) & (kLoading | kSounding));
}

void HkPlayOn(uint8_t* mgr, int channel, const Voice* voice) {
  if (mgr != g_mgr || channel < 0 || channel >= kChannels || !g_playing(mgr, channel)) {
    if (mgr == g_mgr && channel >= 0 && channel < kChannels) {
      AcquireSRWLockExclusive(&g_lock);
      g_pending[channel].on = false;
      ReleaseSRWLockExclusive(&g_lock);
    }
    g_origPlay(mgr, channel, voice);
    return;
  }
  AcquireSRWLockExclusive(&g_lock);
  uint8_t* slot = Slot(mgr, channel);
  Pending& p = g_pending[channel];
  // Si ya se está apagando por otra voz que esperaba, no se vuelve a pedir: sería empezar de nuevo.
  if (!Waiting(slot, p)) {
    void* lib = At<void*>(At<uint8_t*>(mgr, kLibrary), 0x20);
    At<uint32_t>(slot, kSlotFlags) &= ~(kSounding | kPaused | kAskPause | kAskResume);
    g_pause(lib, 1u << channel, 0, 0);  // en pausa no se desvanecería
    g_fade(lib, 1u << channel, kFadeMs, 0);
    g_commit(At<void*>(At<uint8_t*>(mgr, kReady), 0x18), 0x10000);
    p.since = GetTickCount64();
  }
  p.on = true;
  p.voice = *voice;
  At<int32_t>(slot, kSlotId) = voice->id;
  At<uint32_t>(slot, kSlotFlags) &= ~(kAskPause | kAskResume);
  ReleaseSRWLockExclusive(&g_lock);
}

void HkUpdate(uint8_t* mgr, float dt) {
  if (mgr == g_mgr)
    for (int c = 0; c < kChannels; ++c) {
      if (!g_pending[c].on || g_playing(mgr, c)) continue;
      AcquireSRWLockExclusive(&g_lock);
      uint8_t* slot = Slot(mgr, c);
      const Pending p = g_pending[c];
      g_pending[c].on = false;
      if (Waiting(slot, p)) {
        const uint32_t asked = At<uint32_t>(slot, kSlotFlags) & (kAskPause | kAskResume);
        At<int32_t>(slot, kSlotId) = -1;  // como lo deja StopVoice
        g_origPlay(mgr, c, &p.voice);
        if (At<int32_t>(slot, kSlotId) == p.voice.id) At<uint32_t>(slot, kSlotFlags) |= asked;
        if (++g_count == 1 || g_count % 100 == 0)
          LOG("Fixes: voces: %u cambio(s) sin detener el juego; el último esperó %llu ms", g_count,
              static_cast<unsigned long long>(GetTickCount64() - p.since));
      }
      ReleaseSRWLockExclusive(&g_lock);
    }
  g_origUpdate(mgr, dt);
}

bool Hook(uint8_t* at, void* to, void** orig) {
  if (MH_CreateHook(at, to, orig) != MH_OK) return false;
  if (MH_EnableHook(at) == MH_OK) return true;
  MH_RemoveHook(at);
  return false;
}

}  // namespace

namespace voicewait {

bool Find() {
  for (uint8_t* p : aob::FindAll(kPlayVoiceTail)) {
    uint8_t* mgr = aob::Rel32(p + 10);
    uint8_t* play = aob::Rel32(p + 15);
    if (g_playAt && (play != g_playAt || mgr != g_mgr)) return false;  // no se adivina
    g_playAt = play, g_mgr = mgr;
  }
  if (!g_playAt || aob::FindIn(g_playAt, 0x60, kPlayOn) != g_playAt) return false;
  uint8_t* start = aob::Rel32(g_playAt + kPlayOnStart + 1);
  uint8_t* ask = aob::FindIn(start, 0x110, kStartStop);
  if (!ask) return false;
  uint8_t* stop = aob::Rel32(ask + kStartStopCall + 1);
  uint8_t* pause = aob::FindIn(stop, 0x180, kStopPause);
  uint8_t* fade = aob::FindIn(stop, 0x180, kStopFade);
  g_updateAt = aob::FindUnique(kUpdate);
  if (!pause || !fade || !g_updateAt) return false;
  g_playing = reinterpret_cast<Playing_t>(aob::Rel32(ask + 1));
  g_pause = reinterpret_cast<Lib_t>(aob::Rel32(pause + sizeof(kStopPause) / 3));
  g_fade = reinterpret_cast<Lib_t>(aob::Rel32(fade + kStopFadeCall + 1));
  g_commit = reinterpret_cast<Commit_t>(aob::Rel32(fade + kStopCommitCall + 1));
  return true;
}

bool Install(void (*log)(const char*, ...)) {
  g_log = log;
  // Primero el que las arranca: así nunca queda una voz apuntada que nadie pida.
  if (!Hook(g_updateAt, reinterpret_cast<void*>(&HkUpdate), reinterpret_cast<void**>(&g_origUpdate)) ||
      !Hook(g_playAt, reinterpret_cast<void*>(&HkPlayOn), reinterpret_cast<void**>(&g_origPlay))) {
    LOG("Fixes: voces: no se pudo enganchar; cambiar de voz detiene el juego 100 ms, como siempre");
    return false;
  }
  const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  const auto rva = [base](const void* p) { return static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(p) - base); };
  LOG("Fixes: voces: cambiar de voz ya no detiene el juego (pedir exe+0x%llX, cuadro exe+0x%llX, gestor exe+0x%llX)",
      rva(g_playAt), rva(g_updateAt), rva(g_mgr));
  return true;
}

}  // namespace voicewait
