#pragma once
#include <string>

namespace barrel {

struct Config {
  bool loadPlugins = true;
  bool diagnostics = false;
  double slowCallMs = 2.0;
  double hitchMs = 25.0;
  int summarySeconds = 10;
};

Config LoadConfig(const std::wstring& iniPath);

}  // namespace barrel
