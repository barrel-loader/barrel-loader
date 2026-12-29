// Lo que dicen los archivos fuente de los eventos de Firis, traducido. Va en el
// mismo orden que kFirisTitles y se suma a esos títulos.
// Generado por tools/gen_eventselector_firis_info.py; no editar a mano.
#pragma once

struct EventInfo {
  const char* title;  // título interno, si kFirisTitles enseña un diálogo
  // Dónde y cómo empieza, qué pide, qué sigue, opciones, la escena, reparto,
  // mapa y música, comentario de los devs. nullptr = no hay.
  const char* text[8];
};

inline constexpr EventInfo kFirisInfo[] = {
    {nullptr, {nullptr, nullptr, nullptr, nullptr, "Placeholder text: \"Please give us a message about this game (30 seconds to 2 minutes)\"", "Firis, Liane, Ilmeria, Drossel, Shanon, Heintz, Revy, Kald, Angriff, Oskar, Sophie, Edel, Dion, Aurelie, Ren, Norbert, Kirsche, Tiana, Anne, Luis, Escha, Bernd, Lukas, Nicola, Kai, Mea, Nanna, Henrikka, Plachta, Julio, Fritz, Pamela, Logy, Meklet, Atomina", nullptr, nullptr}},  // AA01_010
    {"Walking the Underground Town", {"Ertona, plaza. Start a New Game from the title screen", nullptr, "MM01_020 \"The Underground Town and a Girl\"", nullptr, nullptr, "Firis", "Music: EV_UNDERGROUND01_A", nullptr}},  // MM01_010
    {"The Underground Town and a Girl", {"Ertona", "Right after MM01_010 \"Walking the Underground Town\"", "MM01_030 \"Her \"Job\"\"", nullptr, nullptr, "Liane, Firis", "Map: Ertona. Music: EV_UNDERGROUND01_B", nullptr}},  // MM01_020
    {"Her \"Job\"", {"Ertona, mine", "Right after MM01_020 \"The Underground Town and a Girl\"", nullptr, "Yes / No", nullptr, "Bernd, Firis", "Map: Ertona. Music: EV_UNDERGROUND01_A, SY_TUTORIAL01", nullptr}},  // MM01_030
    {"Her \"Job\": blocked path", {"Ertona, mine. Try to leave the mine without finishing the gathering", nullptr, nullptr, nullptr, nullptr, "Bernd, Firis", "Map: Ertona", nullptr}},  // MM01_040
    {"After the \"Job\"", {"Ertona, mine. Gather from every gathering point", nullptr, nullptr, nullptr, nullptr, "Bernd, Firis", "Map: Ertona. Music: EV_DAILY01_A", nullptr}},  // MM01_050
    {"Feelings for the Door", {"Ertona, in front of the door. Reach the area in front of the door", "MM01_050 \"After the \"Job\"\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Ertona. Music: EV_FIRIS01_A, EV_LIANE01_A", nullptr}},  // MM01_060
    {"Liane Back from Work", {"Enter the plaza", nullptr, nullptr, nullptr, nullptr, "Bernd, Liane, Firis", "Map: Ertona. Music: EV_DAILY01_B", nullptr}},  // MM01_070
    {"Back Home", {"Ertona, Firis' house. Enter Firis' house", "MM01_070 \"Liane Back from Work\"", "MM01_090 \"The Usual Morning\"", nullptr, nullptr, "Firis, Liane, Nicola, Lukas", "Map: Ertona, Firis' House. Music: EV_UNDERGROUND01_A, SY_PASS01", nullptr}},  // MM01_080
    {"The Usual Morning", {"Ertona, Firis' house", "Right after MM01_080 \"Back Home\"", nullptr, nullptr, nullptr, "Firis, Lukas, Nicola", "Map: Firis' House. Music: EV_DAILY02_A", nullptr}},  // MM01_090
    {"The Place Where Light Shines", {"Ertona, where light shines in (underground lake shore). Go to the shore of the underground lake", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Ertona. Music: EV_DAILY01_A, EV_COMICAL02_A", nullptr}},  // MM01_100
    {"The Place Where Light Shines: blocked path", {"Ertona, outside Firis' house. Use the door of Firis' house", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM01_110
    {"An Encounter with a Bang", {"Ertona, in front of the door. Come to the door", nullptr, nullptr, nullptr, "Shows event art 01; can give a trophy", "Firis, Sophie, Plachta", "Map: Ertona. Music: EV_SUNSET01_A, EV_COMICAL03_B, EV_HAPPY01_C", nullptr}},  // MM01_120
    {"The Repaired Door", {"Ertona, in front of the door. Examine the door", "MM01_120 \"An Encounter with a Bang\"; only if MM01_160 \"Sophie's Portable Atelier\" has not happened", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM01_130
    {"Firis' \"Job\"", {"Ertona, plaza (unsure). Enter the plaza", "MM01_120 \"An Encounter with a Bang\"", nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Map: Ertona. Music: EV_DAILY02_A", nullptr}},  // MM01_140
    {"The \"Outside\" World", {"Ertona, area outside Firis' house. Enter the area outside Firis' house", nullptr, nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Map: Ertona. Music: EV_DAILY02_B", nullptr}},  // MM01_150
    {"Sophie's Portable Atelier", {"Ertona, beside Firis' house. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Map: Ertona. Music: EV_DAILY01_D", nullptr}},  // MM01_160
    {"Sophie's Portable Atelier: blocked path", {"Ertona, outside Firis' house. Try to leave the area outside Firis' house", nullptr, nullptr, nullptr, nullptr, "Sophie, Firis", "Map: Ertona. Music: TM_UNDERGROUND01", nullptr}},  // MM01_170
    {"The Atelier in the Tent", {"The atelier. Enter the atelier", "MM01_160 \"Sophie's Portable Atelier\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Music: EV_HAPPY01_A, SY_ITEM01, FM_ATELIER01", "Keep the screen black"}},  // MM01_180
    {"The Atelier in the Tent: blocked path", {"The atelier. Try to leave the tent", "MM01_180 \"The Atelier in the Tent\"; only if MM01_200 or MM01_205 have not happened", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", nullptr, nullptr}},  // MM01_190
    {"First Synthesis A", {"The atelier. Use the cauldron", nullptr, nullptr, nullptr, nullptr, "Sophie, Firis", "Map: Atelier", "A synthesis where you pick the materials, like the start of the previous game...?"}},  // MM01_200
    {"First Synthesis B", {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Map: Atelier, Ertona", nullptr}},  // MM01_205
    {"First Synthesis: blocked path", {"Ertona, outside the atelier. Try to enter the atelier", "MM01_200 or MM01_205; only if MM01_220 \"Excited Firis\" has not happened", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM01_210
    {"Excited Firis", {"Ertona, Firis' house. Enter Firis' house", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Lukas, Nicola", "Map: Firis' House. Music: EV_DAILY01_A, SY_PASS01, EV_DAILY02_B", nullptr}},  // MM01_220
    {"If Only I Had Alchemy", {"Ertona, near the atelier. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Sophie, Lukas, Bernd", "Map: Ertona. Music: EV_COMICAL02_B, EV_FIRIS01_A", nullptr}},  // MM01_230
    {"Please Make Me Your Apprentice!", {"Ertona, the atelier. Enter the atelier", "MM01_230 \"If Only I Had Alchemy\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Music: EV_DAILY02_C", nullptr}},  // MM01_240
    {"Please Make Me Your Apprentice: blocked path", {"Try to go outside or enter the atelier", "MM01_240 \"Please Make Me Your Apprentice!\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM01_250
    {"A Family Fight", {"Ertona, Firis' house. Enter Firis' house", "MM01_240 \"Please Make Me Your Apprentice!\"", "MM01_270 \"Feelings\"", nullptr, nullptr, "Firis, Nicola, Sophie, Lukas", "Map: Firis' House. Music: EV_UNDERGROUND01_A, EV_SERIOUS01_B", nullptr}},  // MM01_260
    {"Feelings", {"Ertona, in front of the door", "Right after MM01_260 \"A Family Fight\"", nullptr, nullptr, nullptr, "Sophie, Firis", "Map: Ertona. Music: EV_SERIOUS01_A, EV_HAPPY01_C", nullptr}},  // MM01_270
    {"The Condition for Alchemy", {"Ertona, outside Firis' house. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Liane, Bernd, Firis, Sophie", "Map: Ertona. Music: EV_UNDERGROUND01_A, EV_DAILY01_B", nullptr}},  // MM01_280
    {"The Condition for Alchemy: blocked path", {"Ertona, outside Firis' house. Use the door of Firis' house", "MM01_280 \"The Condition for Alchemy\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM01_290
    {"Alchemy Lessons", {"Ertona, the atelier. Enter the atelier", "MM01_280 \"The Condition for Alchemy\"", nullptr, nullptr, nullptr, "Plachta, Sophie, Firis", "Map: Atelier. Music: EV_DAILY01_A, SY_PASS01, EV_HAPPY01_B", "A date about 2 months before the exam year"}},  // MM02_010
    {"Building the Basics of Alchemy A", {"Ertona, the atelier. Use the cauldron", "MM02_010 \"Alchemy Lessons\"", "MM02_025 \"Building the Basics of Alchemy B\"", nullptr, nullptr, "Sophie, Firis, Plachta", "Map: Atelier", nullptr}},  // MM02_020
    {"Building the Basics of Alchemy B", {nullptr, "Right after MM02_020 \"Building the Basics of Alchemy A\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Map: Atelier", nullptr}},  // MM02_025
    {"Looking for Troubles", {"Ertona, outside the atelier. Leave the atelier", "MM02_020 or MM02_025", nullptr, "Yes / No", "Shows event art 43, 44, 45", "Firis", "Map: Ertona. Music: EV_DAILY02_A, SY_TUTORIAL01", nullptr}},  // MM02_030
    {"The Townspeople's Troubles 1", {"Ertona. Go to a set spot", nullptr, nullptr, nullptr, "Part of a chain quest", "Firis", "Map: Ertona. Music: EV_DAILY01_D", nullptr}},  // MM02_040
    {"The Townspeople's Troubles 2", {"Ertona. Go to a set spot", nullptr, nullptr, nullptr, "Part of a chain quest", "Firis", "Map: Ertona. Music: EV_DAILY01_B", nullptr}},  // MM02_050
    {"The Townspeople's Troubles 3", {"Ertona. Go to a set spot", nullptr, nullptr, nullptr, "Part of a chain quest", "Firis", "Map: Ertona. Music: EV_DAILY01_A", nullptr}},  // MM02_060
    {"I Asked Them, But...", {"Ertona, anywhere. Hear all 3 troubles of the townspeople", nullptr, nullptr, "Yes / No", nullptr, "Firis", "Map: Ertona. Music: EV_DAILY01_B, SY_TUTORIAL01", nullptr}},  // MM02_070
    {"How to Solve the Troubles", {"Ertona, the atelier. Return to the atelier", "MM02_070 \"I Asked Them, But...\"", nullptr, "Yes / No", "Shows event art 48, 49", "Firis, Sophie, Plachta", "Map: Atelier. Music: EV_HAPPY01_C, SY_TUTORIAL01", nullptr}},  // MM02_080
    {"Trouble Solved 1", {"Ertona. Deliver a bomb to the man", "MM02_080 \"How to Solve the Troubles\"", nullptr, nullptr, nullptr, "Firis", "Map: Ertona. Music: EV_DAILY01_D", nullptr}},  // MM02_090
    {"Trouble Solved 2", {"Ertona. Deliver medicine to the young man", "MM02_080 \"How to Solve the Troubles\"", nullptr, nullptr, nullptr, "Firis", "Map: Ertona. Music: EV_HAPPY01_A", nullptr}},  // MM02_100
    {"Trouble Solved 3", {"Ertona. Deliver tanning fluid to the young woman", "MM02_080 \"How to Solve the Troubles\"", nullptr, nullptr, nullptr, "Firis", "Map: Ertona. Music: EV_HAPPY01_B", nullptr}},  // MM02_110
    {"Firis Is Pleased", {"Ertona, plaza. Solve 1 trouble of the townspeople", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Ertona. Music: EV_HAPPY01_B", nullptr}},  // MM02_120
    {"The Elder Talks about the Recommendation", {"Ertona, plaza. Solve 2 troubles of the townspeople", nullptr, nullptr, nullptr, nullptr, "Firis, Bernd, Sophie", "Map: Ertona. Music: EV_DAILY01_C", nullptr}},  // MM02_130
    {"Troubles Solved!", {"Ertona, the atelier. Solve 3 troubles of the townspeople; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Ertona. Music: EV_DAILY01_A", nullptr}},  // MM02_140
    {"Liane Tours the Atelier", {"Ertona, the atelier. After synthesizing in the atelier", "MM02_080 \"How to Solve the Troubles\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta, Liane", "Music: EV_DAILY01_A, EV_TROUBLE01_B", "From here on, Liane is placed in the town as an NPC"}},  // MM02_150
    {"Sophie and Plachta", {"Ertona, the atelier. Be in the atelier", "MM02_150 \"Liane Tours the Atelier\"", nullptr, nullptr, nullptr, "Sophie, Plachta, Firis", "Music: EV_DAILY01_D", nullptr}},  // MM02_160
    {"About the Atelier", {"Ertona, the atelier. Be in the atelier", "MM02_150 \"Liane Tours the Atelier\"", nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Music: EV_DAILY02_A", nullptr}},  // MM02_170
    {"Liane's Snack", {"Ertona, the atelier. After synthesizing", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Music: FM_ATELIER01, SY_ITEM01", nullptr}},  // MM02_180
    {"Liane Cleans Up", {"Ertona, the atelier. After synthesizing", "MM02_180 \"Liane's Snack\"", nullptr, nullptr, nullptr, "Liane, Firis, Sophie, Plachta", "Music: EV_COMICAL01_A", nullptr}},  // MM02_190
    {"A Request from the Elder", {"Ertona, the atelier", "MM02_140 \"Troubles Solved!\"; MM02_190 \"Liane Cleans Up\"", nullptr, "Yes / No", "Part of a chain quest; shows event art 103, 104, 105", "Bernd, Firis, Sophie, Plachta", "Map: Atelier. Music: EV_COMICAL03_A, SY_TUTORIAL01", nullptr}},  // MM02_200
    {"First Battle", {"Ertona, mining district. Go to a set spot", nullptr, nullptr, "Yes / No", "Shows event art 53", "Firis", "Map: Ertona. Music: EV_TROUBLE01_A, SY_TUTORIAL01, EV_TROUBLE01_B", "As far as possible, make it impossible to lose"}},  // MM02_210
    {"First Battle: retry", {"Ertona, mining district. Go to a set spot; can happen any number of times", "Losing the battle of MM02_210 \"First Battle\"", nullptr, nullptr, nullptr, "Firis", "Map: Ertona. Music: EV_TROUBLE01_A", nullptr}},  // MM02_220
    {"Solving the Elder's Trouble", {"Ertona, mining district. Right after the battle", "Winning the battle of MM02_210 \"First Battle\"", nullptr, nullptr, nullptr, "Firis, Bernd", "Map: Ertona. Music: EV_DAILY02_A", nullptr}},  // MM02_230
    {"Task Failed", {"Ertona, the atelier. Deadline reached without solving the town's troubles", nullptr, nullptr, nullptr, nullptr, "Bernd, Firis, Sophie, Plachta, Liane", "Map: Ertona, Atelier. Music: EV_TROUBLE01_B, EV_ENDING02", "Bad ending, so no staff roll and no clear save"}},  // MM02_240
    {"Task Completed", {"Ertona, the atelier. Be in the atelier", "MM02_230 \"Solving the Elder's Trouble\"", "MM02_260 \"The Day before Departure\"", nullptr, nullptr, "Bernd, Firis, Sophie, Plachta, Liane", "Music: FM_ATELIER01, EV_HAPPY01_B, EV_COMICAL01_B, EV_LIANE01_A", "Can't finishing this early just be an advantage for the exam deadline?"}},  // MM02_250
    {"The Day before Departure", {"Ertona, the atelier", "Right after MM02_250 \"Task Completed\"", "MM02_270 \"Departure to Faraway\"", nullptr, "Shows event art 233, 234, 235, 236, 237, 238", "Firis, Sophie, Lukas, Nicola", "Music: SY_PASS01, EV_DAILY02_A", nullptr}},  // MM02_260
    {"Departure to Faraway", {"Ertona, in front of the door", "Right after MM02_260 \"The Day before Departure\"", "MM02_280 \"The Spreading Blue Sky\"", nullptr, nullptr, "Sophie, Bernd, Plachta, Firis, Liane, Lukas, Nicola", "Map: Ertona, Firis' House. Music: EV_SERIOUS01_A, EV_SAD01_B, EV_FIRIS01_C", "Can we show a mouth starting to open and closing again?"}},  // MM02_270
    {"The Spreading Blue Sky", {"Wilderness 2 (large)", "Right after MM02_270 \"Departure to Faraway\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta, Liane", "Map: Parched Plains. Music: EV_HAPPY01_A, EV_SUNSET01_B, SY_ITEM01, EV_HAPPY01_C", nullptr}},  // MM02_280
    {"About the Recommendations", {"The atelier", "Some time after MM02_280 \"The Spreading Blue Sky\"", nullptr, nullptr, "Shows event art 63, 64", "Firis, Liane", "Music: FM_ATELIER01, SY_TUTORIAL01", nullptr}},  // MM02_290
    {"Seeing the World", {"Great grassland. Enter the great grassland", nullptr, nullptr, "Yes / No", "Shows event art 240", "Firis, Liane", "Map: Faave Hills. Music: EV_FIRIS01_A, SY_TUTORIAL01, SY_ITEM01", nullptr}},  // MM03_010
    {"Liane's Book", {"The atelier. Be outside the town; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_DAILY01_A", nullptr}},  // MM03_020
    {"The Genius Alchemist Girl in the Forest (not met yet)", {"Forest 1. Enter forest 1", nullptr, nullptr, nullptr, nullptr, "Firis, Ilmeria, Liane", "Map: Traveler's Grove, Atelier. Music: EV_ILMELIA01_A, EV_DAILY02_A, SY_ITEM01", nullptr}},  // MM03_030
    {"The Genius Alchemist Girl in the Forest (already met)", {"Forest 1. Enter forest 1", nullptr, nullptr, nullptr, nullptr, "Firis, Ilmeria, Liane", "Map: Traveler's Grove, Atelier. Music: EV_ILMELIA01_B, EV_DAILY02_A, SY_ITEM01", nullptr}},  // MM03_040
    {"Sisters Who Don't Look Alike", {"The atelier. Be in the atelier", "MM03_040 or MM03_030", nullptr, nullptr, nullptr, "Ilmeria, Firis, Liane", "Music: EV_DAILY02_A", nullptr}},  // MM03_050
    {"The Reason for the Journey", {"The atelier. Be in the atelier", "MM03_050 \"Sisters Who Don't Look Alike\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_B", nullptr}},  // MM03_060
    {"The One Who Hears and the One Who Doesn't", {"The field", "MM03_060 \"The Reason for the Journey\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Map: Parched Plains. Music: EV_ILMELIA01_E, SY_ITEM01", nullptr}},  // MM03_070
    {"Arriving in Flussheim", {"Flussheim. Enter Flussheim", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Flussheim. Music: TM_LAKESIDE01", nullptr}},  // MM04_010
    {"Irritated Il", {"Flussheim. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Ilmeria, Firis, Liane", "Map: Flussheim. Music: EV_ILMELIA01_A", nullptr}},  // MM04_020
    {"About Halfway?", {"Flussheim, plaza. Go to the plaza", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Kai, Mea", "Map: Flussheim. Music: EV_LAKESIDE01_A", nullptr}},  // MM04_030
    {"Reporting to Il", {"Flussheim, inn. Talk to Il", "MM04_030 \"About Halfway?\"", nullptr, nullptr, nullptr, "Ilmeria, Firis, Liane", "Map: Cocotier Resort. Music: EV_DAILY02_A", nullptr}},  // MM04_040
    {"Flussheim: way to the harbor blocked", {"Flussheim. Try to go to the dock", "MM04_040 \"Reporting to Il\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM04_050
    {"Meeting Logy", {"Flussheim. Approach the smithy", "MM04_020 \"Irritated Il\"", nullptr, nullptr, nullptr, "Firis, Liane, Logy", "Map: Flussheim, Blacksmith Shop. Music: EV_DAILY02_C, EV_TRAVELLER01_A", nullptr}},  // MM04_060
    {"Asking Logy about the Lake Town", {"Flussheim, smithy. Talk to Logy", "MM04_060 \"Meeting Logy\"; MM04_040 \"Reporting to Il\"", nullptr, nullptr, nullptr, "Firis, Logy, Liane", "Map: Blacksmith Shop. Music: EV_TRAVELLER01_B", nullptr}},  // MM04_070
    {"The Girl of the Lake Town", {"Flussheim, plaza. Go to a set spot", "MM04_040 \"Reporting to Il\"; MM04_070 \"Asking Logy about the Lake Town\"", nullptr, nullptr, "You find Mea fishing", "Firis, Liane, Mea, Escha", "Map: Flussheim. Music: EV_DAILY02_C", nullptr}},  // MM04_080
    {"Mea's Shop", {"Flussheim, Mea's shop. Enter Mea's shop", "MM04_080 \"The Girl of the Lake Town\"", nullptr, nullptr, nullptr, "Mea, Firis, Liane", "Map: Mea's Shop. Music: EV_COMICAL01_A", nullptr}},  // MM04_090
    {"Flussheim's Situation", {"Flussheim, Mea's shop. Spend at least 1 Cole at Mea's shop", nullptr, nullptr, nullptr, nullptr, "Mea, Liane, Firis", "Map: Mea's Shop, Flussheim. Music: EV_TROUBLE01_A", nullptr}},  // MM04_100
    {"Seeing the Tornado", {"Flussheim, dock. Has not crossed the tornado by ship yet; go to the dock", "MM04_100 \"Flussheim's Situation\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Shanty Street. Music: EV_ACCIDENT01_D", nullptr}},  // MM04_110
    {"The Alchemist of the Lake", {"Flussheim, Ren's atelier. Enter Ren's atelier", "MM04_100 \"Flussheim's Situation\"", nullptr, nullptr, nullptr, "Mea, Ren, Firis, Liane", "Map: Ren's Atelier. Music: EV_SUNSET01_A", nullptr}},  // MM04_120
    {"Ilmeria, Star of Hope", {"Flussheim. Leave Ren's atelier", "MM04_120 \"The Alchemist of the Lake\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Flussheim. Music: EV_DAILY02_B", nullptr}},  // MM04_130
    {"A New United Front", {"Flussheim, inn. Talk to Ilmeria", "MM04_130 \"Ilmeria, Star of Hope\"", nullptr, nullptr, nullptr, "Ilmeria, Liane, Firis", "Map: Cocotier Resort. Music: EV_ILMELIA01_C, SY_PASS01, EV_ILMELIA01_D", nullptr}},  // MM04_140
    {"Ship Part: Keel 1", {"Flussheim, dock. Talk to Kai", "MM04_140 \"A New United Front\"", nullptr, nullptr, nullptr, "Kai, Firis, Liane", "Map: Shanty Street. Music: EV_LAKESIDE01_A", nullptr}},  // MM05_010
    {"Ship Part: Keel 2", {"Flussheim, dock. Deliver lumber to Kai", "MM05_010 \"Ship Part: Keel 1\"", nullptr, nullptr, nullptr, "Kai, Firis, Liane", "Map: Shanty Street. Music: EV_LAKESIDE01_A", nullptr}},  // MM05_020
    {"Ship Part: Rudder 1", {"Flussheim, Mea's shop. Use Mea's shop", "MM04_140 \"A New United Front\"; only if MM05_060 \"Ship Part: Rudder 4\" has not happened", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM05_030
    {"Ship Part: Rudder 2", {"Flussheim, plaza. Talk to Mea while she is fishing", "MM04_140 \"A New United Front\"", nullptr, nullptr, nullptr, "Mea, Firis, Liane", "Map: Flussheim. Music: EV_DAILY02_A", nullptr}},  // MM05_040
    {"Ship Part: Rudder 3", {"The atelier. After synthesizing the tasty-looking bait", "MM05_040 \"Ship Part: Rudder 2\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_COMICAL01_A", "May need small changes depending on the item's graphic and name"}},  // MM05_050
    {"Ship Part: Rudder 4", {"Flussheim, plaza. Deliver bait to Mea", "MM05_050 \"Ship Part: Rudder 3\"", nullptr, nullptr, nullptr, "Firis, Mea, Liane", "Map: Flussheim. Music: EV_DAILY02_B", nullptr}},  // MM05_060
    {"Ship Part: Rudder 5", {"Flussheim, Mea's shop", "The same day as MM05_060 \"Ship Part: Rudder 4\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM05_070
    {"Ship Part: Rudder 6", {"Flussheim, Mea's shop. Talk to Mea", "MM05_060 \"Ship Part: Rudder 4\"", nullptr, nullptr, nullptr, "Mea, Liane, Firis", "Map: Mea's Shop. Music: EV_DAILY02_C", nullptr}},  // MM05_080
    {"Meeting Escha", {"Flussheim, plaza. Mornings only; Mea's shop is open", "MM04_140 \"A New United Front\"", nullptr, nullptr, nullptr, "Firis, Liane, Escha", "Map: Flussheim. Music: EV_ESCHA01_A", nullptr}},  // MM05_090
    {"Ship Part: Sail 1", {"Flussheim, plaza. In the morning; talk to Escha", "MM05_090 \"Meeting Escha\"", nullptr, nullptr, nullptr, "Escha, Firis, Liane", "Map: Flussheim. Music: EV_ESCHA01_E, SY_PASS01", nullptr}},  // MM05_100
    {"Ship Part: Sail 2", {"Flussheim. Deliver sweets to Escha", nullptr, nullptr, nullptr, nullptr, "Escha, Liane, Firis", "Map: Flussheim. Music: EV_ESCHA01_A", nullptr}},  // MM05_110
    {"Ship Part: Sail 3", {"Flussheim, plaza. Enter the plaza", "MM05_110 \"Ship Part: Sail 2\"", nullptr, nullptr, nullptr, "Escha, Firis, Liane", "Map: Flussheim. Music: EV_ESCHA01_E", nullptr}},  // MM05_120
    {"Ship Part: Armor 1", {"Flussheim, smithy. Talk to Logy", "MM04_140 \"A New United Front\"", nullptr, nullptr, nullptr, "Logy, Firis, Liane", "Map: Blacksmith Shop. Music: EV_TRAVELLER01_A", nullptr}},  // MM05_130
    {"Ship Part: Armor 2", {"Flussheim, smithy. Deliver a certain item to Logy", "MM05_130 \"Ship Part: Armor 1\"", nullptr, nullptr, nullptr, "Logy, Firis, Liane", "Map: Blacksmith Shop. Music: EV_TRAVELLER01_A", nullptr}},  // MM05_140
    {"Ship Part: Armor 3", {"The atelier. Be in the atelier", "MM05_140 \"Ship Part: Armor 2\"; the day after MM05_140 \"Ship Part: Armor 2\", or later", nullptr, nullptr, nullptr, "Liane, Firis", "Music: EV_DAILY02_A", nullptr}},  // MM05_150
    {"Ship Part: Armor 4", {"Flussheim, smithy. Talk to Logy", "MM05_150 \"Ship Part: Armor 3\"", nullptr, nullptr, nullptr, "Firis, Logy, Liane", "Map: Blacksmith Shop. Music: EV_TRAVELLER01_A", nullptr}},  // MM05_160
    {"Il's Efforts 1", {"Flussheim, outside Ren's atelier", "3+ days after MM04_140 \"A New United Front\"; only if MM06_010 \"Everyone's Shipbuilding Plan 1\" has not happened", nullptr, nullptr, nullptr, "Firis, Ilmeria, Ren", "Map: Flussheim, Ren's Atelier. Music: EV_DAILY02_A, EV_SUNSET01_A, EV_DAILY02_B", nullptr}},  // MM05_170
    {"Il's Efforts 2", {"Flussheim, dock. Has thought of 1+ ship part hints", "3+ days after MM05_170 \"Il's Efforts 1\"; only if MM06_010 \"Everyone's Shipbuilding Plan 1\" has not happened", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Map: Shanty Street. Music: EV_LAKESIDE01_D", nullptr}},  // MM05_180
    {"Il's Efforts 3", {"Flussheim, outside Ren's atelier. Has thought of 3+ ship part hints", "3+ days after MM05_180 \"Il's Efforts 2\"; only if MM06_010 \"Everyone's Shipbuilding Plan 1\" has not happened", nullptr, nullptr, nullptr, "Firis, Ilmeria, Ren", "Map: Flussheim, Ren's Atelier. Music: EV_DAILY02_A, EV_ALCHEMIST01_A, EV_DAILY02_C", nullptr}},  // MM05_190
    {"An Unexpected Visitor", {"The atelier. Has thought of 2+ ship part hints; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Sophie, Plachta, Firis, Liane", "Music: EV_HAPPY01_C", nullptr}},  // MM05_200
    {"Sophie and Il", {"Flussheim, the atelier", "MM05_200 \"An Unexpected Visitor\"; the day after MM05_200 \"An Unexpected Visitor\", or later", nullptr, nullptr, nullptr, "Ilmeria, Firis, Sophie", "Music: EV_ILMELIA01_A, EV_COMICAL02_A, EV_DAILY02_A", nullptr}},  // MM05_210
    {"How Old Are You, Liane?", {"Flussheim, the atelier. Sophie is staying in Flussheim; be in the atelier", "MM02_190 \"Liane Cleans Up\"", nullptr, nullptr, nullptr, "Sophie, Plachta, Liane, Firis", "Map: Atelier. Music: EV_DAILY02_A", nullptr}},  // MM05_220
    {"Everyone's Shipbuilding Plan 1", {"The atelier. Has all 4 ship part hints", "MM05_210 \"Sophie and Il\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Flussheim. Music: EV_DAILY02_A", nullptr}},  // MM06_010
    {"Everyone's Shipbuilding Plan 2", {"Flussheim, dock. Approach Kai (and Ren) at the dock", "MM06_010 \"Everyone's Shipbuilding Plan 1\"", nullptr, nullptr, nullptr, "Kai, Firis, Ren", "Map: Shanty Street. Music: EV_LAKESIDE01_A", nullptr}},  // MM06_020
    {"Everyone's Shipbuilding Plan 3", {"Flussheim, Ren's atelier. Talk to Ren", "MM06_020 \"Everyone's Shipbuilding Plan 2\"", nullptr, nullptr, nullptr, "Ren, Firis, Liane", "Map: Ren's Atelier. Music: EV_SUNSET01_A", nullptr}},  // MM06_030
    {"Everyone's Shipbuilding Plan 4", {"The atelier. Enter the atelier; be in Flussheim", "MM06_030 \"Everyone's Shipbuilding Plan 3\"", nullptr, nullptr, nullptr, "Firis, Liane, Sophie, Plachta", "Music: EV_DAILY02_A", nullptr}},  // MM06_040
    {"Everyone's Shipbuilding Plan 5", {"Flussheim, Ren's atelier. Enter Ren's atelier; Sophie has already arrived", "MM06_040 \"Everyone's Shipbuilding Plan 4\"", nullptr, nullptr, nullptr, "Sophie, Ren, Firis, Ilmeria", "Map: Ren's Atelier, Flussheim. Music: EV_HAPPY01_D, EV_DAILY02_C", nullptr}},  // MM06_050
    {"Teasing Il", {"Flussheim, the atelier. Make 2+ ship parts; be in the atelier", "MM06_050 \"Everyone's Shipbuilding Plan 5\"", nullptr, nullptr, nullptr, "Ilmeria, Firis, Liane, Ren", "Music: FM_ATELIER01", nullptr}},  // MM06_060
    {"The Finished Parts", {"The atelier. Finish all 4 ship parts", "MM06_050 \"Everyone's Shipbuilding Plan 5\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_A", "To be changed a bit once the item name is final"}},  // MM06_070
    {"The Finished Cauldron", {"Flussheim, Ren's atelier. Enter Ren's atelier", "MM06_070 \"The Finished Parts\"", nullptr, nullptr, nullptr, "Ilmeria, Sophie, Firis, Ren", "Map: Ren's Atelier. Music: EV_HAPPY01_B, SY_ITEM01", nullptr}},  // MM06_080
    {"To Build a Furnace", {"The atelier. Be in the atelier", "MM06_080 \"The Finished Cauldron\"", nullptr, nullptr, "Shows event art 68, 69", "Liane, Firis", "Music: EV_FIRIS01_D, SY_TUTORIAL01", "The real tutorial comes when you actually synthesize (depends on the materials)"}},  // MM06_090
    {"The Furnace Is Built", {"The atelier. When the furnace synthesis ends", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_D", nullptr}},  // MM06_100
    {"Asking for the Ship to Be Built", {"Flussheim, dock. Talk to Kai carrying all the parts", "MM06_100 \"The Furnace Is Built\"", nullptr, nullptr, nullptr, "Kai, Firis", "Map: Shanty Street. Music: EV_LAKESIDE01_B", nullptr}},  // MM06_110
    {"The Ship Is Done! A", {"Flussheim, the atelier. Be in the atelier", "3+ days after MM06_110 \"Asking for the Ship to Be Built\"", "MM06_140 \"Set Sail...?\"", nullptr, nullptr, "Kai, Firis", "Music: EV_LAKESIDE01_A", nullptr}},  // MM06_120
    {"The Ship Is Done! B", {"Flussheim, near the entrance. Enter Flussheim", "3+ days after MM06_110 \"Asking for the Ship to Be Built\"", "MM06_140 \"Set Sail...?\"", nullptr, nullptr, "Kai, Firis", "Map: Flussheim. Music: EV_LAKESIDE01_A", nullptr}},  // MM06_130
    {"Set Sail...?", {"Flussheim, dock", "Right after MM06_120 or MM06_130; right after MM06_130 \"The Ship Is Done! B\"", nullptr, nullptr, "Can give a trophy", "Kai, Liane, Firis", "Map: Shanty Street. Music: EV_LAKESIDE01_A", nullptr}},  // MM06_140
    {"Ship Finished: telling Il", {"Flussheim, inn. Talk to Il", "MM06_140 \"Set Sail...?\"; only if MM06_220 \"Over the Storm\" has not happened", nullptr, nullptr, nullptr, "Firis, Ilmeria", "Map: Cocotier Resort. Music: EV_DAILY02_B", nullptr}},  // MM06_150
    {"Ship Finished: telling Sophie and Plachta", {"Flussheim, main street. Talk to Sophie or Plachta", "MM06_140 \"Set Sail...?\"; only if MM06_220 \"Over the Storm\" has not happened", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Map: Flussheim. Music: EV_DAILY02_C", nullptr}},  // MM06_160
    {"Ship Finished: telling Ren", {"Flussheim, Ren's atelier. Talk to Ren", "MM06_140 \"Set Sail...?\"; only if MM06_220 \"Over the Storm\" has not happened", nullptr, nullptr, nullptr, "Firis, Ren, Liane", "Map: Ren's Atelier. Music: EV_SUNSET01_A", nullptr}},  // MM06_170
    {"Ship Finished: telling Escha", {"Flussheim, plaza. Talk to Escha", "MM06_140 \"Set Sail...?\"; only if MM06_220 \"Over the Storm\" has not happened", nullptr, nullptr, nullptr, "Firis, Escha", "Map: Flussheim. Music: EV_ESCHA01_A", nullptr}},  // MM06_180
    {"Ship Finished: telling Mea", {"Flussheim, Mea's shop. Talk to Mea", "MM06_140 \"Set Sail...?\"; only if MM06_220 \"Over the Storm\" has not happened", nullptr, nullptr, nullptr, "Mea, Firis, Liane", "Map: Mea's Shop. Music: EV_DAILY02_A", nullptr}},  // MM06_190
    {"Ship Finished: telling Logy", {"Flussheim, smithy. Talk to Logy", "MM06_140 \"Set Sail...?\"; only if MM06_220 \"Over the Storm\" has not happened", nullptr, nullptr, nullptr, "Firis, Logy", "Map: Blacksmith Shop. Music: EV_TRAVELLER01_A", nullptr}},  // MM06_200
    {"Sail the Ship?", {"Flussheim, dock. Talk to Kai", "MM06_140 \"Set Sail...?\"", "MM06_220 \"Over the Storm\"", "Yes / No. If No, the event ends and can happen again", nullptr, "Kai, Firis", "Map: Shanty Street. Music: EV_LAKESIDE01_A", "In this case the event ends here. It can happen any number of times"}},  // MM06_210
    {"Over the Storm", {"Flussheim, dock", "Right after MM06_210 \"Sail the Ship?\"", "MM07_010 \"On the Other Shore\"", nullptr, nullptr, "Kai, Ilmeria, Liane, Firis, Sophie, Escha, Mea", "Map: Shanty Street, Event Lake, Claudel Prairie. Music: EV_DETERMINATION01_A, SONG_SHIP01_A, EV_HAPPY01_A, SY_PASS01", "Remove Kai in the meantime / Rough staging from here on. The lines only suggest what they are saying, there is no voice"}},  // MM06_220
    {"On the Other Shore", {"Great plains 2, dock", "Right after MM06_220 \"Over the Storm\"", nullptr, nullptr, nullptr, "Kai, Ilmeria, Firis, Liane", "Map: Claudel Prairie. Music: EV_DAILY02_A", nullptr}},  // MM07_010
    {"I Forgot... Maybe", {"Flussheim, dock. Has no recommendation from Flussheim (its first event has not happened)", "2 or 3 steps after MM07_010 \"On the Other Shore\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Claudel Prairie. Music: EV_DAILY02_C", nullptr}},  // MM07_020
    {"Reunion with Il", {"Great plains 2, dock. Leave the dock", "MM07_010 \"On the Other Shore\"", nullptr, nullptr, "Il waits with a smug face", "Ilmeria, Firis", "Map: Claudel Prairie. Music: EV_DAILY02_C, SY_JOIN01", nullptr}},  // MM07_030
    {"Just a Bit More", {"Mountain path (large) 2. Reach a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Ant Nest Trail. Music: EV_SERIOUS01_C", nullptr}},  // MM07_040
    {"Arrived at the Capital!", {"Reisenberg. Enter Reisenberg", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Nanna", "Map: Reisenberg. Music: EV_REISENBERG01_A", nullptr}},  // MM08_010
    {"Time to Sign Up!", {"Reisenberg, government office. Enter the government office", nullptr, nullptr, "Yes / No. If Yes, it changes with 3+ or fewer recommendations", nullptr, "Firis, Liane, Edel", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // MM08_020
    {"Signing Up, This Time for Real!", {"Reisenberg, government office. Talk to Edel", "Having chosen No in MM08_020 \"Time to Sign Up!\"", nullptr, "Yes / No. If Yes, it changes with 3+ or fewer recommendations", nullptr, "Edel, Firis, Liane", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // MM08_030
    {"Signing Up Again!", {"Reisenberg, government office. Has been turned away for lack of recommendations; has 3+ recommendations; talk to Edel", "MM08_020 \"Time to Sign Up!\"", nullptr, nullptr, nullptr, "Firis, Edel, Liane", "Map: Central Government Office. Music: EV_REISENBERG01_B", "Same from here on, we want to cut it in the final script"}},  // MM08_040
    {"What I Want to Do in the Future", {"Reisenberg, the atelier", "Right after MM08_020 or MM08_040", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Atelier, Reisenberg. Music: EV_DAILY02_A", nullptr}},  // MM08_050
    {"Il Signs Up", {"Reisenberg, the atelier or the inn. Has signed up for the exam; talk to Il", nullptr, nullptr, nullptr, nullptr, "Firis, Ilmeria", "Map: Restaurant Seele, Vollmont Hotel, Atelier. Music: EV_DAILY02_A", nullptr}},  // MM08_060
    {"The Exam Is Close!", {"Has signed up for the exam; the deadline has passed; be outside", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Atelier", nullptr}},  // MM08_070
    {"The Night before the Exam", {"Has signed up for the exam; the deadline has passed; be in the atelier", nullptr, nullptr, nullptr, "Night, Firis lies down but cannot sleep", "Firis", "Map: Atelier, Reisenberg. Music: FM_ATELIER01", nullptr}},  // MM08_080
    {"Night Encouragement: Liane", {"Liane has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Liane, Firis", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_090
    {"Night Encouragement: Il", {"Il has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Firis, Ilmeria", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_100
    {"Night Encouragement: Heintz", {"Heintz has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Firis, Heintz", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_110
    {"Night Encouragement: Shanon", {"Shanon has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Shanon, Firis", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_120
    {"Night Encouragement: Drossel", {"Drossel has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Firis, Drossel", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_130
    {"Night Encouragement: Revy", {"Revy has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Revy, Firis", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_140
    {"Night Encouragement: Kald", {"Kald has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Kald, Firis", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_150
    {"Night Encouragement: Angriff", {"Angriff has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Firis, Angriff", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_160
    {"Night Encouragement: Oskar", {"Oskar has the highest friendship", nullptr, "MM08_180 \"Exam Day!\"", nullptr, nullptr, "Oskar, Firis", "Map: Reisenberg. Music: EV_SERIOUS01_A", nullptr}},  // MM08_170
    {"Exam Day!", {"Right after the previous event", "Right after MM08_090 or MM08_100 or MM08_110 or MM08_120 or MM08_130 or MM08_140 or MM08_150 or MM08_160 or MM08_170", nullptr, nullptr, nullptr, "Liane, Firis", "Map: Atelier, Reisenberg. Music: EV_FIRIS01_B", "The party is disbanded here, only Firis stays / Stop the passage of time (or hide it)"}},  // MM08_180
    {"No Detours!", {"Reisenberg. Try to go outside or enter the atelier", "MM08_080 \"The Night before the Exam\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM08_190
    {"Meeting Up with Il", {"Reisenberg. Reach a set spot; only if the one you talked to was not Il", nullptr, nullptr, nullptr, "Changes if you talked to Il in MM08_080 \"The Night before the Exam\"", "Firis, Ilmeria", "Map: Reisenberg. Music: EV_ILMELIA01_D", "Just for show: the party is actually disbanded at the start of the next event"}},  // MM08_200
    {"License Exam: Start", {"Reisenberg, inside the government office. Enter the government office", "MM08_200 \"Meeting Up with Il\"", "MM09_020 \"License Exam: Written Exam Explained\"", nullptr, nullptr, "Edel, Firis, Ilmeria, Sophie", "Map: Central Government Office. Music: EV_DETERMINATION01_A", nullptr}},  // MM09_010
    {"License Exam: Written Exam Explained", {"Reisenberg, government office hall", "Right after MM09_010 \"License Exam: Start\"", nullptr, nullptr, nullptr, "Edel, Firis, Ilmeria, Sophie", "Map: Central Government Office. Music: EV_REISENBERG01_D", nullptr}},  // MM09_020
    {"License Exam: Practical Exam I Explained", {"Reisenberg, inside the government office. Right after the written exam", nullptr, nullptr, nullptr, nullptr, "Edel, Firis, Ilmeria, Sophie", "Map: Central Government Office. Music: EV_REISENBERG01_C", nullptr}},  // MM09_030
    {"License Exam: Practical Exam II Explained 1", {"Reisenberg, inside the government office. Right after practical exam I", nullptr, "MM09_050 \"License Exam: Practical Exam II Explained 2\"", nullptr, nullptr, "Edel, Firis, Sophie, Ilmeria", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // MM09_040
    {"License Exam: Practical Exam II Explained 2", {"Reisenberg, inside the government office", "Right after MM09_040 \"License Exam: Practical Exam II Explained 1\"", nullptr, nullptr, nullptr, "Edel, Firis, Ilmeria, Sophie", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // MM09_050
    {"License Exam: The Fork of Fate", {"Reisenberg, inside the government office. Right after practical exam II", nullptr, "MM10_020 \"Results: failed A\"", nullptr, nullptr, "Edel, Ilmeria, Sophie, Firis", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // MM09_060
    {"License Exam: Practical Exam II EX1, before battle (pass)", {"Reisenberg, inside the government office. Close the preparation screen", "MM09_060 \"License Exam: The Fork of Fate\"", nullptr, nullptr, "Firis and Il face each other", "Ilmeria, Firis", "Map: Central Government Office. Music: EV_DETERMINATION01_A", nullptr}},  // MM09_070
    {"License Exam: Practical Exam II EX1, after battle (pass)", {"Reisenberg, inside the government office. Right after the battle with Il", "MM09_070 \"License Exam: Practical Exam II EX1, before battle (pass)\"", "\"Results\"", nullptr, nullptr, "Edel, Ilmeria, Firis", "Map: Central Government Office. Music: EV_HAPPY01_A", nullptr}},  // MM09_080
    {"License Exam: Practical Exam II EX1, before battle (honors)", {"Reisenberg, inside the government office. Close the preparation screen", "MM09_060 \"License Exam: The Fork of Fate\"", nullptr, nullptr, "Firis and Ilmeria face each other", "Ilmeria, Firis", "Map: Central Government Office. Music: EV_DETERMINATION01_A", nullptr}},  // MM09_090
    {"License Exam: Practical Exam II EX1, after battle (honors)", {"Reisenberg, inside the government office. Right after the battle with Il", "MM09_090 \"License Exam: Practical Exam II EX1, before battle (honors)\"", "MM10_010 or MM10_015", nullptr, nullptr, "Edel, Ilmeria, Firis, Sophie", "Map: Central Government Office. Music: EV_HAPPY01_A, EV_DETERMINATION01_A", nullptr}},  // MM09_100
    {"License Exam: Practical Exam II EX2, before battle (honors)", {"Reisenberg, inside the government office. Close the preparation screen", "MM09_100 \"License Exam: Practical Exam II EX1, after battle (honors)\"", nullptr, nullptr, "Firis and Sophie face each other", "Firis, Sophie", "Map: Central Government Office. Music: EV_DETERMINATION01_B", nullptr}},  // MM09_110
    {"License Exam: Practical Exam II EX2, after battle (honors)", {"Reisenberg, inside the government office. Right after the battle with Sophie; changes if you won or lost against Sophie", "MM09_110 \"License Exam: Practical Exam II EX2, before battle (honors)\"", "MM10_010 or MM10_015", nullptr, nullptr, "Edel, Firis, Sophie", "Map: Central Government Office. Music: EV_HAPPY01_A", nullptr}},  // MM09_120
    {"Results: passed A", {"Reisenberg, inside the government office", nullptr, nullptr, nullptr, nullptr, "Edel, Firis, Ilmeria, Sophie", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // MM10_010
    {"Results: passed B", {nullptr, nullptr, "MM10_040 \"Passing the Exam\"", nullptr, nullptr, "Firis, Edel, Sophie, Ilmeria", "Map: Central Government Office. Music: EV_HAPPY01_A, SY_ITEM01, EV_HAPPY01_B", nullptr}},  // MM10_015
    {"Results: failed A", {"Flussheim, inside the government office. Failed the exam", "Right after MM09_060 \"License Exam: The Fork of Fate\"", nullptr, nullptr, nullptr, "Edel, Firis, Ilmeria, Sophie", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // MM10_020
    {"Results: failed B", {nullptr, nullptr, "MM10_030 \"Failing the Exam\"", nullptr, nullptr, "Firis, Edel, Ilmeria, Sophie", "Map: Central Government Office. Music: EV_SAD01_A", nullptr}},  // MM10_025
    {"Failing the Exam", {"The atelier. Failed the exam", "Right after MM10_020 or MM10_025; right after MM10_025 \"Results: failed B\"", nullptr, nullptr, nullptr, "Liane, Firis, Bernd", "Map: Ertona, Atelier. Music: EV_SAD01_C, EV_FIRIS01_A", "Bad ending, so no staff roll and no clear save"}},  // MM10_030
    {"Passing the Exam", {"Reisenberg, inside the government office", "Right after \"Results\"; right after MM10_015 \"Results: passed B\"", nullptr, nullptr, nullptr, "Firis, Ilmeria, Sophie", "Map: Central Government Office, Reisenberg. Music: EV_HAPPY01_B, SY_RECOMMENDATION01", nullptr}},  // MM10_040
    {"Reporting the Pass: Heintz", {"Reisenberg. Talk to Heintz", nullptr, nullptr, nullptr, nullptr, "Firis, Heintz", "Map: Reisenberg. Music: EV_HEINTZ01_A", nullptr}},  // MM10_050
    {"Reporting the Pass: Shanon", {"Reisenberg. Talk to Shanon; changes if you talked to Shanon the day before the exam", nullptr, nullptr, nullptr, nullptr, "Shanon, Firis", "Map: Reisenberg. Music: EV_SHANON01_A", nullptr}},  // MM10_060
    {"Reporting the Pass: Drossel", {"Reisenberg. Talk to Drossel", nullptr, nullptr, nullptr, nullptr, "Drossel, Firis", "Map: Reisenberg. Music: EV_DROSSEL01_C", nullptr}},  // MM10_070
    {"Reporting the Pass: Revy", {"Reisenberg. Talk to Revy", nullptr, nullptr, nullptr, nullptr, "Firis, Revy", "Map: Reisenberg. Music: EV_REVY01_D", nullptr}},  // MM10_080
    {"Reporting the Pass: Kald", {"Reisenberg. Talk to Kald", nullptr, nullptr, nullptr, nullptr, "Firis, Kald", "Map: Reisenberg. Music: EV_KALD01_E", nullptr}},  // MM10_090
    {"Reporting the Pass: Angriff", {"Reisenberg. Talk to Angriff", nullptr, nullptr, nullptr, nullptr, "Firis, Angriff", "Map: Reisenberg. Music: EV_ANGRIFF01_A", nullptr}},  // MM10_100
    {"Reporting the Pass: Oskar", {"Reisenberg. Talk to Oskar", nullptr, nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Reisenberg. Music: EV_OSKAR01_D", nullptr}},  // MM10_110
    {"Passing the Exam: blocked path", {"Reisenberg. Try to go outside", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM10_120
    {"The End of the Journey, for Now", {"The atelier", "MM10_040 \"Passing the Exam\"", "MM10_140 \"Epilogue\"", nullptr, nullptr, "Firis, Liane, Lukas, Nicola, Bernd", "Map: Ertona, Firis' House. Music: EV_FIRIS01_A, EV_UNDERGROUND01_A, EV_DAILY01_A", "Homage to the opening"}},  // MM10_130
    {"Epilogue", {"After the staff roll", "Right after MM10_130 \"The End of the Journey, for Now\"", nullptr, nullptr, "Shows event art 12; can give a trophy", "Liane, Nicola, Firis, Lukas, Bernd", "Map: Ertona. Music: EV_FIRIS01_A", nullptr}},  // MM10_140
    {"6 months left warning", {"Anywhere. Half a year passed without going to Flussheim", "\"To Reisenberg Once More\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Atelier. Music: EV_TROUBLE01_A", nullptr}},  // MM11_010
    {"3 months left warning: before halfway", {"Anywhere. 3 months left and has not gone to Flussheim", "\"Forced Return Warning\"", nullptr, nullptr, nullptr, "Liane, Firis", "Map: Ertona, Atelier. Music: EV_ACCIDENT01_A, EV_ENDING02", "Bad ending, so no staff roll and no clear save"}},  // MM11_020
    {"3 months left warning: has not crossed the lake", {"Anywhere. Less than 3 months until the exam; has not reached the east side of Flussheim", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Map: Atelier. Music: EV_TROUBLE01_A", nullptr}},  // MM11_030
    {"3 months left warning: lake town and beyond", {"Anywhere. Less than 3 months until the exam; has reached the east side of Flussheim; has not signed up for the exam", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Map: Atelier. Music: EV_TROUBLE01_A", nullptr}},  // MM11_040
    {"Blocked path after signing up", {"A set spot. Has signed up for the exam", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM11_050
    {"Synthesis blocked, the exam is close", {"A set spot. Has signed up for the exam", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM11_060
    {"Absentminded Firis", {"Ertona. Load a cleared game", nullptr, nullptr, nullptr, "Part of a chain quest", "Firis, Liane", "Map: Ertona, Atelier. Music: EV_FIRIS01_A", nullptr}},  // MM12_010
    {"Yearning under the Sky", {"Ertona, where the sky can be seen. Go to the place where the sky can be seen", "MM12_010 \"Absentminded Firis\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Ertona. Music: EV_FIRIS01_B", nullptr}},  // MM12_020
    {"Pleading with the Elder", {"Ertona, the elder's house. Enter the elder's house", nullptr, nullptr, nullptr, nullptr, "Firis, Bernd", "Map: Ertona. Music: EV_DAILY01_B", nullptr}},  // MM12_030
    {"Setting Out Again", {"Ertona, Firis' house. Enter Firis' house", nullptr, nullptr, nullptr, "Nicola and Lukas are there, and Liane is back too", "Lukas, Nicola, Firis, Liane, Bernd", "Map: Firis' House, Ertona, Parched Plains. Music: EV_FIRIS01_D, SONG_AVANT02_A, EV_UNDERGROUND01_C", nullptr}},  // MM12_040
    {"Goal for Now", {"Great wilderness. Walk for a while", "MM12_040 \"Setting Out Again\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Parched Plains. Music: EV_FIRIS01_D, SY_ITEM01", nullptr}},  // MM12_050
    {"Reunion with Sophie", {"Reisenberg, plaza. Talk to Sophie", nullptr, nullptr, nullptr, nullptr, "Sophie, Plachta, Firis", "Map: Reisenberg. Music: EV_HAPPY01_C, SY_JOIN01", "Each storyline starts after this"}},  // MM12_060
    {"A Task from the Two", {"The atelier. Be in the atelier (east side only?)", "MM12_060 \"Reunion with Sophie\"", nullptr, nullptr, nullptr, "Meklet, Atomina, Firis", "Music: EV_TROUBLE01_A", nullptr}},  // MM13_010
    {"Two and Two", {"The atelier. Synthesize a certain item", "MM13_010 \"A Task from the Two\"", nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Music: EV_DAILY02_A", nullptr}},  // MM13_020
    {"A Fateful Reunion", {"The atelier. Enter the atelier (in a town only)", "MM13_020 \"Two and Two\"", nullptr, nullptr, nullptr, "Meklet, Atomina, Firis, Plachta, Sophie", "Music: EV_TROUBLE01_B", nullptr}},  // MM13_030
    {"Firis Is Praised", {"Weisslark. Deliver a certain item to Meklet", "MM13_020 \"Two and Two\"", nullptr, nullptr, nullptr, "Meklet, Atomina, Firis", "Map: Weisslark. Music: EV_DAILY02_A", nullptr}},  // MM13_040
    {"The Two's Alchemy", {"The atelier. Be in the atelier", "MM13_040 \"Firis Is Praised\"", nullptr, nullptr, nullptr, "Atomina, Meklet, Firis", "Music: EV_TROUBLE01_A", nullptr}},  // MM13_050
    {"Rumors of the Floating Continent", {"Weisslark. Deliver a certain item to Meklet and Atomina", nullptr, nullptr, nullptr, nullptr, "Meklet, Atomina, Firis", "Map: Weisslark. Music: EV_DAILY02_A", nullptr}},  // MM13_060
    {"Facing the Floating Continent", {"Where the floating continent can be seen. Go to a set spot; has already seen the floating continent", "MM13_060 \"Rumors of the Floating Continent\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Moon Catcher Pass. Music: EV_DAILY02_A", nullptr}},  // MM13_070
    {"Ruins Mural Hint 1", {"The atelier. Does not have the ruins mural hint; talk to Kald", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Kald", "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // MM13_080
    {"Ruins Mural Hint 2", {"The atelier. Does not have the ruins mural hint; talk to Revy", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Revy", "Revy, Firis", "Music: EV_REVY01_A", nullptr}},  // MM13_090
    {"Ruins Mural Hint 3", {"The atelier. Does not have the ruins mural hint; talk to Anne", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Anne", "Anne, Firis", "Map: Observation Institute. Music: EV_ALCHEMIST01_A", nullptr}},  // MM13_100
    {"Wings to the Sky A", {"Ruins. Examine the mural in the ruins; already knew about the mural", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Silent Labyrinth. Music: EV_SUNSET01_C", nullptr}},  // MM13_110
    {"Wings to the Sky B", {"Ruins. Has already seen the mural in the ruins", "Only if MM13_220 \"Aiming for the Sky 1A\" has not happened", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Silent Labyrinth. Music: EV_SUNSET01_C", nullptr}},  // MM13_120
    {"Airship Hint A: Dion", {"Mechen, Dion's atelier. Talk to Dion", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Dion", "Dion, Firis", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // MM13_130
    {"Airship Hint A: Plachta", {"The atelier. Talk to Plachta", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Plachta", "Plachta, Firis", "Music: EV_DAILY02_C", nullptr}},  // MM13_140
    {"Airship Hint A: Aurelie", {"Dona, Aurelie's atelier. Talk to Aurelie", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Aurelie", "Aurelie, Firis", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // MM13_150
    {"Airship Hint B: Il", {"The atelier. Talk to Il", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Il", "Ilmeria, Firis", "Music: EV_ILMELIA01_A", nullptr}},  // MM13_160
    {"Airship Hint B: Sophie", {"The atelier. Talk to Sophie", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Sophie", "Sophie, Firis", "Music: EV_DAILY02_C", nullptr}},  // MM13_170
    {"Airship Hint B: Kirsche", {"Flocke, Kirsche's atelier. Talk to Kirsche", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Kirsche", "Kirsche, Firis", "Map: Kirsche's Atelier 1. Music: EV_ALCHEMIST01_A", nullptr}},  // MM13_180
    {"Airship Hint C: Ren", {"Flussheim, Ren's atelier. Talk to Ren", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Ren", "Ren, Firis", "Map: Ren's Atelier. Music: EV_SUNSET01_A", nullptr}},  // MM13_190
    {"Airship Hint C: Edel", {"Reisenberg, government office. Talk to Edel", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to Edel", "Edel, Firis", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // MM13_200
    {"Airship Hint C: Norbert", {"Grau-Tal, Norbert's atelier. Talk to N or bert", "MM13_070 \"Facing the Floating Continent\"", nullptr, nullptr, "Firis explains things to N or bert", "Norbert, Firis", "Map: Norbert's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // MM13_210
    {"Aiming for the Sky 1A", {"The atelier. Has already seen the mural in the ruins; be in the atelier", "MM13_070 \"Facing the Floating Continent\"; only if MM13_120 \"Wings to the Sky B\" has not happened", "MM13_250 \"Aiming for the Sky 2\"", nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_A", nullptr}},  // MM13_220
    {"Aiming for the Sky 1B", {"The atelier. After seeing the mural; be in the atelier", nullptr, "MM13_250 \"Aiming for the Sky 2\"", nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_A", nullptr}},  // MM13_230
    {"Aiming for the Sky 1C", {"The atelier. Be in the atelier", "MM13_130, MM13_140, MM13_150, MM13_160, MM13_170, MM13_180, MM13_190, MM13_200, MM13_210", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_A", nullptr}},  // MM13_240
    {"Aiming for the Sky 2", {"The atelier. Right after the previous event", "Right after MM13_220 \"Aiming for the Sky 1A\"; right after MM13_230 \"Aiming for the Sky 1B\"", nullptr, nullptr, nullptr, "Meklet, Atomina, Firis, Liane", "Music: EV_TROUBLE01_A", nullptr}},  // MM13_250
    {"Kai Isn't at the East Dock", {"East dock", "MM13_250 \"Aiming for the Sky 2\"", nullptr, nullptr, "Another sailor stands there instead of Kai", "Firis", "Map: Claudel Prairie. Music: EV_DAILY02_C", "Will probably be used in other situations too"}},  // MM13_260
    {"Aiming for the Sky 3", {"Flussheim. Talk to Kai", "MM13_250 \"Aiming for the Sky 2\"", nullptr, nullptr, nullptr, "Firis, Kai, Logy", "Map: Shanty Street. Music: EV_LAKESIDE01_A", nullptr}},  // MM13_270
    {"Friends of Old", {"The atelier. Synthesize the 2nd airship part", "MM13_270 \"Aiming for the Sky 3\"", nullptr, nullptr, nullptr, "Meklet, Firis, Atomina", "Music: EV_TROUBLE01_C, EV_SAD01_A, EV_DAILY02_A", nullptr}},  // MM13_280
    {"Aiming for the Sky 4", {"The atelier. Collect every airship part", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_C", nullptr}},  // MM13_290
    {"Aiming for the Sky 5", {"Flussheim, smithy. Deliver the airship parts to Logy", nullptr, nullptr, nullptr, "Can give a trophy", "Logy, Firis, Kai, Meklet, Atomina", "Map: Blacksmith Shop, Shanty Street. Music: EV_HAPPY01_A, EV_TROUBLE01_A, EV_COMICAL02_A, EV_HAPPY01_B", "We could show time passing here"}},  // MM13_300
    {"Off to the Floating Continent!", {"Flussheim, dock. Talk to Kai", "MM13_300 \"Aiming for the Sky 5\"", nullptr, "Yes / No", nullptr, "Kai, Meklet, Atomina, Firis", "Map: Shanty Street, Skyfaring Stone Ark: Bilge. Music: EV_LAKESIDE01_A, EV_HAPPY01_A, SY_ITEM01", nullptr}},  // MM13_310
    {"Floating Continent: We Were Waiting", {"Floating continent, dock. Go to the dock again", nullptr, nullptr, nullptr, nullptr, "Meklet, Atomina, Firis", "Map: Skyfaring Stone Ark: Bilge. Music: EV_DETERMINATION01_A", nullptr}},  // MM13_320
    {"The Two's Temptation", {"Floating continent. Go to a set spot", "MM13_310 \"Off to the Floating Continent!\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta, Meklet, Atomina", "Map: Skyfaring Stone Ark: Bilge. Music: EV_DAILY02_A, EV_ACCIDENT01_A, EV_FIRIS01_A", nullptr}},  // MM13_330
    {"Twins of the Sky", {"Floating continent, by the crashed airship. Go to a set spot", "MM13_330 \"The Two's Temptation\"", nullptr, nullptr, nullptr, "Meklet, Firis, Atomina", "Map: Skyfaring Stone Ark: Deck. Music: EV_HAPPY01_A, EV_ACCIDENT01_A", nullptr}},  // MM13_340
    {"Twins of the Sky: rematch", {"Floating continent, by the crashed airship. Go to a set spot", "MM13_340 \"Twins of the Sky\"", nullptr, nullptr, "Meklet and Atomina face the Twin Gods", "Meklet, Atomina, Firis", "Map: Skyfaring Stone Ark: Deck. Music: EV_ACCIDENT01_A", nullptr}},  // MM13_350
    {"The Two's Goal", {"Floating continent, by the airship. Right after defeating the Twin Gods", nullptr, nullptr, nullptr, nullptr, "Atomina, Meklet, Firis", "Map: Skyfaring Stone Ark: Deck. Music: EV_HAPPY01_A, EV_SAD01_A", nullptr}},  // MM13_360
    {"Too Kind", {"The atelier. Be in the atelier", "A few days after MM13_360 \"The Two's Goal\"", nullptr, nullptr, nullptr, "Meklet, Firis, Atomina", "Music: EV_DAILY02_A, EV_SERIOUS01_A", nullptr}},  // MM13_370
    {"The Entrusted Memoir", {"The atelier. Enter the atelier (in a town only?)", "MM13_370 \"Too Kind\"", nullptr, nullptr, nullptr, "Firis, Meklet, Atomina, Sophie, Plachta", "Music: EV_DAILY02_B, SY_ITEM01", nullptr}},  // MM13_380
    {"Advice from the Two", {"Weisslark. Talk to Meklet", "MM13_380 \"The Entrusted Memoir\"", nullptr, nullptr, nullptr, "Firis, Atomina, Meklet", "Map: Weisslark. Music: EV_DAILY02_C", nullptr}},  // MM13_390
    {"What I Want to Do: the path of alchemy", {"The atelier. Be in the atelier", "MM13_390 \"Advice from the Two\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_HAPPY01_A", nullptr}},  // MM13_400
    {"Gathering with Teacher!", {"The atelier. Talk to Sophie", "MM12_060 \"Reunion with Sophie\"", nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Music: EV_FIRIS01_A", nullptr}},  // MM14_010
    {"Sophie's Gathering Skills", {"Wilderness 2. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Sophie, Plachta, Firis", "Map: Past Paradise. Music: EV_DAILY02_A, EV_COMICAL01_A", "Somewhere that looks full of stone materials"}},  // MM14_020
    {"I Can't Hear It Yet", {"The atelier. Enter the atelier", "MM14_020 \"Sophie's Gathering Skills\"", nullptr, nullptr, nullptr, "Sophie, Plachta, Firis", "Music: EV_DAILY01_A, EV_HAPPY01_B", nullptr}},  // MM14_030
    {"What's a Voice? 1", {"The atelier. Be in the atelier", "MM14_030 \"I Can't Hear It Yet\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_COMICAL01_A", nullptr}},  // MM14_040
    {"What's a Voice? 2", {"The atelier. Talk to Sophie", "MM14_040 \"What's a Voice? 1\"", nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Music: EV_DAILY01_A", nullptr}},  // MM14_050
    {"What's a Voice? 3", {"The atelier. Talk to Sophie", "MM14_050 \"What's a Voice? 2\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Music: EV_DAILY02_A, EV_COMICAL01_B, EV_FIRIS01_C", nullptr}},  // MM14_060
    {"Sophie's View", {"The atelier. Be in the atelier", "MM14_060 \"What's a Voice? 3\"", nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Music: EV_DAILY01_A", nullptr}},  // MM14_070
    {"Troubled Sophie", {"The atelier. Be in the atelier", "MM14_070 \"Sophie's View\"", nullptr, nullptr, nullptr, "Sophie, Plachta, Firis", "Music: EV_COMICAL01_A, EV_FIRIS01_A", nullptr}},  // MM14_080
    {"Troubled Sophie 2", {"The atelier. Deliver a certain item to Sophie", "MM14_080 \"Troubled Sophie\"", nullptr, nullptr, nullptr, "Sophie, Plachta, Firis", "Music: EV_DAILY01_A", nullptr}},  // MM14_090
    {"Sophie's Worry", {"The atelier. Be in the atelier", "MM14_090 \"Troubled Sophie 2\"", nullptr, nullptr, nullptr, "Sophie, Firis", "Music: EV_DAILY02_A", nullptr}},  // MM14_100
    {"Sophie's Worry 2", {"The atelier. Enter the atelier", nullptr, nullptr, nullptr, nullptr, "Firis", "Music: EV_FIRIS01_A", nullptr}},  // MM14_110
    {"Sophie's Worry 3", {"The atelier. After synthesizing the shining scarlet crystal", "MM14_110 \"Sophie's Worry 2\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_HAPPY01_B", nullptr}},  // MM14_120
    {"Sophie's Worry 4", {"The atelier. Deliver a certain item to Sophie", "MM14_120 \"Sophie's Worry 3\"", nullptr, nullptr, nullptr, "Sophie, Firis", "Music: EV_DAILY02_B", nullptr}},  // MM14_130
    {"I Can Hear the Voices 1", {"The atelier. Talk to Sophie", "\"Sophie's Worry 5\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Music: EV_HAPPY01_A", nullptr}},  // MM14_140
    {"I Can Hear the Voices 2", {"Wilderness 2. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Sophie, Firis, Liane, Plachta", "Map: Past Paradise, South Cave 6. Music: EV_HAPPY01_A, EV_ACCIDENT01_A, EV_SAD01_A", "We don't want the menu to open here"}},  // MM14_150
    {"I Can Hear the Voices 3", {"Cave. Examine the wall", "MM14_150 \"I Can Hear the Voices 2\"", nullptr, nullptr, "MM14_160 or MM14_170 or MM14_180 can happen in any order", "Firis", nullptr, nullptr}},  // MM14_160
    {"I Can Hear the Voices 4", {"Cave. Examine a gathering point", "MM14_150 \"I Can Hear the Voices 2\"", nullptr, nullptr, "MM14_160 or MM14_170 or MM14_180 can happen in any order", "Firis", nullptr, nullptr}},  // MM14_170
    {"I Can Hear the Voices 5", {"Cave, just before the exit. Go to a set spot", nullptr, nullptr, nullptr, "MM14_160 or MM14_170 or MM14_180 can happen in any order", "Firis", nullptr, nullptr}},  // MM14_180
    {"I Can Hear the Voices 6", {"Cave. Examine the exit", "MM14_150 \"I Can Hear the Voices 2\"; MM14_180 \"I Can Hear the Voices 5\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM14_190
    {"I Can Hear the Voices 7", {"Cave. Starts on its own", "MM14_160, MM14_190", nullptr, nullptr, nullptr, "Firis, Sophie", "Map: South Cave 6. Music: EV_SAD01_A, EV_SERIOUS01_A", "Sophie hurt her leg, so she stays in place"}},  // MM14_200
    {"I Can Hear the Voices 8", {"Cave. Talk to Sophie; optional", "MM14_200 \"I Can Hear the Voices 7\"", nullptr, nullptr, nullptr, "Sophie, Firis", nullptr, nullptr}},  // MM14_210
    {"I Can Hear the Voices 9", {"Cave. Examine a gathering point", "MM14_210 \"I Can Hear the Voices 8\"", nullptr, nullptr, nullptr, "Firis, Sophie, Plachta, Liane", "Map: South Cave 6, Past Paradise. Music: EV_FIRIS01_A, EV_HAPPY01_A", nullptr}},  // MM14_220
    {"I Can Hear the Voices 10", {"The atelier. Talk to Sophie", "MM14_220 \"I Can Hear the Voices 9\"", nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Music: EV_HAPPY01_A, EV_HAPPY01_C, SY_ITEM01", nullptr}},  // MM14_230
    {"What the Voices Are 1", {"The atelier. Be in the atelier", "MM14_230 \"I Can Hear the Voices 10\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_FIRIS01_A", nullptr}},  // MM14_240
    {"About the Voices: Il", {"The atelier. Talk to Il; optional", "MM14_240 \"What the Voices Are 1\"; MM03_070 \"The One Who Hears and the One Who Doesn't\"", nullptr, nullptr, nullptr, "Firis, Ilmeria", "Music: EV_ILMELIA01_A", nullptr}},  // MM14_250
    {"What the Voices Are 2", {"The atelier. Talk to Sophie", "MM14_240 \"What the Voices Are 1\"", nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Music: EV_DAILY02_A", nullptr}},  // MM14_260
    {"What I Want to Do: with my teachers", {"The atelier. Enter the atelier", "MM14_260 \"What the Voices Are 2\"", nullptr, nullptr, nullptr, "Sophie, Plachta, Firis", "Music: EV_TROUBLE01_A, EV_COMICAL01_A, EV_HAPPY01_A", nullptr}},  // MM14_270
    {"Lia's Earring", {"The atelier. Be in the atelier", "MM12_060 \"Reunion with Sophie\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_LIANE01_A", nullptr}},  // MM15_010
    {"What Lia Wants to Do", {"The atelier. Knows Norbert; talk to Liane", "MM15_010 \"Lia's Earring\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_LIANE01_A", nullptr}},  // MM15_020
    {"What \"Certain Place\"?", {"The atelier. Talk to Liane", "MM15_020 \"What Lia Wants to Do\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_LIANE01_A", nullptr}},  // MM15_030
    {"Sisters' Quarrel", {"The atelier. Be in the atelier", "MM15_010 \"Lia's Earring\"", nullptr, nullptr, nullptr, "Liane, Firis", "Music: EV_LIANE01_A, EV_SERIOUS01_B", nullptr}},  // MM15_040
    {"After the Sisters' Quarrel", {"The atelier. Try to go outside, or use the cauldron or such", "MM15_040 \"Sisters' Quarrel\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM15_050
    {"Sisters' Quarrel: talking to Liane", {"The atelier. Talk to Liane", "MM15_040 \"Sisters' Quarrel\"", nullptr, nullptr, nullptr, "Liane, Firis", "Music: EV_SAD01_A", nullptr}},  // MM15_060
    {"Something I Want to Talk About", {"The atelier. Sleep in the bed", "MM15_040 \"Sisters' Quarrel\"", nullptr, nullptr, "Flashback of Firis' early childhood; Liane is about 6, Firis is under 3", "Liane, Firis", "Music: EV_SUNSET01_A, EV_SAD01_B, EV_LIANE01_C", nullptr}},  // MM15_070
    {"Blood and Bonds", {"Ertona", "MM15_070 \"Something I Want to Talk About\"", nullptr, nullptr, nullptr, "Liane, Firis", "Map: Ertona. Music: EV_SAD01_A, EV_LIANE01_B, SY_ITEM01", nullptr}},  // MM15_080
    {"A Clue to the Hometown", {"Ertona. Enter Firis' house", "MM15_080 \"Blood and Bonds\"", nullptr, nullptr, nullptr, "Firis, Liane, Lukas, Nicola", "Map: Firis' House. Music: EV_DAILY01_A", "No voice"}},  // MM15_090
    {"Asking about the Hometown: Logy", {"Flussheim, smithy. Talk to Logy", "MM15_090 \"A Clue to the Hometown\"; only if MM15_110, MM15_120, MM15_130 have not happened", nullptr, nullptr, "Firis and Liane explain things to Logy", "Logy, Liane, Firis", "Map: Blacksmith Shop. Music: EV_TRAVELLER01_A", nullptr}},  // MM15_100
    {"Asking about the Hometown: Anne", {"Weisslark, Observation Institute HQ. Talk to Anne", "MM15_090 \"A Clue to the Hometown\"; only if MM15_100, MM15_120, MM15_130 have not happened", nullptr, nullptr, "Firis and Liane explain things to Anne", "Anne, Firis, Liane", "Map: Observation Institute. Music: EV_DAILY02_A", nullptr}},  // MM15_110
    {"Asking about the Hometown: Luis", {"Anywhere. Talk to Luis", "MM15_090 \"A Clue to the Hometown\"; only if MM15_100, MM15_110, MM15_130 have not happened", nullptr, nullptr, nullptr, "Luis, Liane, Firis", "Map: Bistro Riviere, Reisenberg, Weisslark. Music: EV_TRAVELLER01_A", nullptr}},  // MM15_120
    {"Asking about the Hometown: Nanna", {"Reisenberg, Nanna's shop. Talk to Nanna", "MM15_090 \"A Clue to the Hometown\"; only if MM15_100, MM15_110, MM15_120 have not happened", nullptr, nullptr, nullptr, "Nanna, Liane, Firis", "Map: Atelier (Reisenberg, Edel event), Reisenberg. Music: EV_REISENBERG01_A", nullptr}},  // MM15_130
    {"Liane's Hometown", {"Grau-Tal, Norbert's atelier. Talk to N or bert", "\"Research on the Hometown\"", nullptr, nullptr, nullptr, "Norbert, Liane, Firis", "Map: Norbert's Atelier. Music: EV_COMICAL01_A, EV_SERIOUS01_B, EV_SAD01_C, EV_HAPPY01_C", "The chain quest gives the exact place"}},  // MM15_140
    {"The Truth of the Hometown", {"Liane's hometown. Go to a set spot", "MM15_140 \"Liane's Hometown\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Past Paradise. Music: EV_SERIOUS01_A, EV_SAD01_A", "Don't show the ruins yet"}},  // MM15_150
    {"Norbert's Comfort", {"Grau-Tal, Norbert's atelier. Talk to N or bert", "MM15_150 \"The Truth of the Hometown\"; only if MM15_180 \"The Dragon of Calamity\" has not happened", nullptr, nullptr, nullptr, "Norbert, Liane, Firis", "Map: Norbert's Atelier. Music: EV_SAD01_A, EV_SERIOUS01_B", nullptr}},  // MM15_160
    {"Lia's True Feelings", {"Ertona, Firis' house. Enter Firis' house", "MM15_150 \"The Truth of the Hometown\"", nullptr, nullptr, nullptr, "Firis, Liane, Lukas, Nicola", "Map: Firis' House. Music: EV_SAD01_A, EV_SUNSET01_B, SY_PASS01, EV_DAILY01_C, EV_LIANE01_D", nullptr}},  // MM15_170
    {"The Dragon of Calamity", {"Grau-Tal, Norbert's atelier. Talk to N or bert", "MM15_170 \"Lia's True Feelings\"", nullptr, nullptr, nullptr, "Norbert, Liane, Firis", "Map: Norbert's Atelier, Weist Plain. Music: EV_SERIOUS01_A, EV_ACCIDENT01_B, EV_SAD01_C, SY_ITEM01", nullptr}},  // MM15_180
    {"Resolved to Hunt the Dragon", {"The atelier. Enter the atelier", "MM15_180 \"The Dragon of Calamity\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_SERIOUS01_A, EV_LIANE01_B", nullptr}},  // MM15_190
    {"Sandstorm statue: blocked path", {"Great wilderness, dragon's nest. Examine the statue", "Only if MM15_210 \"To the Dragon's Nest 1\" has not happened", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM15_200
    {"To the Dragon's Nest 1", {"Great wilderness, dragon's nest. Approach the big sandstorm", "MM15_190 \"Resolved to Hunt the Dragon\"", nullptr, nullptr, nullptr, "Firis, Liane, Norbert", "Map: Weist Plain. Music: EV_SERIOUS01_A, EV_ALCHEMIST01_B, EV_LIANE01_C", nullptr}},  // MM15_210
    {"To the Dragon's Nest 2", {"Great wilderness, dragon's nest. Destroy every statue; the sandstorm disappears", "MM15_210 \"To the Dragon's Nest 1\"", nullptr, nullptr, nullptr, "Liane, Firis", "Map: Weist Plain. Music: EV_DETERMINATION01_A", nullptr}},  // MM15_220
    {"The Ruler of the Sky", {"Great wilderness, dragon's nest. Go to a set spot", "MM15_220 \"To the Dragon's Nest 2\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Weist Plain. Music: EV_ACCIDENT01_A, EV_DETERMINATION01_A", nullptr}},  // MM15_230
    {"The Ruler of the Sky: rematch", {"Great wilderness, dragon's nest. Battle retry", "MM15_230 \"The Ruler of the Sky\"", nullptr, nullptr, nullptr, "Liane, Firis", "Map: Weist Plain. Music: EV_DETERMINATION01_A", nullptr}},  // MM15_240
    {"Farewell, My Hometown", {"Great wilderness, dragon's nest. Defeat the Ruler of the Sky; right after the previous event", nullptr, nullptr, nullptr, "Shows event art 06; can give a trophy", "Firis, Liane", "Map: Weist Plain. Music: EV_HAPPY01_A, EV_LIANE01_B", nullptr}},  // MM15_250
    {"Cutting the Ties of Fate", {"Grau-Tal, Norbert's atelier. Talk to N or bert", "MM15_250 \"Farewell, My Hometown\"", nullptr, nullptr, nullptr, "Liane, Norbert, Firis", "Map: Norbert's Atelier, Weist Plain. Music: EV_SERIOUS01_A, EV_LIANE01_B, EV_LIANE02_A", nullptr}},  // MM15_260
    {"Family Picnic: planning", {"The atelier. Be in the atelier", "MM15_260 \"Cutting the Ties of Fate\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_A", nullptr}},  // MM15_270
    {"Family Picnic: preparing", {"The atelier. Deliver a certain item to Liane", "MM15_270 \"Family Picnic: planning\"", nullptr, nullptr, nullptr, "Liane, Firis", "Music: EV_HAPPY01_A", nullptr}},  // MM15_280
    {"Family Picnic: adjusting the time", {"Ertona, Firis' house. Noon or later; enter Firis' house", "MM15_280 \"Family Picnic: preparing\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM15_290
    {"Family Picnic: the day", {"Ertona, Firis' house. Morning to noon; enter Firis' house", "MM15_280 \"Family Picnic: preparing\"", nullptr, nullptr, nullptr, "Firis, Nicola, Lukas, Liane", "Map: Firis' House, Ertona. Music: EV_HAPPY01_A, SY_PASS01", nullptr}},  // MM15_300
    {"What I Want to Do: with Lia", {"The atelier. Enter the atelier", "MM15_300 \"Family Picnic: the day\"", nullptr, nullptr, nullptr, "Liane, Firis", "Music: EV_LIANE01_A, EV_HAPPY01_B, EV_FIRIS01_C", nullptr}},  // MM15_310
    {"To Reexamine Myself", {"The atelier. Meet the conditions of any ending; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MM16_010
    {"Choosing the Future", {"Ertona, the door. Examine the door", "MM16_010 \"To Reexamine Myself\"", nullptr, "Which ending to see, or \"Think it over\"", "Can give a trophy", "Firis", "Map: Ertona. Music: EV_FIRIS01_A", nullptr}},  // MM16_020
    {"Choosing the Future: again", {"Ertona, the door. Examine the door; can happen any number of times", "MM16_020 \"Choosing the Future\"", nullptr, "Which ending to see (same as MM16_020)", "Can give a trophy", "Firis", "Map: Ertona, Parched Plains. Music: EV_FIRIS01_A", "Add only one"}},  // MM16_030
    {"True Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 13; can give a trophy", "Liane, Firis, Sophie, Plachta", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_040
    {"Alchemy Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 15; can give a trophy", "Liane, Meklet, Atomina, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_050
    {"Revy Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 19; can give a trophy", "Liane, Revy, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_060
    {"Kald Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 20; can give a trophy", "Liane, Kald, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_070
    {"Angriff Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 21; can give a trophy", "Liane, Angriff, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_080
    {"Oskar Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 22; can give a trophy", "Liane, Oskar, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_090
    {"Heintz Ending A", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 32", "Liane, Heintz, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_100
    {"Heintz Ending B", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 32", "Liane, Heintz, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_110
    {"Liane Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 16; can give a trophy", "Liane, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_120
    {"Sophie Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 14; can give a trophy", "Liane, Plachta, Firis, Sophie", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_130
    {"Il Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 17; can give a trophy", "Liane, Ilmeria, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_140
    {"Drossel Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 18; can give a trophy", "Liane, Drossel, Fritz, Firis", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_150
    {"Shanon Ending", {"Right after the staff roll", nullptr, nullptr, nullptr, "Shows event art 31", "Liane, Shanon, Firis, Julio", "Map: Ertona. Music: EV_ENDING01", nullptr}},  // MM16_160
    {"In the Grassland Village", {"Enter Mechen", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Ilmeria", "Map: Faave Hills. Music: EV_HAPPY01_A, EV_ILMELIA01_A", nullptr}},  // MS01_010
    {"Finding a Licensed Alchemist 1", {"Mechen. Talk to a villager", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Faave Hills. Music: EV_DAILY01_C", nullptr}},  // MS01_020
    {"Finding a Licensed Alchemist 2", {"Mechen. Talk to a villager", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Faave Hills. Music: EV_DAILY01_D", nullptr}},  // MS01_030
    {"The Alchemist of the Grassland", {"Mechen, the atelier. Has heard about the atelier", nullptr, nullptr, nullptr, nullptr, "Dion, Firis, Liane", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_C, EV_COMICAL01_A", nullptr}},  // MS01_040
    {"Recommendation: Mechen 1", {"Mechen, by the windmill. Go to a set spot", "MS01_040 \"The Alchemist of the Grassland\"", nullptr, nullptr, nullptr, "Dion, Firis, Liane", "Map: Faave Hills. Music: EV_DAILY01_D, EV_COMICAL01_A", nullptr}},  // MS01_050
    {"Recommendation: Mechen 2-1", {"Mechen. Talk to the man", "MS01_050 \"Recommendation: Mechen 1\"", nullptr, nullptr, "MS01_060, MS01_100 can happen in any order; part of a chain quest", "Firis, Liane", "Map: Faave Hills. Music: EV_TRAVELLER01_A", nullptr}},  // MS01_060
    {"Recommendation: Mechen 2-2A", {"Great grassland 1", "MS01_060 \"Recommendation: Mechen 2-1\"; only if MS01_080 \"Recommendation: Mechen 2-2B\" has not happened", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Faave Hills. Music: EV_COMICAL01_A", nullptr}},  // MS01_070
    {"Recommendation: Mechen 2-2B", {"Great grassland 1. Go to the pasture", "MS01_060 \"Recommendation: Mechen 2-1\"; only if MS01_070 \"Recommendation: Mechen 2-2A\" has not happened", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Faave Hills. Music: EV_COMICAL01_D", nullptr}},  // MS01_080
    {"Recommendation: Mechen 2-3", {"Mechen. Talk to the man", "MS01_070 or MS01_080", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Faave Hills. Music: EV_TRAVELLER01_A, SY_ITEM01", nullptr}},  // MS01_090
    {"Recommendation: Mechen 3-1", {"Mechen. Talk to the woman", "MS01_050 \"Recommendation: Mechen 1\"", nullptr, nullptr, "MS01_060, MS01_100 can happen in any order; part of a chain quest", "Firis, Liane", "Map: Faave Hills. Music: EV_DAILY01_C", nullptr}},  // MS01_100
    {"Recommendation: Mechen 3-2", {"Great plains 1, orchard. Arrive at the orchard", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Faave Hills. Music: EV_DAILY01_D", nullptr}},  // MS01_110
    {"Recommendation: Mechen 3-3", {"Mechen. Deliver fruit to the woman", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Faave Hills. Music: EV_DAILY01_C, SY_ITEM01", nullptr}},  // MS01_120
    {"Recommendation: Mechen 4", {"Mechen", "Right after MS01_090, MS01_120", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Faave Hills. Music: EV_DAILY01_A", nullptr}},  // MS01_130
    {"Recommendation: Mechen 5", {"Mechen, Dion's atelier. Enter Dion's atelier", "MS01_130 \"Recommendation: Mechen 4\"", nullptr, nullptr, nullptr, "Dion, Firis, Liane", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_C, EV_TROUBLE01_C, EV_DAILY01_C", nullptr}},  // MS01_140
    {"Recommendation: Mechen 6", {"Mechen, by the windmill. Go to the windmill", "MS01_140 \"Recommendation: Mechen 5\"", nullptr, nullptr, nullptr, "Firis, Dion, Liane", "Map: Faave Hills. Music: EV_COMICAL02_A, EV_COMICAL01_A", nullptr}},  // MS01_150
    {"Recommendation: Mechen 7", {"The atelier. Synthesize the windmill part", "MS01_150 \"Recommendation: Mechen 6\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_DAILY01_A", nullptr}},  // MS01_160
    {"Recommendation: Mechen 8", {"Mechen, Dion's atelier. Talk to Dion", nullptr, nullptr, nullptr, nullptr, "Dion, Firis, Liane", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_C", nullptr}},  // MS01_170
    {"Recommendation: Mechen 9", {"Mechen, by the windmill. Deliver the windmill part to Dion", nullptr, nullptr, nullptr, "Can give a trophy", "Dion, Firis, Liane", "Map: Faave Hills. Music: EV_SUNSET01_A, SY_ITEM01, EV_SUNSET01_B, SY_RECOMMENDATION01, EV_SUNSET01_C", nullptr}},  // MS01_180
    {"In the Village of Dappled Sunlight", {"Dona. Enter Dona", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: White Fog Forest. Music: EV_HAPPY01_A", nullptr}},  // MS02_010
    {"The Old Woman in the Hermitage", {"Dona, Aurelie's atelier. Enter Aurelie's atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Aurelie", "Map: Aurelie's Atelier, White Fog Forest. Music: EV_ALCHEMIST01_C, EV_COMICAL03_A, EV_COMICAL01_C", nullptr}},  // MS02_020
    {"What the Elder Likes 1", {"Dona. Talk to a villager", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: White Fog Forest. Music: EV_DAILY01_A", nullptr}},  // MS02_030
    {"What the Elder Likes 2", {"Dona. Talk to a villager", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: White Fog Forest. Music: EV_DAILY01_A", nullptr}},  // MS02_040
    {"Recommendation: Dona 1-1", {"Dona, Aurelie's atelier. Deliver an item to Aurelie", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Aurelie", "Map: Aurelie's Atelier, White Fog Forest. Music: EV_ALCHEMIST01_C, EV_ACCIDENT01_C, EV_COMICAL01_C", nullptr}},  // MS02_050
    {"(unused) Recommendation: Dona 1-2", {"Dona, Aurelie's atelier. Deliver an item to Aurelie", nullptr, nullptr, nullptr, "Same as MS02_050 \"Recommendation: Dona 1-1\"", "Firis, Liane, Aurelie", "Map: Aurelie's Atelier, White Fog Forest. Music: EV_ALCHEMIST01_C, EV_ACCIDENT01_C, EV_COMICAL01_C", nullptr}},  // MS02_060
    {"Recommendation: Dona 2", {"Dona, Aurelie's atelier. Deliver a certain item to Aurelie", nullptr, nullptr, nullptr, nullptr, "Aurelie, Firis, Liane", "Map: Aurelie's Atelier, White Fog Forest. Music: EV_ALCHEMIST01_C, EV_HAPPY01_C", nullptr}},  // MS02_070
    {"Recommendation: Dona 3-1", {"Dona, Aurelie's atelier. Deliver a certain item to Aurelie", nullptr, nullptr, "Do it / Don't. If you accept, it changes if Firis is better at alchemy or at battle", nullptr, "Aurelie, Firis", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_ALCHEMIST01_B", nullptr}},  // MS02_080
    {"Recommendation: Dona 3-2", {"Dona, Aurelie's atelier", "Having chosen No in MS02_080 \"Recommendation: Dona 3-1\"", nullptr, "Do it / Don't. If you accept, it changes if Firis is better at alchemy or at battle", nullptr, "Aurelie, Firis", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_C, SY_ITEM01", nullptr}},  // MS02_090
    {"Recommendation: Dona 4A-1", {"Near Dona. Aurelie has asked you to slay monsters; go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: White Fog Forest. Music: FM_L_FOREST01", nullptr}},  // MS02_100
    {"Recommendation: Dona 4A-1, retry", {"Near Dona. Aurelie has asked you to slay monsters; go to a set spot", "MS02_100 \"Recommendation: Dona 4A-1\"", nullptr, nullptr, nullptr, "Firis", "Map: White Fog Forest. Music: EV_COMICAL03_A", nullptr}},  // MS02_110
    {"Recommendation: Dona 4A-2", {"Near Dona", "Winning the battle of MS02_100 \"Recommendation: Dona 4A-1\"", nullptr, nullptr, nullptr, "Firis", "Map: White Fog Forest. Music: EV_HAPPY01_A", nullptr}},  // MS02_120
    {"Recommendation: Dona 5", {"Dona, Aurelie's atelier. After slaying the monsters", nullptr, nullptr, nullptr, nullptr, "Firis, Aurelie, Liane", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_C, EV_COMICAL01_C", nullptr}},  // MS02_130
    {"Recommendation: Dona 6", {"Dona, by the Divine Tree. Talk to Aurelie", nullptr, nullptr, nullptr, nullptr, "Aurelie, Firis", "Map: White Fog Forest. Music: EV_SUNSET01_D, SY_ITEM01", nullptr}},  // MS02_140
    {"Recommendation: Dona 7", {"Dona, Aurelie's atelier. Deliver a certain item", nullptr, nullptr, nullptr, "Can give a trophy", "Firis, Aurelie", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_ALCHEMIST01_B, SY_RECOMMENDATION01, EV_SUNSET01_C", nullptr}},  // MS02_150
    {"The Alchemist of the Lake (before building the ship)", {"Flussheim, Ren's atelier. Has not built the ship; the shipbuilding has started; talk to Ren", nullptr, nullptr, nullptr, nullptr, "Firis, Ren", "Map: Ren's Atelier. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_ALCHEMIST01_B", nullptr}},  // MS03_010
    {"The Alchemist of the Lake (after building the ship)", {"Flussheim, Ren's atelier. Has built the ship; talk to Ren", nullptr, nullptr, nullptr, nullptr, "Firis, Ren", "Map: Ren's Atelier. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_ALCHEMIST01_B", nullptr}},  // MS03_020
    {"Recommendation: Flussheim 1", {"The atelier. Make the item from Ren's recipe", nullptr, nullptr, nullptr, nullptr, "Firis", "Music: EV_FIRIS01_A", nullptr}},  // MS03_030
    {"Recommendation: Flussheim 2", {"Flussheim, Ren's atelier. Talk to Ren carrying a certain item", nullptr, nullptr, nullptr, nullptr, "Firis, Ren", "Map: Ren's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // MS03_040
    {"Recommendation: Flussheim 3", {"Flussheim, the atelier. Talk to Ren after using the bomb", nullptr, nullptr, nullptr, nullptr, "Firis, Ren", "Map: Ren's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // MS03_050
    {"Recommendation: Flussheim 4", {"Flussheim, Ren's atelier. Talk to Ren", "MS03_050 \"Recommendation: Flussheim 3\"", nullptr, "Yes / No, then Destruction / Creation", "Can give a trophy", "Ren, Firis", "Map: Ren's Atelier. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_ALCHEMIST01_B, SY_RECOMMENDATION01", nullptr}},  // MS03_060
    {"In the Valley of Ash", {"Grau-Tal. Enter Grau-Tal", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Norbert", "Map: Weist Plain. Music: LM_ROCK01, EV_COMICAL01_D, EV_DAILY02_A", nullptr}},  // MS04_010
    {"Grau-Tal: blocked path", {"Grau-Tal. Go to Norbert's atelier", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS04_020
    {"Where Is the Alchemist of the Valley? 1", {"Grau-Tal. Talk to a villager", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Weist Plain. Music: EV_DAILY01_A", nullptr}},  // MS04_030
    {"Where Is the Alchemist of the Valley? 2", {"Grau-Tal. Talk to a villager", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Weist Plain. Music: EV_HAPPY01_A", nullptr}},  // MS04_040
    {"Where Is the Alchemist of the Valley? 3", {"Grau-Tal. Talk to a villager", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Weist Plain. Music: EV_DAILY01_A", nullptr}},  // MS04_050
    {"The Atelier of the Valley", {"Grau-Tal, entrance", "Right after MS04_030 or MS04_040 or MS04_050", nullptr, nullptr, nullptr, "Firis, Liane, Norbert", "Map: Weist Plain. Music: EV_DAILY01_A, EV_COMICAL01_B", nullptr}},  // MS04_060
    {"The Alchemist of the Valley", {"Grau-Tal, Norbert's atelier. Enter the atelier", "MS04_060 \"The Atelier of the Valley\"", nullptr, nullptr, nullptr, "Firis, Norbert, Liane", "Map: Norbert's Atelier, Weist Plain. Music: EV_DAILY01_A, EV_COMICAL01_D, SY_ITEM01, SY_RECOMMENDATION01, EV_TROUBLE01_A", nullptr}},  // MS04_070
    {"Recommendation: Grau-Tal 1A", {"Grau-Tal, Norbert's atelier. Enter Norbert's atelier", "MS04_070 \"The Alchemist of the Valley\"", nullptr, nullptr, nullptr, "Firis, Norbert, Liane", "Map: Norbert's Atelier. Music: EV_COMICAL01_D, EV_FIRIS01_A, EV_COMICAL03_A", nullptr}},  // MS04_080
    {"Recommendation: Grau-Tal 1B-1", {"Grau-Tal. Leave Norbert's atelier (walk some steps)", "MS04_070 \"The Alchemist of the Valley\"", nullptr, nullptr, nullptr, "Firis, Norbert, Liane", "Map: Weist Plain. Music: EV_TROUBLE01_A, EV_COMICAL03_A", nullptr}},  // MS04_090
    {"Recommendation: Grau-Tal 1B-2", {"Grau-Tal, Norbert's atelier. Enter Norbert's atelier", "MS04_090 \"Recommendation: Grau-Tal 1B-1\"", nullptr, nullptr, nullptr, "Firis, Norbert, Liane", "Map: Norbert's Atelier. Music: EV_COMICAL03_A, EV_SERIOUS01_B, EV_DAILY01_C, EV_FIRIS01_D", nullptr}},  // MS04_100
    {"Recommendation: Grau-Tal 2", {"Grau-Tal, Norbert's atelier. Deliver a certain item to N or bert", "MS04_080 or MS04_100", nullptr, nullptr, nullptr, "Norbert, Firis", "Map: Norbert's Atelier. Music: EV_COMICAL01_D, EV_HAPPY01_A, EV_TROUBLE01_A", "They don't say the item's exact name"}},  // MS04_110
    {"Recommendation: Grau-Tal 3", {"Grau-Tal, Norbert's atelier. Deliver a certain item to N or bert", "MS04_110 \"Recommendation: Grau-Tal 2\"", nullptr, nullptr, nullptr, "Firis, Norbert", "Map: Norbert's Atelier. Music: EV_COMICAL01_D, EV_TROUBLE01_A", nullptr}},  // MS04_120
    {"Recommendation: Grau-Tal 4-1", {"Outside Grau-Tal. Go to a set spot", "MS04_120 \"Recommendation: Grau-Tal 3\"", nullptr, nullptr, nullptr, "Firis", "Map: Weist Plain. Music: EV_COMICAL03_A", nullptr}},  // MS04_130
    {"Recommendation: Grau-Tal 4-2", {"Outside Grau-Tal. Go to a set spot", "MS04_130 \"Recommendation: Grau-Tal 4-1\"", nullptr, nullptr, nullptr, "Firis", "Map: Weist Plain. Music: EV_COMICAL03_B", nullptr}},  // MS04_140
    {"Recommendation: Grau-Tal 4-3", {"Grau-Tal, Norbert's atelier. Lost to the Puni; talk to N or bert", "MS04_130 \"Recommendation: Grau-Tal 4-1\"; only if \"Recommendation: Grau-Tal 5\" has not happened", nullptr, nullptr, nullptr, "Firis, Norbert", "Map: Norbert's Atelier. Music: EV_COMICAL01_A, EV_COMICAL03_B", nullptr}},  // MS04_150
    {"Recommendation: Grau-Tal 5-1", {"Outside Grau-Tal. Defeat the Puni", "\"Recommendation: Grau-Tal 4\"", nullptr, nullptr, nullptr, "Firis", "Map: Weist Plain. Music: EV_COMICAL03_A, EV_ACCIDENT01_A", nullptr}},  // MS04_160
    {"Recommendation: Grau-Tal 5-2", {"Outside Grau-Tal. Rematch", "MS04_160 \"Recommendation: Grau-Tal 5-1\"", nullptr, nullptr, nullptr, "Firis", "Map: Weist Plain. Music: EV_ACCIDENT01_A", nullptr}},  // MS04_170
    {"Recommendation: Grau-Tal 5-3", {"Grau-Tal, Norbert's atelier. Lost the battle; talk to N or bert", "MS04_160 \"Recommendation: Grau-Tal 5-1\"", nullptr, nullptr, nullptr, "Firis, Norbert", "Map: Norbert's Atelier. Music: EV_COMICAL01_D", nullptr}},  // MS04_180
    {"Recommendation: Grau-Tal 6", {"Outside Grau-Tal. Won the event battle", "MS04_160 \"Recommendation: Grau-Tal 5-1\"", nullptr, nullptr, nullptr, "Firis", "Map: Weist Plain. Music: EV_ALCHEMIST01_B", nullptr}},  // MS04_190
    {"Recommendation: Grau-Tal 7", {"Grau-Tal, Norbert's atelier. Talk to N or bert", nullptr, nullptr, nullptr, "Can give a trophy", "Firis, Norbert, Liane", "Map: Norbert's Atelier. Music: EV_COMICAL01_D, EV_SAD01_A, EV_COMICAL03_A, SY_ITEM01, EV_DAILY01_A, SY_RECOMMENDATION01, EV_HAPPY01_D", nullptr}},  // MS04_200
    {"In the Snow Village 1", {"Flocke. Enter Flocke", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_DAILY02_A", nullptr}},  // MS05_010
    {"In the Snow Village 2", {"Flocke. Walk a little", "MS05_010 \"In the Snow Village 1\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_DAILY01_A", nullptr}},  // MS05_020
    {"The Alchemist of the Snow", {"Flocke, Kirsche's atelier. Enter Kirsche's atelier", "MS05_020 \"In the Snow Village 2\"", nullptr, nullptr, nullptr, "Firis, Kirsche, Liane", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_ALCHEMIST01_B", nullptr}},  // MS05_030
    {"Recommendation: Flocke 1", {"Flocke, the atelier. Enter the atelier", "MS05_030 \"The Alchemist of the Snow\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_FIRIS01_A, EV_TROUBLE01_B", nullptr}},  // MS05_040
    {"Recommendation: Flocke 2", {"Flocke, Kirsche's atelier. Talk to Kirsche", "MS05_040 \"Recommendation: Flocke 1\"", nullptr, "Keep trying on my own / Please help me", nullptr, "Kirsche, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A, EV_FIRIS01_B, SY_ITEM01, EV_ALCHEMIST01_C, EV_ALCHEMIST01_B", nullptr}},  // MS05_050
    {"Recommendation: Flocke 3A", {"Flocke. Deliver a certain item to Kirsche", "MS05_050 \"Recommendation: Flocke 2\"", nullptr, nullptr, nullptr, "Kirsche, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_ALCHEMIST01_B", nullptr}},  // MS05_060
    {"Recommendation: Flocke 4A", {"The atelier. Synthesize a certain item", "MS05_060 \"Recommendation: Flocke 3A\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_HAPPY01_A", nullptr}},  // MS05_070
    {"Recommendation: Flocke 5A", {"Flocke, Kirsche's atelier. Deliver a certain item to Kirsche", "MS05_070 \"Recommendation: Flocke 4A\"", nullptr, nullptr, nullptr, "Kirsche, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_HAPPY01_A", nullptr}},  // MS05_080
    {"Recommendation: Flocke 3B", {"Flocke, Kirsche's atelier. Deliver a certain item to Kirsche", nullptr, nullptr, nullptr, nullptr, "Kirsche, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_ALCHEMIST01_B", nullptr}},  // MS05_090
    {"Recommendation: Flocke 4B", {"The atelier. Synthesize a certain item", "MS05_070 \"Recommendation: Flocke 4A\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_HAPPY01_A", nullptr}},  // MS05_100
    {"Recommendation: Flocke 5B", {"Flocke, Kirsche's atelier. Deliver a certain item to Kirsche", "MS05_100 \"Recommendation: Flocke 4B\"", nullptr, nullptr, nullptr, "Kirsche, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_HAPPY01_A", nullptr}},  // MS05_110
    {"Recommendation: Flocke 6", {"Flocke, Kirsche's atelier. Deliver a certain item to Kirsche; route A only", nullptr, nullptr, nullptr, "Can give a trophy", "Firis, Kirsche", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A, SY_ITEM01, EV_HAPPY01_B, SY_RECOMMENDATION01, EV_HAPPY01_C", nullptr}},  // MS05_120
    {"A Thriving Shop", {"Reisenberg, Nanna's shop. Go to the front of Nanna's shop", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Nanna", "Map: Reisenberg, Nanna's Shop. Music: EV_DAILY02_A, EV_REISENBERG01_B, SY_ITEM01, EV_REISENBERG01_C", nullptr}},  // MS06_010
    {"Edel Drops By", {"Reisenberg, Nanna's shop. Knows that Nanna and Edel are childhood friends; after buying at Nanna's shop a set number of times", "MS06_010 \"A Thriving Shop\"", nullptr, nullptr, nullptr, "Nanna, Firis, Liane, Edel", "Map: Nanna's Shop. Music: EV_DAILY02_A, EV_REISENBERG01_B, EV_COMICAL01_C, SY_ITEM01, EV_TROUBLE01_D, EV_COMICAL01_A", nullptr}},  // MS06_020
    {"Nanna in Trouble", {"Reisenberg, Nanna's shop. Has spent a set amount at Nanna's shop; Shanon has decided to overcome her shyness; talk to Nanna", nullptr, nullptr, nullptr, nullptr, "Nanna, Firis, Liane", "Map: Nanna's Shop. Music: EV_REISENBERG01_A, EV_COMICAL01_B", nullptr}},  // MS06_030
    {"Asking for Help at the Shop: Liane", {"The atelier. Talk to Liane", "MS06_030 \"Nanna in Trouble\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_LIANE01_A", nullptr}},  // MS06_040
    {"Asking for Help at the Shop: Shanon", {"The atelier. Talk to Shanon", "MS06_030 \"Nanna in Trouble\"", nullptr, nullptr, nullptr, "Firis, Shanon", "Music: EV_SHANON01_A", nullptr}},  // MS06_050
    {"Welcome to Nanna's Shop", {"Reisenberg, Nanna's shop. Talk to Nanna", "MS06_040, MS06_050", nullptr, nullptr, "Shows event art 28", "Firis, Nanna, Shanon, Liane", "Map: Nanna's Shop. Music: EV_REISENBERG01_A, EV_COMICAL03_B", nullptr}},  // MS06_060
    {"Nanna's Terror", {"Reisenberg, Nanna's shop. Talk to Nanna", "MS06_060 \"Welcome to Nanna's Shop\"", nullptr, nullptr, "Shows event art 28", "Nanna, Firis, Liane", "Map: Nanna's Shop. Music: EV_REISENBERG01_A, EV_COMICAL02_B", nullptr}},  // MS06_070
    {"How to Use the Savings", {"Reisenberg, Nanna's shop. Has finished most of Nanna's events; enter Nanna's shop", nullptr, nullptr, nullptr, nullptr, "Nanna, Edel, Firis", "Map: Nanna's Shop. Music: EV_DAILY02_A, EV_REISENBERG01_B", nullptr}},  // MS06_080
    {"Rumors of a Hot Spring", {"Flocke. Has never talked to Henrikka; talk to Kirsche", nullptr, nullptr, nullptr, nullptr, "Kirsche, Firis", "Map: Kirsche's Atelier 1. Music: EV_ALCHEMIST01_B", nullptr}},  // MS07_010
    {"The Sleepy Caretaker", {"Flocke, hot spring. Talk to Henrikka", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Henrikka", "Map: North Auoro Snowfield. Music: EV_DAILY01_A, EV_TROUBLE01_A", nullptr}},  // MS07_020
    {"Feeding the Fire", {"Flocke, hot spring. Deliver a certain item to Henrikka", "MS07_020 \"The Sleepy Caretaker\"", nullptr, nullptr, nullptr, "Firis, Henrikka", "Map: North Auoro Snowfield. Music: EV_DAILY02_A, EV_HAPPY01_B", nullptr}},  // MS07_030
    {"Going in the Hot Spring?", {"Flocke, hot spring. Talk to Henrikka", "MS07_030 \"Feeding the Fire\"", nullptr, "Go in (500 Cole) / The group course! (5000 Cole) / Not now. If you go in, it changes if you have enough money", nullptr, "Henrikka, Firis", "Map: North Auoro Snowfield. Music: EV_DAILY01_A", "The price is a placeholder"}},  // MS07_040
    {"Hot Spring: Thank You", {"Flocke, hot spring", "Right after MS07_120 or MS07_130 or MS07_140 or MS07_150 or MS07_160 or MS07_170 or MS07_180 or MS07_190 or MS07_200 or MS07_210", nullptr, nullptr, nullptr, "Henrikka, Firis", "Map: North Auoro Snowfield. Music: EV_DAILY02_A", nullptr}},  // MS07_050
    {"Angry Henrikka", {"Flocke, hot spring. Has melted the snow with the Artificial Sun; talk to Henrikka", nullptr, nullptr, nullptr, nullptr, "Henrikka, Firis", "Map: North Auoro Snowfield: Melt. Music: EV_TROUBLE01_A", nullptr}},  // MS07_060
    {"Hot Spring: visit 1", {"Flocke, hot spring. First time in the bath", nullptr, nullptr, nullptr, "Firis and Liane are in the hot spring; can give a trophy", "Firis, Liane, Henrikka", "Map: North Auoro Snowfield. Music: TM_SPA01, EV_DAILY01_B", nullptr}},  // MS07_070
    {"Hot Spring: visit 2", {"Flocke, hot spring. Enter the hot spring a 2nd time", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Henrikka", "Map: North Auoro Snowfield. Music: TM_SPA01, EV_DAILY01_B", nullptr}},  // MS07_080
    {"Hot Spring: visit 3", {"Flocke, hot spring. Enter the hot spring", nullptr, nullptr, nullptr, nullptr, "Firis, Henrikka, Liane", "Map: North Auoro Snowfield. Music: TM_SPA01, EV_DAILY01_B", nullptr}},  // MS07_090
    {"Inviting Everyone", {"Flocke, hot spring. Has had every female character in the party; talk to Henrikka", "MS07_090 \"Hot Spring: visit 3\"", nullptr, nullptr, nullptr, "Henrikka, Firis", "Map: North Auoro Snowfield. Music: EV_DAILY01_A", nullptr}},  // MS07_100
    {"Everyone in the Hot Spring", {"Flocke, hot spring. Choose \"The group course!\"", nullptr, nullptr, nullptr, "Shows event art 02, 27", "Firis, Ilmeria, Drossel, Henrikka, Plachta, Sophie, Liane, Shanon", "Map: North Auoro Snowfield. Music: TM_SPA01, EV_DAILY01_B", nullptr}},  // MS07_110
    {"Bathing Alone: generic A", {"Flocke, hot spring. Enter the hot spring; A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, nullptr, "Firis", "Music: TM_SPA01", nullptr}},  // MS07_120
    {"Bathing Alone: generic B", {"Flocke, hot spring. Enter the hot spring", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, nullptr, "Firis", "Music: TM_SPA01", nullptr}},  // MS07_130
    {"Bathing Alone: generic C", {"Flocke, hot spring. Enter the hot spring; A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, nullptr, "Firis, Liane", "Music: TM_SPA01", nullptr}},  // MS07_140
    {"Bathing Alone: generic D", {"Flocke, hot spring. Enter the hot spring; A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, nullptr, "Firis, Liane", "Music: TM_SPA01", nullptr}},  // MS07_150
    {"Bathing Alone: generic E", {"Flocke, hot spring. Enter the hot spring; A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, nullptr, "Henrikka, Firis", "Music: TM_SPA01", nullptr}},  // MS07_160
    {"Bathing Together: generic A", {"Flocke, hot spring. Enter the hot spring (group course); A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, "Shows event art 02", "Firis, Ilmeria, Henrikka", "Music: TM_SPA01", nullptr}},  // MS07_170
    {"Bathing Together: generic B", {"Flocke, hot spring. Enter the hot spring (group course); A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, "Shows event art 02", "Drossel, Liane, Firis", "Music: TM_SPA01", nullptr}},  // MS07_180
    {"Bathing Together: generic C", {"Flocke, hot spring. Enter the hot spring (group course); knows that Plachta is a doll; A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, "Shows event art 02", "Sophie, Firis, Liane, Plachta", "Music: TM_SPA01", nullptr}},  // MS07_190
    {"Bathing Together: generic D", {"Flocke, hot spring. Enter the hot spring (group course); A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, "Shows event art 02", "Plachta, Drossel, Ilmeria, Sophie, Henrikka", "Music: TM_SPA01", nullptr}},  // MS07_200
    {"Bathing Together: generic E", {"Flocke, hot spring. Enter the hot spring (group course); A to E take turns or come up at random", nullptr, "MS07_050 \"Hot Spring: Thank You\"", nullptr, "Shows event art 27", "Sophie, Shanon, Plachta", "Music: TM_SPA01", nullptr}},  // MS07_210
    {"Rumors of Palmyra: start", {"Anywhere. Talk to Tiana; has not met Palmyra", nullptr, nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_DAILY02_A, EV_HAPPY01_D", nullptr}},  // MS08_010
    {"Maiden of Origin (heard the rumors)", {"Giant tree sanctuary. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Palmyra", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_DAILY02_A", nullptr}},  // MS08_020
    {"Palmyra: first win", {"Giant tree sanctuary. Defeat Palmyra", nullptr, nullptr, nullptr, nullptr, "Palmyra, Firis", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_HAPPY01_B", nullptr}},  // MS08_030
    {"Palmyra: first rematch", {"Giant tree sanctuary. Lose to Palmyra; go to a set spot", "Only if MS08_030 \"Palmyra: first win\" has not happened", nullptr, nullptr, nullptr, "Palmyra, Firis", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_DETERMINATION01_A", nullptr}},  // MS08_040
    {"Palmyra, later fights: before battle", {"Giant tree sanctuary. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Palmyra, Firis", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_HAPPY01_A", nullptr}},  // MS08_050
    {"Palmyra, later fights: after battle (with item)", {"Giant tree sanctuary. Defeat Palmyra", nullptr, nullptr, nullptr, nullptr, "Palmyra, Firis", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_HAPPY01_A", nullptr}},  // MS08_060
    {"Palmyra, later fights: after battle (no item)", {"Giant tree sanctuary. Defeat Palmyra", nullptr, nullptr, nullptr, nullptr, "Palmyra, Firis", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_HAPPY01_A", nullptr}},  // MS08_070
    {"Palmyra's True Identity...?", {"Weisslark, Observation Institute. Talk to Anne", "\"Maiden of Origin\"", nullptr, nullptr, nullptr, "Firis, Anne", "Map: Observation Institute. Music: EV_DAILY02_A", nullptr}},  // MS08_080
    {"Even Knowing What You Are...", {"Giant tree sanctuary. Go to a set spot", "MS08_080 \"Palmyra's True Identity...?\"", nullptr, nullptr, nullptr, "Palmyra, Firis", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_HAPPY01_A", "Maybe Palmyra turns into True Palmyra after this?"}},  // MS08_090
    {"New World: great forest", {"Great forest. First time here", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: FM_S_FOREST01", nullptr}},  // MS08_100
    {"New World: great wilderness", {"Great wilderness. First time here", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: FM_L_WASTELAND01", nullptr}},  // MS08_110
    {"New World: underwater", {"Underwater, anywhere. First time here", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS08_120
    {"New World: snowfield", {"Snowfield 1 or 2", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: FM_S_SNOW01", nullptr}},  // MS08_130
    {"New World: giant tree sanctuary", {"Giant tree sanctuary. First time here", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_SUNSET01_A", nullptr}},  // MS08_140
    {"New World: ruins", {"Ruins. First time here", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Silent Labyrinth. Music: FM_M_REMAIN01", nullptr}},  // MS08_150
    {"New World: Weisslark", {"Weisslark. First time here", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Weisslark. Music: EV_SUNSET01_D", nullptr}},  // MS08_160
    {"New World: Grau-Tal (after clearing the game)", {"Grau-Tal. After clearing the game; first time here", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Weist Plain. Music: LM_ROCK01", nullptr}},  // MS08_170
    {"Finding the Mural: first time", {"Ruins. Examine the mural", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Silent Labyrinth. Music: EV_SUNSET01_A", nullptr}},  // MS08_180
    {"Finding the Mural: visit 2 and later", {"Ruins. Examine the mural", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Silent Labyrinth. Music: EV_SUNSET01_A", nullptr}},  // MS08_190
    {"Finding the Mural: already thought of the airship", {"Ruins. Examine the mural", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS08_200
    {"Finding the Mural: after \"Wings to the Sky\"", {"Ruins. Examine the mural", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS08_210
    {"Using the Artificial Sun", {"Snowy mountain 1 or 2. Use the Artificial Sun", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: South Auoro Snowfield, North Auoro Snowfield, South Auoro Snowfield: Melt, North Auoro Snowfield: Melt. Music: EV_HAPPY01_A", nullptr}},  // MS08_220
    {"New World: floating continent", {"Floating continent. See the floating continent for the first time", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS08_230
    {"Boasting about My Girl", {"The atelier, living room. Liane and Plachta in the party; knows that Plachta is a doll; enter the living room", nullptr, nullptr, nullptr, "Liane and Plachta are talking", "Liane, Plachta, Firis", "Music: EV_DAILY01_D", nullptr}},  // MS09_010
    {"Sweets Showdown", {"The atelier, living room. Liane and Sophie in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Sophie, Liane, Firis", "Music: EV_DAILY01_C", nullptr}},  // MS09_020
    {"Live Cooking Commentary", {"The atelier, living room. Liane and Oskar in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Liane, Oskar, Firis", "Music: EV_DAILY02_A, EV_TROUBLE01_D", nullptr}},  // MS09_030
    {"Big Sis", {"The atelier, living room. Liane and Heintz in the party; Heintz has called Liane \"big sis\"; enter the living room", nullptr, nullptr, nullptr, nullptr, "Heintz, Liane, Firis", "Music: EV_HEINTZ01_A", nullptr}},  // MS09_040
    {"Feeding Her...?", {"The atelier, living room. Liane and Il in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Ilmeria, Liane, Firis", "Music: EV_ILMELIA01_E, EV_COMICAL01_D", nullptr}},  // MS09_050
    {"Shanon and Il", {"The atelier, living room. Il and Shanon in the party; enter the living room", nullptr, nullptr, nullptr, "Il stares at Shanon", "Ilmeria, Shanon, Firis", "Music: EV_SHANON01_A", nullptr}},  // MS09_060
    {"Silly", {"The atelier, living room. Ilmeria and Heintz in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Heintz, Ilmeria, Firis", "Music: EV_HEINTZ01_A", nullptr}},  // MS09_070
    {"Don't Call Me Small!", {"The atelier, living room. Ilmeria and Angriff in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Angriff, Ilmeria, Firis", "Music: EV_ANGRIFF01_A, EV_COMICAL03_B", nullptr}},  // MS09_080
    {"Telling Plants Apart", {"The atelier, living room. Oskar and Ilmeria in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Ilmeria, Oskar, Firis", "Music: EV_OSKAR01_D, EV_COMICAL03_B", nullptr}},  // MS09_090
    {"Genius and Genius?", {"Flocke, Kirsche's atelier. Il in the party; after clearing the game; enter Kirsche's atelier", nullptr, nullptr, nullptr, nullptr, "Ilmeria, Kirsche, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_D", nullptr}},  // MS09_100
    {"Is Il a Lady?", {"The atelier, living room. Ilmeria and Kald in the party; enter the living room", "QC07_KAL_050 \"Kald and His Fear of Women\"", nullptr, nullptr, nullptr, "Kald, Ilmeria, Firis", "Music: EV_KALD01_D, EV_COMICAL02_D, EV_KALD01_E", nullptr}},  // MS09_110
    {"Little An and Doris", {"The atelier, living room. Angriff and Drossel in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Drossel, Angriff, Firis", "Music: EV_HAPPY01_A, EV_DAILY01_B", nullptr}},  // MS09_120
    {"Fritz's Daughter", {"The atelier, living room. Sophie and Drossel in the party; knows that Drossel is Fritz's daughter; enter the living room", nullptr, nullptr, nullptr, nullptr, "Sophie, Drossel, Firis", "Music: EV_DROSSEL01_A, EV_COMICAL01_B, EV_HAPPY01_C", nullptr}},  // MS09_130
    {"Smiling Matters", {"The atelier, living room. Shanon and Drossel in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Drossel, Shanon, Firis", "Music: EV_SHANON01_A", nullptr}},  // MS09_140
    {"Fellow Writers", {"The atelier, living room. Kald and Drossel in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Drossel, Kald, Firis", "Music: EV_DROSSEL01_C, EV_KALD01_C", nullptr}},  // MS09_150
    {"Which One Is Older...?", {"Flussheim, plaza. Drossel in the party; go to a set spot", nullptr, nullptr, nullptr, "You run into Escha and Drossel playing", "Escha, Drossel, Firis", "Map: Flussheim. Music: EV_ESCHA01_A, EV_COMICAL01_B", nullptr}},  // MS09_160
    {"Both Are Nervous", {"The atelier, living room. Shanon and Kald in the party; Shanon has started her plan to conquer shyness; enter the living room", nullptr, nullptr, nullptr, nullptr, "Shanon, Kald, Firis", "Music: EV_SHANON01_A", nullptr}},  // MS09_170
    {"Revy Can't Catch a Break", {"The atelier, living room. Revy and Shanon in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Revy, Shanon, Firis", "Music: EV_SHANON01_A", nullptr}},  // MS09_180
    {"Test of Strength", {"The atelier, living room. Shanon and Angriff in the party; knows that Shanon is super strong; enter the living room", nullptr, nullptr, nullptr, nullptr, "Angriff, Shanon, Firis, Ilmeria", "Music: EV_SHANON01_A", nullptr}},  // MS09_190
    {"Know Any Strong Monsters?", {"The atelier, living room. Sophie and Heintz in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Heintz, Sophie, Firis", "Music: EV_HEINTZ01_A", nullptr}},  // MS09_200
    {"Heintz Gets Scolded", {"The atelier, living room. Heintz and Kald in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Heintz, Kald, Firis", "Music: EV_HEINTZ01_A, EV_KALD01_B", nullptr}},  // MS09_210
    {"Cut Out for Mercenary Work", {"The atelier, living room. Angriff and Heintz in the party; enter the living room", "QC08_ANG_070 \"To Become Strong\"", nullptr, nullptr, nullptr, "Heintz, Angriff, Firis", "Music: EV_HEINTZ01_A", nullptr}},  // MS09_220
    {"Slapstick Cooking", {"The atelier, living room. Heintz and Revy in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Heintz, Revy, Firis", "Music: EV_HEINTZ01_A, EV_COMICAL02_B", nullptr}},  // MS09_230
    {"Plachta's Achievements", {"The atelier, living room. Revy and Plachta in the party; knows that Plachta is a doll; enter the living room", nullptr, nullptr, nullptr, nullptr, "Plachta, Revy, Firis", "Music: EV_REVY01_A", nullptr}},  // MS09_240
    {"Don't Overeat!", {"The atelier, living room. Oskar and Revy in the party; knows that Oskar used to be fat; enter the living room", nullptr, nullptr, nullptr, nullptr, "Oskar, Revy, Firis", "Music: EV_OSKAR01_A, EV_REVY01_B, EV_OSKAR01_C", nullptr}},  // MS09_250
    {"The One with Lots of Dangling Things", {"The atelier, living room. Revy and Drossel in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Drossel, Revy, Firis", "Music: EV_REVY01_C, EV_COMICAL03_A", nullptr}},  // MS09_260
    {"Nanna and Revy", {"Reisenberg, Nanna's shop. Revy in the party; enter Nanna's shop", nullptr, nullptr, nullptr, "Revy is talking to Nanna", "Firis, Nanna, Revy", "Map: Nanna's Shop. Music: EV_REISENBERG01_A, EV_TROUBLE01_B, EV_COMICAL03_C, EV_COMICAL01_D", nullptr}},  // MS09_270
    {"A Regular, Actually", {"Weisslark, Observation Institute HQ. Revy in the party; enter the Observation Institute HQ", nullptr, nullptr, nullptr, nullptr, "Anne, Firis, Revy", "Map: Observation Institute. Music: EV_REVY01_A", nullptr}},  // MS09_280
    {"Glasses Bring Back Memories", {"The atelier, living room. Sophie and Kald in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Sophie, Kald, Firis", "Music: EV_SUNSET01_A, EV_KALD01_B", nullptr}},  // MS09_290
    {"Liane the Homemaker", {"The atelier, living room. Angriff and Liane in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Liane, Angriff, Firis", "Music: EV_LIANE01_A, EV_COMICAL03_A", nullptr}},  // MS09_300
    {"Shady Business Talk", {"Reisenberg, Nanna's shop. Angriff in the party; enter Nanna's shop", nullptr, nullptr, nullptr, nullptr, "Angriff, Nanna, Firis", "Map: Nanna's Shop. Music: EV_TROUBLE01_A", nullptr}},  // MS09_310
    {"Heintz and the Voices of Plants", {"The atelier, living room. Heintz and Oskar in the party; knows that Oskar can hear plants; Firis can hear the voices of materials; enter the living room", nullptr, nullptr, nullptr, nullptr, "Heintz, Oskar, Firis", "Music: EV_HEINTZ01_A, EV_COMICAL02_B", nullptr}},  // MS09_320
    {"You Hear Voices Too...?", {"The atelier, living room. Shanon and Oskar in the party; Shanon is working on her plan to conquer shyness; knows that Oskar can hear plants; enter the living room", nullptr, nullptr, nullptr, "Shanon is talking to a plant", "Shanon, Oskar, Firis", "Music: EV_SHANON01_A", nullptr}},  // MS09_330
    {"Making a Fortune with Alchemy", {"The atelier, living room. Sophie and Angriff in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Angriff, Sophie, Firis", "Music: EV_ANGRIFF01_C, EV_DAILY01_D", nullptr}},  // MS09_340
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS09_350
    {"Thanks, as a Mother", {"Ertona, Firis' house. Sophie in the party; enter Firis' house", nullptr, nullptr, nullptr, nullptr, "Nicola, Sophie, Firis", "Map: Firis' House. Music: EV_DAILY01_A", nullptr}},  // MS09_360
    {"To Be Calm like You", {"The atelier, living room. Plachta and Shanon in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Plachta, Shanon, Firis, Oskar", "Music: EV_SHANON01_A", nullptr}},  // MS09_370
    {"Grown, yet the Same as Ever", {"The atelier, living room. Oskar and Plachta in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Oskar, Plachta, Firis", "Music: EV_OSKAR01_A, EV_COMICAL03_A", nullptr}},  // MS09_380
    {"Found by Drossel", {"The atelier, living room. Drossel and Plachta in the party; knows that Plachta is a doll; Drossel and Fritz have reunited; enter the living room", nullptr, nullptr, nullptr, nullptr, "Drossel, Plachta, Firis", "Music: EV_HAPPY01_A, EV_COMICAL02_B", nullptr}},  // MS09_390
    {"Little Ramizel", {"Dona, Aurelie's atelier. Sophie in the party; enter Aurelie's atelier", nullptr, nullptr, nullptr, "Sophie and Aurelie are talking", "Aurelie, Sophie, Firis", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_A, EV_HAPPY01_B, EV_SUNSET01_C", nullptr}},  // MS09_400
    {"Gathering of Alchemists", {"Reisenberg, government office. Has finished most of the alchemists' events; enter the government office", nullptr, nullptr, nullptr, nullptr, "Edel, Aurelie, Kirsche, Dion, Firis", "Map: Central Government Office. Music: EV_HAPPY01_A", nullptr}},  // MS09_410
    {"Where People Once Lived", {"Wilderness 2. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS09_420
    {"The Taste of Memories", {"Ertona, Firis' house. After clearing the game; noon or night; enter Firis' house", nullptr, nullptr, nullptr, nullptr, "Nicola, Firis", "Map: Firis' House. Music: EV_DAILY01_A, EV_HAPPY01_B, SY_ITEM01, EV_HAPPY01_C", nullptr}},  // MS09_430
    {"Sophie Can Hold Her Drink", {"Flussheim, tavern. At night; Sophie in the party; enter the tavern", nullptr, nullptr, nullptr, nullptr, "Sophie, Logy, Firis", "Map: Bistro Riviere. Music: EV_HAPPY01_A, EV_COMICAL01_B", nullptr}},  // MS09_440
    {"After the Letter of Challenge", {"The atelier. Sophie and Plachta have joined; alchemy level high enough; be in the atelier", nullptr, nullptr, nullptr, "Sophie and Plachta are talking", "Sophie, Plachta, Firis", "Music: EV_FIRIS01_A", nullptr}},  // MS09_450
    {"Veteran Mercenaries", {"Weisslark. Angriff in the party; knows Fritz; enter Weisslark", nullptr, nullptr, nullptr, nullptr, "Angriff, Fritz, Firis", "Map: Weisslark. Music: EV_ANGRIFF01_A, EV_HAPPY01_A", nullptr}},  // MS09_460
    {"An Anonymous Order", {"Weisslark. Drossel in the party; knows Fritz; go to a set spot", nullptr, nullptr, nullptr, nullptr, "Drossel, Fritz, Firis", "Map: Weisslark. Music: EV_HAPPY01_A, EV_COMICAL01_B", nullptr}},  // MS09_470
    {"Just Like a Doll", {"The atelier, living room. Il and Drossel in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Drossel, Ilmeria, Firis", "Music: EV_DROSSEL01_A, EV_COMICAL02_B", nullptr}},  // MS09_480
    {"Pamela and Nanna 1", {"Reisenberg, Nanna's shop. Enter Nanna's shop", nullptr, nullptr, nullptr, nullptr, "Nanna, Pamela, Firis", "Map: Nanna's Shop. Music: EV_TROUBLE01_A, EV_HAPPY01_B", nullptr}},  // MS09_490
    {"Pamela and Nanna 2", {"Reisenberg, Nanna's shop. Enter Nanna's shop", "MS09_490 \"Pamela and Nanna 1\"", nullptr, nullptr, nullptr, "Pamela, Nanna, Firis", "Map: Nanna's Shop. Music: EV_TROUBLE01_A, EV_REISENBERG01_B", nullptr}},  // MS09_500
    {"A Song at the Hot Spring", {"Flocke, outside the hot spring. Go to a set spot", nullptr, nullptr, nullptr, "Henrikka and Luis are talking", "Henrikka, Luis, Firis", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_DAILY01_A, EV_SERIOUS01_B, EV_HAPPY01_C", nullptr}},  // MS09_510
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS09_520
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS09_530
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS09_540
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS09_550
    {"Inn (Ertona): generic 1", {"Ertona, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Shining Crystal Inn. Music: EV_SUNSET01_B", nullptr}},  // MS10_010
    {"Bridge: great plains 2", {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Claudel Prairie. Music: EV_HAPPY01_A, EV_DAILY01_A, EV_HAPPY01_B, SY_ITEM01", nullptr}},  // MS10_020
    {"Inn (Ertona): generic 3", {"Ertona, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Shining Crystal Inn. Music: EV_SUNSET01_C", nullptr}},  // MS10_030
    {"Inn (Ertona): Il", {"Ertona, outside Firis' house. When staying at the inn; Ilmeria in the party", nullptr, nullptr, nullptr, "Ilmeria is outside Firis' house", "Ilmeria, Firis", "Map: Ertona, Shining Crystal Inn. Music: EV_ILMELIA01_E", nullptr}},  // MS10_040
    {"Inn (Ertona): Sophie", {"Ertona, in front of the door. When staying at the inn; Sophie in the party", nullptr, nullptr, nullptr, "Sophie examines the door", "Sophie, Firis", "Map: Ertona, Shining Crystal Inn. Music: EV_SUNSET01_D", nullptr}},  // MS10_050
    {"Inn (Ertona): Shanon", {"Ertona, where light shines in. When staying at the inn; Shanon in the party", nullptr, nullptr, nullptr, "Shanon watches the light from the beach", "Shanon, Firis, Sophie", "Map: Ertona, Shining Crystal Inn. Music: EV_SHANON01_A", nullptr}},  // MS10_060
    {"Inn (Mechen): generic 1", {"Mechen, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Breezy Fugue. Music: EV_DAILY01_A", nullptr}},  // MS10_070
    {"Bridge: great wilderness 2", {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Weist Plain. Music: EV_DAILY01_A, EV_HAPPY01_A, SY_ITEM01", nullptr}},  // MS10_080
    {"Inn (Mechen): generic 3", {"Mechen, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Breezy Fugue. Music: EV_SUNSET01_A", nullptr}},  // MS10_090
    {"Inn (Mechen): Oskar", {"Mechen, flower field. When staying at the inn; Oskar in the party", nullptr, nullptr, nullptr, "Oskar is at the flower field", "Oskar, Firis", "Map: Faave Hills, Breezy Fugue. Music: EV_OSKAR01_A", nullptr}},  // MS10_100
    {"Inn (Mechen): Revy", {"Mechen, pasture. When staying at the inn; Revy in the party", nullptr, nullptr, nullptr, "Revy is surrounded by cows", "Revy, Firis", "Map: Faave Hills, Breezy Fugue. Music: EV_REVY01_D", nullptr}},  // MS10_110
    {"Inn (Mechen): Heintz", {"Mechen, windmill. When staying at the inn; Heintz in the party", nullptr, nullptr, nullptr, "Heintz looks at the windmill", "Heintz, Firis", "Map: Faave Hills, Breezy Fugue. Music: EV_HEINTZ01_A", nullptr}},  // MS10_120
    {"Inn (Dona): generic 1", {"Dona, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Great Tree's Leaves. Music: EV_SUNSET01_B", nullptr}},  // MS10_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS10_140
    {"Inn (Dona): generic 3", {"Dona, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Great Tree's Leaves. Music: EV_DAILY02_A", nullptr}},  // MS10_150
    {"Inn (Dona): Oskar", {"Dona, by the Divine Tree. When staying at the inn; Oskar in the party", nullptr, nullptr, nullptr, "Oskar is by the Divine Tree", "Oskar, Firis", "Map: White Fog Forest, Great Tree's Leaves. Music: EV_SUNSET01_A", nullptr}},  // MS10_160
    {"Inn (Dona): Revy", {"Dona, by the fields. When staying at the inn; Revy in the party", nullptr, nullptr, nullptr, "Revy looks at the fields", "Revy, Firis", "Map: White Fog Forest, Great Tree's Leaves. Music: EV_HAPPY01_D, EV_REVY01_D", nullptr}},  // MS10_170
    {"Inn (Dona): Il", {"Dona, waterside. When staying at the inn; Ilmeria in the party", nullptr, nullptr, nullptr, "Ilmeria looks at the water", "Ilmeria, Firis", "Map: White Fog Forest, Great Tree's Leaves. Music: EV_ILMELIA01_C, EV_COMICAL02_B", nullptr}},  // MS10_180
    {"Inn (Flussheim): generic 1", {"Flussheim, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Cocotier Resort. Music: EV_DAILY02_C", nullptr}},  // MS10_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS10_200
    {"Inn (Flussheim): generic 3", {"Flussheim, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Cocotier Resort. Music: EV_COMICAL02_D", nullptr}},  // MS10_210
    {"Inn (Flussheim): Il", {"Flussheim, dock (east). When staying at the inn; the tornado has calmed down; Ilmeria in the party", nullptr, nullptr, nullptr, "Ilmeria looks at where the tornado was", "Ilmeria, Firis", "Map: Shanty Street, Cocotier Resort. Music: EV_ILMELIA01_D", nullptr}},  // MS10_220
    {"Inn (Flussheim): Angriff", {"Flussheim, canal. When staying at the inn; Angriff in the party", nullptr, nullptr, nullptr, "Angriff looks at the canal", "Angriff, Firis", "Map: Flussheim, Cocotier Resort. Music: EV_ANGRIFF01_B, EV_COMICAL01_D", nullptr}},  // MS10_230
    {"Inn (Flussheim): Drossel", {"Flussheim, bridge. When staying at the inn; Drossel in the party", nullptr, nullptr, nullptr, "Drossel stands on the bridge", "Drossel, Firis", "Map: Flussheim, Cocotier Resort. Music: EV_DROSSEL01_D, EV_COMICAL02_C", nullptr}},  // MS10_240
    {"Inn (Grau-Tal): generic 1", {"Grau-Tal, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Hotel New Tal. Music: EV_DAILY02_C", nullptr}},  // MS10_250
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Institute Lodgings. Music: EV_DAILY02_C", nullptr}},  // MS10_260
    {"Inn (Grau-Tal): generic 3", {"Grau-Tal, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Hotel New Tal. Music: EV_DAILY02_C", nullptr}},  // MS10_270
    {"Inn (Grau-Tal): Kald", {"Grau-Tal, by the monument. When staying at the inn; knows about the town of Grau-Tal; Kald in the party", nullptr, nullptr, nullptr, "Kald looks at the monument", "Kald, Firis", "Map: Weist Plain, Hotel New Tal. Music: EV_SUNSET01_A, EV_KALD01_E", nullptr}},  // MS10_280
    {"Inn (Grau-Tal): Heintz", {"Grau-Tal, by the cliff. When staying at the inn; Heintz in the party", nullptr, nullptr, nullptr, "Heintz looks down the cliff", "Heintz, Firis", "Map: Weist Plain, Hotel New Tal. Music: EV_HEINTZ01_A", nullptr}},  // MS10_290
    {"Inn (Grau-Tal): Sophie", {"Grau-Tal, high ground. When staying at the inn; Sophie in the party", nullptr, nullptr, nullptr, nullptr, "Sophie, Firis", "Map: Weist Plain, Hotel New Tal. Music: EV_SUNSET01_A", nullptr}},  // MS10_300
    {"Inn (Flocke): generic 1", {"Flocke, inn. The snow has not melted; when staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Melting Snow Inn 1. Music: EV_SUNSET01_B", nullptr}},  // MS10_310
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS10_320
    {"Inn (Flocke): generic 3", {"Flocke, inn. The snow has not melted; when staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Melting Snow Inn 1. Music: EV_SUNSET01_B", nullptr}},  // MS10_330
    {"Inn (Flocke): generic 1, snow melted", {"Flocke, inn. The snow has melted; when staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Melting Snow Inn 1. Music: EV_SUNSET01_B", nullptr}},  // MS10_340
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS10_350
    {"Inn (Flocke): generic 3, snow melted", {"Flocke, inn. The snow has melted; when staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Melting Snow Inn 1. Music: EV_SUNSET01_B", nullptr}},  // MS10_360
    {"Inn (Flocke): Angriff", {"Flocke, tavern. When staying at the inn; Angriff in the party", nullptr, nullptr, nullptr, "Angriff stands outside the tavern", "Angriff, Firis", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt, Melting Snow Inn 1. Music: EV_ANGRIFF01_A, EV_COMICAL03_B", nullptr}},  // MS10_370
    {"Inn (Flocke): Shanon", {"Flocke, high ground. When staying at the inn; the snow has not melted; Shanon in the party", nullptr, nullptr, nullptr, "Shanon looks down at the town", "Shanon, Firis", "Map: North Auoro Snowfield, Melting Snow Inn 1. Music: EV_SHANON01_A", nullptr}},  // MS10_380
    {"Inn (Flocke): Plachta", {"Flocke, the torch. When staying at the inn; Plachta in the party", nullptr, nullptr, nullptr, "Plachta looks at the torch", "Plachta, Firis", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt, Melting Snow Inn 1. Music: EV_SUNSET01_A", nullptr}},  // MS10_390
    {"Inn (Weisslark): generic 1", {"Weisslark, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Institute Lodgings. Music: EV_DAILY02_C", nullptr}},  // MS10_400
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // MS10_410
    {"Inn (Weisslark): generic 3", {"Weisslark, inn. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Institute Lodgings. Music: EV_DAILY02_C", nullptr}},  // MS10_420
    {"Inn (Weisslark): Kald", {"Weisslark, outside the Observation Institute HQ. When staying at the inn; Kald in the party", nullptr, nullptr, nullptr, "Kald is outside the Observation Institute HQ", "Kald, Firis", "Map: Weisslark, Institute Lodgings. Music: EV_SUNSET01_A", nullptr}},  // MS10_430
    {"Inn (Weisslark): Drossel", {"Weisslark, Observation Institute HQ. When staying at the inn; Drossel in the party", nullptr, nullptr, nullptr, "Drossel is having fun in the Observation Institute lobby", "Drossel, Firis", "Map: Observation Institute, Institute Lodgings. Music: EV_DROSSEL01_B, EV_SUNSET01_A", nullptr}},  // MS10_440
    {"Inn (Weisslark): Oskar", {"Weisslark, below the flower field on the cliff. When staying at the inn; Oskar in the party", nullptr, nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Weisslark, Institute Lodgings. Music: EV_SUNSET01_A", nullptr}},  // MS10_450
    {"Inn (Reisenberg): generic 1", {"Reisenberg. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Vollmont Hotel. Music: EV_SUNSET01_B", nullptr}},  // MS10_460
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Vollmont Hotel. Music: EV_SUNSET01_B", nullptr}},  // MS10_470
    {"Inn (Reisenberg): generic 3", {"Reisenberg. When staying at the inn", nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Vollmont Hotel. Music: EV_SUNSET01_B", nullptr}},  // MS10_480
    {"Inn (Reisenberg): Sophie", {"Reisenberg, fountain in the nobles' plaza. When staying at the inn; Sophie in the party", nullptr, nullptr, nullptr, "Sophie gazes at the fountain", "Sophie, Firis", "Map: Reisenberg, Vollmont Hotel. Music: EV_SUNSET01_B", nullptr}},  // MS10_490
    {"Inn (Reisenberg): Plachta", {"Reisenberg, alchemists' street. When staying at the inn; Plachta in the party", nullptr, nullptr, nullptr, "Plachta looks at the alchemists' street", "Plachta, Firis", "Map: Reisenberg, Vollmont Hotel. Music: EV_SUNSET01_B", nullptr}},  // MS10_500
    {"Inn (Reisenberg): Shanon", {"Reisenberg, exit towards Adalet. When staying at the inn; Shanon in the party", nullptr, nullptr, nullptr, "Shanon stares at the exit towards Adalet", "Shanon, Firis", "Map: Reisenberg, Vollmont Hotel. Music: EV_SHANON01_A", nullptr}},  // MS10_510
    {"Ship: Kai version", {"Flussheim's dock, or the one across the lake. Talk to Kai", nullptr, nullptr, "Yes / No", nullptr, "Kai, Firis", "Map: Claudel Prairie, Shanty Street, Skyfaring Stone Ark: Bilge. Music: EV_DAILY02_C", nullptr}},  // MS11_010
    {"Ship: sailor version", {"Flussheim's dock, or the one across the lake. Talk to the sail or ", nullptr, nullptr, "Yes / No", nullptr, "Firis, Kai", "Map: Claudel Prairie, Shanty Street. Music: EV_DAILY02_C", nullptr}},  // MS11_020
    {"Cold weather outfit unlocked 1", {"Flocke. Be in Flocke", "MS11_060 \"Tropical outfit unlocked 2\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_DAILY01_B", nullptr}},  // MS11_030
    {"Cold weather outfit unlocked 2", {"Flocke. Deliver materials to the old woman", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_DAILY01_B, EV_HAPPY01_B, SY_CLOTHES01", nullptr}},  // MS11_040
    {"Tropical outfit unlocked 1", {"Flussheim, the atelier. Be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_A", nullptr}},  // MS11_050
    {"Tropical outfit unlocked 2", {"Flussheim, Mea's shop. Talk to Mea", nullptr, nullptr, nullptr, "Shows event art 78, 79", "Liane, Mea, Firis", "Map: Mea's Shop. Music: EV_LAKESIDE01_A, EV_HAPPY01_C, SY_TUTORIAL01, SY_CLOTHES01", nullptr}},  // MS11_060
    {"Explorer/folk outfit unlocked 1", {"Reach a set spot", nullptr, nullptr, nullptr, nullptr, "Liane, Firis, Aurelie", "Map: White Fog Forest. Music: EV_DAILY01_A, EV_COMICAL01_B", nullptr}},  // MS11_070
    {"Explorer/folk outfit unlocked 2", {"Dona. Go to Aurelie's atelier", nullptr, nullptr, nullptr, "Shows event art 78, 79", "Aurelie, Firis, Liane", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_A, EV_COMICAL01_B, EV_HAPPY01_C, SY_TUTORIAL01, SY_CLOTHES01", nullptr}},  // MS11_080
    {"Fancy outfit unlocked 1", {"Reisenberg, Nanna's shop. Talk to Nanna", "MS11_060 \"Tropical outfit unlocked 2\"", nullptr, nullptr, nullptr, "Firis, Nanna", "Map: Nanna's Shop. Music: EV_REISENBERG01_A", nullptr}},  // MS11_090
    {"Fancy outfit unlocked 2", {"Reisenberg, Nanna's shop. Buy the fancy outfit", nullptr, nullptr, nullptr, nullptr, "Firis, Nanna, Liane", "Map: Nanna's Shop, Reisenberg. Music: EV_REISENBERG01_B, EV_HAPPY01_C, EV_COMICAL02_C, SY_CLOTHES01", nullptr}},  // MS11_100
    {"Alchemist outfit unlocked 1", {"The atelier. Go past the lake town", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_SUNSET01_A, EV_SAD01_A", nullptr}},  // MS11_110
    {"Alchemist outfit unlocked 2", {"The atelier", "MS11_110 \"Alchemist outfit unlocked 1\"; the day after MS11_110 \"Alchemist outfit unlocked 1\", or later", nullptr, nullptr, "Shows event art 05, 78, 79; can give a trophy", "Liane, Firis, Nicola", "Music: EV_FIRIS01_A, EV_HAPPY01_B, SY_TUTORIAL01, SY_CLOTHES01", nullptr}},  // MS11_120
    {"Let's Fight My Big Sister 1", {"Wilderness 1. Reach a set spot", nullptr, "MS11_140 \"Let's Fight My Big Sister 2\"", nullptr, "Shows event art 227, 228", "Firis, Liane", "Map: Parched Plains. Music: EV_DAILY01_A, EV_ACCIDENT01_A, SY_TUTORIAL01", "It won't happen again if you lose, so make it hard to lose"}},  // MS11_130
    {"Let's Fight My Big Sister 2", {"Wilderness 1", "Right after MS11_130 \"Let's Fight My Big Sister 1\"", nullptr, nullptr, "Shows event art 55, 56, 57, 58", "Liane, Firis", "Map: Parched Plains. Music: EV_DAILY01_C, SY_TUTORIAL01", nullptr}},  // MS11_140
    {"Link Attacks: advanced", {"The atelier. The party has 4 members; has been to Flussheim; be in the atelier", nullptr, nullptr, nullptr, "Shows event art 83, 84, 85", "Firis, Liane", "Music: EV_FIRIS01_A, SY_TUTORIAL01", nullptr}},  // MS11_150
    {"Link Attacks: mastery", {"The atelier. Battle level high enough; be in the atelier", "MS11_150 \"Link Attacks: advanced\"", nullptr, nullptr, "Shows event art 86, 87, 88, 89, 90", "Firis, Liane", "Music: EV_FIRIS01_A, SY_TUTORIAL01", nullptr}},  // MS11_160
    {"It's Dangerous Outside", {"Wilderness 1. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Parched Plains. Music: EV_DAILY02_C, EV_TROUBLE01_C", nullptr}},  // MS11_170
    {"Ertona: rock blocking the way", {"Ertona, mine tunnel. Before clearing the game; approach the rock", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS11_180
    {"Caves Are Dim", {"Any cave. Enter a cave for the first time", nullptr, nullptr, nullptr, "Shows event art 230, 231", "Firis", "Music: SY_TUTORIAL01", nullptr}},  // MS11_190
    {"Enter the Corneria Doll", {"The atelier. Sophie has joined; be in the atelier", nullptr, nullptr, nullptr, "Shows event art 93, 94, 95", "Sophie, Firis", "Music: EV_FIRIS01_A, SY_ITEM01, SY_TUTORIAL01", nullptr}},  // MS11_200
    {"Walking Order", {"The atelier. Enter the atelier with a party of 3 or more", nullptr, nullptr, nullptr, "Shows event art 98, 99, 100, 101", "Firis, Liane", "Music: EV_FIRIS01_A, SY_TUTORIAL01", nullptr}},  // MS11_210
    {"You Have to Equip It", {"The atelier. Try to leave the atelier", nullptr, nullptr, nullptr, "Shows event art 103, 104, 105, 106", "Firis, Liane", "Music: EV_FIRIS01_B, SY_TUTORIAL01", nullptr}},  // MS11_220
    {"An Atelier of My Own", {"The atelier. Get 1+ item to place with Atelier Making; be in the atelier", nullptr, nullptr, nullptr, "Shows event art 108, 109, 110", "Firis", "Music: EV_FIRIS01_D, SY_TUTORIAL01", nullptr}},  // MS11_230
    {"Synthesis: Air Drop", {"The atelier. After synthesizing the Air Drop", nullptr, nullptr, nullptr, "Shows event art 113, 114", "Firis", "Music: EV_FIRIS01_D, SY_ITEM01, SY_TUTORIAL01", nullptr}},  // MS11_240
    {"Synthesis: Flying Board", {"The atelier. After synthesizing the Flying Board", nullptr, nullptr, nullptr, "Shows event art 118, 119", "Firis", "Music: EV_FIRIS01_D, SY_ITEM01, SY_TUTORIAL01", nullptr}},  // MS11_250
    {"Synthesis: searchlight", {"The atelier. After synthesizing the searchlight", nullptr, nullptr, nullptr, "Shows event art 124", "Firis", "Music: EV_FIRIS01_D, SY_ITEM01, SY_TUTORIAL01", nullptr}},  // MS11_260
    {"Synthesis: Artificial Sun", {"The atelier. After synthesizing the Artificial Sun", nullptr, nullptr, nullptr, "Shows event art 128, 129", "Firis", "Music: EV_FIRIS01_D, SY_ITEM01, SY_TUTORIAL01", nullptr}},  // MS11_270
    {"Synthesis: treasure finder", {"The atelier. After synthesizing the treasure finder", nullptr, nullptr, nullptr, "Shows event art 134, 133", "Firis", "Music: EV_FIRIS01_A, SY_ITEM01, SY_TUTORIAL01", nullptr}},  // MS11_280
    {"Synthesis: pickaxe", {"The atelier. After synthesizing the pickaxe", nullptr, nullptr, nullptr, "Shows event art 139, 138", "Firis", "Music: EV_FIRIS01_A, SY_ITEM01, SY_TUTORIAL01, EV_FIRIS01_C", nullptr}},  // MS11_290
    {"Synthesis: fishing rod", {"The atelier. After synthesizing the fishing rod", nullptr, nullptr, nullptr, "Shows event art 144, 145", "Firis", "Music: EV_FIRIS01_A, SY_ITEM01, SY_TUTORIAL01, EV_FIRIS01_B", nullptr}},  // MS11_300
    {nullptr, {"The atelier. After synthesizing the gathering gloves", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS11_310
    {"Synthesis: fast travel item", {"The atelier. After synthesizing a certain item", nullptr, nullptr, nullptr, "Shows event art 148, 149", "Firis", "Music: EV_FIRIS01_D, SY_ITEM01, SY_TUTORIAL01", "Just in case"}},  // MS11_320
    {"About Time", {"Wilderness 1. When night falls", nullptr, nullptr, nullptr, "Shows event art 153, 154", "Firis, Liane", "Music: EV_SUNSET01_C, SY_TUTORIAL01", nullptr}},  // MS11_330
    {"About Weather", {"Wilderness 1. Reach a set spot; when a shower falls", nullptr, nullptr, nullptr, "Shows event art 158, 159", "Firis, Liane", "Map: Faave Hills. Music: EV_DAILY01_B, SY_TUTORIAL01", nullptr}},  // MS11_340
    {"Travel Safety 1", {"Wilderness 1, near the camp. Go to a set spot", nullptr, nullptr, nullptr, "Shows event art 163, 164, 165", "Firis, Liane", "Map: Parched Plains. Music: EV_SUNSET01_C, SY_TUTORIAL01", "Make the area wide so it always happens"}},  // MS11_350
    {"Travel Safety: blocked path", {"Wilderness 1, near the camp. Try to walk away from the campfire", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", nullptr, nullptr}},  // MS11_360
    {"Travel Safety 2", {"The atelier. Enter the atelier", "MS11_350 \"Travel Safety 1\"", nullptr, "Yes / No", "Shows event art 168, 169; can give a trophy", "Liane, Firis", "Music: EV_FIRIS01_A, SY_TUTORIAL01", nullptr}},  // MS11_370
    {"First Defeat", {"The atelier. After being wiped out for the first time", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Map: Atelier. Music: EV_SERIOUS01_B", "Until around the lake town, maybe?"}},  // MS11_380
    {"Out of Stamina", {"Anywhere. LP drops to 50 or less for the first time", nullptr, nullptr, nullptr, "Shows event art 173, 174", "Liane, Firis", "Music: EV_FIRIS01_A, SY_TUTORIAL01", nullptr}},  // MS11_390
    {"Check Your Map", {"Wilderness 1. Go the opposite way from where you should", nullptr, nullptr, nullptr, "Shows event art 178, 180, 179", "Firis, Liane", "Music: EV_COMICAL01_D, SY_TUTORIAL01, EV_FIRIS01_B", nullptr}},  // MS11_400
    {"What I Realized Is Important", {"Anywhere. When an important recipe comes to mind", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS11_410
    {"Alchemy Skill 1", {"The atelier. Alchemy level 10+; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Music: EV_COMICAL01_B, EV_COMICAL02_A", "The level is a placeholder"}},  // MS11_420
    {"Alchemy Skill 2", {"The atelier. Alchemy level 30+; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Music: EV_HAPPY01_A, SY_ITEM01", "The level is a placeholder"}},  // MS11_430
    {"Alchemy Skill 3", {"The atelier. Alchemy level 50+; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Music: EV_FIRIS01_A, EV_COMICAL01_B", "The level is a placeholder"}},  // MS11_440
    {"Alchemy Skill 4", {"The atelier. Alchemy level 99+; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_HAPPY01_A", "The level is a placeholder"}},  // MS11_450
    {"Welcome to the Observation Institute", {"Any Observation Institute. Enter an Observation Institute for the first time", nullptr, nullptr, nullptr, "Shows event art 183, 184", "Firis", "Map: Observation Institute, Flussheim Institute, Reisenberg Institute. Music: TM_INFO01, SY_TUTORIAL01", nullptr}},  // MS11_460
    {"Staying at an Inn...", {"Any inn. Enter an inn for the first time", nullptr, nullptr, nullptr, "Shows event art 193", "Firis, Liane", "Map: Cocotier Resort, Breezy Fugue, Great Tree's Leaves. Music: EV_DAILY01_A, SY_TUTORIAL01, EV_COMICAL01_D", nullptr}},  // MS11_470
    {"Dion: shop opens", {"Mechen, Dion's atelier. After clearing the game; talk to Dion", nullptr, nullptr, nullptr, "Shows event art 188", "Dion, Firis", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_A, SY_TUTORIAL01", "This also opens the other alchemists' shops"}},  // MS11_480
    {"Aurelie: shop opens", {"Dona, Aurelie's atelier. After clearing the game; talk to Aurelie", nullptr, nullptr, nullptr, "Shows event art 189", "Aurelie, Firis", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_A, SY_TUTORIAL01", "This also opens the other alchemists' shops"}},  // MS11_490
    {"Ren: shop opens", {"Flussheim, Ren's atelier. After clearing the game; talk to Ren", nullptr, nullptr, nullptr, "Shows event art 190", "Ren, Firis", "Map: Ren's Atelier. Music: EV_ALCHEMIST01_A, SY_TUTORIAL01", "This also opens the other alchemists' shops"}},  // MS11_500
    {"Norbert: shop opens", {"Grau-Tal, Norbert's atelier. After clearing the game; talk to N or bert", nullptr, nullptr, nullptr, "Shows event art 191", "Norbert, Firis", "Map: Norbert's Atelier. Music: EV_ALCHEMIST01_A, SY_TUTORIAL01", "This also opens the other alchemists' shops"}},  // MS11_510
    {"Kirsche: shop opens", {"Flocke, Kirsche's atelier. After clearing the game; talk to Kirsche", nullptr, nullptr, nullptr, "Shows event art 192", "Kirsche, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A, SY_TUTORIAL01", "This also opens the other alchemists' shops"}},  // MS11_520
    {"Drowning in the Air Drop", {"Anywhere. After drowning in the Air Drop for the first time", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // MS11_530
    {"Generic blocked path", {"Sleep", nullptr, nullptr, nullptr, "Generic line for a blocked path", "Firis", nullptr, nullptr}},  // MS11_540
    {"Generic discovery", {nullptr, nullptr, nullptr, nullptr, "Generic line for a discovery", "Firis", nullptr, nullptr}},  // MS11_550
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // QC01_LIA_010
    {"Il the Genius", {"The atelier. Be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Ilmeria", "Music: EV_ILMELIA01_A", nullptr}},  // QC02_ILM_010
    {"Il the Student", {"The atelier, living room. Be in the atelier", "QC02_ILM_010 \"Il the Genius\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_A", nullptr}},  // QC02_ILM_020
    {"Il the Caretaker", {"The atelier. Be in the atelier", "QC02_ILM_020 \"Il the Student\"", nullptr, nullptr, nullptr, "Ilmeria, Firis, Liane", "Music: EV_ILMELIA01_A", nullptr}},  // QC02_ILM_030
    {"The Leinweber Family", {"The atelier. Be in the atelier", "QC02_ILM_030 \"Il the Caretaker\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_A, SY_ITEM01", nullptr}},  // QC02_ILM_040
    {"A Letter to Il", {"The atelier, living room. After clearing the game; has passed the license exam; talk to Il", "QC02_ILM_040 \"The Leinweber Family\"", nullptr, nullptr, nullptr, "Liane, Ilmeria, Firis", "Music: EV_ILMELIA01_D", nullptr}},  // QC02_ILM_050
    {"Shopping Together", {"The atelier, living room. Talk to Il", "QC02_ILM_050 \"A Letter to Il\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_A", nullptr}},  // QC02_ILM_060
    {"Different Tastes", {"Reisenberg, shopping district. Go to Reisenberg", "QC02_ILM_060 \"Shopping Together\"", nullptr, nullptr, nullptr, "Firis, Ilmeria, Nanna", "Map: Reisenberg, Nanna's Shop. Music: EV_DAILY01_A, EV_REISENBERG01_B, EV_COMICAL01_B, EV_HAPPY01_A, EV_SERIOUS01_A", nullptr}},  // QC02_ILM_070
    {"A Fight with a Friend", {"The atelier, living room. Talk to Il", "QC02_ILM_070 \"Different Tastes\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Map: Atelier, Reisenberg. Music: SY_PASS01, EV_SERIOUS01_A", "Il leaves the party for a while / She cannot be hired either"}},  // QC02_ILM_080
    {"Il Won't Talk to Me", {"The tavern. Talk to Il", "QC02_ILM_080 \"A Fight with a Friend\"", nullptr, nullptr, nullptr, "Firis, Ilmeria", "Music: EV_SAD01_A", nullptr}},  // QC02_ILM_090
    {"A Present for Ilmeria", {"Reisenberg, Nanna's shop. Buy the stuffed toy", "QC02_ILM_090 \"Il Won't Talk to Me\"", nullptr, nullptr, nullptr, "Nanna, Firis", "Map: Nanna's Shop. Music: EV_DAILY01_A", nullptr}},  // QC02_ILM_100
    {"Making Up", {"The atelier. Be in the atelier", "QC02_ILM_100 \"A Present for Ilmeria\"", nullptr, nullptr, "Shows event art 07; can give a trophy", "Ilmeria, Firis", "Music: EV_SERIOUS01_A, EV_ILMELIA01_C, SY_ITEM01", nullptr}},  // QC02_ILM_110
    {"I Am Me", {"The atelier. Be in the atelier", "QC02_ILM_110 \"Making Up\"", nullptr, nullptr, nullptr, "Firis, Ilmeria", "Music: EV_ILMELIA01_A, SY_ITEM01", nullptr}},  // QC02_ILM_120
    {"A Fine Alchemist", {"The atelier, living room. Talk to Il", "QC02_ILM_120 \"I Am Me\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_D", nullptr}},  // QC02_ILM_130
    {"Making Recipes Together", {"The atelier, living room. Talk to Il", "QC02_ILM_130 \"A Fine Alchemist\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_D", nullptr}},  // QC02_ILM_140
    {"Doesn't Click...?", {"The atelier, living room. Deliver the item to Il", "QC02_ILM_140 \"Making Recipes Together\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_D", nullptr}},  // QC02_ILM_150
    {"The Town's Alchemist", {"Flussheim. Enter Flussheim", "QC02_ILM_150 \"Doesn't Click...?\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Map: Flussheim. Music: EV_LAKESIDE01_A, EV_ILMELIA01_C", nullptr}},  // QC02_ILM_160
    {"Off to Ren's", {"The atelier, living room. Talk to Il", "QC02_ILM_160 \"The Town's Alchemist\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_D", nullptr}},  // QC02_ILM_170
    {"How to Open an Atelier", {"Flussheim, Ren's atelier. Enter Ren's atelier", "QC02_ILM_170 \"Off to Ren's\"", nullptr, nullptr, nullptr, "Ren, Ilmeria, Firis", "Map: Ren's Atelier, Flussheim. Music: EV_ALCHEMIST01_A", nullptr}},  // QC02_ILM_180
    {"What Il Wants to Do", {"The atelier. Enter the atelier", "QC02_ILM_180 \"How to Open an Atelier\"", nullptr, nullptr, nullptr, "Firis, Ilmeria", "Music: EV_ILMELIA01_D, SY_ITEM01", nullptr}},  // QC02_ILM_190
    {"Cutting Ties", {"The atelier, living room. Talk to Il", "QC02_ILM_190 \"What Il Wants to Do\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_D", nullptr}},  // QC02_ILM_200
    {"The Path of an Alchemist", {"The atelier. Be in the atelier", "QC02_ILM_200 \"Cutting Ties\"", nullptr, nullptr, nullptr, "Liane, Ilmeria, Firis", "Music: EV_ILMELIA01_A", nullptr}},  // QC02_ILM_210
    {"Il's Atelier", {"The atelier, living room. Talk to Il", "QC02_ILM_210 \"The Path of an Alchemist\"", nullptr, nullptr, nullptr, "Ilmeria, Firis", "Music: EV_ILMELIA01_A", nullptr}},  // QC02_ILM_220
    {"A Big Lost Child?", {"Great forest. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Liane, Firis, Drossel", "Map: White Fog Forest. Music: EV_DAILY02_A, EV_DROSSEL01_A", nullptr}},  // QC03_DRO_010
    {"A Big Lost Child: epilogue", {"The atelier. Only if Drossel has not joined; be in the atelier", "QC03_DRO_010 \"A Big Lost Child?\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A, SY_JOIN01", nullptr}},  // QC03_DRO_020
    {"Drossel's Sweetheart?", {"The atelier. Talk to Drossel", "Drossel joining in QC03_DRO_010 or QC03_DRO_020", nullptr, nullptr, nullptr, "Firis, Drossel, Liane", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_030
    {"Who Drossel Is Looking For", {"The atelier. Talk to Drossel", "QC03_DRO_030 \"Drossel's Sweetheart?\"", nullptr, nullptr, nullptr, "Firis, Drossel", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_040
    {"Drossel the Bookworm", {"The atelier. Be in the atelier", "QC03_DRO_040 \"Who Drossel Is Looking For\"", nullptr, nullptr, nullptr, "Firis, Drossel", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_050
    {"Drossel's Curiosity", {"The atelier. Talk to Drossel", "QC03_DRO_050 \"Drossel the Bookworm\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_E", nullptr}},  // QC03_DRO_060
    {"Drossel Transformed", {"The atelier. Deliver a certain item", "QC03_DRO_060 \"Drossel's Curiosity\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_070
    {"The Best Puppet Show", {"The atelier. After clearing the game; has passed the license exam; has met Fritz; talk to Drossel", "QC03_DRO_070 \"Drossel Transformed\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A, SY_ITEM01", nullptr}},  // QC03_DRO_080
    {"Drossel's Father", {"The atelier. Talk to Drossel", "QC03_DRO_080 \"The Best Puppet Show\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_090
    {"What Her Father Looks Like", {"The atelier. Has seen Fritz suddenly change; talk to Drossel", "QC03_DRO_090 \"Drossel's Father\"", nullptr, nullptr, nullptr, "Firis, Drossel", "Music: EV_DROSSEL01_E", nullptr}},  // QC03_DRO_100
    {"Fritz and Drossel", {"Weisslark. Talk to Fritz with Drossel in the party; talk to Fritz", "QC03_DRO_100 \"What Her Father Looks Like\"", nullptr, nullptr, nullptr, "Drossel, Fritz, Firis", "Map: Weisslark. Music: EV_HAPPY01_A, EV_COMICAL01_D, EV_DROSSEL01_C", nullptr}},  // QC03_DRO_110
    {"The Same Goal", {"The atelier. Talk to Drossel", "QC03_DRO_110 \"Fritz and Drossel\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_120
    {"The Best Puppet Show: the reason", {"The atelier. Talk to Drossel", "QC03_DRO_120 \"The Same Goal\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_130
    {"Fritz Breaks Down", {"The atelier. Be in the atelier", "QC03_DRO_130 \"The Best Puppet Show: the reason\"", nullptr, nullptr, nullptr, "Drossel, Fritz, Firis", "Music: EV_DROSSEL01_A, EV_ACCIDENT01_B, EV_SAD01_C, EV_SERIOUS01_D, SY_ITEM01, EV_SERIOUS01_E", nullptr}},  // QC03_DRO_140
    {"A Puppet Show to Make Up", {"The atelier, living room. Enter the living room", "QC03_DRO_140 \"Fritz Breaks Down\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_SERIOUS01_A, SY_ITEM01", nullptr}},  // QC03_DRO_150
    {"Firis' Role", {"The atelier. Deliver a certain item to Drossel", "QC03_DRO_150 \"A Puppet Show to Make Up\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_E", nullptr}},  // QC03_DRO_160
    {"Making Up with Fritz", {"Weisslark. Talk to Fritz", "QC03_DRO_160 \"Firis' Role\"", nullptr, nullptr, nullptr, "Drossel, Fritz, Firis", "Map: Weisslark. Music: EV_SERIOUS01_A, EV_HAPPY01_D", nullptr}},  // QC03_DRO_170
    {"Setting a Date for the Show", {"The atelier. Be in the atelier", "QC03_DRO_170 \"Making Up with Fritz\"", nullptr, nullptr, nullptr, "Firis, Drossel", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_180
    {"A Puppet Show for Three", {"Ertona. Talk to Bernd", "QC03_DRO_180 \"Setting a Date for the Show\"", nullptr, nullptr, "Shows event art 08; can give a trophy", "Bernd, Firis, Liane, Drossel, Fritz", "Map: Ertona. Music: EV_UNDERGROUND01_A, EV_HAPPY01_A", nullptr}},  // QC03_DRO_190
    {"Puppets Together", {"The atelier. Talk to Drossel", "QC03_DRO_190 \"A Puppet Show for Three\"", nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_200
    {"The Axe Is a Sword", {"The atelier, living room. Drossel in the party; has fought a battle; talk to Drossel", nullptr, nullptr, nullptr, nullptr, "Firis, Drossel", "Music: EV_DROSSEL01_A, SY_ITEM01", "One-off, put it below the chain"}},  // QC03_DRO_210
    {"Don't Read It Halfway!", {"The atelier, living room. Drossel in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_220
    {"The Corneria Doll Is So Cute", {"The atelier. Has placed the Corneria Doll; enter the atelier", nullptr, nullptr, nullptr, nullptr, "Drossel, Firis", "Music: EV_DROSSEL01_A", nullptr}},  // QC03_DRO_230
    {"Feeling Watched", {"Dona. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Shanon", "Map: White Fog Forest. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_010
    {"The Knight in Armor", {"Dona. Deliver thread to the young woman", "QC04_SHA_010 \"Feeling Watched\"", nullptr, nullptr, nullptr, "Firis, Liane, Shanon", "Map: White Fog Forest. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_020
    {"Shy Shanon", {"The atelier, living room. Talk to Shanon", "QC04_SHA_020 \"The Knight in Armor\"", nullptr, nullptr, nullptr, "Firis, Shanon", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_030
    {"Is Shanon Super Strong?", {"The atelier. Be in the atelier", "QC04_SHA_030 \"Shy Shanon\"", nullptr, nullptr, nullptr, "Firis, Shanon", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_040
    {"The Reason for Her Strength", {"The atelier, living room. Talk to Shanon", "QC04_SHA_040 \"Is Shanon Super Strong?\"", nullptr, nullptr, nullptr, "Firis, Shanon", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_050
    {"A Knight's Job", {"The atelier. Talk to Shanon", "QC04_SHA_050 \"The Reason for Her Strength\"", nullptr, nullptr, nullptr, "Firis, Shanon", "Music: EV_SHANON01_A, SY_ITEM01", nullptr}},  // QC04_SHA_060
    {"An Alchemist's Job", {"The atelier. Be in the atelier", "QC04_SHA_060 \"A Knight's Job\"", nullptr, nullptr, nullptr, "Shanon, Firis", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_070
    {"A Little More Used to It?", {"The atelier, living room. Talk to Shanon", "QC04_SHA_070 \"An Alchemist's Job\"", nullptr, nullptr, nullptr, "Shanon, Firis, Liane", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_080
    {"To Be a Full Knight", {"The atelier, living room. After clearing the game; after passing the exam; talk to Shanon", nullptr, nullptr, nullptr, nullptr, "Shanon, Firis", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_090
    {"Shanon's Report", {"The atelier, living room. Talk to Shanon", "QC04_SHA_090 \"To Be a Full Knight\"", nullptr, nullptr, nullptr, "Shanon, Firis", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_100
    {"Shanon Is Summoned", {"The atelier, living room. Talk to Shanon", "QC04_SHA_100 \"Shanon's Report\"", nullptr, nullptr, nullptr, "Shanon, Firis", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_110
    {"Vice Captain Julio", {"Reisenberg. Enter the government office", "QC04_SHA_110 \"Shanon Is Summoned\"", nullptr, nullptr, nullptr, "Shanon, Julio, Firis", "Map: Central Government Office. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_120
    {"Shanon's Tears", {"The atelier. Enter the atelier", "QC04_SHA_120 \"Vice Captain Julio\"", nullptr, nullptr, nullptr, "Shanon, Firis", "Map: Atelier, Reisenberg. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_130
    {"Conquer Shyness Plan 1", {"The atelier, living room. Talk to Shanon", "QC04_SHA_130 \"Shanon's Tears\"", nullptr, nullptr, nullptr, "Firis, Shanon", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_140
    {"Conquer Shyness Plan 2", {"Ertona. Enter Firis' house", "QC04_SHA_140 \"Conquer Shyness Plan 1\"", nullptr, nullptr, nullptr, "Firis, Shanon, Nicola, Lukas", "Map: Firis' House. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_150
    {"Conquer Shyness Plan 3", {"Flussheim. Enter Ren's atelier", "QC04_SHA_150 \"Conquer Shyness Plan 2\"", nullptr, nullptr, nullptr, "Firis, Ren, Shanon", "Map: Ren's Atelier. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_160
    {"Conquer Shyness Plan 4", {"Dona. Talk to a certain person", "QC04_SHA_160 \"Conquer Shyness Plan 3\"", nullptr, nullptr, "QC04_SHA_160, QC04_SHA_170 can happen in any order", "Shanon, Firis", "Map: White Fog Forest. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_170
    {"Conquer Shyness Plan 5", {"Dona. Talk to a certain person", "QC04_SHA_160 \"Conquer Shyness Plan 3\"", nullptr, nullptr, "QC04_SHA_160, QC04_SHA_170 can happen in any order", "Shanon, Firis", "Map: White Fog Forest. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_180
    {"Conquer Shyness Plan 6", {"Dona", "QC04_SHA_170, QC04_SHA_180", nullptr, nullptr, nullptr, "Shanon, Firis, Julio", "Map: White Fog Forest. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_190
    {"Summoned Again", {"The atelier, living room. Talk to Shanon", "QC04_SHA_190 \"Conquer Shyness Plan 6\"", nullptr, nullptr, nullptr, "Shanon, Firis", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_200
    {"Julio's Test", {"Reisenberg, government office. Talk to Julio", "QC04_SHA_200 \"Summoned Again\"", nullptr, nullptr, nullptr, "Shanon, Julio, Firis", "Map: Central Government Office. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_210
    {"Julio's Test: again", {"Reisenberg, government office. Talk to Julio", "Losing the battle of QC04_SHA_210 \"Julio's Test\"", nullptr, nullptr, nullptr, "Julio, Shanon, Firis", "Map: Central Government Office. Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_220
    {"Becoming a Full Knight", {"Reisenberg, government office. Defeat Julio", "QC04_SHA_210 or QC04_SHA_220", nullptr, nullptr, nullptr, "Shanon, Firis, Julio", "Map: Central Government Office. Music: EV_SHANON01_A, SY_ITEM01", nullptr}},  // QC04_SHA_230
    {"Aiming to Be the Ideal Knight", {"The atelier, living room. Talk to Shanon", "QC04_SHA_230 \"Becoming a Full Knight\"", nullptr, nullptr, nullptr, "Firis, Shanon", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_240
    {"Shanon's Efforts", {"The atelier, living room. Shanon in the party; talk to Shanon", nullptr, nullptr, nullptr, nullptr, "Shanon, Firis", "Music: EV_SHANON01_A", "One-off, put it below the chain"}},  // QC04_SHA_250
    {"Daydreaming Shanon", {"The atelier, living room. Shanon in the party; talk to Shanon", nullptr, nullptr, nullptr, nullptr, "Firis, Shanon", "Music: EV_SHANON01_A", nullptr}},  // QC04_SHA_260
    {"Shanon Is Tall", {"The atelier, living room. Shanon in the party; talk to Shanon", nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Shanon", "Music: EV_SHANON01_A, SY_ITEM01", nullptr}},  // QC04_SHA_270
    {"Shanon Isn't Here 1", {"Reisenberg, government office. Shanon not in the party; talk to Julio", "QC04_SHA_200 \"Summoned Again\"; only if QC04_SHA_210 \"Julio's Test\" has not happened", nullptr, nullptr, "Blocks the area between QC04_SHA_200 and QC04_SHA_230", "Julio, Firis", nullptr, nullptr}},  // QC04_SHA_280
    {"Shanon Isn't Here 2", {"Reisenberg, government office. Shanon not in the party; talk to Julio", "QC04_SHA_210 \"Julio's Test\"; only if QC04_SHA_230 \"Becoming a Full Knight\" has not happened", nullptr, nullptr, nullptr, "Julio, Firis", nullptr, nullptr}},  // QC04_SHA_290
    {"The Injured Boy", {"Wilderness. Go to a set spot", nullptr, nullptr, nullptr, "Heintz is crouching on the ground", "Liane, Firis, Heintz", "Map: Parched Plains, Atelier. Music: EV_DAILY01_A, EV_HEINTZ01_A", nullptr}},  // QC05_HEI_010
    {"Raising... Monsters?", {"The atelier, living room. After fighting at least once; talk to Heintz", "QC05_HEI_010 \"The Injured Boy\"", nullptr, nullptr, nullptr, "Heintz, Firis, Liane", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_020
    {"Heintz's Tribe", {"The atelier, living room. Talk to Heintz", "QC05_HEI_020 \"Raising... Monsters?\"", nullptr, nullptr, nullptr, "Firis, Heintz", "Map: Atelier. Music: EV_HEINTZ01_A, SY_ITEM01", nullptr}},  // QC05_HEI_030
    {"The Reason He Left Home", {"The atelier, living room. Talk to Heintz", "QC05_HEI_030 \"Heintz's Tribe\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_040
    {"Monster-Repelling Incense", {"The atelier, living room. Talk to Heintz", "QC05_HEI_040 \"The Reason He Left Home\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_050
    {"Why Burn It!?", {"The atelier, living room. Deliver a certain item to Heintz", "QC05_HEI_050 \"Monster-Repelling Incense\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A, EV_COMICAL03_A", nullptr}},  // QC05_HEI_060
    {"Big Sis Liane", {"The atelier. Be in the atelier", "QC05_HEI_060 \"Why Burn It!?\"", nullptr, nullptr, nullptr, "Liane, Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A, SY_ITEM01", nullptr}},  // QC05_HEI_070
    {"Off to Catch a Big Fish", {"The atelier. After clearing the game; has passed the license exam; talk to Heintz", "QC05_HEI_070 \"Big Sis Liane\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_080
    {"Fighting the Big Fish", {"Waterside. Go to a set spot", "QC05_HEI_080 \"Off to Catch a Big Fish\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Timelost Lake. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_090
    {"Fighting the Big Fish: retry", {"Waterside. Go to a set spot", "Losing the battle of QC05_HEI_090 \"Fighting the Big Fish\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Timelost Lake. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_100
    {"Big Fish: capture failed", {"Waterside. Defeat the land fish", "QC05_HEI_090 or QC05_HEI_100", nullptr, nullptr, nullptr, "Firis, Heintz", "Map: Timelost Lake. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_110
    {"Big Fish: lessons learned", {"The atelier. Enter the atelier", "Losing the battle of QC05_HEI_110 \"Big Fish: capture failed\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_120
    {"The Monster That Scatters Pollen", {"The atelier, living room. Talk to Heintz", "QC05_HEI_120 \"Big Fish: lessons learned\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_130
    {"Fighting the Pollen Monster", {"Grassland. Go to a set spot", "QC05_HEI_130 \"The Monster That Scatters Pollen\"", nullptr, nullptr, nullptr, "Firis, Heintz", "Map: Heavenly Tree Einhorn: Space. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_140
    {"Fighting the Pollen Monster: retry", {"Grassland. Go to a set spot", "Losing the battle of QC05_HEI_140 \"Fighting the Pollen Monster\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Heavenly Tree Einhorn: Sanc. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_150
    {"Pollen Monster: capture failed", {"Grassland. Go to a set spot", "QC05_HEI_140 or QC05_HEI_150", nullptr, nullptr, nullptr, "Firis, Heintz", "Map: Heavenly Tree Einhorn: Space. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_160
    {"Heintz Is Well Liked", {"The atelier. Be in the atelier", "Losing the battle of QC05_HEI_160 \"Pollen Monster: capture failed\"", nullptr, nullptr, nullptr, "Firis, Heintz", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_170
    {"Heintz's Dream", {"The atelier, living room. Talk to Heintz", "QC05_HEI_170 \"Heintz Is Well Liked\"", nullptr, nullptr, nullptr, "Firis, Heintz", "Map: Atelier. Music: EV_HEINTZ01_A, SY_ITEM01", nullptr}},  // QC05_HEI_180
    {"Proof of Bonds", {"The atelier, living room. Enter the living room", "QC05_HEI_180 \"Heintz's Dream\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_190
    {"Rumors of a Strong Monster", {"The atelier. Be in the atelier", "QC05_HEI_190 \"Proof of Bonds\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_200
    {"Strong Monster: a miss", {"Forest. Go to a set spot", "QC05_HEI_200 \"Rumors of a Strong Monster\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Traveler's Grove. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_210
    {"Make the Bait and Go", {"The atelier. Deliver a certain item", "QC05_HEI_210 \"Strong Monster: a miss\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_220
    {"The Puni Repays the Favor", {"Forest. Go to a set spot", "QC05_HEI_220 \"Make the Bait and Go\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Traveler's Grove. Music: EV_HEINTZ01_A, EV_ACCIDENT01_A", nullptr}},  // QC05_HEI_230
    {"The Wish to Protect", {"The atelier, living room. Talk to Heintz", "QC05_HEI_230 \"The Puni Repays the Favor\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_240
    {"The Meaning of the Proof of Bonds", {"Weisslark, Observation Institute HQ. Talk to Anne", "QC05_HEI_240 \"The Wish to Protect\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Observation Institute. Music: EV_DAILY02_A", nullptr}},  // QC05_HEI_250
    {"Proof of Bonds... Try Making It?", {"The atelier. Be in the atelier", "QC05_HEI_250 \"The Meaning of the Proof of Bonds\"", nullptr, nullptr, nullptr, "Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_260
    {"Proof of Bonds... I Made It, But", {"The atelier. Synthesize a certain item", "QC05_HEI_260 \"Proof of Bonds... Try Making It?\"", nullptr, nullptr, nullptr, "Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_270
    {"\"Partner\"", {"The atelier, living room. Talk to Heintz", "QC05_HEI_270 \"Proof of Bonds... I Made It, But\"", nullptr, "Give it / Don't give it", "Shows event art 29", "Firis, Heintz", "Map: Atelier. Music: EV_HEINTZ01_A", "Probably needs a limit, like once a day"}},  // QC05_HEI_280
    {"Fighting the Skeleton Knight", {"The atelier, living room. After defeating Avenger or Death Knight Addis; Heintz in the party; talk to Heintz", nullptr, nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", "One-off, put it below the chain / Does he have to be in the party when it is defeated?"}},  // QC05_HEI_290
    {"Fighting the One from the Deep", {"The atelier, living room. After defeating the one awakened from the deep or Nameless Ancient One; Heintz in the party; talk to Heintz", nullptr, nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", "Does he have to be in the party when it is defeated?"}},  // QC05_HEI_300
    {"Fighting the Wyvern", {"The atelier, living room. After defeating Logius, Ruler of the Sky or the super dragon; Heintz in the party; talk to Heintz", nullptr, nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", "Does he have to be in the party when it is defeated?"}},  // QC05_HEI_310
    {"Fighting the Twins of the Sky", {"The atelier, living room. After defeating Twin Gods Emuel or its stronger form; Heintz in the party; talk to Heintz", nullptr, nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", "Does he have to be in the party when it is defeated?"}},  // QC05_HEI_320
    {"Fighting Palmyra", {"The atelier, living room. After defeating Palmyra, Maiden of Origin or Palmyra the Creator; Heintz in the party; talk to Heintz", nullptr, nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", "Does he have to be in the party when it is defeated?"}},  // QC05_HEI_330
    {"Is Heintz a Good Cook? 1", {"The atelier, living room. Heintz in the party; talk to Heintz", nullptr, nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_340
    {"Is Heintz a Good Cook? 2", {"The atelier, living room. Heintz in the party; talk to Heintz", "QC05_HEI_340 \"Is Heintz a Good Cook? 1\"", nullptr, nullptr, nullptr, "Heintz, Firis", "Map: Atelier. Music: EV_HEINTZ01_A", nullptr}},  // QC05_HEI_350
    {"A Sudden Visitor", {"The atelier. Be in the atelier; has thought of enough recipes", nullptr, nullptr, nullptr, nullptr, "Liane, Firis, Revy, Drossel", "Music: EV_REVY01_A, SY_ITEM01, EV_REVY01_B, EV_COMICAL01_C", nullptr}},  // QC06_REV_010
    {"Revy's Decision", {"The atelier. Synthesize the White Abyss Key", nullptr, nullptr, nullptr, nullptr, "Liane, Firis, Revy", "Music: EV_DAILY02_A, EV_REVY01_B, SY_JOIN01", nullptr}},  // QC06_REV_020
    {"Is Revy Scary?", {"The atelier. Talk to Revy", nullptr, nullptr, nullptr, nullptr, "Revy, Firis", "Music: EV_REVY01_A, SY_ITEM01", nullptr}},  // QC06_REV_030
    {"An Unexpected Side", {"The atelier. Be in the atelier", "QC06_REV_030 \"Is Revy Scary?\"", nullptr, nullptr, nullptr, "Firis, Liane, Revy", "Music: EV_REVY01_A", nullptr}},  // QC06_REV_040
    {"Revy the Good Cook", {"The atelier. Revy in the party; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Revy, Liane, Firis", "Music: EV_REVY01_A, SY_ITEM01", nullptr}},  // QC06_REV_050
    {"About the Great Treasures", {"The atelier. Talk to Revy", "QC06_REV_040 \"An Unexpected Side\"", nullptr, nullptr, nullptr, "Revy, Firis", "Music: EV_REVY01_A", nullptr}},  // QC06_REV_060
    {"Why He Collects the Treasures", {"The atelier. Talk to Revy", "QC06_REV_060 \"About the Great Treasures\"", nullptr, nullptr, nullptr, "Firis, Revy", "Music: EV_REVY01_A, SY_ITEM01", nullptr}},  // QC06_REV_070
    {"Gazing at the Key", {"The atelier. Has passed the license exam; be in the atelier", "QC06_REV_070 \"Why He Collects the Treasures\"", nullptr, nullptr, nullptr, "Revy, Firis", "Music: EV_REVY01_A", nullptr}},  // QC06_REV_080
    {"About the Treasure", {"The atelier. Talk to Revy", "QC06_REV_080 \"Gazing at the Key\"", nullptr, nullptr, nullptr, "Firis, Revy", "Music: EV_REVY01_A", nullptr}},  // QC06_REV_090
    {"Cooking Is about Ingredients", {"The atelier. Be in the atelier", "QC06_REV_090 \"About the Treasure\"", nullptr, nullptr, nullptr, "Revy, Liane, Firis", "Music: EV_REVY01_B", nullptr}},  // QC06_REV_100
    {"Revy's Hot-Blooded Business Diary", {"Flussheim. Go to Flussheim", "QC06_REV_100 \"Cooking Is about Ingredients\"", nullptr, nullptr, "Shows event art 09; can give a trophy", "Liane, Revy, Firis", "Map: Flussheim. Music: EV_REVY01_A, EV_COMICAL03_A", nullptr}},  // QC06_REV_110
    {"I Want to Eat His Cooking", {"The atelier. Talk to Revy", "QC06_REV_110 \"Revy's Hot-Blooded Business Diary\"", nullptr, nullptr, nullptr, "Firis, Revy", "Music: EV_REVY01_A", nullptr}},  // QC06_REV_120
    {"Rumors of a Skeleton Monster", {"Dona. Enter Dona", "QC06_REV_120 \"I Want to Eat His Cooking\"", nullptr, nullptr, nullptr, "Revy, Firis", "Map: Greiner Tavern. Music: EV_REVY01_A", nullptr}},  // QC06_REV_130
    {"Battle with the Skeleton Swordsman", {"Ruins. Head for the ruins; find the skeleton monster", "QC06_REV_130 \"Rumors of a Skeleton Monster\"", nullptr, nullptr, nullptr, "Revy, Firis", "Map: Silent Labyrinth: Under. Music: EV_ACCIDENT01_C", nullptr}},  // QC06_REV_140
    {"Battle with the Skeleton Swordsman: again", {"Ruins. Lost to the skeleton swordsman; head for the ruins; find the skeleton monster", "QC06_REV_140 \"Battle with the Skeleton Swordsman\"", nullptr, nullptr, nullptr, "Revy, Firis", "Map: Silent Labyrinth: Under. Music: EV_ACCIDENT01_A", nullptr}},  // QC06_REV_150
    {"Couldn't Beat the Skeleton Swordsman", {"Ruins. Win the battle in the ruins", nullptr, nullptr, nullptr, nullptr, "Firis, Revy", "Map: Silent Labyrinth: Under. Music: EV_TROUBLE01_A, EV_ACCIDENT01_A", nullptr}},  // QC06_REV_160
    {"To Defeat the Skeleton", {"The atelier. Enter the atelier", "QC06_REV_160 \"Couldn't Beat the Skeleton Swordsman\"", nullptr, nullptr, nullptr, "Revy, Firis", "Music: EV_SAD01_A, EV_REVY01_A", nullptr}},  // QC06_REV_170
    {"The Silver Key", {"Weisslark, Observation Institute HQ. Enter the Observation Institute HQ", "QC06_REV_170 \"To Defeat the Skeleton\"", nullptr, nullptr, nullptr, "Revy, Anne, Firis", "Map: Observation Institute. Music: EV_REVY01_A", nullptr}},  // QC06_REV_180
    {"The Silver Key: restoration", {"The atelier. Enter the atelier", "QC06_REV_180 \"The Silver Key\"", nullptr, nullptr, nullptr, "Firis, Revy", "Music: EV_REVY01_A, SY_ITEM01", nullptr}},  // QC06_REV_190
    {"Time for a Rematch", {"The atelier. Deliver the silver key to Revy", "QC06_REV_190 \"The Silver Key: restoration\"", nullptr, nullptr, nullptr, "Revy, Firis", "Music: EV_REVY01_A, SY_ITEM01", nullptr}},  // QC06_REV_200
    {"The Silver Key's Power", {"Ruins. Find the skeleton monster", "QC06_REV_200 \"Time for a Rematch\"", nullptr, nullptr, nullptr, "Firis, Revy", "Map: Silent Labyrinth: Under. Music: EV_REVY01_A", nullptr}},  // QC06_REV_210
    {"The Silver Key's Power: rematch", {"Ruins. Has lost to the skeleton monster", "QC06_REV_210 \"The Silver Key's Power\"", nullptr, nullptr, nullptr, "Revy, Firis", "Map: Silent Labyrinth: Under. Music: EV_ACCIDENT01_C", nullptr}},  // QC06_REV_220
    {"The Treasure That Wasn't", {"Ruins. Defeat the skeleton swordsman", "QC06_REV_210 or QC06_REV_220", nullptr, nullptr, nullptr, "Revy, Firis", "Map: Silent Labyrinth: Under. Music: EV_REVY01_A, EV_SUNSET01_B, EV_REVY01_C", nullptr}},  // QC06_REV_230
    {"Thanks from Revy", {"The atelier. Talk to Revy", "QC06_REV_230 \"The Treasure That Wasn't\"", nullptr, nullptr, nullptr, "Revy, Firis", "Music: EV_REVY01_B", nullptr}},  // QC06_REV_240
    {"The Strongest Treasure", {"The atelier. Deliver the materials to Revy", "QC06_REV_240 \"Thanks from Revy\"", nullptr, nullptr, nullptr, "Revy, Firis", "Music: EV_HAPPY01_A, EV_REVY01_A", nullptr}},  // QC06_REV_250
    {"Naming Dispute", {"The atelier. Revy in the party; has the ideas for Bomb, Zettel and Uni Bag; after synthesizing a Bomb", nullptr, nullptr, nullptr, nullptr, "Revy, Firis, Liane", "Music: EV_REVY01_A, EV_COMICAL02_A", "One-off, add it below the chain"}},  // QC06_REV_260
    {"Revy with Child", {"Reisenberg, plaza. Revy in the party; go to a set spot", nullptr, nullptr, nullptr, "Revy is with a child", "Revy, Firis", "Map: Reisenberg. Music: EV_REVY01_A, EV_HAPPY01_A", nullptr}},  // QC06_REV_270
    {"Looters and Researchers", {"Ruins. Enter the ruins", nullptr, nullptr, nullptr, "Kald is arguing with ruin looters", "Firis, Liane, Kald", "Map: Silent Labyrinth. Music: EV_KALD01_A, EV_KALD01_B, SY_JOIN01", nullptr}},  // QC07_KAL_010
    {"About History", {"The atelier. Talk to Kald", "QC07_KAL_010 \"Looters and Researchers\"", nullptr, nullptr, nullptr, "Firis, Kald", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_020
    {"The Guiding Tribe", {"The atelier. Talk to Kald", "QC07_KAL_020 \"About History\"", nullptr, nullptr, nullptr, "Firis, Kald", "Music: EV_KALD01_A, SY_ITEM01", nullptr}},  // QC07_KAL_030
    {"Getting Paper", {"The atelier. Talk to Kald", "QC07_KAL_030 \"The Guiding Tribe\"", nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_040
    {"Kald and His Fear of Women", {"The atelier. Deliver a certain item to Kald", "QC07_KAL_040 \"Getting Paper\"", nullptr, nullptr, nullptr, "Kald, Liane, Firis", "Music: SY_ITEM01, EV_KALD01_A, EV_DAILY01_A, EV_COMICAL02_A", nullptr}},  // QC07_KAL_050
    {"Why He Fears Women", {"The atelier. Talk to Kald", "QC07_KAL_050 \"Kald and His Fear of Women\"", nullptr, nullptr, nullptr, "Firis, Kald, Liane", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_060
    {"History Is a Hobby", {"The atelier. Has passed the license exam; talk to Kald", "QC07_KAL_060 \"Why He Fears Women\"", nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_070
    {"The Reason for the Bombs", {"The atelier. Deliver a certain item to Kald", "QC07_KAL_070 \"History Is a Hobby\"", nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_080
    {"Ancient Romance", {"Wilderness. Go to a set spot", "QC07_KAL_080 \"The Reason for the Bombs\"", nullptr, nullptr, nullptr, "Kald, Firis", "Map: Weist Plain. Music: EV_KALD01_A, SY_ITEM01", nullptr}},  // QC07_KAL_090
    {"History of the Guiding Tribe", {"The atelier. Talk to Kald", "QC07_KAL_090 \"Ancient Romance\"", nullptr, nullptr, nullptr, "Firis, Kald", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_100
    {"History of Ertona", {"The atelier. Be in the atelier", "QC07_KAL_100 \"History of the Guiding Tribe\"", nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_110
    {"Tour of Ertona 1", {"The atelier. Talk to Kald", "QC07_KAL_110 \"History of Ertona\"", nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_120
    {"Tour of Ertona 2", {"Ertona. Enter Ertona", "QC07_KAL_120 \"Tour of Ertona 1\"", nullptr, nullptr, nullptr, "Firis, Kald", "Map: Ertona. Music: EV_KALD01_A, EV_HAPPY01_A", "For some reason, also a visit to her own home"}},  // QC07_KAL_130
    {"To Record History 1", {"The atelier. Talk to Kald", "QC07_KAL_130 \"Tour of Ertona 2\"", nullptr, nullptr, nullptr, "Kald, Firis", "Map: Atelier. Music: EV_KALD01_A, EV_COMICAL02_A", nullptr}},  // QC07_KAL_140
    {"To Record History 2", {"Weisslark. Enter the Observation Institute HQ", "QC07_KAL_140 \"To Record History 1\"", nullptr, nullptr, nullptr, "Kald, Anne, Firis", "Map: Observation Institute. Music: EV_KALD01_A, SY_ITEM01, EV_KALD01_B", nullptr}},  // QC07_KAL_150
    {"Kald's Worry", {"The atelier. Talk to Kald", "QC07_KAL_150 \"To Record History 2\"", nullptr, nullptr, nullptr, "Kald, Firis", "Map: Atelier. Music: EV_KALD01_A", nullptr}},  // QC07_KAL_160
    {"History Left Out of the Records", {"The atelier. Talk to Kald", "QC07_KAL_160 \"Kald's Worry\"", nullptr, nullptr, nullptr, "Firis, Kald", "Map: Atelier. Music: EV_KALD01_A", nullptr}},  // QC07_KAL_170
    {"Called by the Wrong Name", {"The atelier. Has the old memoir from Meklet and Atomina; knows that Plachta is a doll; be in the atelier", "QC07_KAL_170 \"History Left Out of the Records\"", nullptr, nullptr, nullptr, "Kald, Plachta, Firis", "Music: EV_KALD01_A, EV_SUNSET01_A", nullptr}},  // QC07_KAL_180
    {"Reading the Memoir", {"The atelier. Be in the atelier", "QC07_KAL_180 \"Called by the Wrong Name\"", nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A, SY_ITEM01", nullptr}},  // QC07_KAL_190
    {"Feelings for the Past", {"The atelier. Talk to Kald", "QC07_KAL_190 \"Reading the Memoir\"", nullptr, nullptr, nullptr, "Firis, Kald", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_200
    {"A Lecture on Handling Books", {"The atelier. Kald in the party; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Kald", "Music: EV_DAILY01_A, EV_COMICAL02_A", "One-off, put it below the chain"}},  // QC07_KAL_210
    {"Seeing the Giant Tree Sanctuary", {"The atelier, living room. Kald in the party; has taken Kald to the giant tree sanctuary; talk to Kald", nullptr, nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_220
    {"Seeing the Lakebed Temple", {"The atelier, living room. Kald in the party; has taken Kald to the lakebed temple; talk to Kald", nullptr, nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_230
    {"Seeing the Ruins", {"The atelier, living room. Kald in the party; has taken Kald to the ruins; talk to Kald", nullptr, nullptr, nullptr, nullptr, "Kald, Firis", "Music: EV_KALD01_A", nullptr}},  // QC07_KAL_240
    {"An Offer from a Mercenary", {"Flussheim. Enter the tavern", nullptr, nullptr, "Pay / Don't pay. If you pay, it changes if you have enough money", nullptr, "Liane, Angriff, Firis", "Map: Bistro Riviere. Music: EV_ANGRIFF01_A, SY_JOIN01", nullptr}},  // QC08_ANG_010
    {"An Offer from a Mercenary: again", {"Flussheim. Talk to Angriff", "QC08_ANG_010 \"An Offer from a Mercenary\", and Angriff not hired", nullptr, "Pay / Don't pay. If you pay, it changes if you have enough money", nullptr, "Angriff, Firis, Liane", "Map: Bistro Riviere. Music: EV_ANGRIFF01_A, SY_JOIN01", nullptr}},  // QC08_ANG_020
    {"Firis Is a Bean Sprout", {"The atelier. Be in the atelier; Angriff in the party", nullptr, nullptr, nullptr, nullptr, "Angriff, Firis, Liane", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_030
    {"Slovenly Angriff", {"The atelier, living room. Enter the living room", "QC08_ANG_030 \"Firis Is a Bean Sprout\"", nullptr, nullptr, nullptr, "Angriff, Liane, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_040
    {"The Immortal Mercenary", {"The atelier. Be in the atelier", "QC08_ANG_040 \"Slovenly Angriff\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Atelier. Music: EV_DAILY01_A", nullptr}},  // QC08_ANG_050
    {"Angriff's Strength", {"The atelier, living room. Talk to Angriff", "QC08_ANG_050 \"The Immortal Mercenary\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A, EV_COMICAL03_A, SY_ITEM01", nullptr}},  // QC08_ANG_060
    {"To Become Strong", {"The atelier, living room. Talk to Angriff", "QC08_ANG_060 \"Angriff's Strength\"", nullptr, nullptr, nullptr, "Firis, Angriff, Liane", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_070
    {"About the Exam", {"The atelier, living room. Has passed the license exam; talk to Angriff", "QC08_ANG_070 \"To Become Strong\"", nullptr, nullptr, nullptr, "Angriff, Firis, Liane", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_080
    {"Schooling in Ertona", {"The atelier, living room. Be in the atelier", "QC08_ANG_080 \"About the Exam\"", nullptr, nullptr, nullptr, "Angriff, Firis, Liane", "Map: Atelier. Music: EV_ILMELIA01_A", nullptr}},  // QC08_ANG_090
    {"Angriff and Alchemy", {"The atelier. Be in the atelier", "QC08_ANG_090 \"Schooling in Ertona\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_100
    {"Money Matters", {"The atelier, living room. Talk to Angriff", "QC08_ANG_100 \"Angriff and Alchemy\"", nullptr, nullptr, nullptr, "Angriff, Firis, Liane", "Map: Atelier. Music: EV_ANGRIFF01_A, SY_ITEM01", nullptr}},  // QC08_ANG_110
    {"The Get-Rich-Quick Request", {"The atelier, living room. Talk to Angriff", "QC08_ANG_110 \"Money Matters\"", nullptr, "Do it / Don't", nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_120
    {"The Get-Rich-Quick Request: again", {"The atelier, living room. Talk to Angriff", "QC08_ANG_120 \"The Get-Rich-Quick Request\", and not having taken the request", nullptr, "Do it / Don't", nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_130
    {"Delivering the Goods", {"The atelier, living room. Deliver a certain item to Angriff", "The request of QC08_ANG_120 or QC08_ANG_130 taken", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_140
    {"What the Goods Are For", {"The atelier, living room. Talk to Angriff", "QC08_ANG_140 \"Delivering the Goods\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A, EV_COMICAL01_A", nullptr}},  // QC08_ANG_150
    {"The Get-Rich-Quick Request Returns", {"The atelier, living room. Talk to Angriff", "QC08_ANG_150 \"What the Goods Are For\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_160
    {"Fighting for Money", {"Wilderness. Go to a set spot", "QC08_ANG_160 \"The Get-Rich-Quick Request Returns\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Past Paradise. Music: EV_ANGRIFF01_A, EV_ACCIDENT01_A", nullptr}},  // QC08_ANG_170
    {"Fighting for Money: again", {"Wilderness. Go to a set spot", "Losing the battle of QC08_ANG_170 \"Fighting for Money\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Past Paradise. Music: EV_ANGRIFF01_C", nullptr}},  // QC08_ANG_180
    {"A Mercenary's Job", {"Wilderness. Defeat the dragon", "Winning the battle of QC08_ANG_170 or QC08_ANG_180", nullptr, nullptr, nullptr, "Firis, Angriff", "Map: Past Paradise. Music: EV_HAPPY01_A, EV_SERIOUS01_B, EV_ANGRIFF01_C, SY_ITEM01", nullptr}},  // QC08_ANG_190
    {"Angriff's Dream", {"The atelier, living room. Talk to Angriff", "QC08_ANG_190 \"A Mercenary's Job\"", nullptr, nullptr, nullptr, "Angriff, Firis, Liane", "Map: Atelier. Music: EV_ANGRIFF01_A, EV_HAPPY01_A", nullptr}},  // QC08_ANG_200
    {"He Wants to Build a School", {"The atelier, living room. Talk to Angriff", "QC08_ANG_200 \"Angriff's Dream\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_210
    {"Sounding Out Kai", {"Flussheim. Talk to Kai", "QC08_ANG_210 \"He Wants to Build a School\"", nullptr, nullptr, nullptr, "Firis, Kai, Angriff", "Map: Shanty Street. Music: EV_DAILY01_A, EV_HAPPY01_A", nullptr}},  // QC08_ANG_220
    {"Angriff's Decision", {"The atelier, living room. Talk to Angriff", "QC08_ANG_220 \"Sounding Out Kai\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_230
    {"Wage Negotiation", {"The atelier, living room. Talk to Angriff", "QC08_ANG_230 \"Angriff's Decision\"", nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_ANGRIFF01_A", nullptr}},  // QC08_ANG_240
    {"Heavy Drinker", {"Flussheim, tavern. Angriff in the party; enter the tavern", nullptr, nullptr, nullptr, "Shows event art 11; can give a trophy", "Angriff, Logy, Kai, Firis", "Map: Bistro Riviere. Music: EV_COMICAL03_B", "One-off, put it below the chain"}},  // QC08_ANG_250
    {"Shopping Tips", {"The atelier, living room. Angriff in the party; talk to Angriff", nullptr, nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_DAILY01_A", nullptr}},  // QC08_ANG_260
    {"Never Skip Training", {"The atelier, living room. Angriff in the party; enter the living room", nullptr, nullptr, nullptr, nullptr, "Angriff, Firis", "Map: Atelier. Music: EV_SUNSET01_A, EV_COMICAL02_A", nullptr}},  // QC08_ANG_270
    {"The Man Looking at Flowers", {"Jungle. Go to a set spot", nullptr, nullptr, nullptr, "Oskar is crouching", "Firis, Liane, Oskar", "Map: Lebenwald. Music: EV_DAILY02_A, EV_OSKAR01_A, SY_JOIN01", nullptr}},  // QC09_OSK_010
    {"Oskar's Goal", {"The atelier, living room. Talk to Oskar", "QC09_OSK_010 \"The Man Looking at Flowers\"", nullptr, nullptr, nullptr, "Firis, Oskar", "Music: EV_DAILY01_A, EV_OSKAR01_A", nullptr}},  // QC09_OSK_020
    {"Talking with Plants", {"The atelier, living room. Talk to Oskar", "QC09_OSK_020 \"Oskar's Goal\"", nullptr, nullptr, "Oskar is talking to something", "Oskar, Firis", "Map: Atelier. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_030
    {"Firis Hates Vegetables", {"The atelier. Be in the atelier", "QC09_OSK_030 \"Talking with Plants\"", nullptr, nullptr, nullptr, "Firis, Liane, Oskar", "Map: Atelier. Music: EV_DAILY02_A, EV_OSKAR01_A", nullptr}},  // QC09_OSK_040
    {"She Is Chelsea", {"The atelier, living room. Enter the living room", "QC09_OSK_040 \"Firis Hates Vegetables\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Atelier. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_050
    {"Chelsea's Worry", {"The atelier. Talk to Oskar", "QC09_OSK_050 \"She Is Chelsea\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Atelier. Music: EV_ACCIDENT01_A, EV_OSKAR01_A", nullptr}},  // QC09_OSK_060
    {"Oskar and Chelsea", {"The atelier. Deliver a certain item to Oskar", "QC09_OSK_060 \"Chelsea's Worry\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Atelier. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_070
    {"Sophie and Oskar", {"The atelier. Has passed the license exam; be in the atelier", "QC09_OSK_070 \"Oskar and Chelsea\"", nullptr, nullptr, nullptr, "Sophie, Oskar, Firis", "Map: Atelier. Music: EV_OSKAR01_A, SY_ITEM01", nullptr}},  // QC09_OSK_080
    {"Meeting Chelsea", {"The atelier, living room. Enter the living room", "QC09_OSK_080 \"Sophie and Oskar\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Atelier. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_090
    {"Finding Friends for Chelsea: start", {"The atelier. Be in the atelier", "QC09_OSK_090 \"Meeting Chelsea\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Atelier. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_100
    {"Finding Friends for Chelsea 1", {"Mountain path. Go to a set spot", "QC09_OSK_100 \"Finding Friends for Chelsea: start\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Moon Catcher Pass. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_110
    {"Finding Friends for Chelsea 2", {"Grassland. Go to a set spot", "QC09_OSK_100 \"Finding Friends for Chelsea: start\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Faave Hills. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_120
    {"Finding Friends for Chelsea 3", {"Waterside. Go to a set spot", "QC09_OSK_100 \"Finding Friends for Chelsea: start\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Lebenwald. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_130
    {"Finding Friends for Chelsea 4", {"Forest. Go to a set spot", "QC09_OSK_100 \"Finding Friends for Chelsea: start\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Quiet Forest. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_140
    {"Finding Friends for Chelsea: end", {"The atelier, living room. Talk to Oskar; has not visited 2+ places", "QC09_OSK_100 \"Finding Friends for Chelsea: start\"", nullptr, "Yes / No", nullptr, "Oskar, Firis", "Map: Atelier. Music: EV_OSKAR01_A, SY_ITEM01", "The reward depends on how many places you visited"}},  // QC09_OSK_150
    {"Talking with Chelsea", {"The atelier. Talk to Oskar", "QC09_OSK_150 \"Finding Friends for Chelsea: end\"", nullptr, nullptr, nullptr, "Firis, Oskar, Chelsea", "Map: Atelier. Music: EV_OSKAR01_A, EV_HAPPY01_A", nullptr}},  // QC09_OSK_160
    {"Chelsea Feels Down", {"The atelier, living room. Talk to Oskar", "QC09_OSK_160 \"Talking with Chelsea\"", nullptr, nullptr, nullptr, "Oskar, Firis, Chelsea", "Map: Atelier. Music: EV_OSKAR01_A", nullptr}},  // QC09_OSK_170
    {"Giving the Nutrients", {"The atelier, living room. Deliver a certain item to Oskar", "QC09_OSK_170 \"Chelsea Feels Down\"", nullptr, nullptr, nullptr, "Oskar, Chelsea, Firis", "Map: Atelier. Music: EV_SERIOUS01_A", nullptr}},  // QC09_OSK_180
    {"Farewell to Chelsea", {"The atelier, living room. Talk to Oskar", "QC09_OSK_180 \"Giving the Nutrients\"", nullptr, nullptr, nullptr, "Firis, Oskar, Chelsea", "Map: Atelier. Music: EV_SAD01_A", nullptr}},  // QC09_OSK_190
    {"Friends with Plants", {"The atelier, living room. Talk to Oskar", "QC09_OSK_190 \"Farewell to Chelsea\"", nullptr, nullptr, nullptr, "Oskar, Firis", "Map: Atelier. Music: EV_SUNSET01_A", nullptr}},  // QC09_OSK_200
    {"Oskar Used to Be Fat", {"Enter the living room", nullptr, nullptr, nullptr, nullptr, "Sophie, Oskar, Firis", "Map: Atelier. Music: EV_OSKAR01_A, SY_ITEM01", nullptr}},  // QC09_OSK_210
    {"Enemy of Women", {"The atelier, living room. Oskar and Liane in the party; talk to Oskar", "QC09_OSK_210 \"Oskar Used to Be Fat\"", nullptr, nullptr, nullptr, "Oskar, Firis, Liane, Sophie", "Map: Atelier. Music: EV_OSKAR01_A, EV_COMICAL02_A", nullptr}},  // QC09_OSK_220
    {"Telling Vegetables Apart", {"The atelier, living room. Liane and Oskar in the party; knows that Firis hates vegetables; enter the living room", nullptr, nullptr, nullptr, nullptr, "Oskar, Liane, Firis, Sophie", "Map: Atelier. Music: EV_OSKAR01_A, SY_ITEM01", nullptr}},  // QC09_OSK_230
    {"Sophie and Fritz", {"Weisslark. Sophie and Plachta in the party; go to a set spot", nullptr, nullptr, nullptr, nullptr, "Fritz, Sophie, Plachta, Firis", "Map: Weisslark. Music: EV_HAPPY01_C", nullptr}},  // QC10_SOP_010
    {"Sophie and Logy", {"Flussheim, smithy. Sophie in the party; enter the smithy", nullptr, nullptr, nullptr, nullptr, "Logy, Sophie, Firis", "Map: Blacksmith Shop. Music: EV_HAPPY01_A", nullptr}},  // QC10_SOP_020
    {"An Old Story", {"Reisenberg, plaza by the government office. Has finished all of Sophie's reunion events; Sophie and Oskar in the party; go to a set spot", nullptr, nullptr, nullptr, "Shows event art 30", "Pamela, Oskar, Julio, Plachta, Sophie, Firis", "Map: Reisenberg. Music: EV_HAPPY01_A, EV_DAILY02_A", nullptr}},  // QC10_SOP_030
    {"A Capable Mayor", {"Reisenberg. Enter Reisenberg", nullptr, nullptr, nullptr, "Edel is surrounded by townspeople", "Edel, Firis", "Map: Reisenberg. Music: EV_REISENBERG01_A", nullptr}},  // QC11_EDE_010
    {"Where Are You From?", {"Reisenberg, government office. Deliver a certain item to Edel", "QC11_EDE_010 \"A Capable Mayor\"", nullptr, nullptr, nullptr, "Edel, Firis", "Map: Central Government Office, Reisenberg. Music: EV_REISENBERG01_B, EV_COMICAL02_B", nullptr}},  // QC11_EDE_020
    {"Why I Don't Want to Lose", {"Reisenberg, main street. Enter Reisenberg's main street", "QC11_EDE_020 \"Where Are You From?\"", nullptr, nullptr, nullptr, "Edel, Firis", "Map: Reisenberg. Music: EV_DAILY02_A", nullptr}},  // QC11_EDE_030
    {"The Mayor Goes on Inspection", {"Reisenberg, government office. Has passed the license exam; talk to Edel", "QC11_EDE_030 \"Why I Don't Want to Lose\"", nullptr, nullptr, nullptr, "Edel, Firis", "Map: Central Government Office, Reisenberg. Music: EV_REISENBERG01_C", nullptr}},  // QC11_EDE_040
    {"Edel's New Policy", {"Reisenberg. Enter Reisenberg", "3+ days after QC11_EDE_040 \"The Mayor Goes on Inspection\"", nullptr, nullptr, nullptr, "Firis", "Map: Reisenberg. Music: EV_REISENBERG01_D, EV_TROUBLE01_D", nullptr}},  // QC11_EDE_050
    {"The New Policy, Withdrawn", {"Reisenberg, government office. Talk to Edel", "QC11_EDE_050 \"Edel's New Policy\"", nullptr, nullptr, nullptr, "Firis, Edel", "Map: Central Government Office. Music: EV_DAILY01_A", nullptr}},  // QC11_EDE_060
    {"Edel and Nanna", {"Reisenberg, Nanna's shop. Enter Nanna's shop", "The day after QC11_EDE_060 \"The New Policy, Withdrawn\", or later", nullptr, nullptr, "Edel is deep in talk with Nanna", "Edel, Nanna, Firis", "Map: Nanna's Shop. Music: EV_SERIOUS01_A, EV_COMICAL02_B, EV_REISENBERG01_C", nullptr}},  // QC11_EDE_070
    {"Hush Goods", {"Reisenberg, the atelier. Be in the atelier in Reisenberg", "QC11_EDE_070 \"Edel and Nanna\"", nullptr, nullptr, nullptr, "Edel, Firis", "Music: EV_COMICAL01_A, SY_ITEM01", nullptr}},  // QC11_EDE_080
    {"The Mayor Is an Alchemist", {"Reisenberg, government office. Enter the government office", "QC11_EDE_080 \"Hush Goods\"", nullptr, nullptr, nullptr, "Firis, Edel", "Map: Central Government Office. Music: EV_DAILY01_A", nullptr}},  // QC11_EDE_090
    {"The Mayor's Skill", {"Reisenberg, government office. Deliver a certain item to Edel", "QC11_EDE_090 \"The Mayor Is an Alchemist\"", nullptr, nullptr, nullptr, "Edel, Firis", "Map: Central Government Office. Music: EV_DAILY01_A", nullptr}},  // QC11_EDE_100
    {"Why She Is Admired", {"Reisenberg, government office", "QC11_EDE_100 \"The Mayor's Skill\"", nullptr, nullptr, nullptr, "Edel, Firis", "Map: Reisenberg. Music: EV_REISENBERG01_A", nullptr}},  // QC11_EDE_110
    {"Inspecting Flussheim", {"Reisenberg, government office. Talk to Edel", "QC11_EDE_110 \"Why She Is Admired\"", nullptr, nullptr, nullptr, "Edel, Firis", "Map: Central Government Office. Music: EV_REISENBERG01_B", nullptr}},  // QC11_EDE_120
    {"The Mayor Enjoys the Lake Town", {"Flussheim. Talk to Edel in Flussheim", "QC11_EDE_120 \"Inspecting Flussheim\"", nullptr, nullptr, nullptr, "Edel, Firis, Kai", "Map: Flussheim. Music: EV_DAILY01_A", nullptr}},  // QC11_EDE_130
    {"After the Inspection", {"Reisenberg, government office. Talk to Edel", "QC11_EDE_130 \"The Mayor Enjoys the Lake Town\"", nullptr, nullptr, nullptr, "Edel, Firis", "Map: Central Government Office. Music: EV_REISENBERG01_A", nullptr}},  // QC11_EDE_140
    {"Edel's True New Policy", {"Reisenberg. Enter Reisenberg", "3+ days after QC11_EDE_140 \"After the Inspection\"", nullptr, nullptr, nullptr, "Firis", "Map: Reisenberg. Music: EV_REISENBERG01_B", nullptr}},  // QC11_EDE_150
    {"Edel's Ambition", {"Reisenberg, government office. Talk to Edel", "QC11_EDE_150 \"Edel's True New Policy\"", nullptr, nullptr, nullptr, "Edel, Firis", "Map: Central Government Office. Music: EV_DAILY01_A", nullptr}},  // QC11_EDE_160
    {"First Meeting after the Ending: Dion 1", {"Mechen. After clearing the game; Dion has not introduced himself; go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Dion", "Map: Faave Hills. Music: EV_DAILY01_B", nullptr}},  // QC12_DIO_010
    {"First Meeting after the Ending: Dion 2", {"Mechen. Enter Dion's atelier", "QC12_DIO_010 \"First Meeting after the Ending: Dion 1\"", nullptr, nullptr, nullptr, "Firis, Dion, Liane", "Map: Dion's Atelier. Music: EV_COMICAL01_A, EV_ALCHEMIST01_C", nullptr}},  // QC12_DIO_020
    {"After the Ending: Dion", {"Mechen, the atelier. After clearing the game; talk to Dion; even if you gave up on the recommendation", nullptr, nullptr, nullptr, nullptr, "Dion, Firis", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC12_DIO_030
    {"Exam Hardship Stories", {"Mechen, Dion's atelier. After clearing the game; talk to Dion", nullptr, nullptr, nullptr, "Something like a chain quest", "Dion, Firis", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC12_DIO_040
    {"Busy Dion", {"Mechen, Dion's atelier. Enter Dion's atelier", "\"Dion's Year of Waiting\"", nullptr, nullptr, nullptr, "Dion, Firis", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC12_DIO_050
    {"Becoming a Man to Rely On 1", {"Mechen, Dion's atelier. Enter Dion's atelier", "QC12_DIO_050 \"Busy Dion\"", nullptr, nullptr, nullptr, "Dion, Firis", "Map: Dion's Atelier, Faave Hills. Music: EV_ALCHEMIST01_A, EV_TROUBLE01_A, EV_SAD01_A", nullptr}},  // QC12_DIO_060
    {"Becoming a Man to Rely On 2", {"Mechen, Dion's atelier. Enter Dion's atelier", "QC12_DIO_060 \"Becoming a Man to Rely On 1\"", nullptr, nullptr, nullptr, "Dion, Firis", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC12_DIO_070
    {"Becoming a Man to Rely On 3", {"The atelier. Talk to Plachta", "QC12_DIO_070 \"Becoming a Man to Rely On 2\"", nullptr, nullptr, nullptr, "Plachta, Firis", "Map: Atelier. Music: EV_DAILY01_A", nullptr}},  // QC12_DIO_080
    {"Becoming a Man to Rely On 4", {"Mechen, Dion's atelier. Enter Dion's atelier", "QC12_DIO_080 \"Becoming a Man to Rely On 3\"", nullptr, nullptr, nullptr, "Plachta, Dion, Firis", "Map: Dion's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC12_DIO_090
    {"Becoming a Reliable Man 5", {"Mechen, Dion's atelier. Enter Dion's atelier", "QC12_DIO_090 \"Becoming a Man to Rely On 4\"", nullptr, nullptr, nullptr, "Dion, Firis", "Map: Dion's Atelier. Music: EV_HAPPY01_A", nullptr}},  // QC12_DIO_100
    {"Dion at the Flower Field", {"Mechen, flower field. Talk to Dion", nullptr, nullptr, nullptr, "One-off", "Firis, Dion", "Map: Faave Hills. Music: EV_HAPPY01_A", nullptr}},  // QC12_DIO_110
    {"First Meeting after the Ending: Aurelie", {"Dona, outside Aurelie's atelier. After clearing the game; has not met Aurelie; go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Aurelie, Liane", "Map: White Fog Forest, Aurelie's Atelier. Music: EV_TROUBLE01_A, EV_ALCHEMIST01_A", nullptr}},  // QC13_AUR_010
    {"After the Ending, recommendation unfinished: Aurelie A", {"Dona, Aurelie's atelier. After clearing the game; does not know Aurelie's name; talk to Aurelie", nullptr, nullptr, nullptr, nullptr, "Aurelie, Firis, Liane", "Map: Aurelie's Atelier. Music: EV_DAILY01_A", nullptr}},  // QC13_AUR_020
    {"After the Ending, recommendation unfinished: Aurelie B", {"Dona, Aurelie's atelier. After clearing the game; talk to Aurelie", nullptr, nullptr, nullptr, nullptr, "Aurelie, Firis, Liane", "Map: Aurelie's Atelier. Music: EV_DAILY01_A", nullptr}},  // QC13_AUR_030
    {"Old but Still Going", {"Dona, Aurelie's atelier. After clearing the game; enter Aurelie's atelier", nullptr, nullptr, nullptr, "Part of a chain quest", "Firis, Aurelie", "Map: Aurelie's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC13_AUR_040
    {"A Bad Back 1", {"Dona, Aurelie's atelier. After clearing the game; enter Aurelie's atelier", nullptr, nullptr, nullptr, nullptr, "Aurelie, Firis", "Map: Aurelie's Atelier. Music: EV_ACCIDENT01_A", nullptr}},  // QC13_AUR_050
    {"A Bad Back 2", {"Dona, Aurelie's atelier. Deliver a certain item to Aurelie", "QC13_AUR_050 \"A Bad Back 1\"", nullptr, nullptr, nullptr, "Aurelie, Firis", "Map: Aurelie's Atelier. Music: EV_SUNSET01_A", nullptr}},  // QC13_AUR_060
    {"A Bad Back 3", {"The atelier. Be in the atelier", "QC13_AUR_060 \"A Bad Back 2\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_SUNSET01_A", "Like a top-grade staff"}},  // QC13_AUR_070
    {"A Bad Back 4", {"Dona, Aurelie's atelier. Deliver a certain item to Aurelie", "QC13_AUR_070 \"A Bad Back 3\"", nullptr, nullptr, nullptr, "Firis, Aurelie", "Map: Aurelie's Atelier. Music: EV_HAPPY01_A", nullptr}},  // QC13_AUR_080
    {"A Bad Back 5", {"Dona, Aurelie's atelier. Enter Aurelie's atelier", "QC13_AUR_080 \"A Bad Back 4\"", nullptr, nullptr, nullptr, "Aurelie, Firis", "Map: Aurelie's Atelier, White Fog Forest. Music: EV_DAILY01_A", nullptr}},  // QC13_AUR_090
    {nullptr, {"Around the lake. The tornado has not calmed down; try to use the Air Drop", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // QC14_REN_010
    {"Ferry Service Restored", {"Flussheim's dock, or the one at great plains 2. Talk to Kai", "Some time after MM07_010 \"On the Other Shore\"", nullptr, nullptr, nullptr, "Kai, Firis, Sophie", "Map: Shanty Street. Music: EV_HAPPY01_C", nullptr}},  // QC14_REN_020
    {"Storm-Clearing Tool: helping out", {"Flussheim, Ren's atelier. Talk to Ren", "QC14_REN_020 \"Ferry Service Restored\"", nullptr, nullptr, nullptr, "Ren, Firis", "Map: Ren's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC14_REN_030
    {"Storm-Clearing Tool: giving the materials", {"Flussheim, Ren's atelier. Give certain materials to Ren", "QC14_REN_030 \"Storm-Clearing Tool: helping out\"", nullptr, nullptr, nullptr, "Ren, Firis", "Map: Ren's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC14_REN_040
    {"Storm-Clearing Tool: it's finished A", {"Flussheim, near the entrance. Enter Flussheim", "A few days after QC14_REN_040 \"Storm-Clearing Tool: giving the materials\"; only if QC14_REN_060 \"Storm-Clearing Tool: it's finished B\" has not happened", nullptr, nullptr, nullptr, "Ren, Firis", "Map: Flussheim. Music: EV_DAILY01_D", nullptr}},  // QC14_REN_050
    {"Storm-Clearing Tool: it's finished B", {"Flussheim, the atelier. Be in the atelier", "A few days after QC14_REN_040 \"Storm-Clearing Tool: giving the materials\"; only if QC14_REN_050 \"Storm-Clearing Tool: it's finished A\" has not happened", nullptr, nullptr, nullptr, "Ren, Firis", "Map: Atelier, Flussheim. Music: EV_ALCHEMIST01_A", nullptr}},  // QC14_REN_060
    {"Storm-Clearing Tool: in action", {"Flussheim, dock. Talk to Ren", "QC14_REN_050 or QC14_REN_060", nullptr, nullptr, nullptr, "Ren, Firis", "Map: Shanty Street. Music: EV_LAKESIDE01_A, EV_HAPPY01_B", nullptr}},  // QC14_REN_070
    {"The Source of the Storm", {"Flussheim, the atelier. Has not defeated the lake monster; be in the atelier", "Some time after QC14_REN_070 \"Storm-Clearing Tool: in action\"", nullptr, nullptr, nullptr, "Firis, Ren, Liane", "Music: EV_DAILY01_A", nullptr}},  // QC14_REN_080
    {"Tell Me, Kai", {"Flussheim's dock, or the one at great plains 2. Talk to Kai", "Not having been to the lakebed ruins before QC14_REN_080 \"The Source of the Storm\"", nullptr, nullptr, nullptr, "Kai, Firis", "Map: Shanty Street. Music: EV_LAKESIDE01_A", nullptr}},  // QC14_REN_090
    {"Found the Lakebed Ruins, But", {"Entrance of the lakebed ruins. Try to enter the lakebed ruins", "QC14_REN_070 \"Storm-Clearing Tool: in action\"; only if QC14_REN_080 \"The Source of the Storm\" has not happened", nullptr, nullptr, nullptr, "Firis", nullptr, "If there is no model of the entrance, use the first map of the lakebed ruins"}},  // QC14_REN_100
    {"Lakebed Ruins: blocked path", {"Entrance of the lakebed ruins", "QC14_REN_100 \"Found the Lakebed Ruins, But\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // QC14_REN_110
    {"Entering the Lakebed Ruins", {"Lakebed ruins. Enter the lakebed ruins", "QC14_REN_070 \"Storm-Clearing Tool: in action\"; QC14_REN_080 \"The Source of the Storm\"", nullptr, nullptr, nullptr, "Firis, Liane", "Map: Wave Breaker Bridge. Music: EV_ALCHEMIST01_A", nullptr}},  // QC14_REN_120
    {"A Presence in the Ruins", {"Lakebed ruins. Enter a certain map", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Overlapping Wave Corridor. Music: EV_ALCHEMIST01_A", nullptr}},  // QC14_REN_130
    {"The One Lurking on the Lakebed", {"Lakebed ruins, deepest part. Enter the deepest part", nullptr, nullptr, nullptr, "A huge sea dragon is in the deepest part", "Firis, Liane", "Map: Sea Roar Throne. Music: EV_ACCIDENT01_D", nullptr}},  // QC14_REN_140
    {"The One Lurking on the Lakebed: rematch", {"Lakebed ruins, deepest part. Enter the deepest part", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Map: Sea Roar Throne. Music: EV_DETERMINATION01_A", nullptr}},  // QC14_REN_150
    {"Driving Away the Master of the Lakebed", {"Lakebed ruins, deepest part. Defeat the sea dragon", nullptr, nullptr, nullptr, nullptr, "Liane, Firis", "Map: Sea Roar Throne. Music: EV_SERIOUS01_A", nullptr}},  // QC14_REN_160
    {"Reporting to Ren", {"Flussheim, Ren's atelier. Talk to Ren", "QC14_REN_160 \"Driving Away the Master of the Lakebed\"", nullptr, nullptr, nullptr, "Firis, Ren, Liane", "Map: Ren's Atelier, Flussheim. Music: EV_COMICAL01_A", nullptr}},  // QC14_REN_170
    {"Thanks from Ren", {"Flussheim, the atelier", "Some time after QC14_REN_170 \"Reporting to Ren\"", nullptr, nullptr, nullptr, "Ren, Liane, Firis", "Map: Atelier. Music: EV_ALCHEMIST01_A, SY_ITEM01", nullptr}},  // QC14_REN_180
    {"Savior of the Town", {"Flussheim, dock. Talk to Kai", "Some time after QC14_REN_180 \"Thanks from Ren\"", nullptr, nullptr, nullptr, "Kai, Firis, Liane", "Map: Shanty Street. Music: EV_HAPPY01_A", nullptr}},  // QC14_REN_190
    {"A Festival Is Planned", {"Flussheim, the atelier. Be in the atelier", "Some time after QC14_REN_190 \"Savior of the Town\"", nullptr, nullptr, nullptr, "Kai, Firis", "Map: Flussheim. Music: EV_LAKESIDE01_A", "The festival chain quests appear after this"}},  // QC14_REN_200
    {"Festival Preparations Done", {"Flussheim, anywhere. Finish the chain quests of the festival preparations", nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // QC14_REN_210
    {"The Day before the Festival!", {"Flussheim, dock. Talk to Kai", "QC14_REN_210 \"Festival Preparations Done\"", nullptr, nullptr, nullptr, "Kai, Firis", "Map: Flussheim. Music: EV_LAKESIDE01_A", nullptr}},  // QC14_REN_220
    {"Festival: blocked path", {"Try to go outside or to synthesize", "QC14_REN_220 \"The Day before the Festival!\"", nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // QC14_REN_230
    {"Festival Day", {"The atelier. Be in the atelier", "QC14_REN_220 \"The Day before the Festival!\"", nullptr, nullptr, "Shows event art 03; can give a trophy", "Firis, Liane, Kai, Escha, Mea, Ren", "Map: Flussheim. Music: EV_FESTIVAL01, EV_SUNSET01_A, SY_PASS01", "Maybe shrink the Puni model and line up a few / Only up to 6 can be placed, so please hide it with the camera angle"}},  // QC14_REN_240
    {"Firis Appreciation Festival?", {"Flussheim, dock. Talk to Kai", "QC14_REN_240 \"Festival Day\"", nullptr, nullptr, nullptr, "Kai, Firis, Liane", "Map: Shanty Street. Music: EV_LAKESIDE01_A, EV_COMICAL03_A", nullptr}},  // QC14_REN_250
    {"First Meeting after the Ending: Norbert 1", {"Grau-Tal. After clearing the game; go to a set spot", nullptr, nullptr, nullptr, nullptr, "Liane, Firis, Norbert", "Map: Weist Plain. Music: EV_ALCHEMIST01_A", nullptr}},  // QC15_NOR_010
    {"First Meeting after the Ending: Norbert 2", {"Grau-Tal, Norbert's atelier. Enter Norbert's atelier", "QC15_NOR_010 \"First Meeting after the Ending: Norbert 1\"", nullptr, nullptr, nullptr, "Firis, Norbert, Liane", "Map: Norbert's Atelier. Music: EV_COMICAL01_D", nullptr}},  // QC15_NOR_020
    {"After the Ending, recommendation unfinished: Norbert A", {"Grau-Tal, Norbert's atelier. After clearing the game; does not know that Norbert is an alchemist; enter the atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Norbert, Liane", "Map: Norbert's Atelier. Music: EV_TROUBLE01_A", nullptr}},  // QC15_NOR_030
    {"After the Ending, recommendation unfinished: Norbert B", {"Grau-Tal, Norbert's atelier. After clearing the game; knows that Norbert is an alchemist; enter the atelier", nullptr, nullptr, nullptr, nullptr, "Norbert, Firis, Liane", "Map: Norbert's Atelier. Music: EV_ALCHEMIST01_A", nullptr}},  // QC15_NOR_040
    {"Norbert Tends to Slack Off", {"Grau-Tal. After clearing the game; go to a set spot", nullptr, nullptr, nullptr, "Part of a chain quest; Norbert stands by the monument", "Norbert, Firis", "Map: Weist Plain. Music: EV_ALCHEMIST01_A", nullptr}},  // QC15_NOR_050
    {"He Can Be Relied On", {"Grau-Tal, Norbert's atelier. Enter Norbert's atelier", "QC15_NOR_050 \"Norbert Tends to Slack Off\"", nullptr, nullptr, nullptr, "Norbert, Firis, Liane", "Map: Norbert's Atelier. Music: EV_ALCHEMIST01_A, EV_ACCIDENT01_A", nullptr}},  // QC15_NOR_060
    {"Wasn't He Different Before?", {"Grau-Tal. Go to a set spot", "QC15_NOR_060 \"He Can Be Relied On\"", nullptr, nullptr, "Norbert stands by the monument", "Norbert, Firis, Liane", "Map: Weist Plain. Music: EV_SERIOUS01_C", nullptr}},  // QC15_NOR_070
    {"Visiting the Grave", {"Grau-Tal, by the monument. Meets the conditions of Liane's ending; go to a set spot", "QC15_NOR_070 \"Wasn't He Different Before?\"", nullptr, nullptr, "Norbert stares at the monument; shows event art 25", "Norbert, Liane, Firis", "Map: Weist Plain. Music: EV_SERIOUS01_A, EV_LIANE01_B", nullptr}},  // QC15_NOR_080
    {"First Meeting after the Ending: Kirsche 1", {"Flocke. After clearing the game; go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Kirsche", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_ALCHEMIST01_A", nullptr}},  // QC16_KIR_010
    {"First Meeting after the Ending: Kirsche 2", {"Flocke, Kirsche's atelier. Enter Kirsche's atelier", "QC16_KIR_010 \"First Meeting after the Ending: Kirsche 1\"", nullptr, nullptr, nullptr, "Kirsche, Firis, Liane", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A", nullptr}},  // QC16_KIR_020
    {"After the Ending, recommendation unfinished: Kirsche", {"Flocke, the atelier. After clearing the game; talk to Kirsche", nullptr, nullptr, nullptr, nullptr, "Kirsche, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A", nullptr}},  // QC16_KIR_030
    {"I Want Friends 1", {"Flocke, Kirsche's atelier. After clearing the game; enter Kirsche's atelier", nullptr, nullptr, nullptr, "Part of a chain quest or such", "Kirsche, Liane, Firis", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_DAILY02_B", nullptr}},  // QC16_KIR_040
    {"I Want Friends 2", {"Flocke, Kirsche's atelier. Enter Kirsche's atelier", "QC16_KIR_040 \"I Want Friends 1\"", nullptr, nullptr, nullptr, "Firis, Kirsche, Liane", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A", nullptr}},  // QC16_KIR_050
    {"I Want Friends 3", {"Flocke. Go to a set spot", "QC16_KIR_050 \"I Want Friends 2\"", nullptr, nullptr, nullptr, "Firis, Kirsche", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_SUNSET01_A", nullptr}},  // QC16_KIR_060
    {"I Want Friends 4", {"Flocke, Kirsche's atelier. Talk to Kirsche", "QC16_KIR_060 \"I Want Friends 3\"", nullptr, nullptr, nullptr, "Kirsche, Firis, Liane", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A", nullptr}},  // QC16_KIR_070
    {"I Want Friends 5", {"Flocke. Go to a set spot", "QC16_KIR_070 \"I Want Friends 4\"", nullptr, nullptr, nullptr, "Firis, Kirsche", "Map: North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_HAPPY01_A", nullptr}},  // QC16_KIR_080
    {"Kirsche and Henrikka", {"Flocke, outside the hot spring. After clearing the game; has been in the hot spring; go to a set spot", nullptr, nullptr, nullptr, "One-off", "Kirsche, Henrikka, Firis", "Map: North Auoro Snowfield. Music: EV_ALCHEMIST01_A", nullptr}},  // QC16_KIR_090
    {"Picky about Fluff", {"Flocke, Kirsche's atelier. After clearing the game; talk to Kirsche", nullptr, nullptr, nullptr, nullptr, "Firis, Kirsche, Liane", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_DAILY01_A", nullptr}},  // QC16_KIR_100
    {"How to Study Alchemy", {"Flocke, Kirsche's atelier. After clearing the game; talk to Kirsche", nullptr, nullptr, nullptr, nullptr, "Firis, Kirsche, Liane", "Map: Kirsche's Atelier 1, Kirsche's Atelier 2. Music: EV_ALCHEMIST01_A", nullptr}},  // QC16_KIR_110
    {"Are You a Witch?", {"The atelier. Be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Tiana", "Music: EV_COMICAL01_A", nullptr}},  // QC17_TIA_010
    {"Show Me Alchemy!", {"The atelier. Be in the atelier", "QC17_TIA_010 \"Are You a Witch?\"", nullptr, nullptr, nullptr, "Tiana, Firis, Liane", "Music: EV_HAPPY01_A", nullptr}},  // QC17_TIA_020
    {"A Present from Tia", {"Anywhere. Talk to Tia", "QC17_TIA_020 \"Show Me Alchemy!\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A, SY_ITEM01", nullptr}},  // QC17_TIA_030
    {"Tia's Worry", {"Anywhere. Talk to Tia", "QC17_TIA_030 \"A Present from Tia\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_040
    {"Friends", {"Anywhere. Deliver a certain item to Tia", "QC17_TIA_040 \"Tia's Worry\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_050
    {"Let's Make Memories", {"Anywhere. Has passed the license exam; talk to Tia", "QC17_TIA_050 \"Friends\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_060
    {"Sightseeing... Together?", {"Snowfield 1. Go to the spot you were told", "QC17_TIA_060 \"Let's Make Memories\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: South Auoro Snowfield, South Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_070
    {"What We Travel For", {"Anywhere. Talk to Tia", "QC17_TIA_070 \"Sightseeing... Together?\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_080
    {"What I Can Do for a Friend", {"The atelier. Be in the atelier", "QC17_TIA_080 \"What We Travel For\"", nullptr, nullptr, nullptr, "Firis, Liane", "Music: EV_DAILY02_A", nullptr}},  // QC17_TIA_090
    {"Work Experience Guide", {"Anywhere. Talk to Tia", "QC17_TIA_090 \"What I Can Do for a Friend\"", nullptr, nullptr, nullptr, "Firis, Tiana", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_100
    {"Work Experience with Tia: sailor", {"Flussheim, dock. Go to a set spot", "QC17_TIA_100 \"Work Experience Guide\"", nullptr, nullptr, nullptr, "Tiana, Kai, Firis", "Map: Shanty Street. Music: EV_LAKESIDE01_A, EV_TRAVELLER01_B", nullptr}},  // QC17_TIA_110
    {"Work Experience with Tia: mayor", {"Reisenberg, government office. Go to a set spot", "QC17_TIA_110 \"Work Experience with Tia: sailor\"", nullptr, nullptr, nullptr, "Tiana, Edel, Firis", "Map: Central Government Office, Reisenberg. Music: EV_REISENBERG01_A", nullptr}},  // QC17_TIA_120
    {"Work Experience with Tia: alchemist", {"Anywhere. Talk to Tia", "QC17_TIA_120 \"Work Experience with Tia: mayor\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, Atelier, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_130
    {"The Best Part of Traveling", {"Anywhere. Talk to Tia", "QC17_TIA_130 \"Work Experience with Tia: alchemist\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_140
    {"Let's Run a Shop!", {"Anywhere. Talk to Tiana", nullptr, nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_150
    {"A Fair Price", {"Anywhere. After using Tiana's shop", "QC17_TIA_150 \"Let's Run a Shop!\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_160
    {"Tiana Tries Again", {"Anywhere. Talk to Tiana", "QC17_TIA_160 \"A Fair Price\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_HAPPY01_A, EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_170
    {"Fixing the Prices!", {"Anywhere. After using Tiana's shop", "QC17_TIA_170 \"Tiana Tries Again\"", nullptr, nullptr, nullptr, "Tiana, Firis", "Map: Faave Hills, White Fog Forest, North Auoro Snowfield, North Auoro Snowfield: Melt. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_180
    {"Best of Friends", {"Reisenberg, tavern. Has finished all of Tiana's events; has finished all of Luis's events; enter the tavern", nullptr, nullptr, nullptr, "Shows event art 24", "Tiana, Luis, Firis", "Map: Restaurant Seele. Music: EV_TRAVELLER01_A", nullptr}},  // QC17_TIA_190
    {"The Dropped Book", {"Forest 1. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Anne", "Map: Traveler's Grove. Music: EV_DAILY02_A, EV_TRAVELLER01_B", nullptr}},  // QC18_ANN_010
    {"The Observation Institute", {"Flussheim. Go near Flussheim's Observation Institute", "QC18_ANN_010 \"The Dropped Book\"", nullptr, nullptr, "Shows event art 183, 184", "Firis, Anne", "Map: Flussheim, Flussheim Institute. Music: EV_DAILY02_A, SY_TUTORIAL01", nullptr}},  // QC18_ANN_020
    {"Anne in the Middle of Nowhere", {"Great plains 2. Flussheim's ferry is running again; go to a set spot", "QC18_ANN_020 \"The Observation Institute\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Claudel Prairie. Music: EV_HAPPY01_A", nullptr}},  // QC18_ANN_030
    {"Anne Is the Head Librarian", {"Weisslark. Enter the Observation Institute HQ", "QC18_ANN_020 \"The Observation Institute\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Observation Institute. Music: EV_DAILY01_A", nullptr}},  // QC18_ANN_040
    {"Anne the Brilliant", {"Weisslark, Observation Institute HQ. Observation Institute collection rate high enough; enter the Observation Institute HQ", "QC18_ANN_040 \"Anne Is the Head Librarian\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Observation Institute. Music: EV_DAILY01_A", nullptr}},  // QC18_ANN_050
    {"Where Does Anne Belong?", {"Weisslark. After clearing the game; has passed the license exam; Observation Institute collection rate high enough; enter the Observation Institute HQ; optional", "QC18_ANN_050 \"Anne the Brilliant\"", nullptr, nullptr, nullptr, "Firis, Anne", "Map: Observation Institute. Music: EV_DAILY01_A", nullptr}},  // QC18_ANN_060
    {"Grassroots Work in Progress", {"Reisenberg. Has passed the license exam; Observation Institute collection rate high enough; enter Reisenberg", "QC18_ANN_050 \"Anne the Brilliant\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Reisenberg. Music: EV_TRAVELLER01_A", nullptr}},  // QC18_ANN_070
    {"A Luxury Even Notables Want", {"Reisenberg. Deliver a certain item to Anne", "QC18_ANN_070 \"Grassroots Work in Progress\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Reisenberg. Music: EV_TRAVELLER01_A", nullptr}},  // QC18_ANN_080
    {"Tell Me about Your Journey", {"Weisslark, Observation Institute HQ. Observation Institute collection rate high enough; talk to Anne", "QC18_ANN_080 \"A Luxury Even Notables Want\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Observation Institute. Music: EV_HAPPY01_A", nullptr}},  // QC18_ANN_090
    {"Excited Anne", {"Weisslark, Observation Institute HQ. Observation Institute collection rate high enough; talk to Anne", "QC18_ANN_090 \"Tell Me about Your Journey\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Observation Institute. Music: EV_DAILY01_A", nullptr}},  // QC18_ANN_100
    {"A Book Repair Request", {"Weisslark, Observation Institute HQ. Enter the Observation Institute HQ", "3+ days after QC18_ANN_100 \"Excited Anne\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Observation Institute. Music: EV_DAILY02_A", nullptr}},  // QC18_ANN_110
    {"A Bridge to the Future", {"Weisslark, Observation Institute HQ. Deliver a certain item to Anne", "QC18_ANN_110 \"A Book Repair Request\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Observation Institute. Music: EV_HAPPY01_A", nullptr}},  // QC18_ANN_120
    {"Thanks for the Information", {"Weisslark, Observation Institute HQ. Observation Institute collection rate high enough; talk to Anne", "QC18_ANN_120 \"A Bridge to the Future\"", nullptr, nullptr, nullptr, "Anne, Firis", "Map: Observation Institute. Music: EV_HAPPY01_A", nullptr}},  // QC18_ANN_130
    {"The Thank-You Book, Found", {"Mountain crossroads. Go to a set spot", "QC18_ANN_130 \"Thanks for the Information\"", nullptr, nullptr, "There is a book on the ground", "Firis", "Map: Fatalia Summit. Music: EV_DAILY01_A", nullptr}},  // QC18_ANN_140
    {"Come Talk Anytime", {"Weisslark, Observation Institute HQ. Talk to Anne", "QC18_ANN_140 \"The Thank-You Book, Found\"", nullptr, nullptr, nullptr, "Firis, Anne", "Map: Observation Institute. Music: EV_HAPPY01_A, SY_ITEM01", nullptr}},  // QC18_ANN_150
    {"Meeting the Minstrel", {"Flussheim, tavern. Enter the lake town's tavern", nullptr, nullptr, nullptr, nullptr, "Firis, Luis", "Map: Bistro Riviere. Music: EV_TRAVELLER01_A", nullptr}},  // QC19_LUI_010
    {"The Reason for Dressing as a Man", {"Anywhere. Has spent a set amount at Luis's shop; talk to Luis", "QC19_LUI_010 \"Meeting the Minstrel\"", nullptr, nullptr, nullptr, "Firis, Luis", "Map: Bistro Riviere, Weisslark, Reisenberg. Music: EV_TRAVELLER01_A", nullptr}},  // QC19_LUI_020
    {"The Minstrel Lady", {"Anywhere. Tia has appeared; has spent a set amount at Luis's shop; talk to Luis", "QC19_LUI_020 \"The Reason for Dressing as a Man\"", nullptr, nullptr, "Luis is singing", "Luis, Tiana, Firis", "Map: Bistro Riviere, Weisslark, Reisenberg. Music: EV_DAILY02_A", nullptr}},  // QC19_LUI_030
    {"Luis in Trouble", {"Anywhere. Has spent a set amount at Luis's shop; talk to Luis", "QC19_LUI_030 \"The Minstrel Lady\"", nullptr, nullptr, "Luis is feeling down", "Luis, Firis", "Music: EV_DAILY02_A", nullptr}},  // QC19_LUI_040
    {"The Reason for Peddling", {"Anywhere. Deliver a certain item to Luis", "QC19_LUI_040 \"Luis in Trouble\"", nullptr, nullptr, nullptr, "Luis, Firis", "Music: EV_DAILY02_A, EV_COMICAL03_A", nullptr}},  // QC19_LUI_050
    {"What Luis Loves", {"Anywhere. Has spent a set amount at Luis's shop; approach Luis", "QC19_LUI_050 \"The Reason for Peddling\"", nullptr, nullptr, "Luis is practicing a song", "Luis, Firis", "Music: EV_DAILY02_A", nullptr}},  // QC19_LUI_060
    {"Song Is My Lover", {"Anywhere. Has passed the license exam; has spent a set amount at Luis's shop; approach Luis", "QC19_LUI_050 \"The Reason for Peddling\"", nullptr, nullptr, nullptr, "Luis, Firis", "Music: EV_DAILY02_A", nullptr}},  // QC19_LUI_070
    {"Luis Writes Lyrics", {"Anywhere. Has spent a set amount at Luis's shop; talk to Luis", "QC19_LUI_070 \"Song Is My Lover\"", nullptr, nullptr, nullptr, "Luis, Firis", "Music: EV_TRAVELLER01_A, SONG_MINSTREL01_A", nullptr}},  // QC19_LUI_080
    {"Something's Wrong with Luis", {"Anywhere. Has spent a set amount at Luis's shop; after buying at Luis's shop", "QC19_LUI_080 \"Luis Writes Lyrics\"", nullptr, nullptr, nullptr, "Luis, Firis", "Music: EV_SERIOUS01_A", nullptr}},  // QC19_LUI_090
    {"The Voiceless Minstrel", {"Anywhere. Tia has appeared; talk to Luis", "A week or more after QC19_LUI_090 \"Something's Wrong with Luis\"", nullptr, nullptr, "Luis has no energy", "Luis, Firis, Tiana", "Music: EV_SERIOUS01_A", nullptr}},  // QC19_LUI_100
    {"Sheet Music in Hand", {"The atelier. Return to the atelier", "QC19_LUI_100 \"The Voiceless Minstrel\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_FIRIS01_A", nullptr}},  // QC19_LUI_110
    {"Throat Medicine for the Minstrel", {"The atelier. After synthesizing a certain item", "QC19_LUI_110 \"Sheet Music in Hand\"", nullptr, nullptr, nullptr, "Firis", "Music: EV_FIRIS01_A", nullptr}},  // QC19_LUI_120
    {"A Voice Once More", {"Anywhere. Deliver a certain item to Luis", "QC19_LUI_120 \"Throat Medicine for the Minstrel\"", nullptr, nullptr, "Luis has no energy", "Luis, Firis", "Music: EV_DAILY01_A", nullptr}},  // QC19_LUI_130
    {"Be on Time for the Concert", {"Anywhere. Talk to Luis", "A week or more after QC19_LUI_130 \"A Voice Once More\"", nullptr, nullptr, nullptr, "Luis, Firis", "Music: EV_DAILY01_A", nullptr}},  // QC19_LUI_140
    {"Luis's Song", {"Reisenberg, tavern. Talk to Luis", "QC19_LUI_140 \"Be on Time for the Concert\"", nullptr, "Yes / No. It happens again until you say Yes", "Shows event art 04; can give a trophy", "Luis, Firis, Sophie", "Map: Restaurant Seele, Reisenberg. Music: EV_TRAVELLER01_A, SONG_MINSTREL01_A, SY_PASS01", nullptr}},  // QC19_LUI_150
    {"The Minstrel Who Sings and Sells", {"Anywhere. Talk to Luis", "The day after QC19_LUI_150 \"Luis's Song\", or later", nullptr, nullptr, nullptr, "Firis, Luis, Tiana", "Music: EV_TRAVELLER01_A, EV_DAILY01_A", nullptr}},  // QC19_LUI_160
    {"Mea and Escha", {"Flussheim, plaza. Has met Mea; has met Escha", nullptr, nullptr, nullptr, nullptr, "Escha, Mea, Firis", "Map: Flussheim. Music: EV_ESCHA01_A", nullptr}},  // QC20_ESC_010
    {"Escha of the Smithy?", {"Flussheim, smithy. Enter the smithy", "QC20_ESC_010 \"Mea and Escha\"", nullptr, nullptr, nullptr, "Logy, Escha, Firis", "Map: Blacksmith Shop. Music: EV_DAILY02_A", nullptr}},  // QC20_ESC_020
    {"Escha the Shopkeeper", {"Flussheim, smithy. Enter the smithy", "QC20_ESC_020 \"Escha of the Smithy?\"", nullptr, nullptr, nullptr, "Escha, Firis, Logy", "Map: Blacksmith Shop. Music: EV_ESCHA01_A", nullptr}},  // QC20_ESC_030
    {"Logy's Trouble", {"Flussheim, smithy. Enter the smithy", "QC20_ESC_030 \"Escha the Shopkeeper\"", nullptr, nullptr, nullptr, "Escha, Logy, Firis", "Map: Blacksmith Shop. Music: EV_ESCHA01_A", nullptr}},  // QC20_ESC_040
    {"To a Little Shopkeeper", {"Flussheim, smithy. Deliver a certain item to Escha", "QC20_ESC_040 \"Logy's Trouble\"", nullptr, nullptr, nullptr, "Escha, Logy, Firis", "Map: Blacksmith Shop. Music: EV_ESCHA01_A, SY_ITEM01", nullptr}},  // QC20_ESC_050
    {"Fascinated by Alchemy", {"Flussheim, smithy. Talk to Escha", "QC20_ESC_050 \"To a Little Shopkeeper\"", nullptr, nullptr, nullptr, "Escha, Firis, Logy", "Map: Blacksmith Shop. Music: EV_ESCHA01_A", nullptr}},  // QC20_ESC_060
    {"Escha and Alchemy", {"Flussheim, smithy. After clearing the game; has passed the license exam; talk to Escha", "QC20_ESC_060 \"Fascinated by Alchemy\"", nullptr, nullptr, nullptr, "Escha, Firis, Liane, Logy", "Map: Blacksmith Shop, Atelier, Flussheim. Music: EV_ESCHA01_A, EV_FIRIS01_A, EV_HAPPY01_A", nullptr}},  // QC20_ESC_070
    {"Logy's Wandering Trip", {"Flussheim, smithy. Go to the front of the smithy", "QC20_ESC_070 \"Escha and Alchemy\"", nullptr, nullptr, nullptr, "Escha, Firis, Logy", "Map: Flussheim. Music: EV_ESCHA01_A, EV_ESCHA01_E", nullptr}},  // QC20_ESC_080
    {"To Hold On to Memories", {"Flussheim, smithy. Talk to Escha", "QC20_ESC_080 \"Logy's Wandering Trip\"", nullptr, nullptr, nullptr, "Escha, Firis, Logy", "Map: Blacksmith Shop. Music: EV_ESCHA01_A", nullptr}},  // QC20_ESC_090
    {"A Gift for Logy", {"Flussheim, smithy. Talk to Escha", "3+ days after QC20_ESC_090 \"To Hold On to Memories\"", nullptr, nullptr, nullptr, "Escha, Logy, Firis", "Map: Blacksmith Shop, Flussheim. Music: EV_DAILY02_A", nullptr}},  // QC20_ESC_100
    {"Escha the Alchemist", {"Flussheim, smithy. Deliver a certain item to Escha", "QC20_ESC_100 \"A Gift for Logy\"", nullptr, nullptr, nullptr, "Escha, Firis, Logy", "Map: Blacksmith Shop, Atelier, Flussheim. Music: EV_DAILY02_A, EV_HAPPY01_A", nullptr}},  // QC20_ESC_110
    {"Escha's Promise", {"Flussheim, smithy. Talk to Escha", "The day after QC20_ESC_110 \"Escha the Alchemist\", or later", nullptr, nullptr, "Shows event art 26", "Escha, Firis, Logy", "Map: Blacksmith Shop, Flussheim. Music: EV_ESCHA01_A", nullptr}},  // QC20_ESC_120
    {"Escha's Decision", {"Flussheim, smithy. Talk to Escha", "QC20_ESC_120 \"Escha's Promise\"", nullptr, nullptr, nullptr, "Escha, Firis, Logy", "Map: Blacksmith Shop. Music: EV_DAILY02_A", nullptr}},  // QC20_ESC_130
    {"Body Maintenance", {"The atelier. Sophie and Plachta in the party; knows that Plachta is a doll; enter the atelier", nullptr, nullptr, nullptr, nullptr, "Plachta, Sophie, Firis", "Music: EV_TROUBLE01_A, EV_DAILY02_A", nullptr}},  // QC21_PLA_010
    {"Teach Me, Plachta", {"The atelier. Sophie and Plachta in the party; be in the atelier", nullptr, nullptr, nullptr, nullptr, "Firis, Sophie, Plachta", "Music: EV_DAILY02_A", nullptr}},  // QC21_PLA_020
    {"Where Does the Food Go?", {"The atelier, living room. Sophie and Plachta in the party; knows that Plachta is a doll; enter the living room", nullptr, nullptr, nullptr, nullptr, "Sophie, Firis, Plachta", "Music: EV_DAILY02_A", nullptr}},  // QC21_PLA_030
    {"Julio's Request", {"Reisenberg, the atelier. Be in the atelier", "QC04_SHA_130 \"Shanon's Tears\"", nullptr, nullptr, nullptr, "Julio, Firis, Liane", "Music: EV_TRAVELLER01_A", nullptr}},  // QC22_JUL_010
    {"Sophie and Julio", {"Reisenberg, the atelier. Enter the atelier", nullptr, nullptr, nullptr, nullptr, "Sophie, Julio, Firis, Plachta", "Music: EV_DAILY01_A", nullptr}},  // QC22_JUL_020
    {"Meeting Fritz", {"Weisslark. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Firis, Fritz", "Map: Weisslark. Music: EV_HAPPY01_A", nullptr}},  // QC23_FRI_010
    {"Also Working as a Mercenary", {"Weisslark. Enter Weisslark", "QC23_FRI_010 \"Meeting Fritz\"", nullptr, nullptr, nullptr, "Fritz, Firis, Sophie", "Map: Weisslark. Music: EV_DAILY01_A", nullptr}},  // QC23_FRI_020
    {"Suspicious Fritz", {"Weisslark. Talk to Fritz", "QC23_FRI_020 \"Also Working as a Mercenary\"", nullptr, nullptr, nullptr, "Fritz, Firis, Sophie", "Map: Weisslark. Music: EV_DAILY01_A", nullptr}},  // QC23_FRI_030
    {"About His Wife 1", {"Weisslark. Has heard about the best puppet show from Drossel; talk to Fritz", nullptr, nullptr, nullptr, nullptr, "Firis, Fritz", "Map: Weisslark. Music: EV_DAILY02_A", nullptr}},  // QC23_FRI_040
    {"About His Wife 2", {"Weisslark. Talk to Fritz", "QC23_FRI_040 \"About His Wife 1\"", nullptr, nullptr, nullptr, "Firis, Fritz", "Map: Weisslark. Music: EV_DAILY02_A", nullptr}},  // QC23_FRI_050
    {"A Sister Minding a Shop?", {"Reisenberg. Go to a set spot", nullptr, nullptr, nullptr, nullptr, "Liane, Firis, Pamela", "Map: Reisenberg. Music: EV_DAILY01_A", nullptr}},  // QC24_PAM_010
    {"Sister Pamela", {"Reisenberg. Talk to Pamela", "QC24_PAM_010 \"A Sister Minding a Shop?\"", nullptr, nullptr, nullptr, "Firis, Pamela, Liane", "Map: Reisenberg. Music: EV_DAILY01_A", nullptr}},  // QC24_PAM_020
    {"From Another Town", {"Reisenberg. After spending a set amount at Pamela's shop", "QC24_PAM_020 \"Sister Pamela\"", nullptr, nullptr, nullptr, "Pamela, Firis", "Map: Reisenberg. Music: EV_DAILY01_A", nullptr}},  // QC24_PAM_030
    {"A Sister at Heart", {"Reisenberg. Has spent a set amount at Pamela's shop; go to a set spot", "QC24_PAM_030 \"From Another Town\"", nullptr, nullptr, nullptr, "Pamela, Firis, Liane", "Map: Reisenberg. Music: EV_SUNSET01_A", nullptr}},  // QC24_PAM_040
    {"Sophie and Pamela", {"Reisenberg. Go to a set spot", "MM12_060 \"Reunion with Sophie\"", nullptr, nullptr, nullptr, "Pamela, Firis, Sophie", "Map: Reisenberg. Music: EV_DAILY02_C", nullptr}},  // QC24_PAM_050
    {"Why Are You Here?", {"Reisenberg. Go to a set spot", "QC24_PAM_050 \"Sophie and Pamela\"", nullptr, nullptr, nullptr, "Pamela, Firis, Sophie", "Map: Reisenberg. Music: EV_HAPPY01_A", nullptr}},  // QC24_PAM_060
    {"A Ghost?", {"Reisenberg. Talk to Pamela", "QC24_PAM_060 \"Why Are You Here?\"", nullptr, nullptr, nullptr, "Firis, Pamela, Liane", "Map: Reisenberg. Music: EV_SUNSET01_A", nullptr}},  // QC24_PAM_070
    {"Pamela's True Skill", {"Reisenberg, the atelier. At night; be in the atelier", "QC24_PAM_070 \"A Ghost?\"", nullptr, nullptr, nullptr, "Firis, Pamela, Liane", "Music: EV_TROUBLE01_A, EV_COMICAL03_A", nullptr}},  // QC24_PAM_080
    {"Apologizing to Pamela", {"Reisenberg. Talk to Pamela", "QC24_PAM_080 \"Pamela's True Skill\"", nullptr, nullptr, nullptr, "Firis, Pamela, Liane", "Map: Reisenberg. Music: EV_DAILY02_A", nullptr}},  // QC24_PAM_090
    {"Thanks from Pamela", {"Reisenberg. Has spent a set amount at Pamela's shop; talk to Pamela", nullptr, nullptr, nullptr, nullptr, "Pamela, Firis", "Map: Reisenberg. Music: EV_HAPPY01_A, SY_ITEM01", nullptr}},  // QC24_PAM_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // QC25_LOG_010
    {"Meklet and Atomina: the meeting", {"Mountain crossroads. Enter the mountain crossroads", nullptr, nullptr, nullptr, nullptr, "Firis, Meklet, Atomina, Liane", "Map: Fatalia Summit, Atelier, Weist Plain. Music: EV_DAILY02_A, EV_TRAVELLER01_B", nullptr}},  // QC26_MA_010
    {"What the Two Are Looking Into", {"Weisslark. Talk to Meklet and Atomina; has not cleared the game", "QC26_MA_010 \"Meklet and Atomina: the meeting\"", nullptr, nullptr, nullptr, "Meklet, Atomina, Firis", "Map: Weisslark. Music: EV_SUNSET01_A, SY_ITEM01", nullptr}},  // QC26_MA_020
    {"What the Two Found", {"Weisslark. Talk to Meklet or Atomina", "3+ days after QC26_MA_020 \"What the Two Are Looking Into\"", nullptr, nullptr, nullptr, "Atomina, Meklet, Firis", "Map: Weisslark. Music: EV_SUNSET01_A", nullptr}},  // QC26_MA_030
    {"The Sage's Guide", {"Weisslark. Go to a set spot", "MM13_050 \"The Two's Alchemy\"", nullptr, nullptr, nullptr, "Meklet, Atomina, Firis, Sophie, Plachta", "Map: Weisslark. Music: EV_HAPPY01_A", nullptr}},  // QC26_MA_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF01_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF02_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF03_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF04_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis", nullptr, nullptr}},  // XF05_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF05_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF06_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XF07_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis, Liane", "Map: Atelier. Music: EV_FIRIS01_A", nullptr}},  // XG01_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG01_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG02_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG03_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG04_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Claudel Prairie. Music: EV_DAILY01_A, EV_HAPPY01_A", nullptr}},  // XG05_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis", "Map: Weist Plain. Music: EV_DAILY01_A, SY_ITEM01, EV_HAPPY01_A", nullptr}},  // XG05_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG05_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG06_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG07_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG08_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, "Meant to be started by a gimmick; no staging, only shows a voiced message", "Sophie", nullptr, nullptr}},  // XG09_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, "Meant to be started by event conditions; no staging, only shows a voiced message", "Sophie", nullptr, nullptr}},  // XG09_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_160
    {nullptr, {"Synthesis", nullptr, nullptr, nullptr, "Generic line for a blocked path", "Sophie", nullptr, nullptr}},  // XG09_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG09_240
    {nullptr, {"Use the well outside the atelier (\"not this one\")", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_010
    {nullptr, {"Use the fountain in the plaza", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_020
    {nullptr, {"Use the smithy's furnace", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_030
    {nullptr, {"Use the clock at the clock shop", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_040
    {nullptr, {"Use the book on the bookstore's desk", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_050
    {nullptr, {"Use the farm's wheat field", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_060
    {nullptr, {"Use the small room in the ruins", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_070
    {nullptr, {"Use the small room in the ruins", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_110
    {nullptr, {"Use the middle islet of the stagnant isles", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_120
    {nullptr, {"Use the end of the bridge in the shore ruins", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_130
    {nullptr, {"Use the pedestal of the prayerless altar", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_140
    {nullptr, {"Use the top of the scar of the earth", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_180
    {nullptr, {"Use the statue in the silent bedroom", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_190
    {nullptr, {"Use the middle pedestal of the blue sky altar", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG10_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG11_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG12_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG13_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG14_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG15_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG16_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG17_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG18_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG19_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG20_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG21_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG22_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG23_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG24_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XG25_240
    {nullptr, {"Anywhere. Reach battle level 10", nullptr, nullptr, nullptr, nullptr, nullptr, "Music: SY_ITEM01", nullptr}},  // XH01_010
    {nullptr, {"Anywhere. Reach battle level 20", nullptr, nullptr, nullptr, nullptr, nullptr, "Music: SY_ITEM01", nullptr}},  // XH01_020
    {nullptr, {"Anywhere. Reach battle level 30", nullptr, nullptr, nullptr, nullptr, nullptr, "Music: SY_ITEM01", nullptr}},  // XH01_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Firis, Liane, Sophie", "Map: Ertona. Music: TM_SNOW01", nullptr}},  // XH01_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH01_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_130
    {nullptr, {"Anywhere. The deadline has passed; from Flussheim to Reisenberg", nullptr, nullptr, nullptr, "Shows event art 221", "Liane, Firis", "Map: Ertona, Atelier. Music: EV_ACCIDENT01_A, EV_ENDING02", "Bad ending, so no staff roll and no clear save"}},  // XH02_140
    {nullptr, {"Anywhere. The deadline has passed; from Reisenberg on", nullptr, nullptr, nullptr, "Shows event art 221", "Liane, Firis", "Map: Ertona, Atelier. Music: EV_ACCIDENT01_A, EV_ENDING02", "Bad ending, so no staff roll and no clear save"}},  // XH02_150
    {nullptr, {"Load a cleared save", nullptr, nullptr, "Yes / No", "After clearing the game, asks whether to skip the Ertona events; shows event art 239", "Firis", "Map: Ertona. Music: EV_DAILY01_A", nullptr}},  // XH02_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, "Shortcuts unlocked", nullptr, "Music: SY_ITEM01", nullptr}},  // XH02_220
    {nullptr, {"Enter the atelier", nullptr, nullptr, nullptr, nullptr, nullptr, "Music: SY_ITEM01", nullptr}},  // XH02_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH02_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XH03_240
    {nullptr, {nullptr, nullptr, nullptr, "Yes / No", nullptr, "Firis", "Map: Atelier. Music: EV_LIANE02_A", "We use this every time. Do not delete it!"}},  // XX01_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // XX01_120
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY01_010
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY01_020
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY01_030
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY01_040
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY01_050
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY01_060
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY01_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY01_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY01_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY01_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY01_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY01_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY02_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY03_010
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY03_020
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY03_030
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_ITEM01", nullptr}},  // YY03_040
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_ITEM01", nullptr}},  // YY03_050
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_ITEM01", nullptr}},  // YY03_060
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY03_070
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY03_080
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY03_090
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY03_100
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY03_110
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_ITEM01", nullptr}},  // YY03_120
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY04_010
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY04_020
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY04_030
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY04_040
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY04_050
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY04_060
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_CLOTHES01", nullptr}},  // YY04_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_ITEM01", nullptr}},  // YY04_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, "The camera does not change", nullptr, "Music: SY_ITEM01", nullptr}},  // YY04_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY04_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY04_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY04_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY05_120
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY06_010
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY06_020
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY06_030
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY06_040
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY06_050
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY06_060
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY06_070
    {nullptr, {"When the DLC is installed", nullptr, nullptr, nullptr, "The camera does not change", nullptr, nullptr, nullptr}},  // YY06_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY06_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY06_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY06_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // YY06_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Plachta, Firis", "Map: Claudel Prairie", nullptr}},  // ZZ01_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Plachta, Firis", "Map: Claudel Prairie", nullptr}},  // ZZ01_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Plachta, Firis", "Map: Claudel Prairie", nullptr}},  // ZZ01_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "This is in use"}},  // ZZ01_090
    {nullptr, {"Before the boss map is unlocked", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "This is in use"}},  // ZZ01_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "This is in use"}},  // ZZ01_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, "They went around the gathering areas, but there is no dragon", nullptr, nullptr, nullptr}},  // ZZ01_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "This is in use"}},  // ZZ01_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "This is in use"}},  // ZZ01_150
    {nullptr, {"Back at the atelier from a gathering area", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ01_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, "Sophie", nullptr, nullptr}},  // ZZ01_230
    {nullptr, {"Great plains", nullptr, nullptr, nullptr, nullptr, "Firis, Liane", nullptr, nullptr}},  // ZZ01_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ02_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ03_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ04_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ05_240
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_010
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_020
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_030
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_040
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_050
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_060
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_070
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_080
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_090
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_100
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_110
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_120
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_130
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_140
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_150
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_160
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_170
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_180
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_190
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_200
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_210
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_220
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_230
    {nullptr, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}},  // ZZ06_240
};
