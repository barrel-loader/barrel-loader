// Dibujo del menú con D3D11 en IDXGISwapChain::Present, con las texturas y
// la fuente del propio juego (leídas de sus PAK, sin modificar nada).
#pragma once
#include <d3d11.h>
#include <dxgi.h>

#include <cstdint>
#include <string>

namespace barrel::render {

// Lee del disco lo que se necesita (en un hilo; no toca D3D).
void LoadAssetsAsync(const std::wstring& gameDir);
bool AssetsReady();

// Texturas del juego que usa el menú.
enum Tex { kWindow0, kWindow2, kSystem, kNotebook, kLibrary, kFont, kCursor, kWhite, kTexCount };

struct Rect {
  float x, y, w, h;
};
struct Color {
  float r, g, b, a;
};
constexpr Color kWhiteColor{1, 1, 1, 1};

// Un cuadro: Begin ... Draw* ... End. Coordenadas "virtuales" del juego
// (1280x720), centradas y escaladas al backbuffer como hace el juego.
bool Begin(IDXGISwapChain* sc);
void End();
float Scale();                     // píxeles por unidad virtual
float VirtualLeft();               // x virtual del borde izquierdo de la pantalla (ultrawide < 0)
float VirtualWidth();
void ToVirtual(float px, float py, float* vx, float* vy);

void Quad(Tex t, Rect dst, Rect uv /*en píxeles de la textura*/, Color c = kWhiteColor);
// Igual, pero girado 90 grados a la derecha (una flecha a la derecha apunta abajo).
void QuadTurned(Tex t, Rect dst, Rect uv, Color c = kWhiteColor);
void Fill(Rect dst, Color c);
// Ventana de 9 cortes: márgenes en píxeles de la textura (izq, arriba, der, abajo).
void NineSlice(Tex t, Rect dst, Rect uv, float l, float t2, float r, float b, Color c = kWhiteColor);
// Texto con la fuente del juego. size = font_size de sus XML. Devuelve el ancho.
float Text(const char* utf8, float x, float y, float size, Color c, int align = 0 /*0 izq, 1 centro, 2 der*/);
float TextWidth(const char* utf8, float size);
// BarrelAPI::SetTextIcons.
void SetTextIcons(uint32_t firstCp, uint32_t count, void* fontView);

// Imágenes del disco (PNG/JPG), solo en el hilo de render. ImageFor da un id
// fijo por ruta; ImageSize la lee en un hilo la primera vez (y otra vez si el
// archivo cambia) y devuelve false mientras no haya imagen.
int ImageFor(const std::wstring& path);
// Igual, de un g1t de los PAK del juego (su ruta interna; la primera textura).
// Solo se conservan las últimas: el id sirve para este cuadro, se pide cada vez.
int GameImageFor(const std::string& name);
bool ImageSize(int id, float* w, float* h);
// Toda la imagen, o su esquina de arriba a la izquierda de uvW x uvH píxeles.
void Image(int id, Rect dst, Color c = kWhiteColor, float uvW = 0, float uvH = 0);
// Solo el pedazo `src` de la imagen, en píxeles de su textura.
void ImagePart(int id, Rect dst, Rect src);

}  // namespace barrel::render
