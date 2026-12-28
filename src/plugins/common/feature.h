// Una función que se prende y apaga: la busca, la engancha y pone su opción.
#pragma once
#include <windows.h>

#include <string>

#include <MinHook.h>

#include "bundle.h"

namespace bundle {

struct Feature {
  uint32_t games;
  const wchar_t* key;  // en [BarrelFix] de BarrelLoader.ini, donde siempre ha estado
  const char* label;
  const char* help;
  const char* about;  // texto del panel derecho
  bool (*install)(bool on);
  void (*enable)(bool on);
};

inline void OnFeature(int32_t v, void* user) { static_cast<const Feature*>(user)->enable(v != 0); }

inline void RunFeature(const Feature& f) {
  if (!(f.games & (1u << g_real->game))) return;
  const MH_STATUS mh = MH_Initialize();
  const std::wstring ini = std::wstring(g_real->gameDir) + L"BarrelLoader.ini";
  const bool on = GetPrivateProfileIntW(L"BarrelFix", f.key, 1, ini.c_str()) != 0;
  if ((mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) || !f.install(on)) {
    g_real->Log("%s: \"%s\": no se reconoció esa parte del juego; queda como siempre", g_plugin, f.label);
    return;
  }
  g_real->Log("%s: \"%s\": %s", g_plugin, f.label, on ? "prendido" : "apagado");
  BarrelOption o{};
  o.size = sizeof o;
  o.plugin = g_plugin;
  o.section = L"BarrelFix";
  o.type = BARREL_OPTION_BOOL;
  o.label = f.label;
  o.help = f.help;
  o.key = f.key;
  o.value = on;
  o.onChange = &OnFeature;
  o.user = const_cast<Feature*>(&f);
  const int id = g_real->AddOption(&o);
  if (id >= 0 && f.about && BarrelHasOptionDescription(g_real)) g_real->SetOptionDescription(id, f.about);
}

template <size_t N>
void RunFeatures(const Feature (&list)[N]) {
  for (const Feature& f : list) RunFeature(f);
}

}  // namespace bundle
