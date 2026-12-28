# Barrel Loader

Plugin and mod loader for the Atelier Mysterious trilogy on PC (Steam):
**Atelier Sophie DX**, **Atelier Firis DX** and **Atelier Lydie & Suelle DX**.

Each download comes with the essential fixes for its game
(**Sophie Fixes**, **Journey Fixes** or **Gallery Fixes**), plus **Graphics**
and **Controller**. The Fixes names come from the alpha versions Gust gave the
three games.

**[Browse every plugin](https://kaizocontacto-ui.github.io/barrel-loader/)** ·
**[Download](https://github.com/kaizocontacto-ui/barrel-loader/releases/latest)**

## Download

| Game | Steam version | Download |
|---|---|---|
| Atelier Sophie DX | 1.02 | `BarrelLoader-AtelierSophieDX.zip` (Barrel Loader + Sophie Fixes, Graphics and Controller) |
| Atelier Firis DX | 1.02 | `BarrelLoader-AtelierFirisDX.zip` (Barrel Loader + Journey Fixes, Graphics and Controller) |
| Atelier Lydie & Suelle DX | 1.01 | `BarrelLoader-AtelierLydieSuelleDX.zip` (Barrel Loader + Gallery Fixes, Graphics and Controller) |

All three are on the [Releases](https://github.com/kaizocontacto-ui/barrel-loader/releases/latest) page.

## Install

1. Open the game folder: in Steam, right-click the game, then
   **Manage > Browse local files**. It is the folder with the game's exe
   (`Atelier_Firis_DX.exe`, for example).
2. Extract the zip there. You get `dinput8.dll` next to the exe and a
   `barrel` folder.
3. Start the game as usual.

To uninstall, delete `dinput8.dll` and the `barrel` folder.

Barrel Loader never changes the game's exe or its PAK files.

## Use

- **F10** opens the mod menu. With a controller, press **Select + Start**
  together. It uses the game's own Options screen look and works with
  keyboard, mouse and controller.
- Every option is in the menu. **Save** writes your choices to
  `BarrelLoader.ini`, next to the exe.
- `BarrelLoader.log`, next to the exe, says what was loaded and what was
  found in the game. If something doesn't work, look there first.
- If the game crashes, a report is saved in `barrel\crashes\`. Its memory dump
  (`crash.dmp`) can include your Windows user name and folder paths: only
  share it with people you trust.

## What the Fixes fix

Every Fixes plugin only fixes what is broken in the PC version. None of them
change how the game plays. Each fix can be turned off in the menu.

**All three games**

- **Controller fix:** stops the stutter every second when no controller is
  connected. A controller turned on mid-game, also through BetterJoy or
  DS4Windows, still works (**Settle time** sets how long to wait for it).
- **Fix mouse camera:** the mouse camera turns the same at any FPS, as at 60.
- **Menu mouse fix:** the selection no longer jumps back to a still mouse
  while you use keys, a controller or the wheel.

**Atelier Sophie DX (Sophie Fixes)**

- **World map cursor fix:** the world map cursor moves at the same speed at
  any FPS, as at 60.
- **Title screen fix:** the logo is no longer stretched.
- **Character pop-in fix:** people, enemies and objects appear all together,
  not one by one.
- **Multi-core loading:** areas load faster, their files are unpacked by
  several processor cores instead of one.
- **Text style:** the game stretches its English letters. Pick how you want
  them: Original, Compact, Firis or Lydie & Suelle.

**Atelier Firis DX (Journey Fixes)**

- **Faster area loading** and **Skip GPU wait:** shorter waits while loading
  and while drawing.
- **Quick file search:** areas load faster and new people arrive with less of
  a hitch, for example at 6 in the morning.
- **Multi-core loading:** areas load faster, their files are unpacked by
  several processor cores instead of one.
- **Chain finisher buttons:** with a controller, the first and fourth
  characters of a chain finisher show the button that really picks them.
- **Talk to big characters:** lets you talk to the cows, like in
  Lydie & Suelle. Their lines were already in the game.

**Atelier Lydie & Suelle DX (Gallery Fixes)**

- **Faster area loading** and **Skip GPU wait:** shorter waits while loading
  and while drawing.
- **Move after using items:** after using an item on a rock or other field
  object, you can move right away, like in Firis.
- **Painting map:** the painting map no longer shows streaks past its frame in
  English and Chinese. Always on.

## More plugins

The [plugin page](https://kaizocontacto-ui.github.io/barrel-loader/) shows
every Barrel Plugin for the trilogy: graphics options, gathering balloons,
event icons, fast travel, Suelle's guns, the twin who follows you and more.
Only Barrel Loader, the Fixes, Graphics and Controller can be downloaded for now; the page marks the
rest as not released yet.

## Barrel Plugins and Barrel Mods

Barrel Loader is a single file, `dinput8.dll`. The game loads it when it
starts, and it loads the rest from the `barrel` folder:

| Name | Folder | What it is |
|---|---|---|
| Barrel Plugins | `barrel\plugins\` | `.dll` and `.asi` files that change how the game works |
| Barrel Mods | `barrel\mods\<mod name>\` | Loose files the game reads instead of the ones in its PAK files, one folder per mod |

A Barrel Mod mirrors the game's own paths, for example
`barrel\mods\<mod name>\Data\x64\...`. Each mod can be turned on or off in
the menu, and the PAK files are never changed: delete the folder and the game
is back to normal.

## Build from source

You need Visual Studio 2022 with **Desktop development with C++** (it
includes CMake). MinHook is downloaded during the first build, pinned to
v1.3.4.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

`dinput8.dll` ends up in `build\bin\Release\`, and the three Fixes in
`build\bin\Release\barrel\plugins\`.

## Write a Barrel Plugin

A Barrel Plugin is an x64 DLL that exports
`extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api);`.
Barrel Loader calls it right after loading the DLL, once the game's code is
ready to be scanned. The API, in [`include/barrel.h`](include/barrel.h), tells
the plugin which game is running, writes to `BarrelLoader.log` and adds
options to the menu. The Fixes in [`src/plugins/Fixes`](src/plugins/Fixes)
are a complete example: they find the game's code with byte patterns, never
fixed addresses, and a part that isn't found turns itself off and says so in
the log.

## License

Barrel Loader and the Fixes are under the [MIT License](LICENSE).
They are built with [MinHook](https://github.com/TsudaKageyu/minhook)
(BSD-2-Clause); its notice is in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).
The PAK format notes in the code come from VitaSmith's
[gust_tools](https://github.com/VitaSmith/gust_tools) documentation.

Barrel Loader is a fan project. It is not affiliated with or endorsed by
KOEI TECMO or GUST, and it contains no game files.
