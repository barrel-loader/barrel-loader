#include "log.h"

#include <windows.h>

#include <cstdio>
#include <cstring>

namespace barrel::log {
namespace {

HANDLE g_file = INVALID_HANDLE_VALUE;
SRWLOCK g_lock = SRWLOCK_INIT;
LARGE_INTEGER g_freq{};
LARGE_INTEGER g_start{};

struct ClockInit {
  ClockInit() {
    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_start);
  }
} g_clockInit;

// Las últimas líneas de los plugins, para el reporte de crasheos (que no puede
// confiar en leer el archivo ni pedir memoria).
char g_recent[kRecent][400];
unsigned g_recentCount = 0;

void Remember(const char* buf, int len) {
  len -= 2;  // sin el salto de línea
  if (len > static_cast<int>(sizeof g_recent[0]) - 1) len = sizeof g_recent[0] - 1;
  AcquireSRWLockExclusive(&g_lock);
  char* line = g_recent[g_recentCount % kRecent];
  memcpy(line, buf, static_cast<size_t>(len));
  line[len] = 0;
  ++g_recentCount;
  ReleaseSRWLockExclusive(&g_lock);
}

void Emit(const char* buf, int len) {
  if (g_file == INVALID_HANDLE_VALUE || len <= 0) return;
  DWORD written = 0;
  AcquireSRWLockExclusive(&g_lock);
  WriteFile(g_file, buf, static_cast<DWORD>(len), &written, nullptr);
  ReleaseSRWLockExclusive(&g_lock);
}

int Format(char* buf, int cap, int used, const char* fmt, va_list ap) {
  int n = vsnprintf(buf + used, static_cast<size_t>(cap - used - 2), fmt, ap);
  if (n < 0) n = 0;
  if (used + n > cap - 2) n = cap - 2 - used;
  used += n;
  buf[used++] = '\r';
  buf[used++] = '\n';
  return used;
}

}  // namespace

bool Open(const wchar_t* path) {
  g_file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, nullptr);
  if (g_file == INVALID_HANDLE_VALUE) return false;
  Emit("\xEF\xBB\xBF", 3);  // BOM UTF-8, para que Notepad & cía. muestren bien los acentos
  return true;
}

int64_t Qpc() {
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return t.QuadPart;
}

double QpcToMs(int64_t ticks) {
  return static_cast<double>(ticks) * 1000.0 / static_cast<double>(g_freq.QuadPart);
}

double NowMs() { return QpcToMs(Qpc() - g_start.QuadPart); }

static void WriteLine(bool plugin, const char* fmt, va_list ap) {
  if (g_file == INVALID_HANDLE_VALUE) return;
  const DWORD err = GetLastError();
  char buf[2048];
  int used = snprintf(buf, sizeof buf, "[%10.3f][T%05lu] ", NowMs() / 1000.0,
                      GetCurrentThreadId());
  used = Format(buf, sizeof buf, used, fmt, ap);
  Emit(buf, used);
  if (plugin) Remember(buf, used);
  SetLastError(err);
}

void WriteV(const char* fmt, va_list ap) { WriteLine(false, fmt, ap); }
void WritePluginV(const char* fmt, va_list ap) { WriteLine(true, fmt, ap); }

const char* Recent(int back) {
  const unsigned n = static_cast<unsigned>(back);
  if (back < 1 || back > kRecent || n > g_recentCount) return nullptr;
  return g_recent[(g_recentCount - n) % kRecent];
}

void Write(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  WriteV(fmt, ap);
  va_end(ap);
}

void Raw(const char* fmt, ...) {
  if (g_file == INVALID_HANDLE_VALUE) return;
  const DWORD err = GetLastError();
  char buf[2048];
  va_list ap;
  va_start(ap, fmt);
  const int used = Format(buf, sizeof buf, 0, fmt, ap);
  va_end(ap);
  Emit(buf, used);
  SetLastError(err);
}

}  // namespace barrel::log
