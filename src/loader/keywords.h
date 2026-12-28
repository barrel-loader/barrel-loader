// Palabras clave del buscador del menú: lo que alguien escribiría para buscar
// una opción y no sale ni en su nombre ni en su ayuda. "of" es el nombre de una
// opción o el de un mod, tal como salen en el menú. En inglés y en español, sin
// acentos ni ñ, porque el menú no los deja escribir.
#pragma once

namespace barrel {

struct Keywords {
  const char* of;
  const char* words;
};

inline constexpr Keywords kKeywords[] = {
    // Graphics
    {"Max FPS", "framerate frame rate limit cap unlock uncap 30 60 120 144 hz performance cuadros limite rendimiento"},
    {"VSync", "fps framerate vertical sync tearing screen tear input lag vertical sincronizacion"},
    {"Internal resolution", "supersampling ssaa dsr resolution render scale 540p 720p 900p 1080p 1440p 4k steam deck battery antialiasing jaggies blurry resolucion interna escala bateria borroso nitidez"},
    {"Anti-aliasing", "antialiasing aa smaa fxaa msaa jaggies edges bordes dientes suavizado"},
    {"Anisotropic filtering", "af textures blurry floor texturas borroso piso"},
    {"Draw distance", "lod pop in popin view distance grass distancia dibujado pasto"},
    {"Shadows", "shadow quality resolution sombras calidad"},
    {"SSAO", "ambient occlusion ao shadows sombras oclusion"},
    {"Reflections", "ssr water mirror reflejos agua"},
    {"Bloom", "light shine brillo resplandor luz"},
    {"Glow", "bloom light shine brillo resplandor luz"},
    {"Point lights", "lamps lighting luces lamparas iluminacion"},
    {"Mode", "fullscreen full screen borderless windowed window pantalla completa ventana bordes"},
    {"Alt+Enter", "altenter fullscreen borderless windowed pantalla completa ventana"},
    {"Keep aspect", "aspect ratio ultrawide stretch 16 9 21 proporcion estirado"},
    {"Scale mouse", "cursor pointer raton puntero"},
    {"Remember window", "position posicion ventana"},
    {"Match resolution", "resolucion ventana"},
    // Fixes
    {"Controller fix", "gamepad pad joystick xbox playstation dualsense dualshock stutter freeze disconnect lag control mando tirones"},
    {"Fix mouse camera", "fps sensitivity raton camara sensibilidad"},
    {"Menu mouse fix", "cursor pointer wheel scroll raton puntero rueda"},
    {"Chain finisher buttons", "battle combat ab swap prompt batalla botones"},
    {"Talk to big characters", "cow npc vaca hablar"},
    {"Move after using items", "stuck freeze control atorado moverse objeto"},
    {"World map cursor fix", "fast speed 144 cursor mapa mundo velocidad"},
    {"Faster area loading", "load times loading screen fast carga pantalla rapido"},
    {"Skip GPU wait", "load times loading performance carga rapido rendimiento"},
    // Improvements y Beta Features
    {"Gathering balloon", "gather collect icon materials recolectar recoleccion globo icono materiales"},
    {"Event icon on characters", "npc quest exclamation question icono evento mision personajes"},
    {"World map event marks", "quest icon story icono evento mision mapa mundo historia"},
    {"Fast travel from the world map", "teleport warp viaje rapido teletransporte mapa"},
    {"Sort the save list", "saves slots order guardado partidas ordenar"},
    {"Air Drop gauge on foot", "oxygen hud oxigeno aire agua barra"},
    {"Recipe hint pages", "ideas hints recetas pistas"},
    {"Hide Move/Camera help", "hud button prompts guide ocultar barra botones ayuda"},
    {"Gathering points on minimap", "gather radar recolectar recoleccion minimapa puntos verdes"},
    {"Unused field talk", "voice voices lines dialogue voces dialogos cut content"},
    {"Red skull for fearsome bosses", "boss enemies icon jefe jefes calavera minimapa icono cut content"},
    {"Extra furniture space", "atelier making decorate muebles decorar espacio cut content"},
    {"Unused idea animation", "recipe receta animacion cut content"},
    {"Strong staff swing", "one hit kill instant death attack baston golpe fuerte matar cut content"},
    {"One-hit field kills", "instant death attack golpe matar cut content"},
    // Los demás, por el nombre del mod
    {"Controller", "xbox playstation switch nintendo keyboard prompts glyphs gamepad controller iconos botones teclado control mando"},
    {"KeyMap", "keyboard keys rebind bindings remap controls wasd teclado teclas controles"},
    {"CameraAssist", "follow rotate camara automatica seguir"},
    {"FastLoader", "boot startup intro start faster arranque inicio saltar logos"},
    {"TimeWarp", "speedhack slow motion fast forward turbo velocidad camara lenta rapido"},
    {"DebugUnlock", "developer dev tools free camera freecam noclip photo teleport hud camara libre foto"},
    {"PerfMeter", "fps framerate frame time benchmark stutter medir rendimiento cuadros"},
    {"Performance HUD", "fps framerate counter meter contador rendimiento cuadros"},
    {"EventSelector", "cutscene scene story replay gallery debug escena escenas historia eventos"},
    {"MapSelector", "teleport warp area level debug mapa mapas teletransporte"},
    {"ItemSelector", "cheat give spawn trait traits debug objeto objetos trucos rasgos inventario"},
    {"NoLP", "stamina energy infinite life points cheat energia cansancio infinito"},
    {"NoBackpack", "bag hide mochila ocultar"},
    {"NoManualLink", "title screen browser web manual titulo navegador"},
    {"FaceNPC", "turn look talk npc voltear mirar hablar personajes"},
    {"TownRide", "broom vehicle ride mount fast travel town escoba vehiculo pueblo"},
    {"AlchemyMastery", "synthesis level alquimia sintesis nivel maestria"},
};

}  // namespace barrel
