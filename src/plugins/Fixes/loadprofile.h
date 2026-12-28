// En qué se va el tiempo de cada carga (solo con [Diagnostics] Enabled=1): ver loadprofile.cpp.
#pragma once
#include <atomic>
#include <cstdint>

namespace loadprofile {

using LogFn = void (*)(const char* fmt, ...);

// El hilo que ahora mismo espera un archivo (0 = ninguno). Lo pone la espera de
// trabajos que mide NoGpuWait: en una carga es el hilo principal del juego.
extern std::atomic<uint32_t> g_waiter;

void Start(LogFn log);

// Empieza a tomar muestras del hilo que espera. Se ignora si ya se está tomando.
void Trigger(const char* name);

}  // namespace loadprofile
