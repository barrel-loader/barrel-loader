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

## More mods

Optional Barrel Plugins, downloaded on their own: one zip per game, on the
[More mods release](https://github.com/kaizocontacto-ui/barrel-loader/releases/tag/more-mods).
Extract the zip next to the game's exe, like the main download.

### Quality of life

| Plugin | Games | What it does |
|---|---|---|
| Improvements | Sophie, Firis, Lydie & Suelle | Small conveniences for exploring, menus and maps, different in each game: what a gathering point can give, fast travel and event marks on the world map in Firis, and more. |
| No Manual Link | Sophie, Firis, Lydie & Suelle | Removes Manual from the game's main menu. In the PC version, pressing it by mistake opens your default web browser on the KOEI TECMO website. |
| Fast Loader | Sophie, Firis, Lydie & Suelle | Faster startup: skips the logos and the opening movie, and can load your last save on its own. |
| Lydie & Suelle Time | Firis | Time works like in Atelier Lydie & Suelle: the clock runs in real time, the sun and the shadows move with it, and gathering is free. |
| Alchemy Mastery | Firis | Each synthesis gives more mastery points: x2 at alchemy Lv 10, x5 at Lv 20, x10 at Lv 30 and x26 at Lv 50, where one synthesis masters a recipe. |
| Broom Music | Firis | The broom music keeps playing for the whole ride instead of cutting out when you cross into another music zone. It can also be turned off. |
| No Backpack | Firis | Firis without her giant backpack, like in the prologue. Cosmetic only. |

### Lore-friendly

Mods that don't break the story.

| Plugin | Games | What it does |
|---|---|---|
| Suelle Gun | Lydie & Suelle | Suelle draws her guns in the field to break objects, provoke enemies from afar and defeat the weak ones without a battle. |
| Twin Follow | Lydie & Suelle | The twin you are not playing walks behind you in the field, with her own walk and run animations. |
| No LP | Firis | Walking, gathering and fighting cost no LP: no gauge and no tired warnings. |
| Corneria Duplicates | Firis | Lets the Corneria doll in your atelier duplicate the items you synthesized, like in the rest of the trilogy. Copies are paid with Milk Points. |

### Game-breaking / Dev

| Plugin | Games | What it does |
|---|---|---|
| Map Selector | Sophie, Firis, Lydie & Suelle | Pick any map or area and travel there. Back up SAVEDATA first: jumping ahead of the story can break your progress. |
| Event Selector | Sophie, Firis, Lydie & Suelle | Mark any event as seen or not seen, or play it. Back up SAVEDATA first: it can break your story progress. |
| Item Selector | Firis | Add any item to your basket, or to your container inside the atelier, with the quality and traits you want. The items stay if you save your game. |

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

`dinput8.dll` ends up in `build\bin\Release\`, and the three Fixes and
the other mods in `build\bin\Release\barrel\plugins\`.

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

Using an AI assistant? Give it [`docs/ai-guide.md`](docs/ai-guide.md): one
file with Barrel Mods, Barrel Plugins, the API and the rules that keep a mod
working.

## License

Barrel Loader and the Fixes are under the [MIT License](LICENSE).
They are built with [MinHook](https://github.com/TsudaKageyu/minhook)
(BSD-2-Clause); its notice is in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).
The PAK format notes in the code come from VitaSmith's
[gust_tools](https://github.com/VitaSmith/gust_tools) documentation.

Barrel Loader is a fan project. It is not affiliated with or endorsed by
KOEI TECMO or GUST, and it contains no game files.
