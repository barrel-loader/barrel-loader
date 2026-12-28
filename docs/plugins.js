// Generated from the F10 menu texts of each plugin. One entry per Barrel Plugin.
window.BARREL_DATA = {
 "plugins": [
  {
   "id": "barrel-loader",
   "name": "Barrel Loader",
   "menu": "Barrel Loader",
   "dll": "dinput8.dll",
   "category": "fixes",
   "released": true,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Loads the Barrel Plugins and Barrel Mods in the barrel folder and draws the F10 menu, where you can change their settings while you play.",
   "options": [
    {
     "label": "Menu key",
     "help": "Opens this menu anywhere (the game keeps running).",
     "ini": "[Menu] Key",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Open with controller",
     "help": "Press both buttons together to open or close this menu.",
     "ini": "[Menu] Pad",
     "type": "choice",
     "choices": [
      "Off",
      "Select + Start",
      "L3 + R3"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "sophie-fixes",
   "name": "Sophie Fixes",
   "menu": "Sophie Fixes",
   "dll": "SophieFixes.dll",
   "category": "fixes",
   "released": true,
   "games": [
    "sophie"
   ],
   "description": "Fixes what is broken in the PC version: stutter, controllers, the mouse camera and more. It does not change how the game plays.",
   "options": [
    {
     "label": "Controller fix",
     "help": "Stops the stutter every second with no controller.",
     "ini": "[BarrelFix] ControllerScanCache",
     "type": "toggle",
     "restart": true,
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Settle time (ms)",
     "help": "Wait after plugging a controller (BetterJoy, DS4Windows).",
     "ini": "[BarrelFix] ControllerSettleMs",
     "type": "slider",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Fix mouse camera",
     "help": "Mouse camera turns the same at any FPS (as at 60).",
     "ini": "[FrameLimit] MouseCameraFix",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Menu mouse fix",
     "help": "The selection no longer jumps back to a still mouse while you use keys, a controller or the wheel.",
     "about": "In menus, a still mouse no longer takes the selection while you move with keys, a controller or the wheel. Move the mouse and it selects again.",
     "ini": "[BarrelFix] MenuMouseFix",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "World map cursor fix",
     "help": "The world map cursor moves at the same speed at any FPS (as at 60).",
     "ini": "[BarrelFix] WorldMapCursorFix",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Title screen fix",
     "help": "The logo is no longer stretched.",
     "about": "The logo is no longer stretched. Restart the game to see the change.",
     "ini": "[BarrelFix] TitleScreen",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Character pop-in fix",
     "help": "People, enemies and objects appear all together, not one by one.",
     "about": "The game shows an area before its people, enemies and objects finish loading, so they pop in one by one. This keeps the ones that are ready hidden until the rest arrive and then shows them all in the same frame, also after a scene. The screen never stays black any longer.",
     "ini": "[BarrelFix] NoPopIn",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Multi-core loading",
     "help": "Areas load faster: their files are unpacked by several processor cores instead of one.",
     "about": "The game unpacks each file with a single processor core while the others wait. This shares that work between several cores, only while loading. The files come out exactly the same. It counts from the next area you enter.",
     "ini": "[BarrelFix] UnpackThreads",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Text style",
     "help": "The game stretches its English letters. Pick how you want them.",
     "about": "The game squeezes English letters but keeps their full height, so they look stretched tall. This gives them back their shape, in the size you like. Messages never take more lines. Open the menu or area again to see the change.",
     "ini": "[BarrelFix] TextStyle",
     "type": "choice",
     "choices": [
      "Original",
      "Compact",
      "Firis",
      "Lydie & Suelle"
     ],
     "games": [
      "sophie"
     ]
    }
   ]
  },
  {
   "id": "journey-fixes",
   "name": "Journey Fixes",
   "menu": "Journey Fixes",
   "dll": "JourneyFixes.dll",
   "category": "fixes",
   "released": true,
   "games": [
    "firis"
   ],
   "description": "Fixes what is broken in the PC version: stutter, controllers, the mouse camera and more. It does not change how the game plays.",
   "options": [
    {
     "label": "Controller fix",
     "help": "Stops the stutter every second with no controller.",
     "ini": "[BarrelFix] ControllerScanCache",
     "type": "toggle",
     "restart": true,
     "games": [
      "firis"
     ]
    },
    {
     "label": "Settle time (ms)",
     "help": "Wait after plugging a controller (BetterJoy, DS4Windows).",
     "ini": "[BarrelFix] ControllerSettleMs",
     "type": "slider",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Fix mouse camera",
     "help": "Mouse camera turns the same at any FPS (as at 60).",
     "ini": "[FrameLimit] MouseCameraFix",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Faster area loading",
     "help": "While loading, the game checks its loading threads every 10 microseconds, but on PC each check sleeps over 1 ms. This makes the check as short as the game asked.",
     "ini": "[NoGpuWait] FastPoll",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Skip GPU wait",
     "help": "Copy the per-frame buffers on the graphics card instead of waiting for it.",
     "ini": "[NoGpuWait] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Menu mouse fix",
     "help": "The selection no longer jumps back to a still mouse while you use keys, a controller or the wheel.",
     "about": "In menus, a still mouse no longer takes the selection while you move with keys, a controller or the wheel. Move the mouse and it selects again.",
     "ini": "[BarrelFix] MenuMouseFix",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Chain finisher buttons",
     "help": "With a controller, the first and fourth characters of a chain finisher show the button that really picks them.",
     "ini": "[BarrelFix] ChainButtons",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Talk to big characters",
     "help": "Lets you talk to the cows, like in Lydie & Suelle. Their lines were already in the game.",
     "ini": "[BarrelFix] BigTalk",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Quick file search",
     "help": "Areas load faster and new people arrive with less of a hitch, for example at 6 in the morning.",
     "about": "For every person, enemy and plant it prepares, the game reads through the names of all its files to find the right ones. This makes it look only in the folder it needs. It finds exactly the same files.",
     "ini": "[BarrelFix] FileSearch",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Multi-core loading",
     "help": "Areas load faster: their files are unpacked by several processor cores instead of one.",
     "about": "The game unpacks each file with a single processor core while the others wait. This shares that work between several cores, only while loading. The files come out exactly the same. It counts from the next area you enter.",
     "ini": "[BarrelFix] UnpackThreads",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "gallery-fixes",
   "name": "Gallery Fixes",
   "menu": "Gallery Fixes",
   "dll": "GalleryFixes.dll",
   "category": "fixes",
   "released": true,
   "games": [
    "lydie"
   ],
   "description": "Fixes what is broken in the PC version: stutter, controllers, the mouse camera and more. It does not change how the game plays.",
   "options": [
    {
     "label": "Controller fix",
     "help": "Stops the stutter every second with no controller.",
     "ini": "[BarrelFix] ControllerScanCache",
     "type": "toggle",
     "restart": true,
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Settle time (ms)",
     "help": "Wait after plugging a controller (BetterJoy, DS4Windows).",
     "ini": "[BarrelFix] ControllerSettleMs",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Fix mouse camera",
     "help": "Mouse camera turns the same at any FPS (as at 60).",
     "ini": "[FrameLimit] MouseCameraFix",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Faster area loading",
     "help": "While loading, the game checks its loading threads every 10 microseconds, but on PC each check sleeps over 1 ms. This makes the check as short as the game asked.",
     "ini": "[NoGpuWait] FastPoll",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Skip GPU wait",
     "help": "Copy the per-frame buffers on the graphics card instead of waiting for it.",
     "ini": "[NoGpuWait] Enabled",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Menu mouse fix",
     "help": "The selection no longer jumps back to a still mouse while you use keys, a controller or the wheel.",
     "about": "In menus, a still mouse no longer takes the selection while you move with keys, a controller or the wheel. Move the mouse and it selects again.",
     "ini": "[BarrelFix] MenuMouseFix",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Move after using items",
     "help": "After using an item on a rock or other field object, you can move right away, like in Firis.",
     "ini": "[BarrelFix] ItemUseControl",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "barrelfixcorneria",
   "name": "BarrelFixCorneria",
   "menu": "BarrelFix",
   "dll": "BarrelFixCorneria.dll",
   "category": "fixes",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Talking to the Corneria doll asks first if you want to duplicate items for Milk Points.",
   "options": [
    {
     "label": "Corneria duplication",
     "help": "Talking to the Corneria doll asks first if you want to duplicate items for Milk Points.",
     "ini": "[BarrelFix] CorneriaDuplicate",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Copy cost",
     "help": "Milk Points per copy = this x the item's price (or its quality, if higher).",
     "ini": "[BarrelFix] CorneriaCostMultiplier",
     "type": "slider",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "controller",
   "name": "Controller",
   "menu": "Controller",
   "dll": "Controller.dll",
   "category": "fixes",
   "released": true,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Shows Nintendo or PlayStation button icons instead of the Xbox ones, or follows the controller you plug in.",
   "options": [
    {
     "label": "Enabled",
     "help": "Draw Nintendo or PlayStation icons instead of Xbox ones.",
     "ini": "[ButtonIcons] Enabled",
     "type": "toggle",
     "restart": true,
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Button icons",
     "help": "Auto follows the controller that is really plugged in.",
     "ini": "[ButtonIcons] Layout",
     "type": "choice",
     "choices": [
      "Auto",
      "Xbox",
      "Nintendo",
      "PlayStation"
     ],
     "games": [
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "fastloader",
   "name": "FastLoader",
   "menu": "FastLoader",
   "dll": "FastLoader.dll",
   "category": "fixes",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Faster startup: skips the logos and the opening movie, and can load your last save on its own.",
   "options": [
    {
     "label": "Skip logos",
     "help": "Skip the Koei Tecmo / Gust logos at startup.",
     "ini": "[FastLoader] SkipLogos",
     "type": "toggle",
     "restart": true,
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Skip opening",
     "help": "Skip the opening movie at startup.",
     "ini": "[FastLoader] SkipOpening",
     "type": "toggle",
     "restart": true,
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Load last save",
     "help": "Go straight into your last save (hold Ctrl to skip).",
     "ini": "[FastLoader] AutoLoadLastSave",
     "type": "toggle",
     "restart": true,
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Skip forced loading",
     "help": "Show Now Loading only when a load takes more than a second.",
     "ini": "[FastLoader] SkipForcedLoading",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    }
   ]
  },
  {
   "id": "graphics",
   "name": "Graphics",
   "menu": "Graphics",
   "dll": "Graphics.dll",
   "category": "fixes",
   "released": true,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "The game's graphics settings, without the launcher: window mode, frame rate, supersampling, smoother edges and draw distance.",
   "options": [
    {
     "label": "Max FPS",
     "help": "The game is made for 60: above it, things like the map go faster.",
     "ini": "[FrameLimit] MaxFPS",
     "type": "choice",
     "choices": [
      "Off",
      "30",
      "40",
      "45",
      "50",
      "60",
      "72",
      "75",
      "90",
      "100",
      "120",
      "144",
      "165",
      "180",
      "240"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "VSync",
     "help": "Wait for the monitor's refresh (no tearing).",
     "ini": "[FrameLimit] VSync",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Mode",
     "help": "Off applies after restarting the game.",
     "ini": "[WindowMode] Mode",
     "type": "choice",
     "choices": [
      "Windowed",
      "Borderless",
      "Off"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Alt+Enter",
     "help": "Alt+Enter switches windowed and borderless.",
     "ini": "[WindowMode] AltEnter",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Keep aspect",
     "help": "Keep the game's shape when resizing the window.",
     "ini": "[WindowMode] KeepAspect",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Scale mouse",
     "help": "Map the mouse to the game's resolution.",
     "ini": "[WindowMode] ScaleMouse",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Remember window",
     "help": "Remember where the window was.",
     "ini": "[WindowMode] RememberWindow",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Match resolution",
     "help": {
      "sophie": "Render at the size the window has when the game starts."
     },
     "ini": "[WindowMode] RenderMatchWindow",
     "type": "toggle",
     "restart": true,
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Supersampling",
     "help": "Smooth edges. 1.5x costs about twice the GPU, 2x about four times.",
     "ini": "[Graphics] Supersampling",
     "type": "choice",
     "choices": [
      "Off",
      "1.5x",
      "2x"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Anti-aliasing",
     "help": "Smooths jagged edges. FXAA is the game's own and blurs a little; SMAA is sharper.",
     "ini": "[Graphics] AntiAliasing",
     "type": "choice",
     "choices": [
      "Off",
      "FXAA",
      "SMAA"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "SSAO",
     "help": "Soft shadows where objects meet.",
     "ini": "[Graphics] SSAO",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Reflections",
     "help": "Reflections on water and floors.",
     "ini": "[Graphics] RLR",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Bloom",
     "help": "Glow around bright lights.",
     "ini": "[Graphics] Bloom",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Point lights",
     "help": "Light from lamps and other small sources.",
     "ini": "[Graphics] PointLight",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Glow",
     "help": "Glow around bright lights.",
     "ini": "[Graphics] PostEffectGlow",
     "type": "toggle",
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Anisotropic filtering",
     "help": "Sharper ground and walls seen at an angle. Costs very little.",
     "ini": "[Graphics] Anisotropic",
     "type": "choice",
     "choices": [
      "Off",
      "2x",
      "4x",
      "8x",
      "16x"
     ],
     "restart": true,
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Ground textures",
     "help": "Breaks the repeating pattern of grass, dirt, sand and snow. Stone paths and bricks stay as they are.",
     "ini": "[Graphics] GroundTextures",
     "type": "choice",
     "choices": [
      "Original",
      "No repetition"
     ],
     "games": [
      "firis"
     ]
    },
    {
     "label": "Draw distance",
     "help": "How far objects and characters show up. Higher costs more CPU.",
     "ini": "[Graphics] DrawDistance",
     "type": "choice",
     "choices": [
      "1x",
      "1.5x",
      "2x",
      "3x"
     ],
     "games": [
      "sophie",
      "firis"
     ]
    },
    {
     "label": "HUD position",
     "help": "Where the clock, minimap, key prompts and battle results go in windows wider than 16:9.",
     "ini": "[Graphics] HudPosition",
     "type": "choice",
     "choices": [
      "Centered",
      "Screen edges"
     ],
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Synthesis cauldron",
     "help": "The cauldron behind the synthesis screen in windows that are not 16:9.",
     "ini": "[Graphics] SynthesisCauldron",
     "type": "choice",
     "choices": [
      "Original",
      "Fill window"
     ],
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Puddles",
     "help": "Rain puddles. Water is see-through: the ground shows under it, with the drops.",
     "ini": "[Graphics] Puddles",
     "type": "choice",
     "choices": [
      "Original",
      "Water"
     ],
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Shadows",
     "help": "Shadow detail.",
     "ini": "[Graphics] Shadow",
     "type": "choice",
     "choices": [
      "Off",
      "Low",
      "Medium",
      "High"
     ],
     "restart": true,
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "improvements",
   "name": "Improvements",
   "menu": "Improvements",
   "dll": "Improvements.dll",
   "category": "fixes",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Small conveniences for exploring, menus and maps. Turn on only the ones you like.",
   "options": [
    {
     "label": "Gathering balloon",
     "help": "Shows what a gathering point can give. Gray = never gathered.",
     "ini": "[BarrelFix] GatherBalloon",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Event icon on characters",
     "help": "! = talking to them starts an event. ? = they have a quest or wait for an item.",
     "ini": "[BarrelFix] EventIcon",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "World map event marks",
     "help": "Star = main story. ! = event. ? = quest to talk about or deliver.",
     "ini": "[BarrelFix] MapEventMarks",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Fast travel from the world map",
     "help": "The world map you open from the area map lets you travel, like at a campfire. No time passes.",
     "ini": "[BarrelFix] FastTravel",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Sort the save list",
     "help": "Adds Sort to the save and load list. Files are never changed.",
     "ini": "[BarrelFix] SortSaves",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Air Drop gauge on foot",
     "help": "Shows how much air is left when you walk underwater, with the same gauge the ship has.",
     "ini": "[BarrelFix] AirDropGauge",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Recipe hint pages",
     "help": "Related Item also works on recipe hints and opens the page of what they ask for.",
     "ini": "[BarrelFix] RecipeHintPages",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Cold Idle",
     "help": "In the snow, the twin you control starts to shiver after standing still for a while.",
     "ini": "[BarrelFix] ColdIdle",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Always Snow in Morrakis Range",
     "help": "It always snows in Fated Foothills and Eternal Peak. Other places keep their weather.",
     "ini": "[BarrelFix] AlwaysSnowMorrakis",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Hide Move/Camera help",
     "help": "Takes Move and Camera off the button bar shown when you stand still.",
     "ini": "[BarrelFix] HideMoveCameraHelp",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "keymap",
   "name": "KeyMap",
   "menu": "KeyMap",
   "dll": "KeyMap.dll",
   "category": "fixes",
   "released": false,
   "games": [
    "firis",
    "lydie"
   ],
   "description": "Keyboard layouts for the game's controls, set in BarrelLoader.ini instead of the game's Setting.ini.",
   "options": [
    {
     "label": "Keyboard scheme",
     "help": "Use the keys in [KeyMap.OnFoot] instead of Setting.ini.",
     "ini": "[KeyMap] Enabled",
     "type": "toggle",
     "restart": true,
     "games": [
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "nomanuallink",
   "name": "NoManualLink",
   "menu": "NoManualLink",
   "dll": "NoManualLink.dll",
   "category": "fixes",
   "released": false,
   "games": [
    "firis",
    "lydie"
   ],
   "description": "Show Manual in the main menu (SELECT / M): hide it, keep only the QR screen, or leave it as is. Hidden and QR only never open the web browser.",
   "options": [
    {
     "label": "Show Manual",
     "help": "Hidden: gone from the menu. QR only: the QR screen, no browser. Vanilla: as the game ships.",
     "ini": "[NoManualLink] Mode",
     "type": "choice",
     "choices": [
      "Hidden",
      "QR only",
      "Vanilla"
     ],
     "games": [
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "alchemymastery",
   "name": "AlchemyMastery",
   "menu": "AlchemyMastery",
   "dll": "AlchemyMastery.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Recipe mastery grows faster the higher your alchemy level is.",
   "options": [
    {
     "label": "Mastery scales with alchemy level",
     "help": "Each synthesis gives more mastery points the higher your alchemy level: x2 at Lv 10, x5 at Lv 20, x10 at Lv 30, x26 at Lv 50 (one synthesis masters a recipe). Saves keep working without the plugin.",
     "ini": "[AlchemyMastery] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "battletime",
   "name": "BattleTime",
   "menu": "BattleTime",
   "dll": "BattleTime.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Battles you win or escape on your first turn take half an hour instead of one.",
   "options": [
    {
     "label": "Short battles take less time",
     "help": "Won or escaped on your first turn: 30 minutes instead of 1 hour.",
     "ini": "[BattleTime] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "broommusic",
   "name": "BroomMusic",
   "menu": "BroomMusic",
   "dll": "BroomMusic.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Keeps the broom music playing for the whole ride instead of losing it when you cross into another music zone, or turns it off.",
   "options": [
    {
     "label": "Broom music",
     "help": "Always: plays for the whole ride. Never: the area's music keeps playing.",
     "ini": "[BroomMusic] Mode",
     "type": "choice",
     "choices": [
      "Game default",
      "Always",
      "Never"
     ],
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "cameraassist",
   "name": "CameraAssist",
   "menu": "CameraAssist",
   "dll": "CameraAssist.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "firis",
    "lydie"
   ],
   "description": "The field camera slowly swings behind Firis as you walk, like in Atelier Lydie & Suelle.",
   "options": [
    {
     "label": "Auto camera",
     "help": "Camera swings behind you as you walk. Dynamic: only while you play with the controller.",
     "ini": "[CameraAssist] Mode",
     "type": "choice",
     "choices": [
      "Off",
      "On",
      "Dynamic"
     ],
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Speed (%)",
     "help": "How fast it swings behind you. 100 = like Atelier Lydie & Suelle.",
     "ini": "[CameraAssist] Speed",
     "type": "slider",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Delay (ms)",
     "help": "Wait after you turn the camera yourself before it starts helping again.",
     "ini": "[CameraAssist] Delay",
     "type": "slider",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Keep character centered",
     "help": "Experimental. Near walls the game pushes the camera but keeps aiming past you; this aims it back at you.",
     "ini": "[CameraAssist] KeepCentered",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "facenpc",
   "name": "FaceNPC",
   "menu": "FaceNPC",
   "dll": "FaceNPC.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Firis turns to face whoever you talk to (people, shops, the inn, requests), like in Atelier Lydie & Suelle.",
   "options": [
    {
     "label": "Face who you talk to",
     "help": "Firis turns to face the NPC when you talk, shop or take a request, like in Lydie & Suelle.",
     "ini": "[FaceNPC] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Turn time (ms)",
     "help": "How long the turn takes. Lower is snappier.",
     "ini": "[FaceNPC] TurnTime",
     "type": "slider",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Turn back after",
     "help": "When the talk ends, Firis turns back the way she was facing.",
     "ini": "[FaceNPC] TurnBack",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Look at their face",
     "help": "Firis also tilts her head up or down to look the NPC in the face.",
     "ini": "[FaceNPC] LookAtHead",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "lydietime",
   "name": "LydieTime",
   "menu": "LydieTime",
   "dll": "LydieTime.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Time works like in Atelier Lydie & Suelle: the clock runs in real time, the sun and the shadows move with it, and gathering is free.",
   "options": [
    {
     "label": "Clock",
     "help": "Real time: 1 minute every half second while you explore. Walking costs nothing.",
     "ini": "[LydieTime] Clock",
     "type": "choice",
     "choices": [
      "Real time",
      "Original"
     ],
     "games": [
      "firis"
     ]
    },
    {
     "label": "Gathering time",
     "help": "Free: gathering takes no time. Original: 30 minutes each.",
     "ini": "[LydieTime] Gathering",
     "type": "choice",
     "choices": [
      "Free",
      "Original"
     ],
     "games": [
      "firis"
     ]
    },
    {
     "label": "Sun and shadows",
     "help": "Moving: sun, moon and shadows move all day. The sky changes slowly.",
     "ini": "[LydieTime] Sun",
     "type": "choice",
     "choices": [
      "Moving",
      "Original"
     ],
     "games": [
      "firis"
     ]
    },
    {
     "label": "Weather zones",
     "help": "Steady: the sky does not flip when you step on a zone's edge.",
     "ini": "[LydieTime] WeatherZones",
     "type": "choice",
     "choices": [
      "Steady",
      "Original"
     ],
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "modern-features",
   "name": "Modern Features",
   "menu": "Modern Features",
   "dll": "ModernFeatures.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Brings the camera, controls and buttons closer to Atelier Sophie 2, lets you pick the area you travel to, like in Atelier Ryza, and makes much weaker enemies run from you. Turn it all on or off, or pick what you like.",
   "options": [
    {
     "label": "Modern features",
     "help": "Turns everything below on or off at once. Your choices are kept.",
     "ini": "[ModernFeatures] Enabled",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Modern camera",
     "help": "Look up at the sky and down from above, like in Atelier Sophie 2.",
     "ini": "[ModernFeatures] Camera",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Look up",
     "help": "How far up you can look, in degrees. 30 = like Atelier Sophie 2.",
     "ini": "[ModernFeatures] LookUp",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Look down",
     "help": "How far down you can look, in degrees. 45 = like Atelier Sophie 2.",
     "ini": "[ModernFeatures] LookDown",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Vertical camera speed",
     "help": "How fast the right stick looks up and down, in %. 100 = as fast as it turns sideways in the original. Controller only.",
     "ini": "[ModernFeatures] VerticalSpeed",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Horizontal camera speed",
     "help": "How fast the right stick turns sideways, in %. 100 = like the original. Controller only.",
     "ini": "[ModernFeatures] HorizontalSpeed",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Follow delay",
     "help": "How late the camera follows you, in ms. 0 = always centered, like the original.",
     "ini": "[ModernFeatures] FollowDelay",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Auto-center camera",
     "help": "Turns the camera behind you as you walk (controller only). Modern: like Atelier Sophie 2, it stays calm when you walk toward it. Classic: like Lydie & Suelle. Replaces CameraAssist.",
     "ini": "[ModernFeatures] AutoCenter",
     "type": "choice",
     "choices": [
      "Off",
      "Classic",
      "Modern"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Auto-center speed",
     "help": "How fast it turns behind you, in %. 100 = normal.",
     "ini": "[ModernFeatures] AutoCenterSpeed",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Zoom",
     "help": "Zoom in with L2 and out with R2 or the mouse wheel, like Atelier Firis and Lydie & Suelle. Running moves to R1 and Clip to up on the d-pad. Off = the original buttons.",
     "ini": "[ModernFeatures] Zoom",
     "type": "choice",
     "choices": [
      "Off",
      "On"
     ],
     "games": [
      "sophie"
     ]
    },
    {
     "label": "Closest zoom",
     "help": {
      "firis": "How close you can zoom in, in cm. 200 = like Atelier Sophie 2, 400 = like the original.",
      "lydie": "How close you can zoom in, in cm. 200 = like Atelier Sophie 2, 400 = like the original.",
      "sophie": "How close you can zoom in, in cm. 200 = like Atelier Sophie 2."
     },
     "ini": "[ModernFeatures] ZoomIn",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Modern controls",
     "help": "Walk exactly where the left stick points, and turn smoothly. Controller only.",
     "ini": "[ModernFeatures] Controls",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Stick dead zone",
     "help": "How far to tilt the left stick before you move, in %. The original is about 26.",
     "ini": "[ModernFeatures] DeadZone",
     "type": "slider",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Smooth turning",
     "help": "How gradually your character turns, in ms. 0 = sudden, like the original.",
     "ini": "[ModernFeatures] TurnTime",
     "type": "slider",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Slippery ice",
     "help": "Slip and slide when you walk or run on ice. Works with the keyboard too.",
     "ini": "[ModernFeatures] Ice",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Ice start-up",
     "help": "How long it takes to reach full speed on ice, in ms. 0 = right away, like the original.",
     "ini": "[ModernFeatures] IceStart",
     "type": "slider",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Ice slide",
     "help": "How long you keep sliding after letting go at full speed, in ms. Turning around takes this long too.",
     "ini": "[ModernFeatures] IceSlide",
     "type": "slider",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Choose the area",
     "help": "On the painting map, confirm a painting and then pick which of its areas to travel to, like in Atelier Ryza. Only areas you have already been to.",
     "ini": "[ModernFeatures] Areas",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Weaker enemies run away",
     "help": "Field enemies run from you when your party is much stronger, like in Atelier Sophie 2. Bosses, strong enemies and the ones from quests and events don't.",
     "ini": "[ModernFeatures] Enemies",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Level difference",
     "help": "How many levels above them your party has to be, on average, for them to run away.",
     "ini": "[ModernFeatures] EnemyLevels",
     "type": "slider",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Escape speed",
     "help": "How fast they run away, in %. Running is still faster.",
     "ini": "[ModernFeatures] EnemySpeed",
     "type": "slider",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Angry enemies in the DLC areas",
     "help": "Enemies in Riesentrain and Vestier Holy Land never run away. They get angry when they see you, whatever your level is. Bosses don't change.",
     "ini": "[ModernFeatures] AngryEnemies",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Confirm button",
     "help": "Right: A on Nintendo, Circle on PlayStation, B on Xbox. Bottom: B on Nintendo, Cross on PlayStation, A on Xbox. Changes when you close this menu.",
     "ini": "[ModernFeatures] ConfirmButton",
     "type": "choice",
     "choices": [
      "Game setting",
      "Right button",
      "Bottom button"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "nolp",
   "name": "NoLP",
   "menu": "NoLP",
   "dll": "NoLP.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Turns off LP, the energy Firis spends walking, gathering and fighting in the field.",
   "options": [
    {
     "label": "No LP",
     "help": "LP never goes down: no LP gauge, no tired warnings. Saves are not changed.",
     "ini": "[NoLP] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "suellegun",
   "name": "SuelleGun",
   "menu": "SuelleGun",
   "dll": "SuelleGun.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "lydie"
   ],
   "description": "Suelle draws her guns in the field to break objects, provoke enemies from afar and defeat the weak ones without a battle. Only with Suelle; her kick stays the same.",
   "options": [
    {
     "label": "Field guns",
     "help": "Suelle can draw her guns while exploring.",
     "ini": "[SuelleGun] Enabled",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Keyboard key",
     "help": "Draws the guns and puts them away. Left click shoots.",
     "ini": "[SuelleGun] Key",
     "type": "key",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Controller: D-pad Down",
     "help": "Draws the guns and puts them away. R2 shoots.",
     "ini": "[SuelleGun] ControllerButton",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Shot damage",
     "help": "A kick does 1. Most objects have 5.",
     "ini": "[SuelleGun] Damage",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Range (meters)",
     "help": "How far a shot reaches.",
     "ini": "[SuelleGun] Range",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "One-shot weak enemies",
     "help": "Common enemies this many levels below your party fall with one shot, without a battle. 0 turns it off.",
     "ini": "[SuelleGun] OneShotLevels",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Angry enemies (% per shot)",
     "help": "Enemies that survive a shot chase you this much faster with each one, up to 3 times. 0 turns it off.",
     "ini": "[SuelleGun] AngrySpeed",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Muzzle flash (%)",
     "help": "Size of the battle flash when she shoots. 0 removes it.",
     "ini": "[SuelleGun] MuzzleFlash",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Aim walk speed",
     "help": "While aiming, in centimeters per second. 0 keeps her still.",
     "ini": "[SuelleGun] WalkSpeed",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Camera distance",
     "help": "Behind her, in centimeters.",
     "ini": "[SuelleGun] CameraDistance",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Camera shoulder",
     "help": "Left shoulder below 0, right shoulder above 0. In centimeters.",
     "ini": "[SuelleGun] CameraShoulder",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Camera height",
     "help": "From the floor, in centimeters.",
     "ini": "[SuelleGun] CameraHeight",
     "type": "slider",
     "games": [
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "townride",
   "name": "TownRide",
   "menu": "TownRide",
   "dll": "TownRide.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Lets you use the broom and the other vehicles in town streets. Shops and houses still get you off, like in the field.",
   "options": [
    {
     "label": "Vehicles in towns",
     "help": "Broom and vehicles work in town streets. Interiors still get you off.",
     "ini": "[TownRide] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "twinfollow",
   "name": "TwinFollow",
   "menu": "TwinFollow",
   "dll": "TwinFollow.dll",
   "category": "gameplay",
   "released": false,
   "games": [
    "lydie"
   ],
   "description": "Lydie & Suelle: the twin you are not playing walks behind you in the field, with her own walk and run animations.",
   "options": [
    {
     "label": "Twin follows you",
     "help": "The other twin walks behind you in the field.",
     "ini": "[TwinFollow] Enabled",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Distance",
     "help": "How far behind you she walks, in cm.",
     "ini": "[TwinFollow] Distance",
     "type": "slider",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Change twins in the field",
     "help": "While standing still, the button bar offers Change Character: you take over the other twin on the spot, without leaving the field.",
     "ini": "[TwinFollow] SwapInField",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Twin helps you break things",
     "help": "When you keep hitting an object with a life bar, she hits it too. You still land the last hit, and you get the items from her hits as well.",
     "ini": "[TwinFollow] HelpBreak",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "beta-features",
   "name": "Beta Features",
   "menu": "Beta Features",
   "dll": "BetaFeatures.dll",
   "category": "looks",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Content the developers left unused in the game files, working again. Pick an option to see what it does.",
   "options": [
    {
     "label": "Gathering points on minimap",
     "help": "Green dots where there is something to gather, like in the game's beta.",
     "about": "Green dots on the minimap where there is something to gather, like in the game's beta.",
     "ini": "[BarrelFix] GatherDots",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Unused field talk",
     "help": "On: Firis and her party say voiced lines that the game has but never plays, when they fit.",
     "about": "Firis says the field lines that were recorded but never play: hidden treasure nearby, almost out of LP, liquids, villages and landmarks. The party warns about dragons and other fearsome monsters nearby.",
     "ini": "[RestoredFieldTalk] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Red skull for fearsome bosses",
     "help": "On: dragons, the Twin Gods and Death Knight Addis get a red skull on the minimap. Applies on the next map.",
     "about": "The game's unused red skull, on the minimap for the most fearsome bosses: dragons, the Twin Gods and Death Knight Addis. Other bosses keep the normal skull.",
     "ini": "[RedBossIcon] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Extra furniture space",
     "help": "Applies the next time you open Atelier Making. Furniture already there stays.",
     "about": "Brings back a furniture space the developers turned off in Atelier Making, on the right wall of the portable atelier.",
     "ini": "[AtelierSpace] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Unused idea animation",
     "help": "Each twin's own pose, plus a facial expression and sounds.",
     "about": "When you get a recipe idea in the field, plays the version left unused in the game files: each twin's own pose, with a facial expression and sounds.",
     "ini": "[RecipeIdea] UnusedAnimation",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Strong staff swing",
     "help": "The unused strong staff swing. Much weaker monsters fall in one hit, without a battle.",
     "about": "The unused strong staff swing. Monsters 10 or more levels below the party fall in one hit, without a battle.",
     "ini": "[StrongSwing] Enabled",
     "type": "toggle",
     "games": [
      "sophie",
      "firis"
     ]
    },
    {
     "label": "One-hit field kills",
     "help": "Hit a much weaker monster on the field and it falls without a battle.",
     "about": "An unused one-hit kill: monsters 10 or more levels below the party fall in one hit on the field, without a battle.",
     "ini": "[StrongSwing] Enabled",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "nobackpack",
   "name": "NoBackpack",
   "menu": "NoBackpack",
   "dll": "NoBackpack.dll",
   "category": "looks",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Firis without her giant backpack, like in the prologue. Cosmetic only.",
   "options": [
    {
     "label": "Hide Firis' backpack",
     "help": "Firis without her backpack, like in the prologue. Cosmetic only.",
     "ini": "[NoBackpack] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "nofieldtalk",
   "name": "NoFieldTalk",
   "menu": "NoFieldTalk",
   "dll": "NoFieldTalk.dll",
   "category": "looks",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Keeps the party quiet in the field: no comments about the time of day, the weather, the place or what you gather. Good for recording clean footage.",
   "options": [
    {
     "label": "Mute Field Talk",
     "help": "On: the party stops commenting while you explore. Story scenes, NPCs and battles still talk.",
     "ini": "[NoFieldTalk] Enabled",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "nohud",
   "name": "NoHUD",
   "menu": "NoHUD",
   "dll": "NoHUD.dll",
   "category": "looks",
   "released": false,
   "games": [
    "firis",
    "lydie"
   ],
   "description": "Hides the HUD while you explore: minimap, date, gauges, button prompts and quests. Talks, menus and shops stay.",
   "options": [
    {
     "label": "Hide HUD",
     "help": "No minimap, date, gauges or prompts while you explore. It comes back while fishing.",
     "ini": "[NoHUD] Hide",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Hide mod text too",
     "help": "Also hides what mods write on screen: free camera, slow loading, speed, performance HUD.",
     "ini": "[NoHUD] ModText",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Hide battle UI too",
     "help": "Also hides the whole battle UI, commands included. Use the key to bring it back.",
     "ini": "[NoHUD] Battle",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Show/hide key",
     "help": "Shows or hides the HUD right away.",
     "ini": "[NoHUD] Key",
     "type": "key",
     "games": [
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "photosky",
   "name": "PhotoSky",
   "menu": "PhotoSky",
   "dll": "PhotoSky.dll",
   "category": "looks",
   "released": false,
   "games": [
    "lydie"
   ],
   "description": "Pick the time of day and the weather, and stop the clock, for screenshots without sunset or rain.",
   "options": [
    {
     "label": "Time of day",
     "help": "Keeps the clock at this hour while you are in the field.",
     "ini": "[PhotoSky] TimeOfDay",
     "type": "choice",
     "choices": [
      "Game",
      "0:00",
      "1:00",
      "2:00",
      "3:00",
      "4:00",
      "5:00",
      "6:00",
      "7:00",
      "8:00",
      "9:00",
      "10:00",
      "11:00",
      "12:00",
      "13:00",
      "14:00",
      "15:00",
      "16:00",
      "17:00",
      "18:00",
      "19:00",
      "20:00",
      "21:00",
      "22:00",
      "23:00"
     ],
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Weather",
     "help": "Replaces the weather the game picks.",
     "ini": "[PhotoSky] Weather",
     "type": "choice",
     "choices": [
      "Game",
      "Clear",
      "Cloudy",
      "Rain",
      "Thunderstorm",
      "Sun shower",
      "Snow"
     ],
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Stop the clock",
     "help": "Time does not pass while you walk. Synthesis, travel and battles still take time.",
     "ini": "[PhotoSky] StopClock",
     "type": "toggle",
     "games": [
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "treewind",
   "name": "TreeWind",
   "menu": "TreeWind",
   "dll": "TreeWind.dll",
   "category": "looks",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Trees sway with the wind. Needs the Barrel Mod Tree Wind; only White Fog Forest for now.",
   "options": [
    {
     "label": "Tree wind",
     "help": "Off: the trees stay still as in the original game. Changes at once.",
     "ini": "[TreeWind] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "animviewer",
   "name": "AnimViewer",
   "menu": "AnimViewer",
   "dll": "AnimViewer.dll",
   "category": "tools",
   "released": false,
   "games": [
    "firis",
    "lydie"
   ],
   "description": {
    "firis": "Debug tool: Firis plays any of her 194 animations in place, including the 26 the game never uses. F7 or L3 + R3 in the field.",
    "lydie": "Debug tool: the twin you control plays any of her animations in place, including the ones the game never uses. F7 or L3 + R3 in the field."
   },
   "options": [
    {
     "label": "Show the viewer",
     "help": "Opens it when you close this menu. Walk freely in the field first.",
     "ini": "[AnimViewer] Open",
     "type": "action",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Keyboard key",
     "help": "Opens and closes the viewer.",
     "ini": "[AnimViewer] Key",
     "type": "key",
     "games": [
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Controller: L3 + R3",
     "help": "Click both sticks together to open and close it.",
     "ini": "[AnimViewer] ControllerCombo",
     "type": "toggle",
     "games": [
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "debugunlock",
   "name": "DebugUnlock",
   "menu": "DebugUnlock",
   "dll": "DebugUnlock.dll",
   "category": "tools",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Debug tools: the engine's performance HUD, a free camera and a position panel for map XML files.",
   "options": [
    {
     "label": "Performance HUD",
     "help": "The engine's own debug info: FPS, CPU/GPU time, draw calls, VRAM.",
     "ini": "[DebugUnlock] PerfHud",
     "type": "choice",
     "choices": [
      "Off",
      "FPS only",
      "Basic",
      "Full"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "HUD key",
     "help": "Cycles the HUD: Off, FPS only, Basic, Full.",
     "ini": "[DebugUnlock] PerfHudKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "HUD corner",
     "help": "Where the HUD sits on the screen.",
     "ini": "[DebugUnlock] PerfHudCorner",
     "type": "choice",
     "choices": [
      "Top left",
      "Top right",
      "Bottom left",
      "Bottom right"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "HUD size",
     "help": "Text size in percent.",
     "ini": "[DebugUnlock] PerfHudScale",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "HUD refresh (ms)",
     "help": "How often the numbers change. 0 = every frame.",
     "ini": "[DebugUnlock] PerfHudRefreshMs",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Position panel",
     "help": "Player and camera position (in meters, like the map XML files) and the map you are in.",
     "ini": "[DebugUnlock] PositionPanel",
     "type": "toggle",
     "games": [
      "sophie",
      "firis"
     ]
    },
    {
     "label": "Position panel key",
     "help": "Shows and hides the position panel.",
     "ini": "[DebugUnlock] PositionPanelKey",
     "type": "key",
     "games": [
      "sophie",
      "firis"
     ]
    },
    {
     "label": "Copy position key",
     "help": "Copies position=\"x,y,z\" rotationY=\"r\" of the player, ready for a map XML. Also written to the log.",
     "ini": "[DebugUnlock] PositionCopyKey",
     "type": "key",
     "games": [
      "sophie",
      "firis"
     ]
    },
    {
     "label": "Position panel place",
     "help": "Where the position panel sits on the screen.",
     "ini": "[DebugUnlock] PositionPanelCorner",
     "type": "choice",
     "choices": [
      "Top left",
      "Top right",
      "Bottom left",
      "Bottom right",
      "Top center"
     ],
     "games": [
      "sophie",
      "firis"
     ]
    },
    {
     "label": "Free camera key",
     "help": "Debug free camera: no walls, no limits.",
     "ini": "[DebugUnlock] FreeCamKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Lock camera key",
     "help": "In free camera: leave it where it is and move the player. Again to move it.",
     "ini": "[DebugUnlock] FreeCamLockKey",
     "type": "key",
     "games": [
      "sophie",
      "firis"
     ]
    },
    {
     "label": "Free camera text",
     "help": "The speed, position and key help the free camera writes on the screen.",
     "ini": "[DebugUnlock] FreeCamText",
     "type": "toggle",
     "games": [
      "sophie",
      "firis"
     ]
    },
    {
     "label": "Teleport key",
     "help": "In free camera: put your character where the camera is.",
     "ini": "[DebugUnlock] TeleportKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Back to player key",
     "help": "In free camera: jump back to the game's camera.",
     "ini": "[DebugUnlock] ReturnKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Origin key",
     "help": "In free camera: jump to coordinates 0,0,0.",
     "ini": "[DebugUnlock] OriginKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "FOV reset key",
     "help": "In free camera: back to the game's field of view (+ and - change it).",
     "ini": "[DebugUnlock] FovResetKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Mouse speed",
     "help": "Free camera mouse sensitivity, in percent.",
     "ini": "[DebugUnlock] FreeCamMouse",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Start speed",
     "help": "Free camera speed when it turns on (wheel changes it).",
     "ini": "[DebugUnlock] FreeCamSpeed",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Slow loading",
     "help": "Reads game files slowly so loading screens last longer.",
     "ini": "[DebugUnlock] SlowLoad",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Slow loading key",
     "help": "Turns slow loading on and off.",
     "ini": "[DebugUnlock] SlowLoadKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Slow loading speed",
     "help": "How fast files are read while slow loading is on, in KB per second. Lower = longer loading screens.",
     "ini": "[DebugUnlock] SlowLoadKBps",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "eventselector",
   "name": "EventSelector",
   "menu": "EventSelector",
   "dll": "EventSelector.dll",
   "category": "tools",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "GAME BREAKING. Mark any event as seen or not seen, or play it. Off by default: back up SAVEDATA first, it can break your story progress.",
   "options": [
    {
     "label": "Enabled (game breaking)",
     "help": "Back up SAVEDATA first! Changing events can break your story progress.",
     "ini": "[EventSelector] Enabled",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Group",
     "help": "Event group (tag prefix). All events in the game are listed, unused and test ones too.",
     "ini": "[EventSelector] Group",
     "type": "choice",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Event",
     "help": {
      "sophie": "Event tag, with its first line of dialogue below. Open the list to search.",
      "firis": "Event tag, with its first line of dialogue below. Open the list to search.",
      "lydie": "Event tag, with the developers' own title below (translated). Open the list to search."
     },
     "ini": "[EventSelector] Event",
     "type": "choice",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Details",
     "help": "From the developers' own event files, translated. They are older than the final game, so some things may differ.",
     "ini": "[EventSelector] Details",
     "type": "choice",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Seen",
     "help": "Seen in the loaded game. Change it to mark it. Map objects update when you re-enter the map.",
     "ini": "[EventSelector] Seen",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Play now",
     "help": "Plays the event when you close this menu (only while walking in the field).",
     "ini": "[EventSelector] PlayNow",
     "type": "action",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Open dev test scene",
     "help": "PS4-exclusive scene (ggu_test), so it needs its Barrel Mod. Title screen only. Confirm starts it, R3 leaves.",
     "ini": "[EventSelector] OpenTestScene",
     "type": "action",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "eventskip",
   "name": "EventSkip",
   "menu": "EventSkip",
   "dll": "EventSkip.dll",
   "category": "tools",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Skips whole scenes like Atelier Sophie 2: press Skip Scene during a scene and confirm. If there is a choice, it skips up to the choice.",
   "options": [
    {
     "label": "Skip scenes",
     "help": "Press Skip Scene during a scene and confirm.",
     "ini": "[EventSkip] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "itemselector",
   "name": "ItemSelector",
   "menu": "ItemSelector",
   "dll": "ItemSelector.dll",
   "category": "tools",
   "released": false,
   "games": [
    "firis"
   ],
   "description": "Add any item to your basket (or your container, inside the atelier), with the quality and traits you want. A testing tool: the items stay if you save your game.",
   "options": [
    {
     "label": "Enabled",
     "help": "Added items are kept if you save your game.",
     "ini": "[ItemSelector] Enabled",
     "type": "toggle",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Add items",
     "help": "Pick any item, its quality and traits, and add it to your basket or container.",
     "type": "action",
     "games": [
      "firis"
     ]
    }
   ]
  },
  {
   "id": "mapselector",
   "name": "MapSelector",
   "menu": "MapSelector",
   "dll": "MapSelector.dll",
   "category": "tools",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Pick any map or area and travel there. Off by default: back up SAVEDATA first, jumping ahead of the story can break your progress.",
   "options": [
    {
     "label": "Enabled",
     "help": "Back up SAVEDATA first! Jumping ahead of the story can break progress.",
     "ini": "[MapSelector] Enabled",
     "type": "toggle",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Category",
     "help": "Kind of place. Destination below only lists this kind.",
     "ini": "[MapSelector] Category",
     "type": "choice",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Destination",
     "help": "Map or area to travel to. You arrive at its normal entrance.",
     "ini": "[MapSelector] Destination",
     "type": "choice",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Travel now",
     "help": "Travels right away (only while walking in the field). Goes back to OFF when the trip starts.",
     "ini": "[MapSelector] TravelNow",
     "type": "action",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Travel key",
     "help": "Travel to the chosen destination (only while walking in the field).",
     "ini": "[MapSelector] TravelKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "perfmeter",
   "name": "PerfMeter",
   "menu": "PerfMeter",
   "dll": "PerfMeter.dll",
   "category": "tools",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Measures what slows each frame down and writes it to PerfMeter.txt. Changes nothing.",
   "options": [
    {
     "label": "Measure key",
     "help": "One beep when it starts, two when the report is ready.",
     "ini": "[PerfMeter] Key",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Seconds to measure",
     "help": "Stay in the spot you want to check until you hear two beeps.",
     "ini": "[PerfMeter] Seconds",
     "type": "slider",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "skinselector",
   "name": "SkinSelector",
   "menu": "SkinSelector",
   "dll": "SkinSelector.dll",
   "category": "tools",
   "released": false,
   "games": [
    "firis",
    "lydie"
   ],
   "description": "Pick the skin, animation set and facial expressions of the playable character. Changes show after the next area change.",
   "options": [
    {
     "label": "Firis skin group",
     "help": "The skin arrows go through this group. Enter on the skin lists them all.",
     "ini": "[SkinSelector] FirisSkinGroup",
     "type": "choice",
     "choices": [
      "Atelier Sophie",
      "Atelier Firis",
      "Lydie & Suelle",
      "NPCs",
      "Enemies",
      "Objects and other",
      "Barrel Mods"
     ],
     "games": [
      "firis"
     ]
    },
    {
     "label": "Firis skin",
     "help": "Model and textures. * = unused model. Shows after an area change.",
     "ini": "[SkinSelector] FirisSkin",
     "type": "choice",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Firis animations",
     "help": "Animation set. 'From skin' = the one that comes with the skin.",
     "ini": "[SkinSelector] FirisAnim",
     "type": "choice",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Firis face",
     "help": "Facial expressions. 'From skin' = the ones that come with the skin.",
     "ini": "[SkinSelector] FirisFace",
     "type": "choice",
     "games": [
      "firis"
     ]
    },
    {
     "label": "Lydie skin group",
     "help": "The skin arrows go through this group. Enter on the skin lists them all.",
     "ini": "[SkinSelector] LydieSkinGroup",
     "type": "choice",
     "choices": [
      "Atelier Sophie",
      "Atelier Firis",
      "Lydie & Suelle",
      "NPCs",
      "Enemies",
      "Objects and other",
      "Barrel Mods"
     ],
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Lydie skin",
     "help": "Model and textures. * = unused model. Shows after an area change.",
     "ini": "[SkinSelector] LydieSkin",
     "type": "choice",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Lydie animations",
     "help": "Animation set. 'From skin' = the one that comes with the skin.",
     "ini": "[SkinSelector] LydieAnim",
     "type": "choice",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Lydie face",
     "help": "Facial expressions. 'From skin' = the ones that come with the skin.",
     "ini": "[SkinSelector] LydieFace",
     "type": "choice",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Suelle skin group",
     "help": "The skin arrows go through this group. Enter on the skin lists them all.",
     "ini": "[SkinSelector] SuelleSkinGroup",
     "type": "choice",
     "choices": [
      "Atelier Sophie",
      "Atelier Firis",
      "Lydie & Suelle",
      "NPCs",
      "Enemies",
      "Objects and other",
      "Barrel Mods"
     ],
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Suelle skin",
     "help": "Model and textures. * = unused model. Shows after an area change.",
     "ini": "[SkinSelector] SuelleSkin",
     "type": "choice",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Suelle animations",
     "help": "Animation set. 'From skin' = the one that comes with the skin.",
     "ini": "[SkinSelector] SuelleAnim",
     "type": "choice",
     "games": [
      "lydie"
     ]
    },
    {
     "label": "Suelle face",
     "help": "Facial expressions. 'From skin' = the ones that come with the skin.",
     "ini": "[SkinSelector] SuelleFace",
     "type": "choice",
     "games": [
      "lydie"
     ]
    }
   ]
  },
  {
   "id": "timewarp",
   "name": "TimeWarp",
   "menu": "TimeWarp",
   "dll": "TimeWarp.dll",
   "category": "tools",
   "released": false,
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "description": "Slow motion and fast forward, just for fun. Press the key to cycle speeds; Shift + key goes back to normal.",
   "options": [
    {
     "label": "Game speed",
     "help": "Slow motion or fast forward. Just for fun.",
     "ini": "[TimeWarp] Speed",
     "type": "choice",
     "choices": [
      "0.25x",
      "0.5x",
      "1x (normal)",
      "2x",
      "3x",
      "4x",
      "6x",
      "8x",
      "10x"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Cycle speed key",
     "help": "Key: next speed. Shift + key: back to 1x.",
     "ini": "[TimeWarp] CycleKey",
     "type": "key",
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Speed indicator",
     "help": "Small label with the current speed.",
     "ini": "[TimeWarp] Indicator",
     "type": "choice",
     "choices": [
      "While not 1x",
      "On change",
      "Off"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    },
    {
     "label": "Indicator place",
     "help": "Where the label sits on the screen.",
     "ini": "[TimeWarp] IndicatorPosition",
     "type": "choice",
     "choices": [
      "Top center",
      "Top left",
      "Top right",
      "Bottom left",
      "Bottom right"
     ],
     "games": [
      "sophie",
      "firis",
      "lydie"
     ]
    }
   ]
  }
 ]
};
