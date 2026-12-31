// Cerrar el juego sin esperar a hilos de carga que ya terminaron (Atelier Lydie & Suelle DX).
//
// El juego carga sus archivos en tres filas, cada una con su hilo y su cuenta de
// pedidos pendientes. Cuando decide cerrarse levanta una marca (+0x58 del objeto de la
// aplicación); el hilo que la ve pone su cuenta en cero y termina. Lo que se pida
// después sube la cuenta de una fila sin hilo, y al cerrar las filas el juego espera a
// que baje: 3000 vueltas de Sleep(1), unos 46 s por fila, con la ventana trabada.
//
// Pasa con END GAME en el título: ahí el juego todavía pide un mapa y sus objetos. Con
// el juego trabado (2026-12-29) la fila 0 tenía 55 pendientes, de earlychars.cpp, y la 1
// uno del propio juego. earlychars.cpp ya no pide nada con la marca puesta; esto cubre
// lo que pida el juego: si el hilo ya terminó, su cuenta queda en cero, como él la deja.
//
// Direcciones del exe de Steam del 2026-12-29: el hilo 0x6F4D00, cerrar las filas 0x6F7660, las
// filas 0x110BBC0, la aplicación 0x110BB20.
#include "quitwait.h"

#include <windows.h>

#include <MinHook.h>

#include <cstdint>

#include "aob.h"

namespace quitwait {
namespace {

// En el hilo de cada fila: mov rax,[aplicación] / cmp byte [rax+58h],0 / jne terminar / mov ebx,[r14+10h] / call
constexpr const char* kFlag = "48 8B 05 ?? ?? ?? ?? 80 78 58 00 0F 85 ?? ?? ?? ?? 41 8B 5E 10 FF 15";
constexpr size_t kFlagApp = 3, kAppQuitting = 0x58;
// void CloseRows(): por cada fila espera su cuenta, la pone en -1 y espera a su hilo.
constexpr const char* kCloseRows =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 8D 1D ?? ?? ?? ?? BE 03 00 00 00 0F 1F 44 00 00 48 8B 03 48 8B 48 "
    "08 48 83 C1 10 FF 15 ?? ?? ?? ?? 8B 43 18 33 FF 85 C0 74";
constexpr size_t kCloseRowsAt = 0x12;
// Desde la dirección que usa CloseRows, 8 bytes adentro de la fila.
constexpr size_t kRows = 3, kRowSize = 0x30, kThread = 0x08, kPending = 0x18;
constexpr size_t kThreadHandle = 0x18;
constexpr DWORD kWaitMs = 3000;  // lo que tarde en acabar el archivo que tenga a la mitad

uint8_t* const* g_app = nullptr;
uint8_t *g_closeRows = nullptr, *g_rows = nullptr;
void (*g_origCloseRows)() = nullptr;
LogFn g_log = nullptr;

void HkCloseRows() {
  int freed = 0;
  for (size_t i = 0; i < kRows && Quitting(); ++i) {
    uint8_t* const row = g_rows + i * kRowSize;
    auto* const pending = reinterpret_cast<volatile LONG*>(row + kPending);
    const uint8_t* const thread = *reinterpret_cast<uint8_t* const*>(row + kThread);
    if (*pending <= 0 || !thread) continue;
    if (WaitForSingleObject(*reinterpret_cast<const HANDLE*>(thread + kThreadHandle), kWaitMs) != WAIT_OBJECT_0) continue;
    if (InterlockedExchange(pending, 0) > 0) ++freed;
  }
  if (freed && g_log) g_log("Fixes: cerrar el juego: %d fila(s) de carga sin hilo, no se esperan", freed);
  g_origCloseRows();
}

}  // namespace

bool Quitting() { return g_app && *g_app && *reinterpret_cast<const volatile uint8_t*>(*g_app + kAppQuitting); }

bool Find() {
  if (g_closeRows) return true;
  uint8_t* flag = aob::FindUnique(kFlag);
  uint8_t* close = aob::FindUnique(kCloseRows);
  if (!flag || !close) return false;
  g_app = reinterpret_cast<uint8_t* const*>(aob::Rel32(flag + kFlagApp));
  g_rows = aob::Rel32(close + kCloseRowsAt);
  g_closeRows = close;
  return true;
}

bool Install(LogFn log) {
  if (!g_closeRows) return false;
  g_log = log;
  if (MH_CreateHook(g_closeRows, reinterpret_cast<void*>(&HkCloseRows), reinterpret_cast<void**>(&g_origCloseRows)) !=
      MH_OK)
    return false;
  if (MH_EnableHook(g_closeRows) != MH_OK) {
    MH_RemoveHook(g_closeRows);
    return false;
  }
  if (log)
    log("Fixes: cerrar el juego no espera a hilos de carga que ya terminaron (exe+0x%llX)",
        static_cast<unsigned long long>(g_closeRows - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))));
  return true;
}

}  // namespace quitwait
