// NoManualLink — controla el "Show Manual" del menú principal (SELECT en el
// mando, M en el teclado).
//
// Cómo lo hace el juego:
//   El menú principal (MainMenuStateMenu) revisa cada cuadro la acción
//   "Show Manual" con IsTriggered(botón 10, 1, 0x40007A). 0x40007A es a la vez
//   el id de la acción y el del texto "Show Manual" (str_menu_define.xml). Esa
//   misma llamada es la que pone el texto en la barra de botones de abajo: el
//   juego guarda, por botón, la etiqueta de la última acción que se revisó, y
//   la tabla se limpia cada cuadro. Si nadie revisa la acción, no sale.
//
//   Al apretarla se empuja el estado 0x18, MainMenuStateManualOffline: una
//   pantalla (uil_a18_menu_manual.xml) con el texto, el QR y la URL, y al
//   final de su Enter llama a OpenManual(). OpenManual arma la URL según el
//   idioma (koeitecmoamerica para inglés) y llama a ShellExecuteExA, que abre
//   el navegador. El otro estado, MainMenuStateManualOnline (0x17), solo
//   llama a OpenManual y se cierra solo; en PC no lo usa nadie.
//
// Qué hace el plugin (nunca toca la partida):
//   - Hidden: IsTriggered contesta "no" para esa acción sin llamar al
//     original, así que no se registra la etiqueta (sale de la barra) y
//     SELECT/M no hace nada en el menú. OpenManual tampoco hace nada, por si
//     acaso.
//   - QROnly: el botón funciona y sale la pantalla del QR, pero OpenManual
//     regresa sin abrir el navegador.
//   - Vanilla: todo pasa directo al juego.
//
// Atelier Lydie & Suelle hace lo mismo con otros números (acción 0x4000A3,
// estado 0x17) y OpenManual es igual. Ahí la revisión de botones no se
// engancha: TwinFollow ya la engancha y la busca por sus primeros bytes, que
// un gancho nuestro taparía. En su lugar se cambia el destino de esa única
// llamada del menú, con un salto propio cerca del exe.
//
// Atelier Sophie también lo trae, pero ahí la revisión de botones recibe el
// texto ("Show Manual" o el japonés) en lugar de un número. Se redirige solo
// esa llamada, como en Lydie, y se busca por datos y no por bytes de código:
// las clases del menú (RTTI), el texto y la importación de ShellExecuteExA
// (ver FindSophie).
//
// Todo se busca con patrones AOB y se valida; si algo no cuadra, no se
// aplica nada y el juego queda como siempre.
#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

#include "aob.h"
#include "barrel.h"

namespace {

const BarrelAPI* g_api = nullptr;

#define LOG(...) g_api->Log(__VA_ARGS__)

enum Mode : int32_t { kHidden = 0, kQROnly = 1, kVanilla = 2 };
const char* const kModeLabels[] = {"Hidden", "QR only", "Vanilla"};
const wchar_t* const kModeValues[] = {L"Hidden", L"QROnly", L"Vanilla"};

std::atomic<int32_t> g_mode{kHidden};

// --- OpenManual() ------------------------------------------------------------
using OpenManual_t = void (*)();
OpenManual_t g_origOpenManual = nullptr;
std::atomic<int> g_blockedOpen{0};

void HookOpenManual() {
  if (g_mode.load(std::memory_order_relaxed) != kVanilla) {
    const int n = g_blockedOpen.fetch_add(1, std::memory_order_relaxed) + 1;
    if (n <= 5 || n % 50 == 0) LOG("NoManualLink: no se abre el navegador con el manual (van %d)", n);
    return;
  }
  LOG("NoManualLink: Vanilla, el juego abre el manual en el navegador");
  g_origOpenManual();
}

// --- IsTriggered(botón, modo, acción) -----------------------------------------
// La revisión de botones con caché por botón que usan los menús. Solo se
// filtra la acción "Show Manual"; todo lo demás pasa directo.
using IsTriggered_t = bool (*)(int32_t button, int32_t mode, uint32_t action);
IsTriggered_t g_origIsTriggered = nullptr;
uint32_t g_manualAction = 0;
std::atomic<bool> g_loggedHidden{false};

bool HookIsTriggered(int32_t button, int32_t mode, uint32_t action) {
  if (action == g_manualAction && g_mode.load(std::memory_order_relaxed) == kHidden) {
    if (!g_loggedHidden.exchange(true, std::memory_order_relaxed))
      LOG("NoManualLink: \"Show Manual\" quitado del menú (botón %d)", button);
    return false;
  }
  return g_origIsTriggered(button, mode, action);
}

// Lydie & Suelle y Sophie: solo la llamada del menú llega aquí. Los dos últimos
// argumentos se pasan enteros (64 bits): en Sophie el tercero es un puntero al
// texto. El original se llama en su dirección, con los ganchos que otros
// plugins le hayan puesto.
using MenuCheck_t = bool (*)(int32_t button, int32_t mode, uintptr_t action, uintptr_t flag);
MenuCheck_t g_menuCheck = nullptr;

bool HookMenuCheck(int32_t button, int32_t mode, uintptr_t action, uintptr_t flag) {
  if (g_mode.load(std::memory_order_relaxed) == kHidden) {
    if (!g_loggedHidden.exchange(true, std::memory_order_relaxed))
      LOG("NoManualLink: \"Show Manual\" quitado del menú (botón %d)", button);
    return false;
  }
  return g_menuCheck(button, mode, action, flag);
}

void OnMode(int32_t value, void*) {
  if (value < kHidden || value > kVanilla) return;
  g_mode.store(value, std::memory_order_relaxed);
  g_loggedHidden.store(false, std::memory_order_relaxed);
  LOG("NoManualLink: Mode=%ls", kModeValues[value]);
}

// --- patrones ----------------------------------------------------------------

// OpenManual: prólogo, std::string vacío y lea de la URL por defecto.
constexpr const char* kOpenManualPattern =
    "40 57 48 81 EC C0 00 00 00 48 C7 44 24 40 FE FF FF FF 48 89 9C 24 D0 00 00 00 "
    "48 C7 44 24 38 0F 00 00 00 48 C7 44 24 30 00 00 00 00 C6 44 24 20 00 48 8D 15";
constexpr size_t kOpenManualUrl = 0x34;  // disp32 del lea rdx, [URL]
// Dentro de OpenManual: memset del SHELLEXECUTEINFOA, cbSize = 0x70,
// nShow = SW_SHOWDEFAULT y call [ShellExecuteExA].
constexpr const char* kShellExecPattern =
    "33 D2 44 8D 42 70 48 8D 4C 24 50 E8 ?? ?? ?? ?? 48 C7 44 24 50 70 00 00 00 "
    "48 8D 44 24 20 48 83 7C 24 38 10 48 0F 43 44 24 20 48 89 44 24 68 0F 57 C0 "
    "66 0F 7F 44 24 70 C7 84 24 80 00 00 00 0A 00 00 00 48 8D 4C 24 50 FF 15";
constexpr size_t kShellExecIat = 0x4A;  // disp32 del call [ShellExecuteExA]

// En el update del menú principal:
//   IsTriggered(10, 1, 0x40007A) -> si sí, SE, [this+39h] = 1, push(0x18)
constexpr const char* kMenuSitePattern =
    "BA 01 00 00 00 41 B8 ?? ?? ?? ?? 8D 4A 09 E8 ?? ?? ?? ?? 84 C0 74 ?? 33 C9 E8 ?? ?? ?? ?? "
    "BA 18 00 00 00 C6 47 39 01";
constexpr size_t kMenuSiteAction = 0x07;  // imm32 de la acción
constexpr size_t kMenuSiteCall = 0x0F;    // disp32 del call a IsTriggered
// Inicio de IsTriggered: caché de (acción -> asignación) por botón.
constexpr const char* kIsTriggeredPattern =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83 EC 20 "
    "48 63 F1 4C 8D 35 ?? ?? ?? ?? 41 8B D8 8B EA 45 39 84 B6";

// Lo mismo en Lydie & Suelle:
//   IsTriggered(10, 1, 0x4000A3, 1) -> si sí, SE, push(0x17)
constexpr const char* kMenuSiteLydiePattern =
    "BA 01 00 00 00 41 B1 01 41 B8 ?? ?? ?? ?? 8D 4A 09 E8 ?? ?? ?? ?? 84 C0 74 ?? 33 C9 E8 ?? ?? ?? ?? "
    "BA 17 00 00 00 48 8B CF E8";
constexpr size_t kMenuSiteLydieAction = 0x0A;
constexpr size_t kMenuSiteLydieCall = 0x12;

uintptr_t Rva(const void* p) {
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

uint8_t* Find(const char* pattern, const char* what) {
  size_t count = 0;
  uint8_t* hit = aob::FindUnique(pattern, &count);
  if (!hit) LOG("NoManualLink: no se encontró %s (%zu coincidencias), no se hace nada", what, count);
  return hit;
}

// Memoria ejecutable a menos de 2 GB de `near`, para que un call rel32 llegue.
uint8_t* AllocNear(const uint8_t* near_) {
  SYSTEM_INFO si{};
  GetSystemInfo(&si);
  const uintptr_t gran = si.dwAllocationGranularity;
  const uintptr_t base = reinterpret_cast<uintptr_t>(near_) & ~(gran - 1);
  for (uintptr_t d = gran; d < 0x70000000; d += gran) {
    for (const uintptr_t at : {base + d, base - d}) {
      if (at > base && d > base) continue;  // base - d dio la vuelta
      void* p = VirtualAlloc(reinterpret_cast<void*>(at), gran, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
      if (p) return static_cast<uint8_t*>(p);
    }
  }
  return nullptr;
}

// Cambia el destino del call cuyo disp32 está en `disp`. Corre antes del main
// del juego, así que nadie está ejecutando ese código.
bool RedirectCall(uint8_t* disp, void* to) {
  uint8_t* stub = AllocNear(disp);
  if (!stub) return false;
  const uint8_t jmp[] = {0xFF, 0x25, 0, 0, 0, 0};  // jmp [rip+0]
  std::memcpy(stub, jmp, sizeof jmp);
  std::memcpy(stub + sizeof jmp, &to, sizeof to);
  DWORD old = 0;
  const int64_t rel = stub - (disp + 4);
  if (rel != static_cast<int32_t>(rel) || !VirtualProtect(stub, 16, PAGE_EXECUTE_READ, &old) ||
      !VirtualProtect(disp, 4, PAGE_EXECUTE_READWRITE, &old)) {
    VirtualFree(stub, 0, MEM_RELEASE);
    return false;
  }
  const int32_t rel32 = static_cast<int32_t>(rel);
  std::memcpy(disp, &rel32, 4);
  VirtualProtect(disp, 4, old, &old);
  FlushInstructionCache(GetCurrentProcess(), disp, 4);
  FlushInstructionCache(GetCurrentProcess(), stub, 16);
  return true;
}

// --- Sophie ------------------------------------------------------------------

struct Range {
  uint8_t* begin = nullptr;
  uint8_t* end = nullptr;
  bool Has(const uint8_t* p) const { return p >= begin && p < end; }
};

Range Section(const char* name) {
  auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
  const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec)
    if (std::strncmp(reinterpret_cast<const char*>(sec->Name), name, 8) == 0)
      return {base + sec->VirtualAddress, base + sec->VirtualAddress + sec->Misc.VirtualSize};
  return {};
}

// La única copia de unos bytes en la sección (nullptr si no hay o hay varias).
uint8_t* FindData(const Range& r, const void* data, size_t size, size_t step = 1) {
  uint8_t* found = nullptr;
  const uint8_t first = *static_cast<const uint8_t*>(data);
  for (uint8_t* p = r.begin; p && p + size <= r.end; p += step) {
    if (*p != first || std::memcmp(p, data, size) != 0) continue;
    if (found) return nullptr;
    found = p;
  }
  return found;
}

// La tabla de métodos de una clase, por su RTTI de MSVC. `type` es el nombre
// tal como está en el exe, p. ej. ".?AVMainMenuStateMenu@@".
uint8_t* const* FindVtable(const char* type) {
  const Range data = Section(".data"), rdata = Section(".rdata");
  uint8_t* name = FindData(data, type, std::strlen(type) + 1);
  if (!name) return nullptr;
  const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  const uint32_t descriptor = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(name) - 0x10 - base);
  // Localizador: firma 1, desplazamiento 0, descriptor en +0xC y él mismo en +0x14.
  for (uint8_t* p = rdata.begin; p + 0x18 <= rdata.end; p += 4) {
    uint32_t v[6];
    std::memcpy(v, p, sizeof v);
    if (v[3] != descriptor || v[0] != 1 || v[1] != 0 || v[5] != reinterpret_cast<uintptr_t>(p) - base) continue;
    uint8_t* slot = FindData(rdata, &p, sizeof p, 8);
    return slot ? reinterpret_cast<uint8_t* const*>(slot + 8) : nullptr;
  }
  return nullptr;
}

// Los límites de la función que contiene `at`, con sus trozos encadenados.
Range Function(uint8_t* at) {
  const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  const auto* pe = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
  const IMAGE_DATA_DIRECTORY& dir = pe->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
  const auto* fn = reinterpret_cast<const RUNTIME_FUNCTION*>(base + dir.VirtualAddress);
  const size_t n = dir.Size / sizeof *fn;
  const uint32_t rva = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(at) - base);
  auto chained = [&](size_t i) { return (*reinterpret_cast<const uint8_t*>(base + fn[i].UnwindData) >> 3 & UNW_FLAG_CHAININFO) != 0; };
  size_t lo = 0, hi = n;
  while (lo < hi) {
    const size_t mid = (lo + hi) / 2;
    if (fn[mid].EndAddress <= rva) lo = mid + 1; else hi = mid;
  }
  if (lo == n || rva < fn[lo].BeginAddress) return {};
  size_t first = lo, last = lo;
  while (first > 0 && chained(first)) --first;
  while (last + 1 < n && chained(last + 1)) ++last;
  return {reinterpret_cast<uint8_t*>(base + fn[first].BeginAddress), reinterpret_cast<uint8_t*>(base + fn[last].EndAddress)};
}

// La casilla de importación de una función.
uint8_t* ImportSlot(const char* dll, const char* func) {
  auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
  const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  if (!dir.VirtualAddress) return nullptr;
  for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
    if (_stricmp(reinterpret_cast<const char*>(base + d->Name), dll) != 0 || !d->OriginalFirstThunk) continue;
    const auto* t = reinterpret_cast<const IMAGE_THUNK_DATA*>(base + d->OriginalFirstThunk);
    for (size_t i = 0; t[i].u1.AddressOfData; ++i) {
      if (IMAGE_SNAP_BY_ORDINAL(t[i].u1.Ordinal)) continue;
      const auto* by = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + t[i].u1.AddressOfData);
      if (std::strcmp(by->Name, func) == 0) return base + d->FirstThunk + i * sizeof(void*);
    }
  }
  return nullptr;
}

// ¿Hay en [r] un call/jmp rel32 a `target`?
bool Calls(const Range& r, const uint8_t* target) {
  for (uint8_t* p = r.begin; p && p + 5 <= r.end; ++p)
    if ((*p == 0xE8 || *p == 0xE9) && aob::Rel32(p + 1) == target) return true;
  return false;
}

// Los bytes de un lugar que no salió como se esperaba, para el log.
void LogBytes(const char* what, const uint8_t* p, size_t n) {
  char line[3 * 160 + 1] = {};
  for (size_t i = 0; i < n && i < 160; ++i) sprintf_s(line + i * 3, 4, "%02X ", p[i]);
  LOG("NoManualLink: %s exe+0x%llX: %s", what, static_cast<unsigned long long>(Rva(p)), line);
}

// Ubica en Sophie la función que abre el navegador y la llamada del menú que
// revisa el botón. Cada dato se comprueba contra otro; si algo no cuadra,
// regresa false y no se toca nada.
bool FindSophie(uint8_t** openOut, const char** urlOut, uint8_t** callOut) {
  const Range text = Section(".text"), rdata = Section(".rdata");
  uint8_t* const* offline = FindVtable(".?AVMainMenuStateManualOffline@@");
  uint8_t* const* online = FindVtable(".?AVMainMenuStateManualOnline@@");
  uint8_t* const* menu = FindVtable(".?AVMainMenuStateMenu@@");
  uint8_t* import = ImportSlot("shell32.dll", "ShellExecuteExA");
  static const char kLabel[] = "\0Show Manual";  // entero, con sus dos ceros
  uint8_t* label = FindData(rdata, kLabel, sizeof kLabel);
  if (!text.begin || !offline || !online || !menu || !import || !label) {
    LOG("NoManualLink: Sophie: faltan datos (estados %p %p, menú %p, ShellExecuteExA %p, texto %p), no se hace nada",
        static_cast<const void*>(offline), static_cast<const void*>(online), static_cast<const void*>(menu),
        static_cast<void*>(import), static_cast<void*>(label));
    return false;
  }
  ++label;

  // Una sola pasada: el call a ShellExecuteExA y el lea del texto, que solo
  // cuenta dentro de un método del estado del menú principal.
  auto ofMenu = [&](uint8_t* at) {
    const uint8_t* begin = Function(at).begin;
    for (int i = 0; begin && i < 8; ++i)
      if (menu[i] == begin) return true;
    return false;
  };
  uint8_t *shell = nullptr, *lea = nullptr, *other = nullptr;
  int shells = 0, leas = 0;
  for (uint8_t* p = text.begin; p + 7 <= text.end; ++p) {
    if (p[0] == 0xFF && p[1] == 0x15 && aob::Rel32(p + 2) == import) shell = p, ++shells;
    if ((p[0] & 0xFB) == 0x48 && p[1] == 0x8D && (p[2] & 0xC7) == 0x05 && aob::Rel32(p + 3) == label) {
      if (ofMenu(p)) lea = p, ++leas; else other = p;
    }
  }
  if (shells != 1 || leas != 1) {
    LOG("NoManualLink: Sophie: %d llamadas a ShellExecuteExA y %d usos de \"Show Manual\" en el menú (se esperaba 1 y 1), "
        "no se hace nada", shells, leas);
    if (other) LogBytes("texto usado fuera del menú", other - 0x20, 0x90);
    return false;
  }

  // OpenManual: usa una URL del manual y la llaman los dos estados del manual.
  const Range open = Function(shell);
  const char* url = nullptr;
  for (uint8_t* p = open.begin; p && p + 7 <= open.end && !url; ++p) {
    if ((p[0] & 0xFB) != 0x48 || p[1] != 0x8D || (p[2] & 0xC7) != 0x05) continue;
    const uint8_t* t = aob::Rel32(p + 3);
    if (!rdata.Has(t) && !Section(".data").Has(t)) continue;
    const char* c = reinterpret_cast<const char*>(t);
    if (std::strncmp(c, "https://", 8) == 0 && std::strstr(c, "/manual/")) url = c;
  }
  const Range onlineEnter{online[1], online[1] + 0x10};
  if (!url || !Calls(onlineEnter, open.begin) || !Calls(Function(offline[1]), open.begin)) {
    LOG("NoManualLink: Sophie: la función que llama a ShellExecuteExA no es la del manual (URL %s), no se hace nada",
        url ? url : "no");
    LogBytes("Online::Enter", online[1], 0x10);
    LogBytes("llamada", shell - 0x40, 0x50);
    return false;
  }

  const Range update = Function(lea);
  // La consulta del botón: el primer call después del texto que va a una
  // función que empieza comparando el botón con 0x12 (confirmar/cancelar) y
  // cuyo resultado se revisa enseguida (test al, al).
  uint8_t* call = nullptr;
  for (uint8_t* p = lea + 7; p + 7 <= update.end && p < lea + 0x80 && !call; ++p) {
    if (p[0] != 0xE8 || p[5] != 0x84 || p[6] != 0xC0) continue;
    uint8_t* t = aob::Rel32(p + 1);
    if (text.Has(t) && t + 0x20 <= text.end && aob::FindIn(t, 0x20, "83 F9 12")) call = p + 1;
  }
  if (!call) {
    LOG("NoManualLink: Sophie: no se encontró la revisión del botón (texto en exe+0x%llX), no se hace nada",
        static_cast<unsigned long long>(Rva(lea)));
    LogBytes("código", lea - 0x20, 0x90);
    return false;
  }
  *openOut = open.begin;
  *urlOut = url;
  *callOut = call;
  return true;
}

// Engancha OpenManual y desvía la llamada del menú (Lydie & Suelle y Sophie).
bool HookAndRedirect(uint8_t* open, uint8_t* call) {
  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("NoManualLink: MH_Initialize falló (%s), no se hace nada", MH_StatusToString(mh));
    return false;
  }
  MH_STATUS st = MH_CreateHook(open, reinterpret_cast<void*>(&HookOpenManual), reinterpret_cast<void**>(&g_origOpenManual));
  if (st == MH_OK) st = MH_EnableHook(open);
  if (st != MH_OK) {
    LOG("NoManualLink: no se pudo enganchar OpenManual (%s), no se hace nada", MH_StatusToString(st));
    MH_RemoveHook(open);
    return false;
  }
  g_menuCheck = reinterpret_cast<MenuCheck_t>(aob::Rel32(call));
  if (!RedirectCall(call, reinterpret_cast<void*>(&HookMenuCheck))) {
    LOG("NoManualLink: no se pudo redirigir la revisión del menú (error %lu), no se hace nada", GetLastError());
    MH_RemoveHook(open);
    return false;
  }
  return true;
}

bool InstallSophie() {
  uint8_t *open = nullptr, *call = nullptr;
  const char* url = nullptr;
  if (!FindSophie(&open, &url, &call)) return false;
  uint8_t* query = aob::Rel32(call);
  if (!HookAndRedirect(open, call)) return false;
  LOG("NoManualLink: listo en Sophie, Mode=%ls (OpenManual exe+0x%llX con %s, llamada del menú exe+0x%llX, consulta exe+0x%llX)",
      kModeValues[g_mode.load()], static_cast<unsigned long long>(Rva(open)), url,
      static_cast<unsigned long long>(Rva(call - 1)), static_cast<unsigned long long>(Rva(query)));
  return true;
}

bool Install() {
  // Se busca todo antes de tocar nada: o va completo o no va.
  uint8_t* open = Find(kOpenManualPattern, "OpenManual");
  if (!open) return false;
  const char* url = reinterpret_cast<const char*>(aob::Rel32(open + kOpenManualUrl));
  uint8_t* shellExec = aob::FindIn(open, 0x200, kShellExecPattern);
  bool urlOk = false;
  __try {
    urlOk = std::strncmp(url, "https://", 8) == 0 && std::strstr(url, "/manual/") != nullptr;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    urlOk = false;
  }
  if (!urlOk || !shellExec) {
    LOG("NoManualLink: OpenManual no tiene la forma esperada, no se hace nada");
    return false;
  }
  // El call va a ShellExecuteExA (solo se avisa si no: alguien más pudo
  // haber enganchado la importación).
  void* const* iat = reinterpret_cast<void* const*>(aob::Rel32(shellExec + kShellExecIat));
  HMODULE shell32 = GetModuleHandleW(L"shell32.dll");
  void* real = shell32 ? reinterpret_cast<void*>(GetProcAddress(shell32, "ShellExecuteExA")) : nullptr;
  if (*iat != real) LOG("NoManualLink: aviso, el call de OpenManual no apunta a ShellExecuteExA de shell32");

  uint8_t* lydieSite = aob::FindUnique(kMenuSiteLydiePattern);
  uint8_t* site =
      lydieSite ? lydieSite : Find(kMenuSitePattern, "la revisión de \"Show Manual\" en el menú");
  if (!site) return false;
  uint32_t action = 0;
  std::memcpy(&action, site + (lydieSite ? kMenuSiteLydieAction : kMenuSiteAction), 4);
  uint8_t* call = site + (lydieSite ? kMenuSiteLydieCall : kMenuSiteCall);
  uint8_t* isTriggered = aob::Rel32(call);
  // En Lydie no se revisa el inicio de la función: no se toca, y otro plugin
  // ya pudo haberla enganchado.
  if (!lydieSite && aob::FindIn(isTriggered, 64, kIsTriggeredPattern) != isTriggered) {
    LOG("NoManualLink: la revisión de botones no tiene la forma esperada, no se hace nada");
    return false;
  }
  g_manualAction = action;

  if (lydieSite) {
    if (!HookAndRedirect(open, call)) return false;
    LOG("NoManualLink: listo en Lydie & Suelle, Mode=%ls (OpenManual exe+0x%llX con %s, consulta exe+0x%llX, acción 0x%X)",
        kModeValues[g_mode.load()], static_cast<unsigned long long>(Rva(open)), url,
        static_cast<unsigned long long>(Rva(isTriggered)), action);
    return true;
  }

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("NoManualLink: MH_Initialize falló (%s), no se hace nada", MH_StatusToString(mh));
    return false;
  }
  struct HookDef {
    void* target;
    void* detour;
    void** orig;
    const char* what;
  } hooks[] = {
      {open, reinterpret_cast<void*>(&HookOpenManual), reinterpret_cast<void**>(&g_origOpenManual), "OpenManual"},
      {isTriggered, reinterpret_cast<void*>(&HookIsTriggered), reinterpret_cast<void**>(&g_origIsTriggered),
       "IsTriggered"},
  };
  for (const HookDef& h : hooks) {
    const MH_STATUS st = MH_CreateHook(h.target, h.detour, h.orig);
    if (st != MH_OK) {
      LOG("NoManualLink: no se pudo enganchar %s (%s), no se hace nada", h.what, MH_StatusToString(st));
      for (const HookDef& u : hooks) MH_RemoveHook(u.target);
      return false;
    }
  }
  for (const HookDef& h : hooks) MH_EnableHook(h.target);
  LOG("NoManualLink: listo en Firis, Mode=%ls (OpenManual exe+0x%llX con %s, IsTriggered exe+0x%llX, acción 0x%X)",
      kModeValues[g_mode.load()], static_cast<unsigned long long>(Rva(open)), url,
      static_cast<unsigned long long>(Rva(isTriggered)), action);
  return true;
}

// Hay loaders de Lydie & Suelle que también dicen ser v3 pero en el lugar de
// SetPluginDescription traen el id del juego (2): llamarlo truena. Solo se
// llama si apunta al mismo módulo que Log.
bool InLoader(const BarrelAPI* api, const void* fn) {
  HMODULE fnMod = nullptr, logMod = nullptr;
  constexpr DWORD kFlags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
  if (!fn || !GetModuleHandleExW(kFlags, static_cast<LPCWSTR>(fn), &fnMod)) return false;
  if (!GetModuleHandleExW(kFlags, reinterpret_cast<LPCWSTR>(api->Log), &logMod)) return false;
  return fnMod == logMod;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  if (BarrelHasPluginDescription(api) && InLoader(api, reinterpret_cast<const void*>(api->SetPluginDescription)))
    api->SetPluginDescription("NoManualLink",
                              "Show Manual in the main menu (SELECT / M): hide it, keep only the QR screen, "
                              "or leave it as is. Hidden and QR only never open the web browser.");
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  wchar_t buf[32] = {};
  GetPrivateProfileStringW(L"NoManualLink", L"Mode", L"Hidden", buf, 32, ini.c_str());
  int32_t mode = kHidden;
  for (int32_t i = 0; i < 3; ++i)
    if (_wcsicmp(buf, kModeValues[i]) == 0) mode = i;
  g_mode.store(mode);

  // Se engancha aunque esté en Vanilla, para poder cambiarlo desde el menú.
  if (!(BarrelGame(api) == BARREL_GAME_SOPHIE ? InstallSophie() : Install())) return;

  if (BarrelHasOptions(api)) {
    BarrelOption o{};
    o.size = sizeof o;
    o.type = BARREL_OPTION_CHOICE;
    o.plugin = "NoManualLink";
    o.section = L"NoManualLink";
    o.key = L"Mode";
    o.label = "Show Manual";
    o.help = "Hidden: gone from the menu. QR only: the QR screen, no browser. Vanilla: as the game ships.";
    o.value = mode;
    o.choiceLabels = kModeLabels;
    o.choiceValues = kModeValues;
    o.choiceCount = 3;
    o.onChange = &OnMode;
    api->AddOption(&o);
  }
}
