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
   "about": "Small conveniences for exploring, menus and maps.",
   "description": {
    "sophie": [
     "**Gathering balloon**: Shows what a gathering point can give. Items new to you show in gray.",
     "**Hide Move/Camera help**: From the button bar shown when you stand still."
    ],
    "firis": [
     "**Gathering balloon**: Shows what a gathering point can give. Items new to you show in gray.",
     "**Event icon on characters**: ! = talking to them starts an event. ? = they have a quest or wait for an item.",
     "**World map event marks**: Star = main story. ! = event. ? = quest to talk about or deliver.",
     "**Fast travel from the world map**: Opened from the area map, like at a campfire. No time passes.",
     "**Sort the save list**: Last saved, Slot number or Play time, from the button bar. Pick the active one again to flip it.",
     "**Air Drop gauge on foot**: Air left while you walk underwater, on the ship's gauge.",
     "**Hide Move/Camera help**: From the button bar shown when you stand still."
    ],
    "lydie": [
     "**Gathering balloon**: Shows what a gathering point can give. Items new to you show in gray.",
     "**Recipe hint pages**: Related Item also works on recipe hints and opens the page of what they ask for.",
     "**Cold Idle**: In the snow, the twin you control starts to shiver after standing still for a while.",
     "**Always Snow in Morrakis Range**: In Fated Foothills and Eternal Peak. Other places keep their weather.",
     "**Hide Move/Camera help**: From the button bar shown when you stand still."
    ]
   }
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
   "about": "Keeps Show Manual in the main menu (SELECT / M) from opening the web browser.",
   "description": [
    "**Show Manual**: QR only keeps just the QR screen. Vanilla opens the browser, as the game ships."
   ]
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
   "about": "Faster startup.",
   "description": {
    "sophie": [
     "**Skip logos**: Koei Tecmo and Gust.",
     "**Skip opening**: The movie before the title screen.",
     "**Load last save**: Hold Ctrl to skip it.",
     "**Skip forced loading**: Show Now Loading only when a load takes more than a second."
    ],
    "firis": [
     "**Skip logos**: Koei Tecmo and Gust.",
     "**Skip opening**: The movie before the title screen.",
     "**Load last save**: Hold Ctrl to skip it."
    ],
    "lydie": [
     "**Skip logos**: Koei Tecmo and Gust.",
     "**Skip opening**: The movie before the title screen.",
     "**Load last save**: Hold Ctrl to skip it."
    ]
   }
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
   "description": [
    "**Clock, Real time**: 1 minute every half second while you explore. Walking costs nothing.",
    "**Gathering time, Free**: Instead of 30 minutes each.",
    "**Sun and shadows, Moving**: All day, the moon too. The sky changes slowly.",
    "**Weather zones, Steady**: The sky does not flip when you step on a zone's edge.",
    "Original on any option keeps it as in Firis."
   ]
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
   "description": [
    "**Plays**: Always keeps it for the whole ride, even across music zones. Never leaves the area's music playing."
   ]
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
   "about": "Break objects, provoke enemies from afar and defeat the weak ones without a battle. Only with Suelle; her kick stays the same.",
   "description": [
    "**Shot damage**: A kick does 1. Most objects have 5.",
    "**One-shot weak enemies**: Common enemies this many levels below your party, without a battle. 0 turns it off.",
    "**Angry enemies**: Those that survive a shot chase you this much faster, up to 3 shots. 0 turns it off.",
    "**Angry enemies jump**: Over short obstacles, with one of their own attacks.",
    "**Disrespecting the dead**: Shoot there and the bullet comes back. It is a real defeat: she loses part of the basket and wakes up at home."
   ]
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
   "about": "The twin you are not playing walks behind you in the field, with her own walk and run animations.",
   "description": [
    "**Distance**: Behind you, in cm.",
    "**Change twins in the field**: While standing still, the button bar offers Change Character: you take over the other twin on the spot.",
    "**Twin helps you break things**: When you keep hitting an object with a life bar. You still land the last hit, and you get the items from her hits as well."
   ]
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
   "about": "Walking, gathering and fighting cost nothing; no gauge and no tired warnings."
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
   "about": "Travel to any map or area.",
   "description": [
    "**Enabled**: Back up SAVEDATA first! Jumping ahead of the story can break progress.",
    "**Destination**: You arrive at its normal entrance.",
    "**Travel now**: Only while walking in the field. Goes back to Off when the trip starts."
   ]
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
   "about": "Mark any event as seen or not seen, or play it.",
   "description": [
    "**Enabled (game breaking)**: Back up SAVEDATA first.",
    "**Group**: Tag prefix. All events are listed, unused and test ones too.",
    "**Seen**: In the loaded game. Map objects update when you re-enter the map.",
    "**Play now**: When you close this menu, while walking in the field."
   ]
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
   "about": "A testing tool. Items go to your basket, or to the container inside the atelier.",
   "description": [
    "**Enabled**: Added items stay if you save your game.",
    "**Add items**: Any item, with its quality and traits."
   ]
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
   "about": "Like in the prologue. Cosmetic only."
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
   "about": "The doll in your atelier copies the items you synthesized, like in the rest of the trilogy.",
   "description": [
    "**Enabled**: Talking to her asks first.",
    "**Copy cost**: Milk Points per copy = this x the item's price (or its quality, if higher)."
   ]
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
