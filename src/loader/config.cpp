#include "config.h"

#include <windows.h>

#include <cstdlib>

namespace barrel {
namespace {

double ReadDouble(const wchar_t* ini, const wchar_t* sec, const wchar_t* key, double def) {
  wchar_t buf[64] = {};
  GetPrivateProfileStringW(sec, key, L"", buf, 64, ini);
  if (!buf[0]) return def;
  wchar_t* end = nullptr;
  const double v = wcstod(buf, &end);
  return end != buf ? v : def;
}

int ReadInt(const wchar_t* ini, const wchar_t* sec, const wchar_t* key, int def) {
  return static_cast<int>(GetPrivateProfileIntW(sec, key, def, ini));
}

}  // namespace

Config LoadConfig(const std::wstring& iniPath) {
  Config c;
  const wchar_t* ini = iniPath.c_str();
  c.loadPlugins = ReadInt(ini, L"Loader", L"LoadPlugins", 1) != 0;
  c.diagnostics = ReadInt(ini, L"Diagnostics", L"Enabled", 0) != 0;
  c.slowCallMs = ReadDouble(ini, L"Diagnostics", L"SlowCallMs", c.slowCallMs);
  c.hitchMs = ReadDouble(ini, L"Diagnostics", L"HitchMs", c.hitchMs);
  c.summarySeconds = ReadInt(ini, L"Diagnostics", L"SummarySeconds", c.summarySeconds);
  if (c.slowCallMs < 0.05) c.slowCallMs = 0.05;
  if (c.hitchMs < 1.0) c.hitchMs = 1.0;
  if (c.summarySeconds < 1) c.summarySeconds = 1;
  return c;
}

}  // namespace barrel
