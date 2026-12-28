// Textos sueltos de los Barrel Mods: cambian un texto del juego por su número,
// sin traer completo el strCombineAll.xml que lo contiene.
#pragma once
#include <atomic>
#include <string>

namespace barrel::texts {

// `key`: ruta dentro del mod, en minúsculas y con '\'. Si es un archivo de
// textos ("text_en\loquesea.txt" o "saves\text_en\loquesea.txt") devuelve true
// y deja en `lang` la carpeta de idioma ("text_en").
bool IsTextFile(const std::string& key, std::string* lang);

// Lee un archivo. Los mods se cargan en orden de prioridad: el primero que
// cambie un texto gana mientras esté activo. `label` y `enabled` tienen que
// vivir todo el programa. Devuelve cuántos textos trae.
size_t Load(const std::wstring& path, const std::string& lang, const std::string& label,
            const std::atomic<bool>* enabled);

bool Any();

// El juego encontró `key` en un PAK: si es la tabla de textos, dice en qué
// idioma está jugando.
void NoteFile(const std::string& key);

// Engancha las dos funciones del juego que piden un texto por número.
// `logAll`: anota cada texto que pide el juego, con su número (una vez).
void Install(bool logAll);

}  // namespace barrel::texts
