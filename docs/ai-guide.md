# Barrel Loader: guide for AI assistants

Give this file to your AI assistant before asking it to help you make a mod.
It explains how Barrel Loader works, how to make a Barrel Mod and how to write
a Barrel Plugin, with the rules that keep a mod working.

If you are the assistant: read all of it before answering. Everything here is
about the PC versions on Steam of Atelier Sophie DX (1.02), Atelier Firis DX
(1.02) and Atelier Lydie & Suelle DX (1.01). The full API, with comments, is in
`include/barrel.h` of https://github.com/kaizocontacto-ui/barrel-loader.

## 1. What Barrel Loader is

Barrel Loader is a proxy `dinput8.dll` placed next to the game's exe. The game
loads it at startup, and it loads everything else from the `barrel` folder:

```
<game folder>\
  dinput8.dll              Barrel Loader
  BarrelLoader.ini         settings of the loader and of every plugin
  BarrelLoader.log         what the loader and each plugin did on the last launch
  barrel\
    plugins\               Barrel Plugins: .dll and .asi files
      previews\            pictures shown in the F10 menu
    mods\
      <mod name>\          one Barrel Mod per folder
```

F10, or Select + Start on a controller, opens the in-game menu, where every
Barrel Mod can be turned on or off and every plugin shows its options.

There are two kinds of mods:

| | Barrel Mod | Barrel Plugin |
|---|---|---|
| What it changes | Game files: models, textures, maps, music, texts | How the game works: code, rules, menus, camera |
| What it is | A folder of loose files | An x64 DLL |
| Code | None | C++ |

Always pick a Barrel Mod when replacing files is enough.

## 2. Barrel Mods

### Loose files

Loose files are confirmed in Firis and Lydie & Suelle; in Sophie they are not
tested yet.

A Barrel Mod is a folder in `barrel\mods\` that copies the game's own paths.
The game reads the mod's file instead of the one in its PAK files:

```
barrel\mods\My Mod\Data\x64\Character\PC20A\...
```

- Paths start at the game folder, like the paths inside the PAK files
  (`Data\x64\...`).
- The PAK files and the exe are never changed. Never tell the user to unpack
  and repack a PAK: deleting the mod folder must be enough to undo the mod.
- Each mod shows up in F10 and can be turned on or off there.
- When two mods have the same file, the first in priority wins. Priority is
  alphabetical by folder name, unless `BarrelLoader.ini` lists an order:

```ini
[BarrelMods]
Order=My Mod, Another Mod
```

- `[BarrelMods] LogLookups=1` writes every path the game looks for to
  `BarrelLoader.log`. Use it to find the exact path of a file.
- Files lying loose in the root of the mod folder (a readme, a picture) are
  not game files and are ignored.

### Texts (Firis and Lydie & Suelle)

A mod can replace single texts without touching the game's text tables. Put
`.txt` files in `Text_EN\` inside the mod, one text per line: the text number,
then the new text.

```
barrel\mods\My Mod\Text_EN\texts.txt

4194336   Fast Forward
```

The number is the `String_No` of the text in `Saves\Text_XX\strCombineAll.xml`.
Keep the same `%d`, `%s` placeholders as the original text. Event dialogue
(`Event\...\*.ebm`) and text drawn in textures do not go through this.

### Maps (Firis and Lydie & Suelle)

A `mod.ini` in the root of the mod can point a map of the game to another
model folder in `Data\x64\Field`:

```ini
[Maps]
S07_M_FOREST_01=S07_M_FOREST_01
```

The key is the map name without `FIELDMAP_`. In Firis, `[Arrivals]` sets where
Firis appears when traveling to a map of that same mod:
`MAP = x, y, z[, degrees]` (meters; 0 degrees faces +Z).

## 3. Barrel Plugins

### The entry point

A Barrel Plugin is an x64 DLL in `barrel\plugins\` (`.dll` or `.asi`). If it
exports this function, Barrel Loader calls it right after loading the DLL:

```cpp
extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api);
```

It runs during the game's startup, before its `main`, outside the loader lock
and with the exe already decrypted, so the game's code can be scanned. A DLL
without this export still loads, like a plain `.asi`.

### Rules that keep a plugin working

1. **Find the game's code with byte patterns, never fixed addresses.** Search
   the exe's code for a unique byte sequence with wildcards (`48 8B 05 ?? ?? ?? ??`)
   and take addresses relative to `GetModuleHandleW(nullptr)`.
2. **Each game is different.** Check `BarrelGame(api)` (`BARREL_GAME_SOPHIE`,
   `BARREL_GAME_FIRIS`, `BARREL_GAME_LYDIE`) and use the pattern of that game.
   If the plugin is only for one game, do nothing in the others.
3. **If a pattern isn't found, turn that part off and say so in the log**
   (`api->Log`). Never patch a guessed address: a wrong patch crashes the game.
4. **Hook with MinHook.** It is in the repo's build (`target_link_libraries(... minhook)`).
5. **`onChange` runs on the game's render thread.** Share values with the
   game's threads through `std::atomic`.
6. **Texts in the menu are drawn with the game's font, which has no accents:**
   write labels, help and descriptions in ASCII.
7. **Check the API version before using a field.** Use the helpers in
   `barrel.h` (`BarrelHasOptions`, `BarrelHasGame`, `BarrelHasOptionDescription`...)
   instead of comparing `version` with `==`. New fields are always added at the
   end, so a newer loader keeps working with older plugins.

### What the API gives a plugin

| Field | Since | What it does |
|---|---|---|
| `Log(fmt, ...)` | v1 | Writes a line to `BarrelLoader.log` (printf, no `\n`) |
| `NowMs()` | v1 | Milliseconds since the loader started |
| `gameDir`, `exePath` | v1 | Game folder (ends with `\`) and exe path |
| `AddOption(&option)` | v2 | Adds an option to F10; returns its id, or -1 |
| `SetOptionValue(id, value)` | v2 | The plugin changed a value itself; the menu shows it |
| `IsMenuOpen()` | v2 | True while F10 is open (the game gets no input then) |
| `SetPluginDescription(plugin, text)` | v3 | One or two short lines shown under the plugin's picture |
| `gameName`, `game`, `userDir` | v4 | Which game is running; `Documents\KoeiTecmo\<game>\` (saves, Setting.ini) |
| `SetOptionNote(id, text)` | v4 | A note under an option, up to about 90 characters |
| `SetOptionEnabled(id, enabled, why)` | v5 | Grays out an option and says why |
| `SetOptionDescription(id, text)` | v9 | Text shown while that option is selected |
| `AddItemPage(&page)` | v10 | A full menu page to pick items, quality and traits |

### Options in F10

Fill a `BarrelOption`, set `size = sizeof(BarrelOption)` and call
`api->AddOption`:

- `type`: `BARREL_OPTION_BOOL`, `BARREL_OPTION_INT` (`minValue`, `maxValue`,
  `step`), `BARREL_OPTION_CHOICE` (`choiceLabels` shown, `choiceValues` written
  to the ini, `choiceCount`) or `BARREL_OPTION_KEY` (a virtual-key code).
- `plugin`: the plugin's name in the menu. Every option with the same name is
  shown together.
- `section` and `key`: where "Save" writes the value in `BarrelLoader.ini`.
- `value`: the current value. **Read it from the ini yourself** before
  registering (`GetPrivateProfileIntW` or `GetPrivateProfileStringW` on
  `gameDir + L"BarrelLoader.ini"`); the loader doesn't do it for you.
- `onChange(value, user)`: called when the value changes in the menu.
- `flags = BARREL_OPTION_RESTART`: saved, but applied only after restarting
  the game (`onChange` is not called).
- `choiceNotes` (v4): a note for each value of a CHOICE.
- `group` (v6): a section title above consecutive options with the same group.
- A note or a choice label that starts with `BARREL_NOTE_WARNING` is drawn in
  red (v7 for notes, v8 for labels). Use it for values that can break something.

Give every feature a single option, with "Off" or the game's own behavior as
its first value, rather than an on/off toggle plus a separate style option.

### Pictures

- `barrel\plugins\previews\<plugin>.jpg` (or `.png`): the plugin's picture in F10.
- `barrel\plugins\previews\<plugin>\<option label>.jpg`: a picture for one
  option (v9), with `-` in place of characters Windows doesn't allow in file
  names. Optional: without it, the plugin's picture is shown.

## 4. Building

The repo builds with Visual Studio 2022 (Desktop development with C++) and
CMake. MinHook is downloaded on the first build.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

A new plugin is a folder in `src/plugins/` with its `CMakeLists.txt`, added to
the top `CMakeLists.txt` with `add_subdirectory`:

```cmake
add_library(MyPlugin SHARED myplugin.cpp)
set_target_properties(MyPlugin PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/barrel/plugins)
target_include_directories(MyPlugin PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_compile_options(MyPlugin PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(MyPlugin PRIVATE minhook)
```

Examples in the repo: `src/plugins/NoManualLink` is small and finds its code
by pattern in all three games; `src/plugins/Fixes` is larger and turns off each
part that isn't found.

## 5. A minimal plugin

```cpp
#include <windows.h>
#include <atomic>
#include <string>
#include "barrel.h"

static std::atomic<bool> g_enabled{true};

static void OnChange(int32_t value, void*) { g_enabled = value != 0; }

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!BarrelHasGame(api)) return;  // an older Barrel Loader
  api->Log("MyPlugin: running on %s", api->gameName);

  // The value saved by the menu, in BarrelLoader.ini next to the exe.
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  g_enabled = GetPrivateProfileIntW(L"MyPlugin", L"Enabled", 1, ini.c_str()) != 0;

  BarrelOption o{};
  o.size = sizeof(o);
  o.type = BARREL_OPTION_BOOL;
  o.plugin = "MyPlugin";
  o.label = "Enabled";
  o.section = L"MyPlugin";
  o.key = L"Enabled";
  o.value = g_enabled ? 1 : 0;
  o.onChange = OnChange;
  api->AddOption(&o);
  api->SetPluginDescription("MyPlugin", "What it does, in one or two short lines.");
}
```

## 6. Testing

1. Close the game, copy the DLL to `barrel\plugins\` (or the mod folder to
   `barrel\mods\`) and start the game.
2. Open `BarrelLoader.log` in the game folder. Every plugin should log what it
   found; a missing pattern means that part is off.
3. Open F10 and check the plugin's options, or that the Barrel Mod is listed
   and turned on.
