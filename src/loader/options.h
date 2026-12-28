// Registro de opciones de los plugins (API v2) y guardado en el ini.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct BarrelOption;

namespace barrel::options {

struct Option {
  uint32_t type = 0, flags = 0;
  std::string plugin, label, help, group;
  std::wstring section, key;
  int32_t value = 0;     // lo que enseña el menú
  int32_t saved = 0;     // lo que hay en el ini (para saber si hay cambios)
  int32_t applied = 0;   // lo último que se le pasó al plugin
  int32_t minValue = 0, maxValue = 1, step = 1;
  std::vector<std::string> choiceLabels;
  std::vector<std::wstring> choiceValues;
  std::vector<bool> choiceWarn;          // el plugin puso <CLRE> al inicio del texto: va en rojo
  std::vector<std::string> choiceNotes;  // un texto por valor; vacío si el plugin no dio
  void (*onChange)(int32_t, void*) = nullptr;
  void* user = nullptr;
};

void Init(const std::wstring& iniPath);

// Implementación de la API.
int Add(const BarrelOption* opt);
void SetValue(int id, int32_t value);
void SetDescription(const char* plugin, const char* text);
void SetNote(int id, const char* text);
void SetOptionDescription(int id, const char* text);
void SetEnabled(int id, bool enabled, const char* why);

// Descripción del plugin (sin importar mayúsculas); vacía si no dio una.
std::string Description(const std::string& plugin);
std::string OptionDescription(int id);  // vacía si no dio una

// false = en gris: se ve, pero el menú no deja cambiarla.
bool IsEnabled(int id);

// Texto debajo de la opción: si está en gris, por qué; si no, el de SetNote o,
// si no hay, el de su valor actual en choiceNotes.
std::string NoteText(int id);
bool HasNote(int id);  // se le aparta un renglón, aunque este valor no tenga texto

// Para el menú (siempre en el hilo de render).
std::vector<Option>& All();
void Change(int id, int32_t value);   // cambia y aplica en vivo
bool Dirty();                          // algo difiere del ini
std::string DirtyList();               // "Plugin/Opción=valor, ..." para el log
int Save();                            // escribe lo cambiado; devuelve cuántas claves
std::string ValueText(const Option& o);
bool ValueWarn(const Option& o);  // el valor elegido va en rojo
std::string KeyName(int vk);
int ParseKey(const wchar_t* name);     // 0 si no se reconoce

}  // namespace barrel::options
