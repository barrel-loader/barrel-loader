// Formatos (documentados por gust_tools de VitaSmith; esta es una lectura
// propia, mínima):
//
// PAK "A18" (64 bits): cabecera {version=0x20000, nFiles, headerSize=16, flags},
// luego nFiles entradas de 168 bytes {name[128], size, key[20], offset u64,
// flags u64}. En Sophie (A17) offset y flags son de 32 bits: 160 bytes por
// entrada. Los datos empiezan después de la tabla. Si la clave no es cero,
// el nombre y los datos van con XOR de la clave (byte i ^= key[i % 20]).
//
// g1t: cabecera {magic "GT1G", version, totalSize, headerSize, nTextures,
// platform, extraSize}, nTextures flags globales, y en headerSize una tabla de
// offsets (relativos a headerSize). Cada textura: 8 bytes {mips:4|zmips:4,
// tipo, dy:4|dx:4, flags[5]} y, si trae datos extra, un bloque cuyo primer
// u32 es su tamaño (puede traer el ancho/alto reales).
#include "gamefiles.h"

#include <windows.h>

#include <cstddef>
#include <cstring>

namespace barrel::gamefiles {
namespace {

#pragma pack(push, 1)
struct PakHeader {
  uint32_t version, nFiles, headerSize, flags;
};
struct PakEntry {
  char name[128];
  uint32_t size;
  uint8_t key[20];
  uint64_t offset;
  uint64_t flags;
};
#pragma pack(pop)
static_assert(sizeof(PakEntry) == 168);
constexpr size_t kEntry32 = 160;  // offset y flags de 32 bits

void Xor(uint8_t* p, size_t n, const uint8_t* key) {
  for (size_t i = 0; i < n; ++i) p[i] ^= key[i % 20];
}

// La entrada `i` de una tabla con entradas de `stride` bytes, ya descifrada.
PakEntry Entry(const std::vector<uint8_t>& table, size_t i, size_t stride, uint32_t flags, bool* enc) {
  static const uint8_t zero[20] = {};
  PakEntry e{};
  const uint8_t* p = &table[i * stride];
  std::memcpy(&e, p, stride == kEntry32 ? offsetof(PakEntry, offset) : sizeof e);
  if (stride == kEntry32) {
    uint32_t off = 0;
    std::memcpy(&off, p + offsetof(PakEntry, offset), 4);
    e.offset = off;
  }
  *enc = (flags & 0x10) || std::memcmp(e.key, zero, 20) != 0;
  if (*enc) Xor(reinterpret_cast<uint8_t*>(e.name), sizeof e.name, e.key);
  e.name[sizeof e.name - 1] = 0;
  return e;
}

// Los nombres son rutas ("\Data\..."); con el tamaño equivocado la segunda
// entrada sale revuelta.
bool LooksLikePath(const char* s) {
  if (*s != '\\') return false;
  size_t n = 0;
  for (; s[n]; ++n)
    if (static_cast<uint8_t>(s[n]) < 0x20) return false;
  return n > 4;
}

bool ReadAt(HANDLE f, uint64_t off, void* dst, DWORD n) {
  LARGE_INTEGER li;
  li.QuadPart = static_cast<LONGLONG>(off);
  DWORD got = 0;
  return SetFilePointerEx(f, li, nullptr, FILE_BEGIN) && ReadFile(f, dst, n, &got, nullptr) && got == n;
}

bool ReadFromPak(const std::wstring& pak, const char* name, std::vector<uint8_t>* out) {
  HANDLE f = CreateFileW(pak.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                         OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (f == INVALID_HANDLE_VALUE) return false;
  bool ok = false;
  PakHeader h{};
  if (ReadAt(f, 0, &h, sizeof h) && h.version == 0x20000 && h.headerSize == sizeof h && h.nFiles && h.nFiles <= 65536) {
    std::vector<uint8_t> table(h.nFiles * kEntry32);
    if (ReadAt(f, sizeof h, table.data(), static_cast<DWORD>(table.size()))) {
      size_t stride = sizeof(PakEntry);
      bool enc = false;
      if (h.nFiles >= 3 && !LooksLikePath(Entry(table, 1, sizeof(PakEntry), h.flags, &enc).name) &&
          LooksLikePath(Entry(table, 1, kEntry32, h.flags, &enc).name))
        stride = kEntry32;
      if (stride != kEntry32) {
        table.resize(h.nFiles * stride);
        if (!ReadAt(f, sizeof h, table.data(), static_cast<DWORD>(table.size()))) table.clear();
      }
      const uint64_t dataStart = sizeof h + static_cast<uint64_t>(h.nFiles) * stride;
      for (size_t i = 0; i < table.size() / stride; ++i) {
        const PakEntry x = Entry(table, i, stride, h.flags, &enc);
        if (_stricmp(x.name, name) != 0) continue;
        out->resize(x.size);
        if (ReadAt(f, dataStart + x.offset, out->data(), x.size)) {
          if (enc) Xor(out->data(), out->size(), x.key);
          ok = true;
        }
        break;
      }
    }
  }
  CloseHandle(f);
  return ok;
}

uint32_t U32(const std::vector<uint8_t>& b, size_t at) {
  uint32_t v = 0;
  if (at + 4 <= b.size()) std::memcpy(&v, &b[at], 4);
  return v;
}

}  // namespace

bool ReadFromPaks(const std::vector<std::wstring>& paks, const char* name, std::vector<uint8_t>* out) {
  for (const auto& p : paks)
    if (ReadFromPak(p, name, out)) return true;
  return false;
}

std::vector<Texture> ParseG1t(const std::vector<uint8_t>& b) {
  std::vector<Texture> res;
  if (b.size() < 28 || std::memcmp(b.data(), "GT1G", 4) != 0) return res;
  const uint32_t headerSize = U32(b, 12), n = U32(b, 16);
  if (n == 0 || n > 256 || headerSize + n * 4 > b.size()) return res;
  for (uint32_t i = 0; i < n; ++i) {
    Texture t;
    const size_t start = headerSize + U32(b, headerSize + 4 * i);
    const size_t end = i + 1 < n ? headerSize + U32(b, headerSize + 4 * (i + 1)) : b.size();
    if (start + 8 > b.size() || end > b.size() || end <= start) {
      res.push_back(t);
      continue;
    }
    const uint8_t* th = &b[start];
    const uint8_t type = th[1];
    t.width = 1u << (th[2] & 0x0F);
    t.height = 1u << (th[2] >> 4);
    // Bit "datos extra": nibble alto del último byte de flags (se guardan con
    // los nibbles volteados).
    size_t pos = start + 8;
    if (th[7] & 0x10) {
      const uint32_t extra = U32(b, pos);
      if (extra >= 0x10) t.width = U32(b, pos + 0x0C);
      if (extra >= 0x14) t.height = U32(b, pos + 0x10);
      if (extra == 0x0C || extra == 0x10 || extra == 0x14) pos += extra;
    }
    uint32_t bpb = 0;  // bytes por bloque de 4x4 (BC) o por píxel
    bool bc = true;
    switch (type) {
      case 0x06: case 0x59: t.format = DXGI_FORMAT_BC1_UNORM; bpb = 8; break;
      case 0x07: case 0x5A: t.format = DXGI_FORMAT_BC2_UNORM; bpb = 16; break;
      case 0x08: case 0x5B: t.format = DXGI_FORMAT_BC3_UNORM; bpb = 16; break;
      case 0x5F: t.format = DXGI_FORMAT_BC7_UNORM; bpb = 16; break;
      case 0x01: t.format = DXGI_FORMAT_R8G8B8A8_UNORM; bpb = 4; bc = false; break;
      default: break;
    }
    if (t.format != DXGI_FORMAT_UNKNOWN) {
      const uint32_t bw = bc ? (t.width + 3) / 4 : t.width, bh = bc ? (t.height + 3) / 4 : t.height;
      t.pitch = bw * bpb;
      t.size = static_cast<size_t>(t.pitch) * bh;
      if (pos + t.size <= end) {
        t.data = &b[pos];
      } else {
        t.format = DXGI_FORMAT_UNKNOWN;
      }
    }
    res.push_back(t);
  }
  return res;
}

}  // namespace barrel::gamefiles
