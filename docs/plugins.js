// The Barrel Plugins in each zip, and more mods.
window.BARREL_DATA = {
 "plugins": [
  {
   "id": "sophie-fixes",
   "name": "Sophie Fixes",
   "games": [
    "sophie"
   ],
   "version": {
    "sophie": "1.0.1"
   },
   "about": "Problems of the PC version, without changing how the game plays.",
   "description": [
    "**Controller fix**: No more stutter when no controller is connected.",
    "**Fix mouse camera**: Speed no longer depends on the FPS.",
    "**Skip GPU wait**: Fewer FPS drops.",
    "**Menu mouse fix**: A still mouse no longer takes the selection. Move the mouse to select with it again.",
    "**World map cursor fix**: Cursor speed no longer depends on the FPS.",
    "**Title screen fix**: The logo is no longer stretched.",
    "**Character pop-in fix**: People, enemies and objects appear all at once. They stay hidden until the last one loads.",
    "**Multi-core loading**: Areas load faster. Several processor cores unpack the files instead of one.",
    "**Text style**: Shape and size of the English letters."
   ],
   "fixes": {
    "sophie": [
     "A controller turned on while playing, through BetterJoy, DS4Windows and similar programs, could stay unresponsive.",
     "A fake \"Please wait\" screen of 0.5 seconds, with nothing loading, when you pick Load Game on the title.",
     "Two more fixed waits before the save list: 0.3 seconds on the title and 1 second in the list.",
     "A fixed 1.5 second wait when opening Save or Load inside the game.",
     "\"Now Loading\" was forced on screen when entering a save, even when nothing needed loading.",
     "Photo mode loaded every party member's poses one file at a time, with the game frozen.",
     "The mouse cursor appeared every time you gathered something."
    ]
   }
  },
  {
   "id": "journey-fixes",
   "name": "Journey Fixes",
   "games": [
    "firis"
   ],
   "version": {
    "firis": "1.0.1"
   },
   "about": "Problems of the PC version, without changing how the game plays.",
   "description": [
    "**Controller fix**: No more stutter when no controller is connected.",
    "**Fix mouse camera**: Speed no longer depends on the FPS.",
    "**Faster area loading**: Shortens the game's pauses between loading steps.",
    "**Skip GPU wait**: Fewer FPS drops.",
    "**Menu mouse fix**: A still mouse no longer takes the selection. Move the mouse to select with it again.",
    "**Chain finisher buttons**: The first and fourth characters now show the right controller button.",
    "**Talk to big characters**: Lets you talk to the cows. Their lines were already in the game.",
    "**Quick file search**: Shorter freezes when new people arrive. The game looks only in the folder it needs, not through all its files.",
    "**Multi-core loading**: Areas load faster. Several processor cores unpack the files instead of one."
   ],
   "fixes": {
    "firis": [
     "A controller turned on while playing, through BetterJoy, DS4Windows and similar programs, could stay unresponsive.",
     "A fake \"Please wait\" screen of 0.5 seconds, with nothing loading, when you pick Load Game on the title.",
     "A fixed 1.5 second wait when opening Save or Load inside the game.",
     "\"Now Loading\" was forced on screen when entering a save, even when nothing needed loading.",
     "Clothes and hair moved differently depending on the FPS. They now move as at 30 FPS, the rate they were made for."
    ]
   }
  },
  {
   "id": "gallery-fixes",
   "name": "Gallery Fixes",
   "games": [
    "lydie"
   ],
   "version": {
    "lydie": "1.0.1"
   },
   "about": "Problems of the PC version, without changing how the game plays.",
   "description": [
    "**Controller fix**: No more stutter when no controller is connected.",
    "**Fix mouse camera**: Speed no longer depends on the FPS.",
    "**Faster area loading**: Shortens the game's pauses between loading steps.",
    "**Skip GPU wait**: Fewer FPS drops.",
    "**Menu mouse fix**: A still mouse no longer takes the selection. Move the mouse to select with it again.",
    "**Move after using items**: No more waiting after using an item on something in the field.",
    "**Early character loading**: Areas load faster from your second visit. Characters load at the same time as the map, not after it.",
    "**Multi-core loading**: Areas load faster. Several processor cores unpack the files instead of one."
   ],
   "fixes": {
    "lydie": [
     "A controller turned on while playing, through BetterJoy, DS4Windows and similar programs, could stay unresponsive.",
     "A fake \"Please wait\" screen of 0.5 seconds, with nothing loading, when you pick Load Game on the title.",
     "\"Now Loading\" was forced on screen when entering a save, even when nothing needed loading.",
     "Clothes and hair moved differently depending on the FPS. They now move as at 30 FPS, the rate they were made for.",
     "The mouse did not work in the Dressing Room.",
     "The game froze for up to 0.1 seconds on a voice line, such as when attacking repeatedly in the field.",
     "END GAME on the title could hang the game for over a minute before closing.",
     "The painting map had streaks past its frame."
    ]
   }
  },
  {
   "id": "graphics",
   "name": "Graphics",
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "version": {
    "sophie": "1.0.1",
    "firis": "1.0.0",
    "lydie": "1.0.0"
   },
   "about": "Screen and image settings, without the launcher.",
   "description": {
    "sophie": [
     "**Max FPS**: Above 60, things like the map go faster.",
     "**VSync**: No screen tearing.",
     "**Mode**: Windowed, Borderless or Off.",
     "**Auto pause**: When you switch to another window. Sound stops too.",
     "**Internal resolution**: Original matches the window. Higher is sharper but slower.",
     "**Anti-aliasing**: Smooths jagged edges. SMAA is sharper than FXAA.",
     "**Point lights**: Lamps and other small sources.",
     "**Glow**: Around bright lights.",
     "**Anisotropic filtering**: Sharper ground and walls seen at an angle.",
     "**Draw distance**: Higher costs more CPU.",
     "**Puddles**: Water lets you see the ground underneath.",
     "**HUD position**: For windows wider than 16:9.",
     "**Shadows**"
    ],
    "firis": [
     "**Max FPS**: Above 60, things like the map go faster.",
     "**VSync**: No screen tearing.",
     "**Mode**: Windowed, Borderless or Off.",
     "**Auto pause**: When you switch to another window. Sound stops too.",
     "**Internal resolution**: Original matches the window. Higher is sharper but slower.",
     "**Anti-aliasing**: Smooths jagged edges. SMAA is sharper than FXAA.",
     "**SSAO**: Soft shadows where objects meet.",
     "**Reflections**: On water and floors.",
     "**Bloom**: Glow around bright lights.",
     "**Depth of field**: Blurs only distant scenery.",
     "**Anisotropic filtering**: Sharper ground and walls seen at an angle.",
     "**Ground textures**: Only grass, dirt, sand and snow.",
     "**Draw distance**: Higher costs more CPU.",
     "**HUD position**: For windows wider than 16:9.",
     "**Shadows**"
    ],
    "lydie": [
     "**Max FPS**: Above 60, things like the map go faster.",
     "**VSync**: No screen tearing.",
     "**Mode**: Windowed, Borderless or Off.",
     "**Auto pause**: When you switch to another window. Sound stops too.",
     "**Internal resolution**: Original matches the window. Higher is sharper but slower.",
     "**Anti-aliasing**: Smooths jagged edges. SMAA is sharper than FXAA.",
     "**SSAO**: Soft shadows where objects meet.",
     "**Reflections**: On water and floors.",
     "**Bloom**: Glow around bright lights.",
     "**Anisotropic filtering**: Sharper ground and walls seen at an angle.",
     "**HUD position**: For windows wider than 16:9.",
     "**Shadows**"
    ]
   },
   "fixes": {
    "sophie": [
     "In full screen the game minimized itself when it lost focus, so screenshots and window capture failed. It now runs windowed or borderless.",
     "The image did not follow the window size. It now does, without restarting.",
     "In windows wider than 16:9 the interface was stretched. It now keeps its shape, and the 3D shows more at the sides.",
     "Shadows were cut into jagged pieces and detached from the feet.",
     "The glow around lights shrank above 1080p. It now looks the same at any resolution.",
     "The Windows cursor stayed on screen after returning to the game's window."
    ],
    "firis": [
     "In full screen the game minimized itself when it lost focus, so screenshots and window capture failed. It now runs windowed or borderless.",
     "The image did not follow the window size. It now does, without restarting.",
     "In windows wider than 16:9 the interface was stretched. It now keeps its shape, and the 3D shows more at the sides.",
     "Six big maps had blockier shadows than the rest. They now use the same shadow layout.",
     "Floor reflections stopped halfway and got blurrier or sharper above 1080p. They now look the same at any resolution.",
     "The glow around lights shrank above 1080p. It now looks the same at any resolution."
    ],
    "lydie": [
     "In full screen the game minimized itself when it lost focus, so screenshots and window capture failed. It now runs windowed or borderless.",
     "The image did not follow the window size. It now does, without restarting.",
     "In windows wider than 16:9 the interface was stretched. It now keeps its shape, and the 3D shows more at the sides.",
     "Shadows drew stripes on skin and ground.",
     "Characters got jagged shadows where light grazes them.",
     "Floor reflections stopped halfway and got blurrier or sharper above 1080p. They now look the same at any resolution.",
     "The glow around lights shrank above 1080p. It now looks the same at any resolution."
    ]
   }
  },
  {
   "id": "controller",
   "name": "Controller",
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "version": {
    "sophie": "1.1.1",
    "firis": "1.1.1",
    "lydie": "1.1.1"
   },
   "about": "Buttons, icons, vibration and camera.",
   "description": {
    "sophie": [
     "**Button icons**: Auto follows the controller you plug in.",
     "**Confirm button**: Applies when this menu closes.",
     "**Vibration**: The option the PC version removed.",
     "**Walk key**: Hold it to walk instead of running.",
     "**Camera Autocorrect**: Turns the camera behind you as you walk; Dynamic does it only with a controller.",
     "**Key Input Settings**: Saved in the game's Setting.ini, like the Launcher.",
     "**Enable Mouse Operation**"
    ],
    "firis": [
     "**Button icons**: Auto follows the controller you plug in.",
     "**Confirm button**: Applies when this menu closes.",
     "**Vibration**: The option the PC version removed.",
     "**Walk key**: Hold it to walk instead of running.",
     "**Camera Autocorrect**: Turns the camera behind you as you walk; Dynamic does it only with a controller.",
     "**Key Input Settings**: Saved in the game's Setting.ini, like the Launcher.",
     "**Enable Mouse Operation**"
    ],
    "lydie": [
     "**Button icons**: Auto follows the controller you plug in.",
     "**Confirm button**: Applies when this menu closes.",
     "**Walk key**: Hold it to walk instead of running.",
     "**Camera Autocorrect**: Turns the camera behind you as you walk; Dynamic does it only with a controller.",
     "**Key Input Settings**: Saved in the game's Setting.ini, like the Launcher.",
     "**Enable Mouse Operation**"
    ]
   },
   "fixes": {
    "sophie": [
     "Without a controller the game still started with Xbox icons. It now starts with keyboard icons."
    ],
    "firis": [
     "Without a controller the game still started with Xbox icons. It now starts with keyboard icons."
    ],
    "lydie": [
     "Without a controller the game still started with Xbox icons. It now starts with keyboard icons.",
     "The PC version removed the Vibration option. It is back in Settings."
    ]
   }
  }
 ],
 "extras": [
  {
   "id": "improvements",
   "name": "Improvements",
   "zip": "Improvements",
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "version": {
    "sophie": "1.0.0",
    "firis": "1.0.0",
    "lydie": "1.0.0"
   },
   "category": "qol",
   "about": "Small conveniences for exploring, menus and maps, such as seeing what a gathering point can give."
  },
  {
   "id": "nomanuallink",
   "name": "No Manual Link",
   "zip": "NoManualLink",
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "version": {
    "sophie": "1.0.0",
    "firis": "1.0.0",
    "lydie": "1.0.0"
   },
   "category": "qol",
   "about": "Keeps Show Manual in the main menu from opening your web browser."
  },
  {
   "id": "fastloader",
   "name": "Fast Loader",
   "zip": "FastLoader",
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "version": {
    "sophie": "1.0.0",
    "firis": "1.0.0",
    "lydie": "1.0.0"
   },
   "category": "qol",
   "about": "Skips the logos and the opening movie, and can load your last save at startup."
  },
  {
   "id": "lydietime",
   "name": "Lydie & Suelle Time",
   "zip": "LydieTime",
   "games": [
    "firis"
   ],
   "version": {
    "firis": "1.0.0"
   },
   "category": "qol",
   "about": "Time passes in real time while you explore, like in Lydie & Suelle."
  },
  {
   "id": "alchemymastery",
   "name": "Alchemy Mastery",
   "zip": "AlchemyMastery",
   "games": [
    "firis"
   ],
   "version": {
    "firis": "1.0.0"
   },
   "category": "qol",
   "about": "Each synthesis gives more mastery points: x2 at alchemy Lv 10, x5 at Lv 20, x10 at Lv 30 and x26 at Lv 50, where one synthesis masters a recipe."
  },
  {
   "id": "broommusic",
   "name": "Broom Music",
   "zip": "BroomMusic",
   "games": [
    "firis"
   ],
   "version": {
    "firis": "1.0.0"
   },
   "category": "qol",
   "about": "Keeps the broom music playing for the whole ride, even when you cross into another music zone."
  },
  {
   "id": "suellegun",
   "name": "Suelle Gun",
   "zip": "SuelleGun",
   "games": [
    "lydie"
   ],
   "version": {
    "lydie": "1.0.1"
   },
   "category": "lore",
   "about": "Suelle draws her guns in the field to break objects, provoke enemies from afar and defeat the weak ones without a battle."
  },
  {
   "id": "twinfollow",
   "name": "Twin Follow",
   "zip": "TwinFollow",
   "games": [
    "lydie"
   ],
   "version": {
    "lydie": "1.0.1"
   },
   "category": "lore",
   "about": "The twin you are not playing walks behind you in the field, with her own walk and run animations."
  },
  {
   "id": "nolp",
   "name": "No LP",
   "zip": "NoLP",
   "games": [
    "firis"
   ],
   "version": {
    "firis": "1.0.0"
   },
   "category": "qol",
   "about": "Walking, gathering and fighting cost no LP, with no gauge and no tired warnings."
  },
  {
   "id": "mapselector",
   "name": "Map Selector",
   "zip": "MapSelector",
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "version": {
    "sophie": "1.0.0",
    "firis": "1.0.0",
    "lydie": "1.0.0"
   },
   "category": "dev",
   "about": "Travel to any map or area. Back up SAVEDATA first: jumping ahead of the story can break your progress."
  },
  {
   "id": "eventselector",
   "name": "Event Selector",
   "zip": "EventSelector",
   "games": [
    "sophie",
    "firis",
    "lydie"
   ],
   "version": {
    "sophie": "1.0.0",
    "firis": "1.0.0",
    "lydie": "1.0.0"
   },
   "category": "dev",
   "about": "Mark any event as seen or not seen, or play it. Back up SAVEDATA first: it can break your story progress."
  },
  {
   "id": "itemselector",
   "name": "Item Selector",
   "zip": "ItemSelector",
   "games": [
    "firis"
   ],
   "version": {
    "firis": "1.0.0"
   },
   "category": "dev",
   "about": "Add any item to your basket, or to the container inside the atelier, with the quality and traits you want."
  },
  {
   "id": "nobackpack",
   "name": "No Backpack",
   "zip": "NoBackpack",
   "games": [
    "firis"
   ],
   "version": {
    "firis": "1.0.0"
   },
   "category": "qol",
   "about": "Removes Firis' backpack, like in the prologue. Only her look changes."
  },
  {
   "id": "corneriaduplicates",
   "name": "Corneria Duplicates",
   "zip": "CorneriaDuplicates",
   "games": [
    "firis"
   ],
   "version": {
    "firis": "1.0.0"
   },
   "category": "lore",
   "about": "The Corneria doll in your atelier copies the items you synthesized, like in the rest of the trilogy."
  }
 ],
 "extraGroups": [
  {
   "id": "qol",
   "title": "Quality of life"
  },
  {
   "id": "lore",
   "title": "Lore-friendly",
   "line": "Mods that don't break the story."
  },
  {
   "id": "dev",
   "title": "Game-breaking / Dev"
  }
 ]
};
