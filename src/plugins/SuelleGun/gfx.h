// Dibujo de SuelleGun: la mira (calculada aquí) y textos con la fuente del
// propio juego, en un gancho propio de IDXGISwapChain::Present.
#pragma once
#include <d3d11.h>
#include <dxgi.h>

#include <string>

namespace sg::gfx {

using LogFn = void (*)(const char* fmt, ...);
using FrameFn = void (*)(IDXGISwapChain* sc);  // cada Present, en el hilo que presenta

// Init solo prepara. Start engancha Present en un hilo, y las texturas se leen
// en otro desde el primer cuadro. Start va ya dentro del juego, no al cargar los
// plugins: dos plugins que enganchan Present al mismo tiempo se pisan (los dos
// copian el inicio de la función antes de que el otro lo cambie) y uno se queda
// sin cuadros. Le pasaba a este con TimeWarp.
void Init(LogFn log, const std::wstring& gameDir, FrameFn onFrame);
void Start();
bool Ready();

// kRing, kDot y kGlow (un brillo redondo) miden kArtSize píxeles por lado.
enum Tex { kFont, kRing, kDot, kGlow, kWhite, kTexCount };
constexpr float kArtSize = 128;

struct Rect {
  float x, y, w, h;
};
struct Color {
  float r, g, b, a;
};
constexpr Color kWhiteColor{1, 1, 1, 1};

// Un cuadro: Begin ... Draw* ... End. Coordenadas virtuales 1280x720,
// centradas y escaladas al backbuffer como las del juego.
bool Begin(IDXGISwapChain* sc);
void End();
float VirtualLeft();   // x virtual del borde izquierdo (ultrawide < 0)
float VirtualWidth();

void Quad(Tex t, Rect dst, Rect uv /*píxeles de la textura*/, Color c = kWhiteColor);
void Fill(Rect dst, Color c);
// Raya suave de a hasta b, con ancho y color en cada punta. round: también se
// desvanece hacia las puntas (una bala); si no, llega pareja (una estela).
struct End2 {
  float x, y, width;
  Color c;
};
void Beam(End2 a, End2 b, bool round);
// Texto con la fuente del juego; size = font_size de sus XML. Devuelve el ancho.
float Text(const char* utf8, float x, float y, float size, Color c, int align = 0 /*0 izq, 1 centro, 2 der*/);
float TextWidth(const char* utf8, float size);

}  // namespace sg::gfx
