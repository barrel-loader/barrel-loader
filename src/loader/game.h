// Qué juego es, y funciones del juego que usa el menú, encontradas con
// patrones AOB. Si algo no aparece, esa parte se desactiva sola.
#pragma once
#include <cstdint>
#include <string>

namespace barrel::game {

// Una vez, al arrancar: lee del exe la carpeta "KoeiTecmo\Atelier ... DX" que
// usa para Setting.ini y las partidas, y de ahí sabe qué juego es.
void Detect();
uint32_t Id();                 // BarrelGameId
const char* Name();            // "Atelier Firis DX", "Atelier Lydie & Suelle DX", "Atelier Sophie DX", "Atelier Sophie 2", "Atelier Ryza 2" o "?"
const std::wstring& UserDir(); // Documentos\KoeiTecmo\<juego>\ (vacía si no se supo)
std::wstring SettingIni();     // UserDir() + "Setting.ini"

// El idioma como lo tiene el exe en memoria (Lydie & Suelle no lo guarda en
// Setting.ini: lo elige al arrancar). Devuelve su carpeta de archivos o false
// si no encontré dónde lo guarda:
//   Lydie:  "Res_EN", "Res_TW"...; "" = la base, japonés.
//   Sophie: "Res" = inglés, "Res_JP", "Res_SC", "Res_TC".
bool ResDir(std::string* out);

#pragma pack(push, 4)
struct Glyph {
  uint32_t key;  // el carácter en UTF-8, como número
  uint16_t x, y, w, h;
  int32_t bearing, top, advance, pad;
};
#pragma pack(pop)

bool Find();  // una vez, en el arranque

// Glifo de la fuente principal (la del idioma del juego); nullptr si no hay.
const Glyph* GetGlyph(uint32_t codepoint);

// El botón de la derecha (B / Circle / A de Nintendo) confirma, según lo que el
// juego usa en este momento: 1 / 0, o -1 si no se encontró la opción.
int CircleDecides();

uintptr_t Rva(const void* p);

}  // namespace barrel::game
