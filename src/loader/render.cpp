#include "render.h"

#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <wincodec.h>
#include <windows.h>

#include <atomic>
#include <cstring>
#include <deque>
#include <initializer_list>
#include <memory>
#include <unordered_map>
#include <vector>

#include "barrel.h"
#include "game.h"
#include "gamefiles.h"
#include "log.h"

namespace barrel::render {
namespace {

// ---------------------------------------------------------------------------
// Archivos del juego
// ---------------------------------------------------------------------------

struct Asset {
  std::vector<uint8_t> file;  // el g1t completo (las texturas apuntan aquí)
  gamefiles::Texture tex;
};
Asset g_assets[kTexCount];
std::atomic<bool> g_assetsReady{false};
std::atomic<bool> g_assetsStarted{false};
std::wstring g_gameDir;

// `a->file` ya trae el g1t leído.
bool UseTexture(const std::string& name, int index, Asset* a) {
  const auto texs = gamefiles::ParseG1t(a->file);
  if (index >= static_cast<int>(texs.size()) || texs[index].format == DXGI_FORMAT_UNKNOWN) {
    log::Write("menú: %s no trae la textura %d en un formato que conozca", name.c_str(), index);
    return false;
  }
  a->tex = texs[index];
  log::Write("menú: %s #%d: %ux%u formato DXGI %d", name.c_str(), index, a->tex.width, a->tex.height, a->tex.format);
  return true;
}

// La primera que exista de `names`.
bool LoadFirst(const std::vector<std::wstring>& paks, std::initializer_list<std::string> names, int index, Asset* a) {
  for (const auto& n : names) {
    if (gamefiles::ReadFromPaks(paks, n.c_str(), &a->file)) return UseTexture(n, index, a);
  }
  log::Write("menú: no encontré %s en los PAK", names.begin()->c_str());
  return false;
}

// Qué archivos usa el menú en cada juego. Los nombres dentro de los PAK no
// distinguen mayúsculas.
struct GameFiles {
  std::vector<const wchar_t*> paks;
  std::string res;     // carpeta del idioma ("Res_EN"; "" = la base)
  std::string window;  // ventanas: textura 0 y la de las barras de selección
  int highlightTex = 2;
  std::string system, notebook, library, font;
  std::string cursor = "\\Data\\x64\\ui\\mouse_cursor.g1t";
  const wchar_t* pakDir = L"Data\\";  // dentro de la carpeta del juego
  std::string fallback;             // otra carpeta de UI, si la del idioma no trae el archivo
};

GameFiles FilesFor(uint32_t gameId, const std::wstring& setting) {
  GameFiles f;
  if (gameId == BARREL_GAME_LYDIE) {
    // Sin [Lang] en Setting.ini: el idioma lo decide el exe al arrancar.
    const UINT screenH = GetPrivateProfileIntW(L"Graphics", L"ScreenHeight", 1080, setting.c_str());
    if (!game::ResDir(&f.res)) f.res = "Res_EN";
    f.paks = {L"PACK00D1", L"PACK00D2", L"PACK00D3", L"PACK00D4", L"PACK00A", L"PACK00B", L"PACK00C",
              L"PACK01", L"PACK02"};
    const std::string dir = f.res.empty() ? "\\Data\\x64\\" : "\\Data\\x64\\" + f.res + "\\";
    f.window = dir + "ui\\a19_window.g1t";
    f.highlightTex = 1;  // gen_a19_win02_hl
    f.system = dir + "ui\\a19_system.g1t";
    f.library = dir + "ui\\a19_library.g1t";
    f.notebook = "\\Data\\x64\\ui\\a19_bg_accessory.g1t";
    f.font = dir + "font\\" + (f.res.empty() && screenH <= 720 ? "mainfont_hd720_x64_0" : "mainfont_hd1080_x64_0") + ".g1t";
    return f;
  }
  if (gameId == BARREL_GAME_SOPHIE) {
    // Los PAK están junto al exe. El idioma es un sufijo de la carpeta:
    // ui (inglés), ui_JP (completa: las demás solo traen lo que cambia)...
    std::string suffix;
    if (game::ResDir(&f.res) && f.res.size() > 3) suffix = f.res.substr(3);  // "Res_SC" -> "_SC"
    f.res = "UI" + suffix;
    f.fallback = "UI_JP";
    f.pakDir = L"";
    f.paks = {L"PACK02_00", L"PACK02_01", L"PACK02_02", L"PACK02_03", L"PACK00_02", L"PACK00_01", L"PACK00_00",
              L"PACK01"};
    const std::string dir = "\\Data\\Win32\\" + f.res + "\\";
    f.window = dir + "a17_window.g1t";
    f.highlightTex = 0;  // gen_a17_win01_hl
    f.system = dir + "a17_system.g1t";
    f.library = dir + "a17_library.g1t";
    f.notebook = dir + "a17_bg02.g1t";
    f.cursor = dir + "mouse_cursor.g1t";
    // También trae MainFontHD720_0, con las letras en otro lugar, pero el exe
    // solo usa esta (su tabla de letras es de esta), hasta en 1280x720.
    f.font = "\\Data\\Win32\\Font" + suffix + "\\MainFontHD1080_0.g1t";
    return f;
  }
  // Firis: [Lang] Language es un índice a la tabla del exe {CMN, TC, EN, JP, KR, SC}.
  static const char* kRes[] = {"CMN", "TC", "EN", "JP", "KR", "SC"};
  const UINT lang = GetPrivateProfileIntW(L"Lang", L"Language", 2, setting.c_str());
  f.res = std::string("Res_") + (lang < 6 && lang != 0 && lang != 4 ? kRes[lang] : "EN");
  f.paks = {L"PACK02_00", L"PACK02_01", L"PACK02_02", L"PACK02_03", L"PACK01", L"PACK00_00",
            L"PACK00_01", L"PACK00_02", L"PACK00_03", L"PACK00_04", L"PACK03"};
  const std::string dir = "\\Data\\x64\\" + f.res + "\\";
  f.window = dir + "ui\\a18_window.g1t";
  f.system = dir + "ui\\a18_system.g1t";
  f.library = dir + "ui\\a18_library.g1t";
  f.notebook = dir + "ui\\a18_bg_accessory.g1t";
  // El exe no usa MainFontHD720_0 (trae las letras en otro lugar), ni en 1280x720.
  f.font = dir + "Font\\MainFontHD1080_0.g1t";
  return f;
}

std::vector<std::wstring> PaksOf(const GameFiles& f) {
  std::vector<std::wstring> paks;
  for (const wchar_t* p : f.paks) paks.push_back(g_gameDir + f.pakDir + p + L".PAK");
  return paks;
}

// Lo mismo sin la carpeta del idioma, o con `other` en su lugar (por si ese
// idioma no trae el archivo).
std::string WithoutRes(const std::string& name, const std::string& res, const std::string& other) {
  if (res.empty()) return name;
  const std::string part = "\\" + res + "\\";
  const size_t at = name.find(part);
  return at == std::string::npos ? name : name.substr(0, at) + (other.empty() ? "" : "\\" + other) + "\\" + name.substr(at + part.size());
}

DWORD WINAPI LoadThread(LPVOID) {
  const double t0 = log::NowMs();
  const GameFiles f = FilesFor(game::Id(), game::SettingIni());
  const std::vector<std::wstring> paks = PaksOf(f);
  auto load = [&](const std::string& name, int index, Asset* a) {
    return LoadFirst(paks, {name, WithoutRes(name, f.res, f.fallback)}, index, a);
  };

  bool ok = load(f.window, 0, &g_assets[kWindow0]);
  if (ok) {
    // La misma g1t trae la textura de las barras de selección: se reusa el buffer.
    g_assets[kWindow2].file = g_assets[kWindow0].file;
    const auto texs = gamefiles::ParseG1t(g_assets[kWindow2].file);
    ok = static_cast<int>(texs.size()) > f.highlightTex && texs[f.highlightTex].format != DXGI_FORMAT_UNKNOWN;
    if (ok) g_assets[kWindow2].tex = texs[f.highlightTex];
  }
  ok = ok && load(f.system, 0, &g_assets[kSystem]);
  ok = ok && load(f.notebook, 0, &g_assets[kNotebook]);
  ok = ok && load(f.library, 0, &g_assets[kLibrary]);
  ok = ok && load(f.font, 0, &g_assets[kFont]);
  ok = ok && load(f.cursor, 0, &g_assets[kCursor]);
  log::Write("menú: texturas del juego (%s) %s en %.0f ms", f.res.empty() ? "base" : f.res.c_str(),
             ok ? "listas" : "INCOMPLETAS", log::NowMs() - t0);
  g_assetsReady.store(ok);
  return 0;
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
  const HRESULT hr = compile(kShader, sizeof kShader - 1, "barrel", nullptr, nullptr, entry, target,
                            D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &err);
  if (FAILED(hr))
    log::Write("menú: error al compilar el shader %s: %s", entry,
               err ? static_cast<const char*>(err->GetBufferPointer()) : "?");
  SafeRelease(err);
  return code;
}

bool CreateTexture(Tex t, const gamefiles::Texture& src) {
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
  if (FAILED(hr)) log::Write("menú: no se pudo crear la textura %d (hr=0x%08lX)", t, hr);
  return SUCCEEDED(hr);
}

bool CreateDeviceObjects() {
  ID3D11Device1* dev1 = nullptr;
  if (FAILED(g_dev->QueryInterface(__uuidof(ID3D11Device1), reinterpret_cast<void**>(&dev1))) ||
      FAILED(g_ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&g_ctx1)))) {
    log::Write("menú: el dispositivo no es D3D11.1; no se puede dibujar sin tocar el estado del juego");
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
    log::Write("menú: CreateDeviceContextState falló (hr=0x%08lX)", hr);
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
  for (int t = 0; t < kWhite && ok; ++t) ok = CreateTexture(static_cast<Tex>(t), g_assets[t].tex);
  static const uint32_t white = 0xFFFFFFFF;
  gamefiles::Texture w;
  w.format = DXGI_FORMAT_R8G8B8A8_UNORM;
  w.width = w.height = 1;
  w.data = reinterpret_cast<const uint8_t*>(&white);
  w.pitch = 4;
  ok = ok && CreateTexture(kWhite, w);
  if (ok) {
    // Ya en la GPU: se liberan los archivos.
    for (auto& a : g_assets) std::vector<uint8_t>().swap(a.file);
    log::Write("menú: recursos D3D11 creados (nivel 0x%X)", fl);
  }
  return ok;
}

void Push(ID3D11ShaderResourceView* srv, float x0, float y0, float x1, float y1, float u0, float v0, float u1,
          float v1, Color c) {
  if (!srv || g_verts.size() + 6 > kMaxVerts) return;
  if (g_cmds.empty() || g_cmds.back().srv != srv)
    g_cmds.push_back({srv, static_cast<UINT>(g_verts.size()), 0});
  // Virtual -> píxeles.
  x0 = g_offX + x0 * g_scale, x1 = g_offX + x1 * g_scale;
  y0 *= g_scale, y1 *= g_scale;
  const Vertex a{x0, y0, u0, v0, c.r, c.g, c.b, c.a}, b{x1, y0, u1, v0, c.r, c.g, c.b, c.a},
      d{x0, y1, u0, v1, c.r, c.g, c.b, c.a}, e{x1, y1, u1, v1, c.r, c.g, c.b, c.a};
  g_verts.insert(g_verts.end(), {a, b, d, b, e, d});
  g_cmds.back().count += 6;
}

// Fuente: unidades virtuales por píxel del glifo con font_size = 1.
// Las letras de MainFontHD1080 miden ~44 px de alto de línea.
constexpr float kFontBase = 44.0f;

uint32_t NextCp(const char*& s) {
  const auto c = static_cast<uint8_t>(*s++);
  if (c < 0x80) return c;
  int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
  uint32_t cp = c & (0x3F >> n);
  while (n-- && (*s & 0xC0) == 0x80) cp = cp << 6 | (*s++ & 0x3F);
  return cp;
}

const game::Glyph* Glyph(uint32_t cp) {
  static std::unordered_map<uint32_t, const game::Glyph*> cache;
  auto it = cache.find(cp);
  if (it != cache.end()) return it->second;
  const game::Glyph* g = game::GetGlyph(cp);
  if (g && (g->x + g->w > g_texW[kFont] || g->y + g->h > g_texH[kFont])) g = nullptr;
  return cache[cp] = g;
}

// ---------------------------------------------------------------------------
// Imágenes del disco (vistas previas de los mods): PNG/JPG con WIC, en un
// hilo; la textura se crea en el hilo de render. Si el archivo cambia, se
// vuelve a leer (se puede editar la imagen con el juego abierto).
// ---------------------------------------------------------------------------

struct Img {
  std::wstring path;
  std::string game;                 // en vez de path: ruta dentro de los PAK
  std::vector<uint8_t> file;        // el g1t de `game`; `tex` apunta aquí
  gamefiles::Texture tex;
  ULONGLONG used = 0;               // `game`: cuándo se pidió por última vez
  ULONGLONG nextCheck = 0;
  FILETIME stamp{};                 // última versión leída (o en lectura)
  std::atomic<int> state{0};        // 0 nada, 1 leyendo, 2 listo para subir
  std::vector<uint8_t> rgba;        // lo deja el hilo; lo sube el render
  uint32_t w = 0, h = 0;
  ID3D11ShaderResourceView* srv = nullptr;
  float srvW = 0, srvH = 0;
};
std::deque<std::unique_ptr<Img>> g_imgs;  // solo el hilo de render agrega

DWORD WINAPI DecodeThread(LPVOID p) {
  Img* img = static_cast<Img*>(p);
  const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  IWICImagingFactory* f = nullptr;
  IWICBitmapDecoder* dec = nullptr;
  IWICBitmapFrameDecode* frame = nullptr;
  IWICFormatConverter* conv = nullptr;
  UINT w = 0, h = 0;
  bool ok = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) &&
            SUCCEEDED(f->CreateDecoderFromFilename(img->path.c_str(), nullptr, GENERIC_READ,
                                                   WICDecodeMetadataCacheOnDemand, &dec)) &&
            SUCCEEDED(dec->GetFrame(0, &frame)) && SUCCEEDED(f->CreateFormatConverter(&conv)) &&
            SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0,
                                       WICBitmapPaletteTypeCustom)) &&
            SUCCEEDED(conv->GetSize(&w, &h)) && w && h && w <= 4096 && h <= 4096;
  std::vector<uint8_t> px;
  if (ok) {
    px.resize(size_t{w} * h * 4);
    ok = SUCCEEDED(conv->CopyPixels(nullptr, w * 4, static_cast<UINT>(px.size()), px.data()));
  }
  SafeRelease(conv);
  SafeRelease(frame);
  SafeRelease(dec);
  SafeRelease(f);
  if (SUCCEEDED(co)) CoUninitialize();
  if (ok) {
    img->rgba.swap(px);
    img->w = w;
    img->h = h;
    log::Write("menú: vista previa %ls (%ux%u)", img->path.c_str(), w, h);
  } else {
    img->rgba.clear();
    img->w = img->h = 0;
    log::Write("menú: no pude leer la vista previa %ls (¿PNG/JPG de hasta 4096 px?)", img->path.c_str());
  }
  img->state.store(2);
  return 0;
}

DWORD WINAPI GameImageThread(LPVOID p) {
  Img* img = static_cast<Img*>(p);
  img->tex = {};
  if (gamefiles::ReadFromPaks(PaksOf(FilesFor(game::Id(), game::SettingIni())), img->game.c_str(), &img->file)) {
    const auto texs = gamefiles::ParseG1t(img->file);
    if (!texs.empty()) img->tex = texs[0];
  }
  if (img->tex.format == DXGI_FORMAT_UNKNOWN) log::Write("menú: no pude leer la imagen %s", img->game.c_str());
  img->state.store(2);
  return 0;
}

// Sube una vez lo que el hilo leyó del PAK. No cambia mientras el juego vive.
void RefreshGame(Img& img) {
  if (img.state.load() != 2) return;
  if (img.tex.format != DXGI_FORMAT_UNKNOWN && g_dev) {
    D3D11_TEXTURE2D_DESC d{};
    d.Width = img.tex.width;
    d.Height = img.tex.height;
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.Format = img.tex.format;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_IMMUTABLE;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA init{img.tex.data, img.tex.pitch, 0};
    ID3D11Texture2D* tex = nullptr;
    if (SUCCEEDED(g_dev->CreateTexture2D(&d, &init, &tex)) &&
        SUCCEEDED(g_dev->CreateShaderResourceView(tex, nullptr, &img.srv))) {
      img.srvW = static_cast<float>(d.Width);
      img.srvH = static_cast<float>(d.Height);
    }
    SafeRelease(tex);
  }
  std::vector<uint8_t>().swap(img.file);
  img.state.store(0);
}

// Revisa si el archivo cambió (cada segundo) y sube lo que el hilo ya leyó.
void Refresh(Img& img) {
  if (!img.game.empty()) return RefreshGame(img);
  if (img.state.load() == 2) {
    SafeRelease(img.srv);
    img.srvW = img.srvH = 0;
    if (!img.rgba.empty() && g_dev) {
      D3D11_TEXTURE2D_DESC d{};
      d.Width = img.w;
      d.Height = img.h;
      d.MipLevels = 1;
      d.ArraySize = 1;
      d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
      d.SampleDesc.Count = 1;
      d.Usage = D3D11_USAGE_IMMUTABLE;
      d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
      const D3D11_SUBRESOURCE_DATA init{img.rgba.data(), img.w * 4, 0};
      ID3D11Texture2D* tex = nullptr;
      if (SUCCEEDED(g_dev->CreateTexture2D(&d, &init, &tex)) &&
          SUCCEEDED(g_dev->CreateShaderResourceView(tex, nullptr, &img.srv))) {
        img.srvW = static_cast<float>(img.w);
        img.srvH = static_cast<float>(img.h);
      }
      SafeRelease(tex);
    }
    std::vector<uint8_t>().swap(img.rgba);
    img.state.store(0);
  }
  const ULONGLONG now = GetTickCount64();
  if (img.state.load() != 0 || now < img.nextCheck) return;
  img.nextCheck = now + 1000;
  WIN32_FILE_ATTRIBUTE_DATA fa{};
  if (!GetFileAttributesExW(img.path.c_str(), GetFileExInfoStandard, &fa)) {
    if (img.srv) log::Write("menú: ya no está %ls", img.path.c_str());
    SafeRelease(img.srv);
    img.srvW = img.srvH = 0;
    img.stamp = {};
    return;
  }
  if (CompareFileTime(&fa.ftLastWriteTime, &img.stamp) == 0) return;
  img.stamp = fa.ftLastWriteTime;
  img.state.store(1);
  if (HANDLE t = CreateThread(nullptr, 0, &DecodeThread, &img, 0, nullptr)) CloseHandle(t);
  else img.state.store(0);
}

}  // namespace

int ImageFor(const std::wstring& path) {
  for (size_t i = 0; i < g_imgs.size(); ++i)
    if (_wcsicmp(g_imgs[i]->path.c_str(), path.c_str()) == 0) return static_cast<int>(i);
  auto img = std::make_unique<Img>();
  img->path = path;
  g_imgs.push_back(std::move(img));
  return static_cast<int>(g_imgs.size() - 1);
}

int GameImageFor(const std::string& name) {
  constexpr size_t kKeep = 24;  // las imágenes que se quedan en memoria
  static ULONGLONG clock = 0;
  size_t have = 0;
  int oldest = -1;
  for (size_t i = 0; i < g_imgs.size(); ++i) {
    Img& img = *g_imgs[i];
    if (img.game.empty()) continue;
    if (img.game == name) {
      img.used = ++clock;
      return static_cast<int>(i);
    }
    ++have;
    if (img.state.load() == 0 && (oldest < 0 || img.used < g_imgs[oldest]->used)) oldest = static_cast<int>(i);
  }
  if (have < kKeep || oldest < 0) {
    g_imgs.push_back(std::make_unique<Img>());
    oldest = static_cast<int>(g_imgs.size() - 1);
  }
  Img& img = *g_imgs[oldest];
  SafeRelease(img.srv);
  img.srvW = img.srvH = 0;
  img.game = name;
  img.used = ++clock;
  img.state.store(1);
  if (HANDLE t = CreateThread(nullptr, 0, &GameImageThread, &img, 0, nullptr)) CloseHandle(t);
  else img.state.store(0);
  return oldest;
}

bool ImageSize(int id, float* w, float* h) {
  if (id < 0 || id >= static_cast<int>(g_imgs.size())) return false;
  Img& img = *g_imgs[id];
  Refresh(img);
  if (!img.srv) return false;
  *w = img.srvW;
  *h = img.srvH;
  return true;
}

void Image(int id, Rect r, Color c, float uvW, float uvH) {
  if (id < 0 || id >= static_cast<int>(g_imgs.size())) return;
  const Img& img = *g_imgs[id];
  Push(img.srv, r.x, r.y, r.x + r.w, r.y + r.h, 0, 0, uvW > 0 ? uvW / img.srvW : 1, uvH > 0 ? uvH / img.srvH : 1, c);
}

void ImagePart(int id, Rect r, Rect s) {
  if (id < 0 || id >= static_cast<int>(g_imgs.size())) return;
  const Img& img = *g_imgs[id];
  if (!img.srv) return;
  Push(img.srv, r.x, r.y, r.x + r.w, r.y + r.h, s.x / img.srvW, s.y / img.srvH, (s.x + s.w) / img.srvW,
       (s.y + s.h) / img.srvH, kWhiteColor);
}

void LoadAssetsAsync(const std::wstring& gameDir) {
  if (g_assetsStarted.exchange(true)) return;
  g_gameDir = gameDir;
  if (HANDLE t = CreateThread(nullptr, 0, &LoadThread, nullptr, 0, nullptr)) CloseHandle(t);
}

bool AssetsReady() { return g_assetsReady.load(); }

bool Begin(IDXGISwapChain* sc) {
  if (g_failed || !g_assetsReady.load()) return false;
  ID3D11Device* dev = nullptr;
  if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&dev))) || !dev) return false;
  if (dev != g_dev) {
    if (g_dev) {  // otro dispositivo (no debería pasar): empezar de cero
      log::Write("menú: el swapchain cambió de dispositivo; el menú se desactiva");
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
    // g_cb es DYNAMIC: UpdateSubresource no sirve con él (lo deja en ceros y
    // todo se dibuja en un punto).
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

    // El estado propio (g_state) guarda lo que tenga puesto aunque esté
    // inactivo: si se queda con la vista del back buffer, esa vista no muere
    // y ResizeBuffers del juego falla para siempre (no se puede cambiar de
    // resolución ni de tamaño de ventana después de abrir el menú).
    g_ctx->OMSetRenderTargets(0, nullptr, nullptr);
    g_ctx1->SwapDeviceContextState(prev, nullptr);
    SafeRelease(prev);
  }
  SafeRelease(g_rtv);
}

float Scale() { return g_scale; }
float VirtualLeft() { return -g_offX / g_scale; }
float VirtualWidth() { return g_bbW / g_scale; }
void ToVirtual(float px, float py, float* vx, float* vy) {
  *vx = (px - g_offX) / g_scale;
  *vy = py / g_scale;
}

void Quad(Tex t, Rect r, Rect uv, Color c) {
  const float tw = g_texW[t] ? g_texW[t] : 1, th = g_texH[t] ? g_texH[t] : 1;
  Push(g_srv[t], r.x, r.y, r.x + r.w, r.y + r.h, uv.x / tw, uv.y / th, (uv.x + uv.w) / tw, (uv.y + uv.h) / th, c);
}

void QuadTurned(Tex t, Rect r, Rect uv, Color c) {
  const size_t at = g_verts.size();
  Quad(t, r, uv, c);
  if (g_verts.size() != at + 6) return;
  // Vértices: a(0,0) b(1,0) d(0,1) | b e(1,1) d. Cada esquina toma la textura
  // de la siguiente en contra del reloj.
  const Vertex a = g_verts[at], b = g_verts[at + 1], d = g_verts[at + 2], e = g_verts[at + 4];
  auto put = [&](size_t i, const Vertex& from) {
    g_verts[at + i].u = from.u;
    g_verts[at + i].v = from.v;
  };
  put(0, d);
  put(1, a), put(3, a);
  put(2, e), put(5, e);
  put(4, b);
}

void Fill(Rect r, Color c) { Quad(kWhite, r, {0, 0, 1, 1}, c); }

void NineSlice(Tex t, Rect r, Rect uv, float l, float tp, float rt, float b, Color c) {
  // Márgenes de la textura (1080p) a unidades virtuales (720p).
  const float k = 720.0f / 1080.0f;
  float dl = l * k, dt = tp * k, dr = rt * k, db = b * k;
  if (dl + dr > r.w) dl = dr = r.w / 2;
  if (dt + db > r.h) dt = db = r.h / 2;
  const float xs[4] = {r.x, r.x + dl, r.x + r.w - dr, r.x + r.w};
  const float ys[4] = {r.y, r.y + dt, r.y + r.h - db, r.y + r.h};
  const float us[4] = {uv.x, uv.x + l, uv.x + uv.w - rt, uv.x + uv.w};
  const float vs[4] = {uv.y, uv.y + tp, uv.y + uv.h - b, uv.y + uv.h};
  for (int j = 0; j < 3; ++j)
    for (int i = 0; i < 3; ++i)
      if (xs[i + 1] > xs[i] && ys[j + 1] > ys[j])
        Quad(t, {xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j]},
             {us[i], vs[j], us[i + 1] - us[i], vs[j + 1] - vs[j]}, c);
}

// Iconos dentro del texto (BarrelAPI::SetTextIcons): sin teñir y, si un
// plugin dio otra textura del mismo tamaño que la fuente, sacados de ahí.
std::atomic<uint32_t> g_iconFirst{0}, g_iconCount{0};
std::atomic<ID3D11ShaderResourceView*> g_iconView{nullptr};
ID3D11ShaderResourceView* g_iconChecked = nullptr;  // solo en el hilo de render
bool g_iconViewOk = false;

bool SameSizeAsFont(ID3D11ShaderResourceView* v) {
  ID3D11Resource* res = nullptr;
  v->GetResource(&res);
  if (!res) return false;
  ID3D11Texture2D* tex = nullptr;
  bool ok = false;
  if (SUCCEEDED(res->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&tex))) && tex) {
    D3D11_TEXTURE2D_DESC d{};
    tex->GetDesc(&d);
    ID3D11Device* dev = nullptr;
    tex->GetDevice(&dev);
    ok = dev == g_dev && static_cast<float>(d.Width) == g_texW[kFont] && static_cast<float>(d.Height) == g_texH[kFont];
    if (dev) dev->Release();
    tex->Release();
  }
  res->Release();
  return ok;
}

ID3D11ShaderResourceView* IconView() {
  ID3D11ShaderResourceView* v = g_iconView.load(std::memory_order_acquire);
  if (!v) return g_srv[kFont];
  if (v != g_iconChecked) {
    g_iconChecked = v;
    g_iconViewOk = SameSizeAsFont(v);
    log::Write("menú: iconos del texto %s", g_iconViewOk ? "con la textura del plugin" : "con la fuente del loader (la del plugin no es del mismo tamaño)");
  }
  return g_iconViewOk ? v : g_srv[kFont];
}

float TextWidth(const char* s, float size) {
  const float k = size / kFontBase;
  float w = 0;
  while (*s) {
    const game::Glyph* g = Glyph(NextCp(s));
    if (!g) g = Glyph('?');
    if (g) w += g->advance * k;
  }
  return w;
}

float Text(const char* s, float x, float y, float size, Color c, int align) {
  const float w = TextWidth(s, size);
  if (align == 1) x -= w / 2;
  if (align == 2) x -= w;
  const float k = size / kFontBase;
  const uint32_t iconFirst = g_iconFirst.load(std::memory_order_relaxed);
  const uint32_t iconCount = g_iconCount.load(std::memory_order_relaxed);
  while (*s) {
    const uint32_t cp = NextCp(s);
    const game::Glyph* g = Glyph(cp);
    if (!g) g = Glyph('?');
    if (!g) continue;
    if (g->w > 3 && g->h > 3) {
      const Rect dst{x + g->bearing * k, y + g->top * k, g->w * k, g->h * k};
      if (cp - iconFirst < iconCount) {
        const float tw = g_texW[kFont] ? g_texW[kFont] : 1, th = g_texH[kFont] ? g_texH[kFont] : 1;
        Push(IconView(), dst.x, dst.y, dst.x + dst.w, dst.y + dst.h, g->x / tw, g->y / th, (g->x + g->w) / tw,
             (g->y + g->h) / th, {1, 1, 1, c.a});
      } else {
        Quad(kFont, dst,
             {static_cast<float>(g->x), static_cast<float>(g->y), static_cast<float>(g->w),
              static_cast<float>(g->h)},
             c);
      }
    }
    x += g->advance * k;
  }
  return w;
}

void SetTextIcons(uint32_t firstCp, uint32_t count, void* fontView) {
  g_iconCount.store(0, std::memory_order_relaxed);
  g_iconFirst.store(firstCp, std::memory_order_relaxed);
  g_iconView.store(static_cast<ID3D11ShaderResourceView*>(fontView), std::memory_order_release);
  g_iconCount.store(count, std::memory_order_relaxed);
}

}  // namespace barrel::render
