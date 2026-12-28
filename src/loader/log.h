#pragma once
#include <cstdarg>
#include <cstdint>

namespace barrel::log {

bool Open(const wchar_t* path);
// Línea con prefijo "[segundos][Thilo] ".
void Write(const char* fmt, ...);
void WriteV(const char* fmt, va_list ap);
// Como WriteV, pero además la recuerda para el reporte de crasheos.
void WritePluginV(const char* fmt, va_list ap);
constexpr int kRecent = 60;
// La penúltima línea de un plugin es Recent(2); nullptr si no hay. Sin candado.
const char* Recent(int back);
// Línea tal cual, sin prefijo.
void Raw(const char* fmt, ...);

int64_t Qpc();
double QpcToMs(int64_t ticks);
double NowMs();  // desde que se cargó la DLL

}  // namespace barrel::log
