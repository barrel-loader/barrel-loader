# Barrel Loader

Plugin and mod loader for the Atelier Mysterious trilogy on PC (Steam):
**Atelier Sophie DX**, **Atelier Firis DX** and **Atelier Lydie & Suelle DX**.

Each download comes with the essential fixes for its game
(**Sophie Fixes**, **Journey Fixes** or **Gallery Fixes**), plus **Graphics**
and **Controller**. The Fixes names come from the alpha versions Gust gave the
three games.

**[Browse every plugin](https://barrel-loader.github.io/barrel-loader/)** ·
**[Download](https://github.com/barrel-loader/barrel-loader/releases/latest)** · **[Make mods](https://barrel-loader.github.io/barrel-loader/guide.html)**

## Download

| Game | Steam version | Download |
|---|---|---|
| Atelier Sophie DX | 1.02 | `BarrelLoader-AtelierSophieDX.zip` (Barrel Loader + Sophie Fixes, Graphics and Controller) |
| Atelier Firis DX | 1.02 | `BarrelLoader-AtelierFirisDX.zip` (Barrel Loader + Journey Fixes, Graphics and Controller) |
| Atelier Lydie & Suelle DX | 1.01 | `BarrelLoader-AtelierLydieSuelleDX.zip` (Barrel Loader + Gallery Fixes, Graphics and Controller) |

All three are on the [Releases](https://github.com/barrel-loader/barrel-loader/releases/latest) page.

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

Problems of the PC version, without changing how the game plays. Each fix with
a name can be turned off in the menu; the rest have no option.

**All three games**

- **Controller fix:** No more stutter when no controller is connected.
- **Fix mouse camera:** Speed no longer depends on the FPS.
- **Skip GPU wait:** Fewer FPS drops.
- **Menu mouse fix:** A still mouse no longer takes the selection. Move the
  mouse to select with it again.
- **Multi-core loading:** Areas load faster. Several processor cores unpack
  the files instead of one.

Also fixed, with no option:

- A controller turned on while playing, through BetterJoy, DS4Windows and
  similar programs, could stay unresponsive.
- A fake "Please wait" screen of 0.5 seconds, with nothing loading, when you
  pick Load Game on the title.
- "Now Loading" was forced on screen when entering a save, even when nothing
  needed loading.

**Atelier Sophie DX (Sophie Fixes)**

- **World map cursor fix:** Cursor speed no longer depends on the FPS.
- **Title screen fix:** The logo is no longer stretched.
- **Character pop-in fix:** People, enemies and objects appear all at once.
  They stay hidden until the last one loads.
- **Text style:** Shape and size of the English letters.

Also fixed, with no option:

- Two more fixed waits before the save list: 0.3 seconds on the title and 1
  second in the list.
- A fixed 1.5 second wait when opening Save or Load inside the game.
- Photo mode loaded every party member's poses one file at a time, with the
  game frozen.
- The mouse cursor appeared every time you gathered something.

**Atelier Firis DX (Journey Fixes)**

- **Faster area loading:** Shortens the game's pauses between loading steps.
- **Chain finisher buttons:** The first and fourth characters now show the
  right controller button.
- **Talk to big characters:** Lets you talk to the cows. Their lines were
  already in the game.
- **Quick file search:** Shorter freezes when new people arrive. The game
  looks only in the folder it needs, not through all its files.

Also fixed, with no option:

- A fixed 1.5 second wait when opening Save or Load inside the game.
- Clothes and hair moved differently depending on the FPS. They now move as at
  30 FPS, the rate they were made for.

**Atelier Lydie & Suelle DX (Gallery Fixes)**

- **Faster area loading:** Shortens the game's pauses between loading steps.
- **Move after using items:** No more waiting after using an item on something
  in the field.
- **Early character loading:** Areas load faster from your second visit.
  Characters load at the same time as the map, not after it.

Also fixed, with no option:

- Clothes and hair moved differently depending on the FPS. They now move as at
  30 FPS, the rate they were made for.
- The mouse did not work in the Dressing Room.
- The game froze for up to 0.1 seconds on a voice line, such as when attacking
  repeatedly in the field.
- END GAME on the title could hang the game for over a minute before closing.
- The painting map had streaks past its frame.

## More mods

Optional Barrel Plugins, downloaded on their own: one zip per game, on the
[More mods release](https://github.com/barrel-loader/barrel-loader/releases/tag/more-mods).
Extract the zip next to the game's exe, like the main download.

### Quality of life

| Plugin | Games | What it does |
|---|---|---|
| Improvements | Sophie, Firis, Lydie & Suelle | Small conveniences for exploring, menus and maps. |
| No Manual Link | Sophie, Firis, Lydie & Suelle | Keeps Show Manual in the main menu (SELECT / M) from opening the web browser. |
| Fast Loader | Sophie, Firis, Lydie & Suelle | Faster startup. Skip logos: Koei Tecmo and Gust. Skip opening: The movie before the title screen. Load last save: Hold Ctrl to skip it. |
| Lydie & Suelle Time | Firis | Clock, Real time: 1 minute every half second while you explore. Walking costs nothing. Gathering time, Free: Instead of 30 minutes each. Sun and shadows, Moving: All day, the moon too. The sky changes slowly. Weather zones, Steady: The sky does not flip when you step on a zone's edge. Original on any option keeps it as in Firis. |
| Alchemy Mastery | Firis | Each synthesis gives more mastery points: x2 at alchemy Lv 10, x5 at Lv 20, x10 at Lv 30 and x26 at Lv 50, where one synthesis masters a recipe. |
| Broom Music | Firis | Always keeps it for the whole ride, even across music zones. Never leaves the area's music playing. |
| No Backpack | Firis | Like in the prologue. Cosmetic only. |
| No LP | Firis | Walking, gathering and fighting cost nothing; no gauge and no tired warnings. |

### Lore-friendly

Mods that don't break the story.

| Plugin | Games | What it does |
|---|---|---|
| Suelle Gun | Lydie & Suelle | Break objects, provoke enemies from afar and defeat the weak ones without a battle. Only with Suelle; her kick stays the same. |
| Twin Follow | Lydie & Suelle | The twin you are not playing walks behind you in the field, with her own walk and run animations. |
| Corneria Duplicates | Firis | The doll in your atelier copies the items you synthesized, like in the rest of the trilogy. |

### Game-breaking / Dev

| Plugin | Games | What it does |
|---|---|---|
| Map Selector | Sophie, Firis, Lydie & Suelle | Travel to any map or area. Back up SAVEDATA first! Jumping ahead of the story can break progress. |
| Event Selector | Sophie, Firis, Lydie & Suelle | Mark any event as seen or not seen, or play it. Back up SAVEDATA first. |
| Item Selector | Firis | A testing tool. Items go to your basket, or to the container inside the atelier. |

## Make and install mods

The **[Make mods](https://barrel-loader.github.io/barrel-loader/guide.html)** page
explains how to install a mod, make a Barrel Mod or a Barrel Plugin, and share
it, without opening or repacking any PAK file.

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

The API is in [`include/barrel.h`](include/barrel.h), and the
[Make mods](https://barrel-loader.github.io/barrel-loader/guide.html#barrel-plugin) page
has a minimal example. Using an AI assistant? Give it [`docs/ai-guide.md`](docs/ai-guide.md): one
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
