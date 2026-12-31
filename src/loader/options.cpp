#include "options.h"

#include <windows.h>

#include <cctype>
#include <map>
#include <mutex>

#include "barrel.h"
#include "log.h"

namespace barrel::options {
namespace {

std::wstring g_ini;
std::vector<Option> g_opts;
std::map<std::string, std::string> g_desc;  // nombre del plugin en minúsculas -> descripción
std::map<int, std::string> g_optDesc;        // id -> texto de SetOptionDescription
std::map<int, std::string> g_notes;          // id -> texto de SetNote
std::map<int, std::string> g_disabled;       // id -> por qué está en gris (puede ir vacío)
std::mutex g_mu;  // Add (arranque) contra el menú (render)

struct KeyEntry {
  int vk;
  const char* name;
};
// Nombres para [Menu] Key y opciones de tipo tecla.
constexpr KeyEntry kKeys[] = {
    {VK_F1, "F1"},       {VK_F2, "F2"},         {VK_F3, "F3"},         {VK_F4, "F4"},
    {VK_F5, "F5"},       {VK_F6, "F6"},         {VK_F7, "F7"},         {VK_F8, "F8"},
    {VK_F9, "F9"},       {VK_F10, "F10"},       {VK_F11, "F11"},       {VK_F12, "F12"},
    {VK_INSERT, "INSERT"}, {VK_DELETE, "DELETE"}, {VK_HOME, "HOME"},   {VK_END, "END"},
    {VK_PRIOR, "PAGE_UP"}, {VK_NEXT, "PAGE_DOWN"}, {VK_PAUSE, "PAUSE"}, {VK_SCROLL, "SCROLL_LOCK"},
    {VK_TAB, "TAB"},     {VK_SPACE, "SPACE"},   {VK_RETURN, "ENTER"},  {VK_BACK, "BS"},
    {VK_OEM_3, "TILDE"}, {VK_NUMPAD0, "KPAD_0"}, {VK_MULTIPLY, "KPAD_MULTIPLY"},
};

}  // namespace

void Init(const std::wstring& iniPath) { g_ini = iniPath; }

std::string KeyName(int vk) {
  for (const auto& k : kKeys)
    if (k.vk == vk) return k.name;
  if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, static_cast<char>(vk));
  char buf[16];
  snprintf(buf, sizeof buf, "VK_%02X", vk);
  return buf;
}

int ParseKey(const wchar_t* name) {
  if (!name || !name[0]) return 0;
  char a[32] = {};
  for (int i = 0; i < 31 && name[i]; ++i) a[i] = static_cast<char>(towupper(name[i]));
  for (const auto& k : kKeys)
    if (strcmp(a, k.name) == 0) return k.vk;
  if (!a[1] && ((a[0] >= 'A' && a[0] <= 'Z') || (a[0] >= '0' && a[0] <= '9'))) return a[0];
  if (strncmp(a, "VK_", 3) == 0) return static_cast<int>(strtol(a + 3, nullptr, 16));
  return 0;
}

int Add(const BarrelOption* o) {
  if (!o || o->size < kBarrelOptionSizeV2 || !o->plugin || !o->label || !o->section || !o->key) return -1;
  Option x;
  x.type = o->type;
  x.flags = o->flags;
  x.plugin = o->plugin;
  x.label = o->label;
  x.help = o->help ? o->help : "";
  x.section = o->section;
  x.key = o->key;
  x.onChange = o->onChange;
  x.user = o->user;
  switch (o->type) {
    case BARREL_OPTION_BOOL:
      x.minValue = 0, x.maxValue = 1, x.step = 1;
      break;
    case BARREL_OPTION_INT:
      if (o->maxValue < o->minValue) return -1;
      x.minValue = o->minValue, x.maxValue = o->maxValue, x.step = o->step > 0 ? o->step : 1;
      break;
    case BARREL_OPTION_CHOICE:
      if (!o->choiceLabels || !o->choiceCount) return -1;
      for (uint32_t i = 0; i < o->choiceCount; ++i) {
        // v7: <CLRE> al inicio pinta el valor en rojo. La marca no se guarda en el
        // texto, así que no sale en el menú, la búsqueda, el log ni el ini.
        std::string label = o->choiceLabels[i] ? o->choiceLabels[i] : "?";
        const bool warn = label.starts_with(BARREL_NOTE_WARNING);
        if (warn) label.erase(0, sizeof BARREL_NOTE_WARNING - 1);
        x.choiceLabels.push_back(std::move(label));
        x.choiceWarn.push_back(warn);
        std::wstring v;
        if (o->choiceValues && o->choiceValues[i]) {
          v = o->choiceValues[i];
        } else {
          for (const char* c = x.choiceLabels.back().c_str(); *c; ++c) v += static_cast<wchar_t>(*c);
        }
        x.choiceValues.push_back(v);
        // En el menú, igual que las opciones de sí/no; el ini conserva su valor.
        std::string& shown = x.choiceLabels.back();
        if (_stricmp(shown.c_str(), "on") == 0) shown = "ON";
        if (_stricmp(shown.c_str(), "off") == 0) shown = "OFF";
      }
      if (o->size >= offsetof(BarrelOption, choiceNotes) + sizeof o->choiceNotes && o->choiceNotes) {
        for (uint32_t i = 0; i < o->choiceCount; ++i)
          x.choiceNotes.emplace_back(o->choiceNotes[i] ? o->choiceNotes[i] : "");
      }
      x.minValue = 0, x.maxValue = static_cast<int32_t>(o->choiceCount) - 1, x.step = 1;
      break;
    case BARREL_OPTION_KEY:
      x.minValue = 1, x.maxValue = 255, x.step = 1;
      break;
    default:
      return -1;
  }
  if (o->size >= offsetof(BarrelOption, group) + sizeof o->group && o->group) x.group = o->group;
  x.value = x.saved = x.applied = o->value;
  std::lock_guard<std::mutex> lk(g_mu);
  g_opts.push_back(std::move(x));
  const int id = static_cast<int>(g_opts.size()) - 1;
  log::Write("menú: opción %d registrada: [%ls] %ls = %s (%s%s)", id, o->section, o->key,
             ValueText(g_opts[id]).c_str(), g_opts[id].plugin.c_str(),
             (o->flags & BARREL_OPTION_RESTART) ? ", requiere reiniciar" : "");
  return id;
}

void SetValue(int id, int32_t value) {
  std::lock_guard<std::mutex> lk(g_mu);
  if (id < 0 || id >= static_cast<int>(g_opts.size())) return;
  Option& o = g_opts[id];
  if (o.value == value) return;
  // No es un cambio pendiente del menú: "Save" solo guarda lo que se cambió ahí.
  o.value = o.applied = o.saved = value;
  log::Write("menú: %s / %s = %s (lo cambió el plugin)", o.plugin.c_str(), o.label.c_str(), ValueText(o).c_str());
}

void SetDescription(const char* plugin, const char* text) {
  if (!plugin || !*plugin) return;
  std::lock_guard<std::mutex> lk(g_mu);
  std::string key = plugin;
  for (char& c : key) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  g_desc[key] = text ? text : "";
}

std::string Description(const std::string& plugin) {
  std::string key = plugin;
  for (char& c : key) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  std::lock_guard<std::mutex> lk(g_mu);
  const auto it = g_desc.find(key);
  return it == g_desc.end() ? std::string() : it->second;
}

void SetOptionDescription(int id, const char* text) {
  std::lock_guard<std::mutex> lk(g_mu);
  if (id < 0 || id >= static_cast<int>(g_opts.size())) return;
  g_optDesc[id] = text ? text : "";
}

std::string OptionDescription(int id) {
  std::lock_guard<std::mutex> lk(g_mu);
  const auto it = g_optDesc.find(id);
  return it == g_optDesc.end() ? std::string() : it->second;
}

void SetNote(int id, const char* text) {
  std::lock_guard<std::mutex> lk(g_mu);
  if (id < 0 || id >= static_cast<int>(g_opts.size())) return;
  g_notes[id] = text ? text : "";
}

void SetEnabled(int id, bool enabled, const char* why) {
  std::lock_guard<std::mutex> lk(g_mu);
  if (id < 0 || id >= static_cast<int>(g_opts.size())) return;
  if (enabled == !g_disabled.count(id) && (enabled || g_disabled[id] == (why ? why : ""))) return;
  if (enabled) g_disabled.erase(id);
  else g_disabled[id] = why ? why : "";
  log::Write("menú: %s / %s %s%s%s", g_opts[id].plugin.c_str(), g_opts[id].label.c_str(),
             enabled ? "disponible" : "en gris", !enabled && why && *why ? ": " : "", !enabled && why ? why : "");
}

bool IsEnabled(int id) {
  std::lock_guard<std::mutex> lk(g_mu);
  return !g_disabled.count(id);
}

std::string NoteText(int id) {
  std::lock_guard<std::mutex> lk(g_mu);
  if (id < 0 || id >= static_cast<int>(g_opts.size())) return {};
  if (const auto it = g_disabled.find(id); it != g_disabled.end() && !it->second.empty()) return it->second;
  if (const auto it = g_notes.find(id); it != g_notes.end() && !it->second.empty()) return it->second;
  const Option& o = g_opts[id];
  return o.value >= 0 && o.value < static_cast<int32_t>(o.choiceNotes.size()) ? o.choiceNotes[o.value]
                                                                               : std::string();
}

bool HasNote(int id) {
  std::lock_guard<std::mutex> lk(g_mu);
  if (id < 0 || id >= static_cast<int>(g_opts.size())) return false;
  const auto it = g_disabled.find(id);
  return g_notes.count(id) || !g_opts[id].choiceNotes.empty() || (it != g_disabled.end() && !it->second.empty());
}

std::vector<Option>& All() { return g_opts; }

void Change(int id, int32_t value) {
  Option* o;
  {
    std::lock_guard<std::mutex> lk(g_mu);
    if (id < 0 || id >= static_cast<int>(g_opts.size())) return;
    if (g_disabled.count(id)) return;  // en gris
    o = &g_opts[id];
    if (value < o->minValue) value = o->minValue;
    if (value > o->maxValue) value = o->maxValue;
    if (o->value == value) return;
    o->value = value;
  }
  log::Write("menú: %s / %s = %s", o->plugin.c_str(), o->label.c_str(), ValueText(*o).c_str());
  if (!(o->flags & BARREL_OPTION_RESTART) && o->onChange && o->applied != value) {
    o->applied = value;
    o->onChange(value, o->user);
  }
  // Lo guardó el plugin (o lo rechazó y lo regresó con SetOptionValue).
  if (o->flags & BARREL_OPTION_OWN_FILE) {
    std::lock_guard<std::mutex> lk(g_mu);
    o->saved = o->value;
  }
}

bool Dirty() {
  for (const auto& o : g_opts)
    if (o.value != o.saved) return true;
  return false;
}

std::string DirtyList() {
  std::string s;
  for (const auto& o : g_opts) {
    if (o.value == o.saved) continue;
    if (!s.empty()) s += ", ";
    s += o.plugin + "/" + o.label + "=" + ValueText(o);
  }
  return s;
}

int Save() {
  int n = 0;
  for (auto& o : g_opts) {
    if (o.value == o.saved) continue;
    std::wstring v;
    switch (o.type) {
      case BARREL_OPTION_CHOICE:
        v = o.choiceValues[o.value];
        break;
      case BARREL_OPTION_KEY: {
        const std::string k = KeyName(o.value);
        v.assign(k.begin(), k.end());
        break;
      }
      default:
        v = std::to_wstring(o.value);
    }
    if (WritePrivateProfileStringW(o.section.c_str(), o.key.c_str(), v.c_str(), g_ini.c_str())) {
      o.saved = o.value;
      ++n;
      log::Write("menú: guardado [%ls] %ls=%ls", o.section.c_str(), o.key.c_str(), v.c_str());
    } else {
      log::Write("menú: ERROR al guardar [%ls] %ls (Win32 error %lu)", o.section.c_str(), o.key.c_str(),
                 GetLastError());
    }
  }
  return n;
}

bool ValueWarn(const Option& o) {
  return o.type == BARREL_OPTION_CHOICE && o.value >= 0 && o.value < static_cast<int32_t>(o.choiceWarn.size()) &&
         o.choiceWarn[o.value];
}

std::string ValueText(const Option& o) {
  switch (o.type) {
    case BARREL_OPTION_BOOL:
      return o.value ? "ON" : "OFF";
    case BARREL_OPTION_CHOICE:
      return o.value >= 0 && o.value < static_cast<int32_t>(o.choiceLabels.size()) ? o.choiceLabels[o.value] : "?";
    case BARREL_OPTION_KEY:
      return KeyName(o.value);
    default:
      return std::to_string(o.value);
  }
}

}  // namespace barrel::options
