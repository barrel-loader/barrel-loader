// Dibujo de SuelleGun: la mira y los textos de ayuda. Copia recortada de
// src/plugins/AnimViewer/gfx.cpp (a su vez del menú de Barrel Loader): el mismo
// gancho de Present y la misma fuente del juego, sin las ventanas.
#include "gfx.h"

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>

#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include <vector>

#include "aob.h"
#include "pak.h"

namespace sg::gfx {
namespace {

LogFn g_log = nullptr;
FrameFn g_onFrame = nullptr;
#define GLOG(...)                  \
  do {                             \
    if (g_log) g_log(__VA_ARGS__); \
  } while (0)

// ---------------------------------------------------------------------------
// Fuente del juego: GetGlyph(?, clave UTF-8 como número, fuente, estilo)
// ---------------------------------------------------------------------------

#pragma pack(push, 4)
struct Glyph {
  uint32_t key;
  uint16_t x, y, w, h;
  int32_t bearing, top, advance, pad;
};
#pragma pack(pop)

using GetGlyph_t = const Glyph*(__fastcall*)(void*, uint32_t, int, int);
GetGlyph_t g_getGlyph = nullptr;

const Glyph* SafeGlyph(uint32_t key) {
  __try {
    return g_getGlyph(nullptr, key, 0, -1);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return nullptr;
  }
}

const Glyph* GameGlyph(uint32_t cp) {
  if (!g_getGlyph) return nullptr;
  uint32_t key = cp;
  if (cp >= 0x80 && cp < 0x800) key = (0xC0u | (cp >> 6)) << 8 | (0x80u | (cp & 0x3F));
  else if (cp >= 0x800 && cp < 0x10000)
    key = (0xE0u | (cp >> 12)) << 16 | (0x80u | ((cp >> 6) & 0x3F)) << 8 | (0x80u | (cp & 0x3F));
  const Glyph* g = SafeGlyph(key);
  return g && g->key == key ? g : nullptr;
}

// ---------------------------------------------------------------------------
// Archivos del juego
// ---------------------------------------------------------------------------

struct Asset {
  std::vector<uint8_t> file;
  pak::Texture tex;
};
Asset g_fontAsset;
bool g_fontOk = false;  // lo escribe LoadThread antes de g_assetsReady
std::atomic<bool> g_assetsReady{false};
std::wstring g_gameDir;

std::wstring SettingIni() {
  wchar_t prof[MAX_PATH];
  if (!GetEnvironmentVariableW(L"USERPROFILE", prof, MAX_PATH)) return L"";
  return std::wstring(prof) + L"\\Documents\\KoeiTecmo\\" +
         L"Atelier Lydie and Suelle DX\\Setting.ini";
}

bool LoadOne(const std::vector<std::wstring>& paks, const std::string& name, int index, Asset* a) {
  if (!pak::ReadFromPaks(paks, name.c_str(), &a->file)) {
    GLOG("SuelleGun: no encontré %s en los PAK", name.c_str());
    return false;
  }
  const auto texs = pak::ParseG1t(a->file);
  if (index >= static_cast<int>(texs.size()) || texs[index].format == DXGI_FORMAT_UNKNOWN) {
    GLOG("SuelleGun: %s no trae la textura %d en un formato que conozca", name.c_str(), index);
    return false;
  }
  a->tex = texs[index];
  return true;
}

// Lydie no guarda el idioma en Setting.ini: se lee del exe, donde `movsxd rax,
// [idioma]; lea rcx, [tabla]; mov rax, [rcx+rax*8]; ret` da la carpeta. Hay
// varias tablas así; vale la que tiene "Res_KR/" en [1] (igual que el menú).
bool LydieResDirRaw(uint8_t* p, char (&out)[16]) {
  __try {
    auto* table = reinterpret_cast<const char* const*>(aob::Rel32(p + 10));
    if (!table[1] || std::strcmp(table[1], "Res_KR/") != 0) return false;
    const int32_t i = *reinterpret_cast<const int32_t*>(aob::Rel32(p + 3));
    return i >= 0 && i < 6 && table[i] && strncpy_s(out, table[i], _TRUNCATE) == 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

std::string LydieResDir() {
  constexpr const char* kLangTable = "48 63 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 48 8B 04 C1 C3";
  constexpr size_t kLen = 19;
  auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  const IMAGE_SECTION_HEADER* text = IMAGE_FIRST_SECTION(nt);  // .text es la primera
  uint8_t* at = base + text->VirtualAddress;
  uint8_t* const end = at + text->Misc.VirtualSize;
  while (uint8_t* p = aob::FindIn(at, end - at, kLangTable)) {
    char buf[16] = {};
    if (LydieResDirRaw(p, buf)) {
      std::string res = buf;  // "Res_EN/", "/" o ""
      while (!res.empty() && res.back() == '/') res.pop_back();
      return res;
    }
    at = p + kLen;
  }
  GLOG("SuelleGun: no encontré el idioma del juego; uso inglés");
  return "Res_EN";
}

DWORD WINAPI LoadThread(LPVOID) {
  const std::string res = LydieResDir();
  const UINT screenH = GetPrivateProfileIntW(L"Graphics", L"ScreenHeight", 1080, SettingIni().c_str());
  const std::string dir = res.empty() ? "\\Data\\x64\\" : "\\Data\\x64\\" + res + "\\";
  const std::string font =
      dir + "font\\" + (res.empty() && screenH <= 720 ? "mainfont_hd720_x64_0" : "mainfont_hd1080_x64_0") + ".g1t";
  std::vector<std::wstring> paks;
  for (const wchar_t* p : {L"PACK00D1", L"PACK00D2", L"PACK00D3", L"PACK00D4", L"PACK00A", L"PACK00B", L"PACK00C",
                           L"PACK01", L"PACK02"})
    paks.push_back(g_gameDir + L"Data\\" + p + L".PAK");
  // Sin la fuente la mira se dibuja igual, solo que sin los textos de ayuda.
  g_fontOk = LoadOne(paks, font, 0, &g_fontAsset) && g_getGlyph;
  GLOG("SuelleGun: fuente del juego (%s) %s", res.empty() ? "base" : res.c_str(), g_fontOk ? "lista" : "NO");
  g_assetsReady.store(true);
  return 0;
}

// ---------------------------------------------------------------------------
// La mira: se calcula aquí, con los colores de las ventanas del juego (crema
// con orilla café). Un aro con cuatro rombos, y aparte el rombo del centro.
// ---------------------------------------------------------------------------

constexpr int kArt = 128;
std::vector<uint32_t> MakeArt(bool ring) {
  std::vector<uint32_t> px(kArt * kArt);
  // Distancia (en píxeles) a la orilla de la figura; negativa = adentro.
  const auto shape = [ring](float x, float y) {
    const float ax = std::fabs(x), ay = std::fabs(y);
    if (!ring) return (ax + ay - 8.0f) * 0.7071f;
    float d = std::fabs(std::hypot(x, y) - 36.0f) - 1.6f;
    // El aro se abre en las diagonales: cuatro arcos.
    const float gap = (9.0f - std::fabs(ax - ay)) * 0.7071f;
    d = std::max(d, gap);
    const float out = std::max(ax, ay), side = std::min(ax, ay);  // rombos alargados hacia afuera
    d = std::min(d, (std::fabs(out - 47.0f) / 2.0f + side - 5.0f) * 0.8f);
    return d;
  };
  constexpr int kSub = 4;
  constexpr float kEdge = 2.6f;  // grueso de la orilla café
  for (int j = 0; j < kArt; ++j)
    for (int i = 0; i < kArt; ++i) {
      float r = 0, g = 0, b = 0, a = 0;
      for (int v = 0; v < kSub; ++v)
        for (int u = 0; u < kSub; ++u) {
          const float d = shape(i + (u + 0.5f) / kSub - kArt / 2, j + (v + 0.5f) / kSub - kArt / 2);
          if (d <= 0) r += 1.0f, g += 0.965f, b += 0.87f, a += 1.0f;
          else if (d <= kEdge) r += 0.208f * 0.8f, g += 0.075f * 0.8f, a += 0.8f;
        }
      if (a <= 0) continue;
      const auto byte = [](float f) { return static_cast<uint32_t>(std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f); };
      px[j * kArt + i] = byte(r / a) | byte(g / a) << 8 | byte(b / a) << 16 | byte(a / (kSub * kSub)) << 24;
    }
  return px;
}

// Brillo redondo que llega a cero en la orilla.
std::vector<uint32_t> MakeGlow() {
  std::vector<uint32_t> px(kArt * kArt);
  for (int j = 0; j < kArt; ++j)
    for (int i = 0; i < kArt; ++i) {
      const float r = std::hypot(i + 0.5f - kArt / 2, j + 0.5f - kArt / 2) / (kArt / 2);
      const float a = r < 1 ? std::exp(-4.5f * r * r) * (1 - r * r) : 0;
      px[j * kArt + i] = 0xFFFFFF | static_cast<uint32_t>(a * 255 + 0.5f) << 24;
    }
  return px;
}

// ---------------------------------------------------------------------------
// D3D11
// ---------------------------------------------------------------------------

struct Vertex {
  float x, y, u, v;
  float r, g, b, a;
};
struct Cmd {
  ID3D11ShaderResourceView* srv;
  UINT start, count;
};

constexpr char kShader[] = R"(
cbuffer C : register(b0) { float4 xf; };
struct VI { float2 p : POSITION; float2 t : TEXCOORD; float4 c : COLOR; };
struct VO { float4 p : SV_Position; float2 t : TEXCOORD; float4 c : COLOR; };
VO vs(VI i) { VO o; o.p = float4(i.p.x * xf.x - 1, 1 - i.p.y * xf.y, 0, 1); o.t = i.t; o.c = i.c; return o; }
Texture2D tx : register(t0);
SamplerState ss : register(s0);
float4 ps(VO i) : SV_Target { return tx.Sample(ss, i.t) * i.c; }
)";

constexpr UINT kMaxVerts = 6 * 4096;

ID3D11Device* g_dev = nullptr;
ID3D11DeviceContext* g_ctx = nullptr;
ID3D11DeviceContext1* g_ctx1 = nullptr;
ID3DDeviceContextState* g_state = nullptr;
ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader* g_ps = nullptr;
ID3D11InputLayout* g_layout = nullptr;
ID3D11Buffer* g_vb = nullptr;
ID3D11Buffer* g_cb = nullptr;
ID3D11BlendState* g_blend = nullptr;
ID3D11SamplerState* g_sampler = nullptr;
ID3D11RasterizerState* g_raster = nullptr;
ID3D11DepthStencilState* g_depth = nullptr;
ID3D11ShaderResourceView* g_srv[kTexCount] = {};
float g_texW[kTexCount] = {}, g_texH[kTexCount] = {};
bool g_failed = false;

ID3D11RenderTargetView* g_rtv = nullptr;
float g_bbW = 0, g_bbH = 0, g_scale = 1, g_offX = 0;
std::vector<Vertex> g_verts;
std::vector<Cmd> g_cmds;

template <typename T>
void SafeRelease(T*& p) {
  if (p) p->Release();
  p = nullptr;
}

ID3DBlob* Compile(const char* entry, const char* target) {
  static auto compile = [] {
    HMODULE m = LoadLibraryW(L"d3dcompiler_47.dll");
    return m ? reinterpret_cast<pD3DCompile>(GetProcAddress(m, "D3DCompile")) : nullptr;
  }();
  if (!compile) return nullptr;
  ID3DBlob *code = nullptr, *err = nullptr;
  const HRESULT hr = compile(kShader, sizeof kShader - 1, "suellegun", nullptr, nullptr, entry, target,
                            D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &err);
  if (FAILED(hr))
    GLOG("SuelleGun: error al compilar el shader %s: %s", entry,
         err ? static_cast<const char*>(err->GetBufferPointer()) : "?");
  SafeRelease(err);
  return code;
}

bool CreateTexture(Tex t, const pak::Texture& src) {
  D3D11_TEXTURE2D_DESC d{};
  d.Width = src.width;
  d.Height = src.height;
  d.MipLevels = 1;
  d.ArraySize = 1;
  d.Format = src.format;
  d.SampleDesc.Count = 1;
  d.Usage = D3D11_USAGE_IMMUTABLE;
  d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  const D3D11_SUBRESOURCE_DATA init{src.data, src.pitch, 0};
  ID3D11Texture2D* tex = nullptr;
  HRESULT hr = g_dev->CreateTexture2D(&d, &init, &tex);
  if (SUCCEEDED(hr)) hr = g_dev->CreateShaderResourceView(tex, nullptr, &g_srv[t]);
  SafeRelease(tex);
  g_texW[t] = static_cast<float>(src.width);
  g_texH[t] = static_cast<float>(src.height);
  if (FAILED(hr)) GLOG("SuelleGun: no se pudo crear la textura %d (hr=0x%08lX)", t, hr);
  return SUCCEEDED(hr);
}

bool CreateDeviceObjects() {
  ID3D11Device1* dev1 = nullptr;
  if (FAILED(g_dev->QueryInterface(__uuidof(ID3D11Device1), reinterpret_cast<void**>(&dev1))) ||
      FAILED(g_ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&g_ctx1)))) {
    GLOG("SuelleGun: el dispositivo no es D3D11.1; no se puede dibujar sin tocar el estado del juego");
    SafeRelease(dev1);
    return false;
  }
  const D3D_FEATURE_LEVEL fl = g_dev->GetFeatureLevel();
  const UINT flags = (g_dev->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED)
                         ? D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED
                         : 0;
  HRESULT hr = dev1->CreateDeviceContextState(flags, &fl, 1, D3D11_SDK_VERSION, __uuidof(ID3D11Device), nullptr,
                                              &g_state);
  dev1->Release();
  if (FAILED(hr)) {
    GLOG("SuelleGun: CreateDeviceContextState falló (hr=0x%08lX)", hr);
    return false;
  }

  ID3DBlob* vs = Compile("vs", "vs_4_0");
  ID3DBlob* ps = Compile("ps", "ps_4_0");
  if (!vs || !ps) {
    SafeRelease(vs);
    SafeRelease(ps);
    return false;
  }
  g_dev->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_vs);
  g_dev->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_ps);
  const D3D11_INPUT_ELEMENT_DESC il[] = {
      {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
      {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
      {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
  };
  g_dev->CreateInputLayout(il, 3, vs->GetBufferPointer(), vs->GetBufferSize(), &g_layout);
  vs->Release();
  ps->Release();

  D3D11_BUFFER_DESC bd{};
  bd.ByteWidth = kMaxVerts * sizeof(Vertex);
  bd.Usage = D3D11_USAGE_DYNAMIC;
  bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
  bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
  g_dev->CreateBuffer(&bd, nullptr, &g_vb);
  bd.ByteWidth = 16;
  bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
  g_dev->CreateBuffer(&bd, nullptr, &g_cb);

  D3D11_BLEND_DESC bl{};
  auto& rt = bl.RenderTarget[0];
  rt.BlendEnable = TRUE;
  rt.SrcBlend = D3D11_BLEND_SRC_ALPHA;
  rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
  rt.BlendOp = D3D11_BLEND_OP_ADD;
  rt.SrcBlendAlpha = D3D11_BLEND_ONE;
  rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
  rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
  rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
  g_dev->CreateBlendState(&bl, &g_blend);

  D3D11_SAMPLER_DESC sd{};
  sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
  sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
  sd.MaxLOD = D3D11_FLOAT32_MAX;
  g_dev->CreateSamplerState(&sd, &g_sampler);

  D3D11_RASTERIZER_DESC rd{};
  rd.FillMode = D3D11_FILL_SOLID;
  rd.CullMode = D3D11_CULL_NONE;
  rd.DepthClipEnable = TRUE;
  g_dev->CreateRasterizerState(&rd, &g_raster);

  D3D11_DEPTH_STENCIL_DESC dd{};
  g_dev->CreateDepthStencilState(&dd, &g_depth);

  bool ok = g_vs && g_ps && g_layout && g_vb && g_cb && g_blend && g_sampler && g_raster && g_depth;
  if (ok && g_fontOk) g_fontOk = CreateTexture(kFont, g_fontAsset.tex);
  for (const Tex t : {kRing, kDot, kGlow}) {
    const std::vector<uint32_t> art = t == kGlow ? MakeGlow() : MakeArt(t == kRing);
    pak::Texture a;
    a.format = DXGI_FORMAT_R8G8B8A8_UNORM;
    a.width = a.height = kArt;
    a.data = reinterpret_cast<const uint8_t*>(art.data());
    a.pitch = kArt * 4;
    ok = ok && CreateTexture(t, a);
  }
  static const uint32_t white = 0xFFFFFFFF;
  pak::Texture w;
  w.format = DXGI_FORMAT_R8G8B8A8_UNORM;
  w.width = w.height = 1;
  w.data = reinterpret_cast<const uint8_t*>(&white);
  w.pitch = 4;
  ok = ok && CreateTexture(kWhite, w);
  if (ok) {
    std::vector<uint8_t>().swap(g_fontAsset.file);
    GLOG("SuelleGun: recursos D3D11 creados");
  }
  return ok;
}

void Push(ID3D11ShaderResourceView* srv, float x0, float y0, float x1, float y1, float u0, float v0, float u1,
          float v1, Color c) {
  if (!srv || g_verts.size() + 6 > kMaxVerts) return;
  if (g_cmds.empty() || g_cmds.back().srv != srv) g_cmds.push_back({srv, static_cast<UINT>(g_verts.size()), 0});
  x0 = g_offX + x0 * g_scale, x1 = g_offX + x1 * g_scale;
  y0 *= g_scale, y1 *= g_scale;
  const Vertex a{x0, y0, u0, v0, c.r, c.g, c.b, c.a}, b{x1, y0, u1, v0, c.r, c.g, c.b, c.a},
      d{x0, y1, u0, v1, c.r, c.g, c.b, c.a}, e{x1, y1, u1, v1, c.r, c.g, c.b, c.a};
  g_verts.insert(g_verts.end(), {a, b, d, b, e, d});
  g_cmds.back().count += 6;
}

constexpr float kFontBase = 44.0f;

uint32_t NextCp(const char*& s) {
  const auto c = static_cast<uint8_t>(*s++);
  if (c < 0x80) return c;
  int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
  uint32_t cp = c & (0x3F >> n);
  while (n-- && (*s & 0xC0) == 0x80) cp = cp << 6 | (*s++ & 0x3F);
  return cp;
}

const Glyph* CachedGlyph(uint32_t cp) {
  static std::unordered_map<uint32_t, const Glyph*> cache;
  auto it = cache.find(cp);
  if (it != cache.end()) return it->second;
  const Glyph* g = GameGlyph(cp);
  if (g && (g->x + g->w > g_texW[kFont] || g->y + g->h > g_texH[kFont])) g = nullptr;
  return cache[cp] = g;
}

// ---------------------------------------------------------------------------
// Present
// ---------------------------------------------------------------------------

using Present_t = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Present1_t = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
Present_t oPresent = nullptr;
Present1_t oPresent1 = nullptr;

// Las texturas se leen desde el primer cuadro: para entonces Lydie ya eligió su idioma.
void Frame(IDXGISwapChain* sc) {
  static std::atomic<bool> loading{false};
  if (!loading.exchange(true))
    if (HANDLE t = CreateThread(nullptr, 0, &LoadThread, nullptr, 0, nullptr)) CloseHandle(t);
  if (g_onFrame) g_onFrame(sc);
}

HRESULT STDMETHODCALLTYPE HkPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
  if (!(flags & DXGI_PRESENT_TEST)) Frame(sc);
  return oPresent(sc, sync, flags);
}

HRESULT STDMETHODCALLTYPE HkPresent1(IDXGISwapChain1* sc, UINT sync, UINT flags, const DXGI_PRESENT_PARAMETERS* p) {
  if (!(flags & DXGI_PRESENT_TEST)) Frame(sc);
  return oPresent1(sc, sync, flags, p);
}

bool Hook(void* target, void* detour, void** orig, const char* what) {
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st != MH_OK) GLOG("SuelleGun: no se pudo enganchar %s (%s)", what, MH_StatusToString(st));
  return st == MH_OK;
}

DWORD WINAPI HookThread(LPVOID) {
  wchar_t sys[MAX_PATH];
  GetSystemDirectoryW(sys, MAX_PATH);
  HMODULE d3d = LoadLibraryW((std::wstring(sys) + L"\\d3d11.dll").c_str());
  auto create = d3d ? reinterpret_cast<PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN>(
                          GetProcAddress(d3d, "D3D11CreateDeviceAndSwapChain"))
                    : nullptr;
  WNDCLASSEXW wc{sizeof wc};
  wc.lpfnWndProc = DefWindowProcW;
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.lpszClassName = L"SuelleGunDummy";
  RegisterClassExW(&wc);
  HWND w = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPED, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance,
                           nullptr);
  DXGI_SWAP_CHAIN_DESC sd{};
  sd.BufferCount = 1;
  sd.BufferDesc.Width = sd.BufferDesc.Height = 64;
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = w;
  sd.SampleDesc.Count = 1;
  sd.Windowed = TRUE;
  IDXGISwapChain* sc = nullptr;
  ID3D11Device* dev = nullptr;
  ID3D11DeviceContext* ctx = nullptr;
  const HRESULT hr = create && w ? create(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
                                          D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx)
                                 : E_FAIL;
  if (SUCCEEDED(hr) && sc) {
    void** vt = *reinterpret_cast<void***>(sc);
    const bool ok = Hook(vt[8], reinterpret_cast<void*>(&HkPresent), reinterpret_cast<void**>(&oPresent),
                         "IDXGISwapChain::Present");
    IDXGISwapChain1* sc1 = nullptr;
    if (SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain1), reinterpret_cast<void**>(&sc1))) && sc1) {
      void** vt1 = *reinterpret_cast<void***>(sc1);
      if (vt1[22] != vt[8])
        Hook(vt1[22], reinterpret_cast<void*>(&HkPresent1), reinterpret_cast<void**>(&oPresent1),
             "IDXGISwapChain1::Present1");
      sc1->Release();
    }
    GLOG("SuelleGun: Present %s", ok ? "enganchado" : "NO enganchado (no se verá el panel)");
  } else {
    GLOG("SuelleGun: no se pudo crear el swapchain de prueba (hr=0x%08lX)", hr);
  }
  if (ctx) ctx->Release();
  if (sc) sc->Release();
  if (dev) dev->Release();
  if (w) DestroyWindow(w);
  UnregisterClassW(wc.lpszClassName, wc.hInstance);
  return 0;
}

}  // namespace

void Init(LogFn log, const std::wstring& gameDir, FrameFn onFrame) {
  g_log = log;
  g_gameDir = gameDir;
  g_onFrame = onFrame;
  // Igual que el menú (src/loader/game.cpp).
  size_t n = 0;
  if (uint8_t* p = aob::FindUnique(
          "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 54 41 56 41 57 48 83 EC 20 "
          "44 8B FA 49 63 ?? 41 8B D0 41 8B ?? 48 8B ?? E8",
          &n);
      p && aob::FindIn(p, 0x140, "4C 6B ?? 1C"))
    g_getGlyph = reinterpret_cast<GetGlyph_t>(p);
  if (!g_getGlyph) GLOG("SuelleGun: no encontré la búsqueda de glifos (%zu coincidencias); sin textos", n);
}

void Start() {
  static std::atomic<bool> started{false};
  if (started.exchange(true)) return;
  if (HANDLE t = CreateThread(nullptr, 0, &HookThread, nullptr, 0, nullptr)) CloseHandle(t);
}

bool Ready() { return g_assetsReady.load() && !g_failed; }

bool Begin(IDXGISwapChain* sc) {
  if (g_failed || !g_assetsReady.load()) return false;
  ID3D11Device* dev = nullptr;
  if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&dev))) || !dev) return false;
  if (dev != g_dev) {
    if (g_dev) {
      GLOG("SuelleGun: el swapchain cambió de dispositivo; el panel se desactiva");
      dev->Release();
      g_failed = true;
      return false;
    }
    g_dev = dev;
    g_dev->GetImmediateContext(&g_ctx);
    if (!CreateDeviceObjects()) {
      g_failed = true;
      return false;
    }
  } else {
    dev->Release();
  }

  DXGI_SWAP_CHAIN_DESC desc{};
  sc->GetDesc(&desc);
  ID3D11Texture2D* bb = nullptr;
  if (FAILED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&bb))) || !bb) return false;
  const HRESULT hr = g_dev->CreateRenderTargetView(bb, nullptr, &g_rtv);
  bb->Release();
  if (FAILED(hr)) return false;
  g_bbW = static_cast<float>(desc.BufferDesc.Width);
  g_bbH = static_cast<float>(desc.BufferDesc.Height);
  g_scale = g_bbH / 720.0f;
  g_offX = (g_bbW - 1280.0f * g_scale) * 0.5f;
  g_verts.clear();
  g_cmds.clear();
  return true;
}

void End() {
  if (!g_rtv) return;
  if (!g_verts.empty()) {
    ID3DDeviceContextState* prev = nullptr;
    g_ctx1->SwapDeviceContextState(g_state, &prev);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(g_ctx->Map(g_vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
      std::memcpy(m.pData, g_verts.data(), g_verts.size() * sizeof(Vertex));
      g_ctx->Unmap(g_vb, 0);
    }
    const float xf[4] = {2.0f / g_bbW, 2.0f / g_bbH, 0, 0};
    if (SUCCEEDED(g_ctx->Map(g_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
      std::memcpy(m.pData, xf, sizeof xf);
      g_ctx->Unmap(g_cb, 0);
    }
    const D3D11_VIEWPORT vp{0, 0, g_bbW, g_bbH, 0, 1};
    g_ctx->RSSetViewports(1, &vp);
    g_ctx->RSSetState(g_raster);
    g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
    const float bf[4] = {};
    g_ctx->OMSetBlendState(g_blend, bf, 0xFFFFFFFF);
    g_ctx->OMSetDepthStencilState(g_depth, 0);
    const UINT stride = sizeof(Vertex), offset = 0;
    g_ctx->IASetVertexBuffers(0, 1, &g_vb, &stride, &offset);
    g_ctx->IASetInputLayout(g_layout);
    g_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_ctx->VSSetShader(g_vs, nullptr, 0);
    g_ctx->VSSetConstantBuffers(0, 1, &g_cb);
    g_ctx->PSSetShader(g_ps, nullptr, 0);
    g_ctx->PSSetSamplers(0, 1, &g_sampler);
    for (const Cmd& c : g_cmds) {
      g_ctx->PSSetShaderResources(0, 1, &c.srv);
      g_ctx->Draw(c.count, c.start);
    }
    // Que el estado propio no se quede con la vista del back buffer (si no,
    // ResizeBuffers del juego falla para siempre).
    g_ctx->OMSetRenderTargets(0, nullptr, nullptr);
    g_ctx1->SwapDeviceContextState(prev, nullptr);
    SafeRelease(prev);
  }
  SafeRelease(g_rtv);
}

float VirtualLeft() { return -g_offX / g_scale; }
float VirtualWidth() { return g_bbW / g_scale; }

void Quad(Tex t, Rect r, Rect uv, Color c) {
  const float tw = g_texW[t] ? g_texW[t] : 1, th = g_texH[t] ? g_texH[t] : 1;
  Push(g_srv[t], r.x, r.y, r.x + r.w, r.y + r.h, uv.x / tw, uv.y / th, (uv.x + uv.w) / tw, (uv.y + uv.h) / th, c);
}

void Beam(End2 a, End2 b, bool round) {
  ID3D11ShaderResourceView* srv = g_srv[kGlow];
  // En tramos: con uno solo, los dos triángulos estiran distinto la textura
  // cuando las puntas no miden lo mismo.
  constexpr int kParts = 16;
  if (!srv || g_verts.size() + 6 * kParts > kMaxVerts) return;
  const float dx = b.x - a.x, dy = b.y - a.y, len = std::hypot(dx, dy);
  if (len < 0.01f) return;
  const float nx = -dy / len, ny = dx / len;
  if (g_cmds.empty() || g_cmds.back().srv != srv) g_cmds.push_back({srv, static_cast<UINT>(g_verts.size()), 0});
  const auto at = [&](int i, float side) {
    const float k = static_cast<float>(i) / kParts, w = (a.width + (b.width - a.width) * k) / 2 * side;
    return Vertex{g_offX + (a.x + dx * k + nx * w) * g_scale, (a.y + dy * k + ny * w) * g_scale,
                  round ? k : 0.5f, 0.5f + side * 0.5f,
                  a.c.r + (b.c.r - a.c.r) * k, a.c.g + (b.c.g - a.c.g) * k,
                  a.c.b + (b.c.b - a.c.b) * k, a.c.a + (b.c.a - a.c.a) * k};
  };
  for (int i = 0; i < kParts; ++i) {
    const Vertex v0 = at(i, -1), v1 = at(i + 1, -1), v2 = at(i, 1), v3 = at(i + 1, 1);
    g_verts.insert(g_verts.end(), {v0, v1, v2, v1, v3, v2});
    g_cmds.back().count += 6;
  }
}

void Fill(Rect r, Color c) { Quad(kWhite, r, {0, 0, 1, 1}, c); }

float TextWidth(const char* s, float size) {
  if (!g_fontOk) return 0;
  const float k = size / kFontBase;
  float w = 0;
  while (*s) {
    const Glyph* g = CachedGlyph(NextCp(s));
    if (!g) g = CachedGlyph('?');
    if (g) w += g->advance * k;
  }
  return w;
}

float Text(const char* s, float x, float y, float size, Color c, int align) {
  if (!g_fontOk) return 0;
  const float w = TextWidth(s, size);
  if (align == 1) x -= w / 2;
  if (align == 2) x -= w;
  const float k = size / kFontBase;
  while (*s) {
    const Glyph* g = CachedGlyph(NextCp(s));
    if (!g) g = CachedGlyph('?');
    if (!g) continue;
    if (g->w > 3 && g->h > 3)
      Quad(kFont, {x + g->bearing * k, y + g->top * k, g->w * k, g->h * k},
           {static_cast<float>(g->x), static_cast<float>(g->y), static_cast<float>(g->w), static_cast<float>(g->h)},
           c);
    x += g->advance * k;
  }
  return w;
}

}  // namespace sg::gfx
