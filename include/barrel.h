// Barrel Loader — API para plugins.
//
// Un plugin (Barrel Plugin) es una DLL x64 en `barrel\plugins\` (o en
// `plugins\`, la carpeta de antes), con extensión .dll o .asi. Si exporta
//
//     extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api);
//
// el loader la llama justo después de cargarlo. Eso pasa durante el arranque
// del CRT del juego (antes de su main), ya fuera del loader lock y con el
// código del exe ya descifrado incluso en el exe de Steam (SteamStub).
//
// Compatibilidad: los campos nuevos siempre se agregan al final. Un plugin
// revisa `version >= 1` para lo básico y BarrelHasOptions() antes de usar lo
// de la versión 2. No compares con `==`: un loader más nuevo sigue sirviendo.
#pragma once
#include <cstddef>
#include <cstdint>

#define BARREL_API_VERSION 13

// v4: qué juego cargó el loader (lo saca de la carpeta de Documentos que el
// exe trae escrita, "KoeiTecmo\Atelier ... DX").
enum BarrelGameId : uint32_t {
  BARREL_GAME_UNKNOWN = 0,
  BARREL_GAME_FIRIS = 1,  // Atelier Firis DX (A18)
  BARREL_GAME_LYDIE = 2,  // Atelier Lydie & Suelle DX (A19)
  BARREL_GAME_SOPHIE = 3, // Atelier Sophie DX (A17)
  BARREL_GAME_SOPHIE2 = 4, // Atelier Sophie 2 (A23); sin menú todavía (no hay piel para sus texturas)
  BARREL_GAME_RYZA2 = 5,   // Atelier Ryza 2 (A22); sin menú (igual que Sophie 2)
};

// ---------------------------------------------------------------------------
// v2: opciones en el menú de Barrel Loader
// ---------------------------------------------------------------------------
//
// Cada plugin registra sus opciones en su BarrelPluginInit. El menú (dentro
// del juego) las enseña agrupadas por plugin; al cambiar una se llama
// onChange con el valor nuevo, en el hilo de render del juego (usa atómicos).
// "Save" escribe el valor en BarrelLoader.ini con WritePrivateProfileString:
// solo cambia esa clave y deja los comentarios como están.
//
// Textos (label, help, choiceLabels): UTF-8, pero se dibujan con la fuente
// del juego, que en inglés no trae acentos: usa ASCII.

enum BarrelOptionType : uint32_t {
  BARREL_OPTION_BOOL = 0,    // value 0/1; en el ini "0"/"1"
  BARREL_OPTION_INT = 1,     // value en [minValue, maxValue] de step en step; en el ini, decimal
  BARREL_OPTION_CHOICE = 2,  // value = índice en choiceLabels; en el ini, choiceValues[value]
  BARREL_OPTION_KEY = 3,     // value = virtual-key (VK_*); en el ini, su nombre ("F10", "INSERT", "A"...)
};

enum : uint32_t {
  BARREL_OPTION_RESTART = 1u << 0,  // se guarda, pero solo se aplica al reiniciar el juego (onChange no se llama)
  // v12: el plugin guarda el valor en otro archivo (p. ej. el Setting.ini del
  // juego) dentro de onChange; el loader no lo escribe en BarrelLoader.ini ni
  // lo cuenta como cambio sin guardar. Un loader más viejo sí lo escribiría:
  // pregunta con BarrelHasOwnFileOptions().
  BARREL_OPTION_OWN_FILE = 1u << 1,
};

struct BarrelOption {
  uint32_t size;          // sizeof(BarrelOption)
  uint32_t type;          // BarrelOptionType
  uint32_t flags;         // BARREL_OPTION_*
  const char* plugin;     // grupo en el menú, p. ej. "ButtonIcons"
  const char* label;      // nombre de la opción
  const char* help;       // una línea de ayuda (opcional)
  const wchar_t* section; // sección del ini, p. ej. L"ButtonIcons"
  const wchar_t* key;     // clave del ini, p. ej. L"Layout"
  int32_t value;          // valor actual al registrar
  int32_t minValue, maxValue, step;     // INT
  const char* const* choiceLabels;      // CHOICE: lo que se ve
  const wchar_t* const* choiceValues;   // CHOICE: lo que se escribe en el ini
  uint32_t choiceCount;                 // CHOICE
  void (*onChange)(int32_t value, void* user);  // opcional
  void* user;
  // --- v4 --- (un loader más viejo no los lee; el campo `size` le dice)
  const char* const* choiceNotes;       // CHOICE: un texto por valor (o nullptr); el menú enseña el del
                                        // valor elegido debajo de la opción, y todos en la lista desplegable
  // --- v6 --- (igual: un loader más viejo no lo lee)
  const char* group;                    // título de sección, p. ej. "Camera" (o nullptr). Sale una vez, arriba de
                                        // las opciones seguidas que traen el mismo
};

// Lo que mide BarrelOption en un plugin compilado con la v2 o la v3.
constexpr uint32_t kBarrelOptionSizeV2 = offsetof(BarrelOption, choiceNotes);

// ---------------------------------------------------------------------------
// v10: página de objetos
// ---------------------------------------------------------------------------
//
// Una página completa del menú para dar objetos: a la izquierda la lista con
// buscador y categorías; a la derecha el objeto elegido, cuántos, su calidad,
// tres rasgos y el botón. El loader la dibuja y atiende teclado, ratón y
// mando; el plugin pone los datos y crea el objeto. Todas las funciones se
// llaman en el hilo de render: `add` solo debe anotar el pedido.
struct BarrelPick {       // un objeto o un rasgo; textos en UTF-8, nunca nullptr
  const char* name;
  const char* kind;       // en gris junto al nombre, p. ej. "Weapon, Lv 35"
  const char* talk;       // lo que dicen de él los personajes; '\n' = el salto de renglón del juego
  int32_t heads[4];       // la cabeza junto a cada renglón de `talk`, o -1
  const char* text;       // qué hace; '\n' parte el renglón
  const char* tag;        // etiqueta corta en rojo, p. ej. "UNUSED", o ""
  const char* tagWhy;     // qué quiere decir la etiqueta, o ""
  uint32_t categories;    // bit i = sale en la categoría i (objetos)
  int32_t icon;           // número de su imagen, o -1
  int32_t traits[3];      // los rasgos que ya trae (índices de la lista de rasgos, -1 = vacío)
};

struct BarrelItemRequest {
  int32_t item;           // índice en la lista de objetos
  int32_t amount, quality;
  int32_t traits[3];      // índices en la lista de rasgos, -1 = vacío
};

struct BarrelItemPage {
  uint32_t size;          // sizeof(BarrelItemPage)
  const char* plugin;     // en qué mod del menú sale
  const char* label;      // la fila que la abre y su título
  const char* help;
  const char* const* categories;
  uint32_t categoryCount;
  const char* icon;       // ruta dentro de los PAK con un %d (el número de BarrelPick::icon), o nullptr
  float iconW, iconH;     // lo que ocupa la imagen en su textura, en píxeles desde la esquina
  const char* heads;      // imagen con las cabezas de BarrelPick::heads, o nullptr
  float headX, headY;     // la primera, en píxeles de su textura
  float headSize, headStep;  // lo que mide cada una y cada cuánto empieza la siguiente
  int32_t headsPerRow;
  int32_t quality, maxQuality;  // la normal y la más alta
  // Los datos. nullptr mientras no estén; lo que devuelven ya no cambia ni se libera.
  const BarrelPick* (*items)(uint32_t* count);
  const BarrelPick* (*traits)(uint32_t* count);
  bool (*traitFits)(int32_t item, int32_t trait);  // false = el juego no lo pondría en ese objeto (se puede elegir igual)
  int32_t (*maxAmount)(int32_t item);
  // Por qué no se puede agregar ahora mismo, o nullptr si se puede.
  const char* (*blocked)();
  void (*add)(const BarrelItemRequest* request);
  // Cómo salió el último `add`, una sola vez; false = nada nuevo.
  bool (*result)(char* text, uint32_t size);
};

struct BarrelAPI {
  uint32_t size;      // sizeof(BarrelAPI) del loader
  uint32_t version;   // BARREL_API_VERSION del loader
  // Escribe una línea en BarrelLoader.log (printf, sin '\n' final).
  void (*Log)(const char* fmt, ...);
  // Milisegundos desde que arrancó el loader.
  double (*NowMs)();
  const wchar_t* gameDir;  // carpeta del exe, con '\' final
  const wchar_t* exePath;
  bool diagnostics;        // [Diagnostics] Enabled

  // --- v2 ---
  // Registra una opción; devuelve su id (>= 0) o -1 si no es válida.
  int (*AddOption)(const BarrelOption* option);
  // El plugin cambió el valor por su cuenta (p. ej. con un atajo): el menú
  // lo refleja. No llama onChange.
  void (*SetOptionValue)(int id, int32_t value);
  // true mientras el menú de Barrel Loader está abierto (el juego no recibe
  // teclado, ratón ni mando).
  bool (*IsMenuOpen)();

  // --- v3 ---
  // Qué hace el plugin, en una o dos frases cortas (ASCII). El menú la enseña
  // en su panel derecho, abajo de la vista previa (barrel\plugins\previews\<plugin>.png),
  // y la parte en renglones él solo (caben unos 4). `plugin` es el mismo nombre que usas en
  // BarrelOption::plugin; si no registras opciones, el nombre del archivo sin
  // extensión (p. ej. "NoBackpack"). Llamarla otra vez reemplaza el texto.
  void (*SetPluginDescription)(const char* plugin, const char* description);

  // --- v4 ---
  // gameName y userDir van justo aquí (y `game` después) a propósito: el
  // loader de Lydie & Suelle de antes tenía su propia v3 con esos dos campos
  // en este mismo lugar, y los plugins compilados con ella los siguen leyendo
  // bien.
  const char* gameName;     // "Atelier Firis DX", "Atelier Lydie & Suelle DX", "Atelier Sophie DX", "Atelier Sophie 2", "Atelier Ryza 2", "?"
  // Carpeta de datos del usuario, con '\' final:
  // Documentos\KoeiTecmo\<juego>\ (ahí están Setting.ini y SAVEDATA\).
  // Vacía si no se pudo saber.
  const wchar_t* userDir;
  uint32_t game;            // BarrelGameId
  // Texto debajo de una opción: a todo el ancho, sin flechas y sin poder
  // elegirse (caben unas 90 letras en dos renglones). Para uno fijo por cada
  // valor de un CHOICE es más fácil BarrelOption::choiceNotes; esta gana sobre
  // esos mientras no sea nullptr o "". Se puede llamar desde cualquier hilo y
  // dentro de onChange; el loader copia el texto.
  void (*SetOptionNote)(int id, const char* note);

  // --- v5 ---
  // Deja una opción en gris (enabled = false): se ve, pero no se puede cambiar
  // desde el menú. Para opciones que ahora mismo no hacen nada. `why` sale
  // debajo mientras esté en gris y dice qué falta (una frase corta, ASCII;
  // puede ser nullptr). Lo guardado en el ini no se toca y SetOptionValue
  // sigue funcionando. Desde cualquier hilo; el loader copia el texto.
  void (*SetOptionEnabled)(int id, bool enabled, const char* why);

  // --- v9 ---
  // Qué hace esa opción, en una o dos frases (ASCII). Sale en el panel derecho,
  // en lugar de la descripción del plugin, mientras la opción está elegida.
  // Su foto es barrel\plugins\previews\<plugin>\<label>.png (o .jpg), con '-' en
  // lugar de lo que Windows no deja en un nombre de archivo. La foto es
  // opcional: sin ella sale la portada del plugin. El loader copia el texto.
  void (*SetOptionDescription)(int id, const char* description);

  // --- v10 ---
  // Agrega una página de objetos (ver BarrelItemPage). El loader copia la
  // estructura, pero no los textos ni las listas a las que apunta.
  bool (*AddItemPage)(const BarrelItemPage* page);

  // --- v11 ---
  // Iconos de botones en los textos del menú (etiquetas, lista desplegable y
  // ayuda). Los caracteres de [firstCp, firstCp + count) se dibujan con sus
  // propios colores, sin teñirlos del color del texto. `fontView` es un
  // ID3D11ShaderResourceView* del dispositivo del juego de dónde sacarlos: una
  // textura del mismo tamaño que la fuente del juego, con cada glifo en su
  // mismo lugar (p. ej. una copia con otros iconos); nullptr = la del loader.
  // Si no es del mismo tamaño se usa la del loader. Se puede volver a llamar
  // (p. ej. al cambiar de mando); el plugin no libera esa vista mientras esté
  // puesta. Desde cualquier hilo.
  void (*SetTextIcons)(uint32_t firstCp, uint32_t count, void* fontView);

  // --- v13 ---
  // El plugin se queda con un Barrel Mod (`mod` = nombre de su carpeta en
  // barrel\mods\, sin distinguir mayúsculas) y lo prende o lo apaga. Desde la
  // primera llamada el mod ya no sale aparte en el menú: su opción es la del
  // plugin. Cuenta la próxima vez que el juego cargue cada archivo, igual que
  // el interruptor del mod. Llámala dentro de BarrelPluginInit y luego cuando
  // quieras, desde cualquier hilo. false = no hay un mod con ese nombre.
  bool (*SetModEnabled)(const char* mod, bool enabled);
};

inline bool BarrelHasOptions(const BarrelAPI* api) {
  return api && api->version >= 2 && api->size >= offsetof(BarrelAPI, IsMenuOpen) + sizeof(void*);
}

inline bool BarrelHasPluginDescription(const BarrelAPI* api) {
  return api && api->version >= 3 &&
         api->size >= offsetof(BarrelAPI, SetPluginDescription) + sizeof(void*);
}

inline bool BarrelHasGame(const BarrelAPI* api) {
  return api && api->version >= 4 && api->size >= offsetof(BarrelAPI, game) + sizeof(uint32_t);
}

// Juego, con un loader viejo (v1/v2) que solo existía para Firis.
inline uint32_t BarrelGame(const BarrelAPI* api) {
  return BarrelHasGame(api) ? api->game : BARREL_GAME_FIRIS;
}

inline bool BarrelHasOptionNotes(const BarrelAPI* api) {
  return api && api->version >= 4 && api->size >= offsetof(BarrelAPI, SetOptionNote) + sizeof(void*);
}

// v7: una nota (choiceNotes o SetOptionNote) que empieza con BARREL_NOTE_WARNING
// sale en rojo. Es para avisos: lo que elijas no va a funcionar o puede cerrar el
// juego. Un loader más viejo enseñaría la marca tal cual, así que pregunta antes.
#define BARREL_NOTE_WARNING "<CLRE>"
inline bool BarrelHasWarningNotes(const BarrelAPI* api) { return api && api->version >= 7; }
// v8: lo mismo al inicio de una choiceLabel pinta ese valor en rojo, en la fila y
// en la lista desplegable. La marca no sale en pantalla, la búsqueda ni el log, y
// sin choiceValues tampoco en el ini. Con un loader v7 la marca sí se vería.
inline bool BarrelHasWarningValues(const BarrelAPI* api) { return api && api->version >= 8; }

inline bool BarrelHasOptionEnabled(const BarrelAPI* api) {
  return api && api->version >= 5 && api->size >= offsetof(BarrelAPI, SetOptionEnabled) + sizeof(void*);
}

inline bool BarrelHasOptionDescription(const BarrelAPI* api) {
  return api && api->version >= 9 && api->size >= offsetof(BarrelAPI, SetOptionDescription) + sizeof(void*);
}

inline bool BarrelHasItemPage(const BarrelAPI* api) {
  return api && api->version >= 10 && api->size >= offsetof(BarrelAPI, AddItemPage) + sizeof(void*);
}

inline bool BarrelHasOwnFileOptions(const BarrelAPI* api) { return api && api->version >= 12; }

inline bool BarrelHasTextIcons(const BarrelAPI* api) {
  return api && api->version >= 11 && api->size >= offsetof(BarrelAPI, SetTextIcons) + sizeof(void*) &&
         api->SetTextIcons;
}

inline bool BarrelHasModControl(const BarrelAPI* api) {
  return api && api->version >= 13 && api->size >= offsetof(BarrelAPI, SetModEnabled) + sizeof(void*) &&
         api->SetModEnabled;
}

using BarrelPluginInit_t = void (*)(const BarrelAPI* api);
