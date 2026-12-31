// En Atelier Sophie DX, al entrar a una zona o al terminar una escena, la gente
// y los enemigos aparecen uno por uno, hasta 1 o 2 segundos después.
//
// El juego le pide cada modelo a su hilo de carga y enseña el mapa sin
// esperarlos. En cada cuadro el sondeo de cada personaje revisa si ya llegó el
// suyo: si llegó, lo termina y sale oscuro, aclarándose en 0.2 s; si no, lo deja
// apagado ese cuadro. Las escenas les dan medio segundo fijo en negro
// (ECT_FIELDMAP_NPC_ENEMY_RESET y ECT_MACRO_TIME_WAIT 50), estén o no. Atelier
// Firis decide igual si carga aparte a cada persona, pero enseguida pisa esa
// decisión con un cero: Gust lo corrigió ahí y Sophie se quedó como estaba.
//
// Aquí la pantalla no espera a nadie: el mapa abre igual que en el juego. Al
// acabar el cambio de mapa, y cuando una pantalla tapada por completo empieza a
// aclararse, si faltan personajes se juntan: el que ya llegó se queda apagado,
// igual que si no hubiera llegado, hasta que lleguen todos. Una vez por cuadro se
// les hace a todos la misma pregunta que hace el juego (¿ya llegó?), y en el
// cuadro en que todos dicen que sí se suelta a todos; los termina el sondeo del
// juego, con su desvanecido, todos en ese mismo cuadro. Si a los 3 s falta
// alguno, salen los que ya están y el resto como siempre. Quien llega con la
// imagen a la vista (otra hora del día) sigue como siempre.
//
// El desvanecido no es transparencia: el juego pinta el modelo al 30% de su color y
// lo sube al 100% en 0.2 s. Si todos ya llegaron cuando la pantalla apenas empieza a
// aclararse (kCoveredMs), ese pintado se alcanza a ver encima del fundido: en el
// Atelier, Plachta salía como silueta oscura aunque su modelo ya estaba completo
// (2026-12-30). En ese caso se terminan sin él, con el segundo argumento del propio
// juego ([vt+0x58](personaje, 1)). Quien llega más tarde lo conserva.
//
// Las tres esperas de carga del juego (un archivo, una cola, todas las colas)
// revisan, duermen 10 µs y vuelven a revisar; Windows redondea ese sueño a su tic
// (15.6 ms si nadie en el proceso pidió un reloj más fino), así que cada revisión
// cuesta eso aunque el archivo ya esté (y cada una le avisa al hilo de carga que
// siga). Con el arreglo prendido esas tres duermen 0.1 ms con un reloj fino. Los
// demás sueños del juego, su límite de cuadros entre ellos, quedan igual.
//
// Las filas de carga. El juego tiene tres, cada una con su hilo: la 0 (prioridad
// normal) casi no la usa, la 1 (arriba de normal) lleva casi todo, un archivo tras
// otro (leerlo, descomprimirlo y armarlo), y la 2 (la más alta) lleva cosas chicas
// de la interfaz que se esperan en el momento. Cada archivo apunta su fila al
// pedirlo (+0x10) y quien lo espera o lo cancela la busca ahí, así que basta con
// pedirlo a otra fila. Al llegar, cada archivo lo arma una función según su tipo.
// La de las texturas el juego ya la corre en las filas 1 y 2 al mismo tiempo; la
// de los modelos y mapas (.elixir.gz) solo en la 1, de una en una: el juego nunca
// arma dos a la vez, y su conteo de referencias no es atómico. En una medición
// eso era casi todo: de 300 a 400 ms por zona, con los modelos de la
// gente (de 30 a 120 ms cada uno) formados detrás de los del mapa, mientras lo que
// el juego ya arma en dos filas sumaba de 10 a 30 ms. Con el arreglo prendido,
// desde que empieza un cambio de mapa hasta que la gente tiene todo (o 3 s), cada
// archivo que iba a la fila 1 se va a la 0 si ésta tiene igual o menos
// pendientes, modelos incluidos: dos hilos armando a la vez, algo que el juego no
// hace por su cuenta. Quien lo espera lo revisa por sí solo (nadie da por hecho
// que llegan en orden).
//
// Prendido o apagado, cada carga deja en el log cuánto esperó el mapa a sus
// archivos, cuánto trabajó cada fila, cuánto se pasó a la fila 0, en qué
// momento tuvo todo cada personaje y cuáles archivos tardaron más (esperando su
// turno, abriéndolo, y leyéndolo y armándolo: el juego lo descomprime mientras lo
// lee al armarlo).
//
// La gente se pide al final. El juego pide los archivos de la gente (modelo,
// movimientos y cara) al terminar el cambio de mapa, 2 ms antes de enseñarlo (en
// una medición, a los 348 ms de 350 y a los 132 de 134), así que
// llegan después del mapa aunque se armen dos a la vez. Al salir de la zona los
// suelta y al regresar los vuelve a cargar del disco. Con el arreglo prendido, al
// cerrar cada carga el plugin se queda con una referencia más a los de la gente
// que llegaron después del mapa (lo mismo que hace el juego cuando dos personajes
// usan el mismo modelo), hasta 96 archivos; si no caben, suelta primero el que el
// juego lleva más tiempo sin pedir. Al regresar a la zona el juego los encuentra
// ya armados en su tabla y la gente sale con el mapa. La primera vez que se entra
// a una zona después de abrir el juego todavía no hay nada guardado. Al apagar el
// arreglo los suelta todos.
//
// Para esa primera vez, el plugin apunta qué archivos pidió la gente de cada mapa
// (en SophieFixes-gente.txt, en la carpeta del juego). Los movimientos, la cara y
// las texturas los pide con unas funciones cortas (0x61F7C0, 0x61F220, ...) que
// solo reciben el nombre, la fila y un número; el modelo, con Request y unos datos
// que arma 0x634FD0 con dos números de cada persona. Lo demás de esos datos sale
// de variables que el juego llena al arrancar (el repartidor de memoria 0,
// [0x1237C28] y [0x1237AD0]), así que el plugin puede pedir exactamente lo mismo. El cambio de mapa recibe el número del mapa al que
// vas (lo primero de su segundo argumento); con ese número, antes de que el cambio
// empiece, el plugin pide lo que pidió la gente de ese mapa la vez pasada, aunque
// haya sido en otra partida. Lo pide en la fila 0 (la de prioridad normal) y, hasta
// que el cambio termine, no se pasa nada de la fila 1 a la 0: el mapa se carga en
// su fila como en el juego y la gente en la otra, al mismo tiempo. Cuando el juego
// pide a la gente al final, sus archivos ya están armados o armándose. La primera
// vez que se entra a un mapa con esta versión todavía no hay lista. Si la gente
// cambia (otra hora, otra parte de la historia), la lista se cambia por la nueva.
#include "nopopin.h"

#include <windows.h>

#include <psapi.h>

#include <intrin.h>

#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "aob.h"

namespace nopopin {
namespace {

// bool ChangeMap(campo, destino), desde su quinto byte: el primero puede ser ya
// el salto de otro plugin. mov rbp,[personajes] está en +0x28.
constexpr const char* kChangeMap =
    "41 54 41 56 41 57 48 81 EC 80 00 00 00 48 8B 05 ?? ?? ?? ?? 48 8B F1 48 8B 0D ?? ?? ?? ?? 4C 8B F2 "
    "48 8B 1D ?? ?? ?? ?? 48 8B 2D ?? ?? ?? ?? 4C 8B 25 ?? ?? ?? ?? 48 89 84 24 D8 00 00 00";
constexpr size_t kCharactersAt = 0x28 + 3;
// void Contrast::Start(this, modo, segundos), desde +6: empieza a tapar o aclarar la pantalla.
constexpr const char* kFade = "77 ?? 48 8B 41 78 0F 57 C0 89 51 30 C6 41 70 01 C7 41 6C 01 00 00 00";
// lea rdx,[tabla de modos] / shl rcx,5 / lea rax,[rcx+rdx]
constexpr const char* kFadeTable = "48 8D 15 ?? ?? ?? ?? 48 C1 E1 05 48 8D 04 11";
constexpr int kFadeModes = 0x15;
// Las tres listas, en la función que mueve a los personajes cada cuadro.
constexpr const char* kPeople =
    "48 8B 5D 10 48 3B 5D 18 74 ?? 66 0F 1F 84 00 00 00 00 00 80 BD C8 00 00 00 00 0F 28 CE 48 8B 0B 48 8B 01 75 05 "
    "FF 50 20";
constexpr const char* kEnemies = "48 8B 5D 68 41 8B FF 48 8B 75 70 48 2B F3 48 83 C6 07 48 C1 EE 03 48 3B 5D 70";
constexpr const char* kObjects =
    "48 8B 5D 38 48 3B 5D 40 74 ?? 66 0F 1F 84 00 00 00 00 00 48 8B 0B 0F 28 CE 48 8B 01 FF 50 20 48 83 C3 08 "
    "48 3B 5D 40";
// bool Poll(personaje, dt), vtable +0x18, cada personaje, cada cuadro: pone
// [+0xA9] = 0 y [+0xAB] = 1; si no está terminado [+0x117] pregunta si ya llegó
// su modelo [vt+0x60]; si llegó lo termina con desvanecido [vt+0x58](personaje,
// 0), y si no, [+0xAB] = 0 y regresa 1 sin moverlo.
constexpr const char* kPoll =
    "48 89 5C 24 08 55 48 8D 6C 24 A9 48 81 EC C0 00 00 00 "
    "80 B9 17 01 00 00 00 48 8B D9 0F 29 B4 24 B0 00 00 00 0F 28 F1 C6 81 A9 00 00 00 00 C6 81 AB 00 00 00 01 75 ?? "
    "48 8B 01 FF 50 60 84 C0 74 ?? 48 8B 03 33 D2 48 8B CB FF 50 58 EB ?? C6 83 AB 00 00 00 00";
// void _Thrd_sleep(const xtime*), la de la biblioteca de C++: hay una sola.
constexpr const char* kThreadSleep =
    "40 53 48 83 EC 40 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24 30 48 8B D9 BA 01 00 00 00 48 8D 4C 24 20 E8 ?? ?? ?? ?? "
    "48 8D 54 24 20 48 8B CB E8 ?? ?? ?? ?? 8B C8 FF 15 ?? ?? ?? ??";
// Cada espera de carga: ahora + 10 µs (add rcx,10000 en ns), a segundos y ns, y call _Thrd_sleep.
constexpr const char* kTenMicro =
    "48 81 C1 10 27 00 00 48 F7 E9 48 C1 FA 1A 48 8B C2 48 C1 E8 3F 48 03 D0 48 69 C2 00 CA 9A 3B 48 89 54 24 20 2B C8 "
    "89 4C 24 28 48 8D 4C 24 30 0F 28 44 24 20 66 0F 7F 44 24 30 E8";
constexpr size_t kTenMicroCall = 0x3A;
constexpr size_t kWaits = 3;

// La carga de archivos (para medirla y repartirla).
// void* Request(nombre, fila, alLlegar, datos, tamaño): pide un archivo a una fila y regresa el archivo.
constexpr const char* kRequest =
    "48 8B C4 4C 89 48 20 4C 89 40 18 89 50 10 55 56 57 41 54 41 55 41 56 41 57 48 8D A8 68 FE FF FF "
    "48 81 EC 60 02 00 00";
// Dentro de Request: fila = tabla + 0x30 * fila; Push(fila, cosa).
constexpr const char* kQueueTable = "4B 8D 0C 7F 48 C1 E1 04 48 8D 05 ?? ?? ?? ?? 48 03 C8 48 8B D7 E8";
constexpr size_t kQueueTableAt = 11, kPushAt = 22;
// bool Read(lector, nombre, archivo, cosa, aviso): el hilo de una fila lee y descomprime un archivo.
constexpr const char* kRead =
    "48 89 5C 24 20 56 57 41 57 48 83 EC 70 45 33 FF 49 8B F1 49 8B D8 4C 89 7C 24 20 48 8B F9 48 8B CE "
    "45 8D 4F 02 45 8D 47 01 E8";
// int SetState(archivo, estado): regresa el anterior; 3 = cargando, 4 = listo, 5 = falló.
constexpr const char* kSetState = "89 54 24 10 8B 44 24 10 87 41 04 C3";
// En el hilo de carga, ya armado el archivo: ...(archivo); SetState(archivo, estado).
constexpr const char* kThreadDone =
    "48 8B 8B 00 01 00 00 E8 ?? ?? ?? ?? 8B 94 24 18 01 00 00 48 8B 8B 00 01 00 00 E8";
constexpr size_t kThreadDoneCall = 0x1A;
// void Wait(archivo): quien pidió el archivo espera a que esté (es la primera de las tres esperas).
constexpr const char* kWait =
    "48 89 5C 24 18 55 56 57 48 83 EC 40 33 F6 48 8B D9 48 BD B3 94 D6 26 E8 0B 2E 11 8D 7E 4A";
// La función genérica que arma un archivo al llegar (alLlegar de Request): la única que el juego ya corre en
// dos filas a la vez.
constexpr const char* kGeneric =
    "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 48 49 8B D9 48 8B F9 48 85 C9 74 ?? 48 85 DB 74 ?? "
    "41 8B 51 04 48 8D 4C 24 40 E8 ?? ?? ?? ?? 90";
constexpr size_t kQueueSize = 0x30, kQueuePending = 0x20;
constexpr size_t kItemName = 0x78, kItemNameSize = 0x80, kItemOnLoad = 0xF8, kItemFile = 0x100;
constexpr int kStateDone = 4, kStateFailed = 5;
// Buscar un archivo en la tabla del juego por su nombre (si está, el juego le suma
// una referencia y lo regresa) y soltar una referencia. Las dos, como Request,
// usan el candado de los archivos: con eso se confirma que son ellas.
constexpr const char* kFindFile =
    "48 8B C4 57 41 54 41 55 41 56 41 57 48 83 EC 50 48 C7 40 A8 FE FF FF FF 48 89 58 08 48 89 68 10 48 89 70 18 "
    "48 8B D9 48 8B 0D ?? ?? ?? ?? 48 83 C1 10 FF 15 ?? ?? ?? ?? 80 3D ?? ?? ?? ?? 00 74";
constexpr const char* kReleaseFile =
    "48 89 5C 24 10 48 89 6C 24 18 56 48 83 EC 20 48 8B 35 ?? ?? ?? ?? 48 8B D9 48 8D 4E 10 FF 15 ?? ?? ?? ?? 83 03 "
    "FF 8B 2B 75";
constexpr size_t kFindFileLock = 0x2A, kReleaseFileLock = 0x12, kRequestLock = 0x39;
constexpr size_t kFileState = 4, kFileKey = 0x28;  // el nombre con el que lo guarda la tabla (std::string)
constexpr int kMaxHeld = 96;
// Las funciones cortas con que el juego pide un archivo: reciben el nombre, la fila
// y un número que va en los datos (si es negativo, 0). Hay cuatro formas; cada
// función que la tenga se confirma con su lea r8 (la función que lo arma) y su
// llamada a Request. En el exe de antes: 0x61F460 y 0x61F520 (un .elixir; la
// segunda, la de la gente), 0x61F900 (otra de la gente), 0x61F220 y 0x61F9C0
// (texturas) y 0x61F7C0 (datos de 0x10).
constexpr const char* kAskElixir =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83 EC 50 41 8B F0 8B EA 4C 8B F1 45 85 "
    "C0 79";
constexpr const char* kAskModel =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 50 41 8B F8 8B F2 48 8B E9 45 85 C0 79";
constexpr const char* kAskTexture = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 41 8B D8 8B FA 48 8B F1 45 85 C0 79";
constexpr const char* kAskSmall = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 40 41 8B D8 8B FA 48 8B F1 45 85 C0 79";
struct AskShape {
  const char* pattern;
  size_t onLoad, call, value;  // el lea r8 de la función que lo arma, la llamada a Request y el número en los datos
};
constexpr AskShape kAskShapes[] = {
    {kAskElixir, 0x77, 0xA0, 0x1C}, {kAskModel, 0x6A, 0x97, 0x1C}, {kAskTexture, 0x3D, 0x5A, 4}, {kAskSmall, 0x46, 0x5E, 8}};
// El modelo de cada persona: Request con la función 0x636220 y datos de 0x20 que
// arma 0x634FD0(datos, a, b) (+0x14 = a, +0x18 = b). Se reconoce por 0x622470,
// que pide con esa misma función y datos de 0x635030 (lo mismo con a = 0 y
// b = 0x1234), y se confirma que las dos leen el mismo byte del juego.
constexpr const char* kAskWithMaker =
    "48 89 5C 24 08 57 48 83 EC 50 48 8B F9 8B DA 48 8D 4C 24 30 E8 ?? ?? ?? ?? 4C 8D 4C 24 30 C7 44 24 20 20 00 00 00 "
    "4C 8D 05 ?? ?? ?? ?? 8B D3 48 8B CF E8";
constexpr size_t kAskWithMakerMake = 0x15, kAskWithMakerOnLoad = 0x29, kAskWithMakerCall = 0x32;
constexpr const char* kMakeDefault =
    "48 89 5C 24 08 57 48 83 EC 20 48 8B F9 E8 ?? ?? ?? ?? 8B D8 E8 ?? ?? ?? ?? C6 07 00 33 D2 48 8B 0D ?? ?? ?? ?? E8 "
    "?? ?? ?? ?? 48 89 47 08 48 8B C7 0F B6 15 ?? ?? ?? ?? 89 5F 14 48 8B 5C 24 30 88 57 10 C6 47 11 0C C7 47 18 34 12 "
    "00 00";
constexpr const char* kMakeModelData =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 41 8B F0 8B DA 48 8B F9 E8 ?? ?? ?? ?? C6 07 00 33 D2 48 8B 0D ?? ?? "
    "?? ?? E8 ?? ?? ?? ?? 48 89 47 08 0F B6 05 ?? ?? ?? ?? 88 47 10 48 8B C7 89 5F 14 48 8B 5C 24 30 89 77 18";
constexpr size_t kMakeFlag = 0x34;  // en las dos: el byte [0x1237AD0] que va en +0x10
constexpr size_t kModelDataSize = 0x20, kModelA = 0x14, kModelB = 0x18;
constexpr int kMaxAsks = 16, kMaxAreaPeople = 48, kMaxAreas = 1024;
constexpr int kPrefetchQueue = 0;
constexpr const wchar_t* kPeopleFile = L"SophieFixes-gente.txt";
constexpr size_t kLists[] = {0x10, 0x38, 0x68};  // gente, objetos, enemigos (vectores)
constexpr size_t kOff = 0xA9, kActive = 0xAB, kDone = 0x117;
constexpr size_t kPollSlot = 0x18 / sizeof(void*), kArrived = 0x60 / sizeof(void*), kFinish = 0x58 / sizeof(void*);
constexpr double kGiveUpMs = 3000;  // si alguno no llega, a los 3 s salen los demás
constexpr double kCoveredMs = 100;  // desde que se abre el mapa o empieza a aclararse (0.3 s): la imagen sigue muy oscura. Al cargar partida en el Atelier, Plachta llegó a los 75
constexpr double kFrameMs = 2;      // los sondeos de un cuadro pasan todos en menos de esto

struct FadeMode {
  float from[4], to[4];  // RGBA
};

using ChangeMapFn = bool (*)(void* field, void* where);
using FadeFn = void (*)(void* contrast, int mode, float seconds);
using PollFn = bool (*)(uint8_t* character, float dt);
using ArrivedFn = bool (*)(uint8_t* character);
using FinishFn = void (*)(uint8_t* character, bool noFade);
using SleepFn = void (*)(const void* until);

uint8_t* g_change = nullptr;
uint8_t* g_fade = nullptr;
uint8_t* g_poll = nullptr;
const FadeMode* g_modes = nullptr;
uint8_t** g_characters = nullptr;  // el juego lo deja en cero al destruirlos
ChangeMapFn g_origChange = nullptr;
FadeFn g_origFade = nullptr;
PollFn g_origPoll = nullptr;
uint8_t* g_sleep = nullptr;
SleepFn g_origSleep = nullptr;
const void* g_waits[kWaits] = {};  // a dónde regresa _Thrd_sleep en cada espera de carga
std::atomic<bool> g_on{false};
LogFn g_log = nullptr;

double NowMs() {
  LARGE_INTEGER t, f;
  QueryPerformanceCounter(&t);
  QueryPerformanceFrequency(&f);
  return static_cast<double>(t.QuadPart) * 1000 / static_cast<double>(f.QuadPart);
}

template <class F>
void ForEach(uint8_t* characters, F&& f) {
  for (size_t list : kLists) {
    auto* const items = reinterpret_cast<uint8_t***>(characters + list);
    for (ptrdiff_t i = 0; i < items[1] - items[0]; ++i)
      if (uint8_t* character = items[0][i]) f(character);
  }
}

void** Vt(uint8_t* character) { return *reinterpret_cast<void***>(character); }
// Los que pasan por el sondeo de siempre: a ellos les pregunta el juego si ya llegaron.
bool Polled(uint8_t* character) { return Vt(character)[kPollSlot] == g_poll; }
bool Arrived(uint8_t* character) { return reinterpret_cast<ArrivedFn>(Vt(character)[kArrived])(character); }

struct Tally {
  int total = 0, pending = 0;
};

Tally Count() {
  Tally t;
  if (uint8_t* characters = *g_characters)
    ForEach(characters, [&](uint8_t* c) {
      ++t.total;
      t.pending += !c[kDone];
    });
  return t;
}

const char* Then() {
  return g_on.load(std::memory_order_relaxed) ? " y van a salir juntos" : " y van a salir uno por uno";
}

// --- La carga de archivos: medirla y repartirla -----------------------------

using RequestFn = void* (*)(const char* name, int queue, void* onLoad, void* data, int size);
using PushFn = uint64_t (*)(uint8_t* queue, uint8_t* item);
using ReadFn = uint64_t (*)(void* reader, const char* name, uint8_t* file, uint8_t* item, void* sync);
using SetStateFn = int (*)(uint8_t* file, int state);
using WaitFn = uint64_t (*)(uint8_t* file);
using FindFileFn = uint8_t* (*)(const char* key);
using ReleaseFileFn = int (*)(uint8_t* file);
using AskFn = void* (*)(const char* name, int queue, int value);
using MakeDataFn = void* (*)(void* data, int a, int b);

uint8_t *g_request = nullptr, *g_push = nullptr, *g_read = nullptr, *g_setState = nullptr, *g_wait = nullptr;
uint8_t* g_queues = nullptr;  // las tres filas, 0x30 bytes cada una
void* g_generic = nullptr;     // nullptr = no se reconoció: se mide pero no se reparte
RequestFn g_origRequest = nullptr;
PushFn g_origPush = nullptr;
ReadFn g_origRead = nullptr;
SetStateFn g_origSetState = nullptr;
WaitFn g_origWait = nullptr;
FindFileFn g_findFile = nullptr;  // nullptr = no se reconoció: no se guarda nada
ReleaseFileFn g_releaseFile = nullptr;
struct Ask {
  const void* onLoad;
  AskFn fn;         // nullptr = se pide con Request y datos de `make`
  size_t value;     // dónde va el número en los datos
  MakeDataFn make;  // solo el modelo: arma los datos con dos números (+0x14 y +0x18)
};
Ask g_asks[kMaxAsks];
int g_askCount = 0;  // 0 = no se reconoció cómo pide la gente: no se pide de antemano
thread_local bool tl_asking = false;  // el plugin pidiendo de antemano: no se reparte ni se apunta
std::atomic<DWORD> g_mainThread{0};
bool g_inChange = false;  // el hilo principal está dentro del cambio de mapa
// El plugin pidió a la gente en la fila 0 antes del cambio: hasta que acabe, el mapa
// se queda en la 1 como en el juego y, si la 1 está ocupada, usa la 2.
std::atomic<bool> g_peopleAhead{false};

const Ask* AskFor(const void* onLoad) {
  for (int i = 0; i < g_askCount; ++i)
    if (g_asks[i].onLoad == onLoad) return &g_asks[i];
  return nullptr;
}
bool g_loadHooks = false;

// Un archivo que se metió a una fila mientras se medía.
struct Load {
  const uint8_t* item;
  const uint8_t* file;
  int queue;
  bool generic, failed;
  double push, start, read, done;  // ms; 0 = todavía no
  char name[44];                   // el final de la ruta
  char key[128];                   // el nombre en la tabla del juego ("" si no cupo)
};
constexpr size_t kMaxLoads = 1024;
SRWLOCK g_loadsLock = SRWLOCK_INIT;
Load g_loads[kMaxLoads];
size_t g_loadCount = 0;
std::atomic<bool> g_recording{false};
std::atomic<double> g_spreadUntil{0};  // hasta cuándo la fila 0 ayuda a la 1
std::atomic<int> g_moved{0};
std::atomic<int> g_movedTwo{0};  // de la 1 a la 2, mientras la gente va en la 0
thread_local int tl_load = -1;  // la carga que está leyendo y armando este hilo
thread_local const uint8_t* tl_file = nullptr;

void Tail(char* to, size_t size, const char* from, size_t max) {
  const size_t n = strnlen(from, max), k = n < size ? n : size - 1;
  std::memcpy(to, from + n - k, k);
  to[k] = 0;
}

int Pending(int queue) {
  return *reinterpret_cast<volatile int*>(g_queues + queue * kQueueSize + kQueuePending);
}

void CopyKey(char* to, size_t size, const uint8_t* file) {
  const uint8_t* s = file + kFileKey;
  const size_t len = *reinterpret_cast<const size_t*>(s + 0x10), cap = *reinterpret_cast<const size_t*>(s + 0x18);
  const char* text = cap >= 16 ? *reinterpret_cast<const char* const*>(s) : reinterpret_cast<const char*>(s);
  if (!text || len >= size) {
    to[0] = 0;
    return;
  }
  std::memcpy(to, text, len);
  to[len] = 0;
}

int StateOf(const uint8_t* file) { return *reinterpret_cast<const volatile int*>(file + kFileState); }

// Los archivos de la gente con los que se quedó el plugin (cada uno con una
// referencia suya). Ponerlos y quitarlos, solo el hilo principal; HkRequest solo
// apunta cuándo los volvió a pedir el juego.
struct Held {
  uint8_t* file;
  double used;
  int window;  // la carga en que se pidió de antemano (0 = se guardó al cerrar una carga)
};
// Lo pedido antes del cambio puede pasarse un rato de kMaxHeld (hasta que llegue algo que soltar).
Held g_held[kMaxHeld + kMaxAreaPeople];
std::atomic<int> g_heldCount{0};
SRWLOCK g_heldLock = SRWLOCK_INIT;
std::atomic<bool> g_dropHeld{false};  // se apagó el arreglo: soltarlos en el hilo principal
std::atomic<int> g_hits{0};           // en esta carga, cuántos pidió el juego que ya estaban guardados
std::atomic<int> g_early{0};          // y cuántos de los que el plugin pidió al empezar
std::atomic<int> g_windowSerial{0};

// 0 = no es del plugin; 1 = guardado de antes; 2 = pedido de antemano en esta carga.
int TouchHeld(const void* file) {
  const double now = NowMs();
  int found = 0;
  AcquireSRWLockExclusive(&g_heldLock);
  for (int i = 0, n = g_heldCount.load(std::memory_order_relaxed); i < n; ++i)
    if (g_held[i].file == file) {
      g_held[i].used = now;
      found = g_held[i].window && g_held[i].window == g_windowSerial.load(std::memory_order_relaxed) ? 2 : 1;
      break;
    }
  ReleaseSRWLockExclusive(&g_heldLock);
  return found;
}

void BeforeGameAsk(const char* name, int queue, const void* onLoad, const void* data);

void* HkRequest(const char* name, int queue, void* onLoad, void* data, int size) {
  const bool ours = tl_asking;
  if (!ours && GetCurrentThreadId() == g_mainThread.load(std::memory_order_relaxed) && g_inChange)
    BeforeGameAsk(name, queue, onLoad, data);
  if (!ours && queue == 1) {
    if (g_peopleAhead.load(std::memory_order_relaxed)) {
      if (Pending(2) < Pending(1)) {
        queue = 2;
        g_movedTwo.fetch_add(1, std::memory_order_relaxed);
      }
    } else if (NowMs() < g_spreadUntil.load(std::memory_order_relaxed) && Pending(0) <= Pending(1)) {
      queue = 0;
      g_moved.fetch_add(1, std::memory_order_relaxed);
    }
  }
  void* const file = g_origRequest(name, queue, onLoad, data, size);
  if (!ours && file && g_heldCount.load(std::memory_order_relaxed)) {
    const int held = TouchHeld(file);
    if (held && g_recording.load(std::memory_order_relaxed)) (held == 2 ? g_early : g_hits).fetch_add(1);
  }
  return file;
}

// La llama Request con su candado puesto: el hilo de la fila todavía no puede sacar la cosa.
uint64_t HkPush(uint8_t* queue, uint8_t* item) {
  const uint64_t ok = g_origPush(queue, item);
  if ((ok & 0xFF) && g_recording.load(std::memory_order_relaxed)) {
    const double now = NowMs();
    AcquireSRWLockExclusive(&g_loadsLock);
    if (g_loadCount < kMaxLoads) {
      Load& l = g_loads[g_loadCount++];
      l = Load{};
      l.item = item;
      l.file = *reinterpret_cast<uint8_t* const*>(item + kItemFile);
      l.generic = g_generic && *reinterpret_cast<void* const*>(item + kItemOnLoad) == g_generic;
      l.queue = static_cast<int>((queue - g_queues) / static_cast<ptrdiff_t>(kQueueSize));
      l.push = now;
      Tail(l.name, sizeof l.name, reinterpret_cast<const char*>(item + kItemName), kItemNameSize);
      CopyKey(l.key, sizeof l.key, l.file);  // Request ya le puso nombre y todavía tiene su candado
    }
    ReleaseSRWLockExclusive(&g_loadsLock);
  }
  return ok;
}

uint64_t HkRead(void* reader, const char* name, uint8_t* file, uint8_t* item, void* sync) {
  int at = -1;
  double start = 0;
  if (g_recording.load(std::memory_order_relaxed)) {
    start = NowMs();
    AcquireSRWLockExclusive(&g_loadsLock);
    for (size_t i = g_loadCount; i-- > 0;)
      if (g_loads[i].item == item && !g_loads[i].start) {
        g_loads[i].start = start;
        at = static_cast<int>(i);
        break;
      }
    ReleaseSRWLockExclusive(&g_loadsLock);
  }
  tl_load = at;
  tl_file = file;
  const uint64_t ok = g_origRead(reader, name, file, item, sync);
  if (at >= 0) {
    const double read = NowMs();
    AcquireSRWLockExclusive(&g_loadsLock);
    if (static_cast<size_t>(at) < g_loadCount && g_loads[at].item == item && g_loads[at].start == start)
      g_loads[at].read = read;
    ReleaseSRWLockExclusive(&g_loadsLock);
  }
  return ok;
}

// La llaman muchos hilos y muchas partes; solo cuenta el hilo de una fila al acabar su archivo.
int HkSetState(uint8_t* file, int state) {
  const int old = g_origSetState(file, state);
  // Al armar, el juego puede cambiar el estado de otros archivos; solo cuenta el suyo.
  if (tl_load >= 0 && file == tl_file && (state == kStateDone || state == kStateFailed)) {
    const int at = tl_load;
    tl_load = -1;
    const double now = NowMs();
    AcquireSRWLockExclusive(&g_loadsLock);
    if (static_cast<size_t>(at) < g_loadCount && g_loads[at].file == file && !g_loads[at].done) {
      g_loads[at].done = now;
      g_loads[at].failed = state == kStateFailed;
    }
    ReleaseSRWLockExclusive(&g_loadsLock);
  }
  return old;
}

void NameOf(const uint8_t* file, char* to, size_t size) {
  const char* found = "(pedido antes de empezar a medir)";
  AcquireSRWLockShared(&g_loadsLock);
  for (size_t i = g_loadCount; i-- > 0;)
    if (g_loads[i].file == file) {
      found = g_loads[i].name;
      break;
    }
  Tail(to, size, found, size);
  ReleaseSRWLockShared(&g_loadsLock);
}

// Una carga: desde que empieza el cambio de mapa (o desde que se destapa la
// pantalla al acabar una escena) hasta que la gente que faltaba tiene todo. Solo
// el hilo principal la toca.
constexpr int kMaxPending = 128;
struct Window {
  bool open = false, map = false;
  double opened = 0;            // cuándo empezó la carga
  double ready = 0, mapMs = 0;  // ready: mapa listo o fundido; desde ahí se cuenta a la gente
  int waits = 0;
  double waitMs = 0, longestWait = 0;
  char longestName[44] = {};
  uint8_t* characters = nullptr;
  int pending = 0, left = 0;
  uint8_t* who[kMaxPending] = {};
  double at[kMaxPending] = {};  // cuándo tuvo todo; 0 = todavía no
  int frames = 0;
  double lastTick = 0, longestFrame = 0;
  int mapId = -1;          // el mapa al que se va (solo en un cambio de mapa)
  char area[48] = {};      // su nombre: el de la lista o, mejor, el primer Field/<nombre>/<nombre>... que pide
  bool namedByGame = false;
  int asked = 0, wereHeld = 0;  // lo que el plugin pidió al empezar, y de eso cuánto ya estaba guardado
  int otherWay = 0;        // archivos de la gente pedidos con una función que no se reconoce
  const void* otherOnLoad = nullptr;
};
Window g_win;

bool IsPersonFile(const char* key) {
  return strstr(key, "_MODEL") || strstr(key, "_MOTION") || strstr(key, "_FACIAL");
}

// Suelta el que el juego lleva más tiempo sin pedir, si ya acabó de cargar.
bool DropOldest() {
  uint8_t* file = nullptr;
  AcquireSRWLockExclusive(&g_heldLock);
  int n = g_heldCount.load(std::memory_order_relaxed), oldest = -1;
  for (int i = 0; i < n; ++i) {
    const int state = StateOf(g_held[i].file);
    if ((state == kStateDone || state == kStateFailed) && (oldest < 0 || g_held[i].used < g_held[oldest].used))
      oldest = i;
  }
  if (oldest >= 0) {
    file = g_held[oldest].file;
    g_held[oldest] = g_held[--n];
    g_heldCount.store(n, std::memory_order_relaxed);
  }
  ReleaseSRWLockExclusive(&g_heldLock);
  if (file) g_releaseFile(file);
  return file != nullptr;
}

void DropAll() {
  while (g_heldCount.load(std::memory_order_relaxed) && DropOldest()) {}
  if (!g_heldCount.load(std::memory_order_relaxed)) g_dropHeld = false;  // si alguno seguía cargando, otra vez luego
}

// Al cerrar una carga: una referencia más a cada archivo de la gente que llegó
// después del mapa (o que no había llegado). Regresa cuántos guardó.
int HoldLate() {
  static char keys[64][sizeof Load::key];
  int nKeys = 0;
  AcquireSRWLockShared(&g_loadsLock);
  for (size_t i = 0; i < g_loadCount && nKeys < 64; ++i) {
    const Load& l = g_loads[i];
    if (l.failed || (l.done && l.done <= g_win.ready) || !l.key[0] || !IsPersonFile(l.key)) continue;
    bool seen = false;
    for (int k = 0; k < nKeys && !seen; ++k) seen = !strcmp(keys[k], l.key);
    if (!seen) strcpy_s(keys[nKeys++], l.key);
  }
  ReleaseSRWLockShared(&g_loadsLock);
  int added = 0;
  for (int k = 0; k < nKeys; ++k) {
    uint8_t* file = g_findFile(keys[k]);  // si sigue en la tabla, con una referencia para el plugin
    if (!file) continue;
    bool keep = !TouchHeld(file);  // si ya lo tenía, sobra esta referencia
    if (keep && g_heldCount.load(std::memory_order_relaxed) >= kMaxHeld) keep = DropOldest();
    if (!keep) {
      g_releaseFile(file);  // alguien más lo tiene: no llega a cero
      continue;
    }
    AcquireSRWLockExclusive(&g_heldLock);
    const int n = g_heldCount.load(std::memory_order_relaxed);
    g_held[n] = {file, NowMs(), 0};
    g_heldCount.store(n + 1, std::memory_order_relaxed);
    ReleaseSRWLockExclusive(&g_heldLock);
    ++added;
  }
  return added;
}

// --- La gente de cada mapa: apuntarla y pedirla al empezar la siguiente vez ----
struct PersonAsk {
  const void* onLoad;
  int value, value2;  // value2: solo el modelo (el segundo número de sus datos)
  std::string name;
  bool operator==(const PersonAsk& o) const {
    return onLoad == o.onLoad && value == o.value && value2 == o.value2 && name == o.name;
  }
};
struct AreaPeople {
  int map;
  std::string name;
  std::vector<PersonAsk> asks;
};
std::vector<AreaPeople> g_areas;     // solo el hilo principal (e Install, antes de enganchar)
std::vector<PersonAsk> g_winPeople;  // lo que pidió la gente en este cambio de mapa
std::wstring g_peoplePath;
bool g_peopleWriteFailed = false;

AreaPeople* FindArea(int map) {
  for (AreaPeople& a : g_areas)
    if (a.map == map) return &a;
  return nullptr;
}

// Field/T01_TOWN_15/T01_TOWN_15...: la carpeta es el nombre si el archivo empieza igual.
bool AreaOf(const char* name, char* to, size_t size) {
  const char* from = strstr(name, "Field/");
  if (!from) return false;
  from += 6;
  const char* slash = strchr(from, '/');
  const size_t n = slash ? static_cast<size_t>(slash - from) : 0;
  if (!n || n >= size || strncmp(slash + 1, from, n) != 0) return false;
  std::memcpy(to, from, n);
  to[n] = 0;
  return true;
}

// Antes de que empiece el cambio de mapa: pide lo que pidió la gente de ese mapa la
// vez pasada, cada archivo con una referencia para el plugin (como lo guardado).
void Prefetch() {
  const AreaPeople* area = FindArea(g_win.mapId);
  if (!area || area->asks.empty()) return;
  const int serial = g_windowSerial.load(std::memory_order_relaxed);
  snprintf(g_win.area, sizeof g_win.area, "%s", area->name.c_str());
  tl_asking = true;
  for (const PersonAsk& p : area->asks) {
    // Se revisa antes de pedir: un archivo recién pedido nunca se suelta (llegaría a cero en la fila).
    if (g_heldCount.load(std::memory_order_relaxed) >= kMaxHeld + kMaxAreaPeople) break;
    const Ask* ask = AskFor(p.onLoad);
    if (!ask) continue;
    uint8_t* file;
    if (ask->make) {
      alignas(16) uint8_t data[kModelDataSize] = {};
      ask->make(data, p.value, p.value2);
      file = static_cast<uint8_t*>(reinterpret_cast<RequestFn>(g_request)(
          p.name.c_str(), kPrefetchQueue, const_cast<void*>(ask->onLoad), data, static_cast<int>(sizeof data)));
    } else {
      file = static_cast<uint8_t*>(ask->fn(p.name.c_str(), kPrefetchQueue, p.value));
    }
    if (!file) continue;
    ++g_win.asked;
    if (TouchHeld(file)) {
      ++g_win.wereHeld;
      g_releaseFile(file);  // ya tenía una: sobra la que dio el pedido
      continue;
    }
    if (g_heldCount.load(std::memory_order_relaxed) >= kMaxHeld) DropOldest();
    AcquireSRWLockExclusive(&g_heldLock);
    const int n = g_heldCount.load(std::memory_order_relaxed);
    g_held[n] = {file, NowMs(), serial};
    g_heldCount.store(n + 1, std::memory_order_relaxed);
    ReleaseSRWLockExclusive(&g_heldLock);
  }
  tl_asking = false;
  if (g_win.asked > g_win.wereHeld) g_peopleAhead = true;
}

// Cada pedido del juego dentro del cambio de mapa, antes de que llegue a Request.
void BeforeGameAsk(const char* name, int, const void* onLoad, const void* data) {
  if (!g_on.load(std::memory_order_relaxed) || !g_win.open || !g_win.map || g_win.mapId < 0 || !g_askCount) return;
  if (!g_win.namedByGame) g_win.namedByGame = AreaOf(name, g_win.area, sizeof g_win.area);
  if (!IsPersonFile(name)) return;
  const Ask* ask = AskFor(onLoad);
  if (!ask || !data) {
    if (!g_win.otherWay++) g_win.otherOnLoad = onLoad;
    return;
  }
  if (g_winPeople.size() >= kMaxAreaPeople) return;
  for (const PersonAsk& p : g_winPeople)
    if (p.name == name) return;
  int value = 0, value2 = 0;
  std::memcpy(&value, static_cast<const uint8_t*>(data) + ask->value, sizeof value);
  if (ask->make) std::memcpy(&value2, static_cast<const uint8_t*>(data) + kModelB, sizeof value2);
  g_winPeople.push_back({onLoad, value, value2, name});
}

uintptr_t ExeBase() { return reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)); }

// mapa \t nombre \t función que lo arma (desde el inicio del exe, en hex) \t número (el modelo: a/b) \t archivo
void SavePeople() {
  if (g_peoplePath.empty()) return;
  std::string text;
  char line[400], number[32];
  for (const AreaPeople& a : g_areas)
    for (const PersonAsk& p : a.asks) {
      const Ask* ask = AskFor(p.onLoad);
      if (ask && ask->make)
        snprintf(number, sizeof number, "%d/%d", p.value, p.value2);
      else
        snprintf(number, sizeof number, "%d", p.value);
      snprintf(line, sizeof line, "%d\t%s\t%llx\t%s\t%s\n", a.map, a.name.c_str(),
               static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(p.onLoad) - ExeBase()), number,
               p.name.c_str());
      text += line;
    }
  const std::wstring tmp = g_peoplePath + L".tmp";
  HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  bool ok = h != INVALID_HANDLE_VALUE;
  DWORD error = ok ? 0 : GetLastError();
  if (ok) {
    DWORD wrote = 0;
    ok = WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &wrote, nullptr) && wrote == text.size();
    CloseHandle(h);
    ok = ok && MoveFileExW(tmp.c_str(), g_peoplePath.c_str(), MOVEFILE_REPLACE_EXISTING);
    if (!ok) {
      error = GetLastError();
      DeleteFileW(tmp.c_str());
    }
  }
  if (!ok && !g_peopleWriteFailed && g_log)
    g_log("Fixes: no se pudo escribir SophieFixes-gente.txt en la carpeta del juego (error %lu); lo que pide la gente "
          "de cada mapa se recuerda solo mientras el juego siga abierto",
          error);
  g_peopleWriteFailed |= !ok;
}

// La gente de este cambio de mapa queda como la de su mapa. Regresa cuántos apuntó (-1 = igual que antes).
int Remember() {
  if (g_winPeople.empty()) return -1;
  AreaPeople* a = FindArea(g_win.mapId);
  if (a && a->asks == g_winPeople && a->name == g_win.area) return -1;
  if (!a) {
    if (g_areas.size() >= kMaxAreas) return -1;
    g_areas.push_back({g_win.mapId, {}, {}});
    a = &g_areas.back();
  }
  a->name = g_win.area;
  a->asks = g_winPeople;
  SavePeople();
  return static_cast<int>(a->asks.size());
}

void LoadPeople(const wchar_t* gameDir) {
  if (!gameDir || !*gameDir) return;
  g_peoplePath = std::wstring(gameDir) + kPeopleFile;
  HANDLE h = CreateFileW(g_peoplePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return;
  std::string text;
  LARGE_INTEGER size{};
  if (GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart < (1 << 22)) {
    text.resize(static_cast<size_t>(size.QuadPart));
    DWORD got = 0;
    if (!ReadFile(h, text.data(), static_cast<DWORD>(text.size()), &got, nullptr)) got = 0;
    text.resize(got);
  }
  CloseHandle(h);
  for (size_t at = 0; at < text.size();) {
    size_t end = text.find('\n', at);
    if (end == std::string::npos) end = text.size();
    std::string line = text.substr(at, end - at);
    at = end + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    size_t tab[4], from = 0;
    bool ok = true;
    for (size_t& t : tab) {
      t = ok ? line.find('\t', from) : std::string::npos;
      ok = t != std::string::npos;
      from = t + 1;
    }
    if (!ok) continue;
    char* numberEnd = nullptr;
    const long map = strtol(line.c_str(), &numberEnd, 10);
    const std::string name = line.substr(tab[0] + 1, tab[1] - tab[0] - 1), file = line.substr(tab[3] + 1);
    const unsigned long long rva = strtoull(line.c_str() + tab[1] + 1, nullptr, 16);
    const std::string number = line.substr(tab[2] + 1, tab[3] - tab[2] - 1);
    const size_t slash = number.find('/');
    const int value = atoi(number.c_str()), value2 = slash == std::string::npos ? 0 : atoi(number.c_str() + slash + 1);
    const void* onLoad = reinterpret_cast<const void*>(ExeBase() + static_cast<uintptr_t>(rva));
    const Ask* ask = AskFor(onLoad);
    if (numberEnd != line.c_str() + tab[0] || map < 0 || map > 0xFFFF || name.size() >= sizeof Window::area ||
        file.empty() || file.size() >= 128 || !ask || (ask->make != nullptr) != (slash != std::string::npos) ||
        !IsPersonFile(file.c_str()))
      continue;
    AreaPeople* a = FindArea(static_cast<int>(map));
    if (!a) {
      if (g_areas.size() >= kMaxAreas) continue;
      g_areas.push_back({static_cast<int>(map), name, {}});
      a = &g_areas.back();
    }
    const PersonAsk p{onLoad, value, value2, file};
    bool repeated = false;
    for (const PersonAsk& q : a->asks) repeated |= q.name == p.name;
    if (!repeated && a->asks.size() < kMaxAreaPeople) a->asks.push_back(p);
  }
}

double MemoryMb() {
  PROCESS_MEMORY_COUNTERS_EX m{};
  m.cb = sizeof m;
  return K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof m)
             ? static_cast<double>(m.PrivateUsage) / (1024.0 * 1024.0)
             : 0;
}

void Summary(const char* cut, int held, int remembered) {
  if (g_win.map && g_loadHooks) {
    if (g_win.waits)
      g_log("Fixes: de esos %.0f ms, el mapa estuvo %.0f ms esperando %d archivo%s (el que más, %.0f ms: %s)",
            g_win.mapMs, g_win.waitMs, g_win.waits, g_win.waits == 1 ? "" : "s", g_win.longestWait, g_win.longestName);
    else
      g_log("Fixes: en esos %.0f ms, el mapa no esperó ningún archivo", g_win.mapMs);
  }
  if (g_loadHooks) {
    struct Queue {
      int n = 0;
      double work = 0;
    } q[3];
    int loading = 0, failed = 0, generic = 0;
    double genericWork = 0;
    Load slow[3] = {};
    AcquireSRWLockShared(&g_loadsLock);
    for (size_t i = 0; i < g_loadCount; ++i) {
      const Load& l = g_loads[i];
      if (l.queue < 0 || l.queue > 2) continue;
      ++q[l.queue].n;
      generic += l.generic;
      if (!l.start || !l.done) {
        ++loading;
        continue;
      }
      failed += l.failed;
      const double work = l.done - l.start;
      q[l.queue].work += work;
      if (l.generic) genericWork += work;
      for (int k = 0; k < 3; ++k)
        if (!slow[k].done || work > slow[k].done - slow[k].start) {
          for (int j = 2; j > k; --j) slow[j] = slow[j - 1];
          slow[k] = l;
          break;
        }
    }
    // Lo que llegó (o seguía cargando) después de que el mapa quedó listo, en orden de llegada.
    struct Late {
      double push, done;  // done < 0: no llegó
      char name[44];
    };
    static Late late[kMaxLoads];  // solo el hilo principal
    int nLate = 0;
    for (size_t i = 0; i < g_loadCount; ++i) {
      const Load& l = g_loads[i];
      if (l.done && l.done <= g_win.ready) continue;
      Late& x = late[nLate++];
      x.push = l.push - g_win.opened;
      x.done = l.done ? l.done - g_win.opened : -1;
      const char* slash = strrchr(l.name, '/');
      Tail(x.name, sizeof x.name, slash ? slash + 1 : l.name, sizeof l.name);
    }
    std::sort(late, late + nLate, [](const Late& x, const Late& y) {
      return (x.done < 0) != (y.done < 0) ? y.done < 0 : x.done < y.done;
    });
    ReleaseSRWLockShared(&g_loadsLock);
    if (nLate) {
      char list[1400] = {};
      size_t used = 0;
      for (int i = 0; i < nLate && used + 80 < sizeof list; ++i)
        used += static_cast<size_t>(
            late[i].done >= 0
                ? snprintf(list + used, sizeof list - used, "%s%s %.0f/%.0f", i ? ", " : "", late[i].name, late[i].push,
                           late[i].done)
                : snprintf(list + used, sizeof list - used, "%s%s %.0f/sin llegar", i ? ", " : "", late[i].name,
                           late[i].push));
      g_log("Fixes: %s a los %.0f ms de empezar; después llegaron (pedido/listo, en ms desde que empezó): %s",
            g_win.map ? "el mapa quedó listo" : "la pantalla empezó a aclararse", g_win.ready - g_win.opened, list);
    }
    if (q[0].n + q[1].n + q[2].n)
      g_log("Fixes: archivos: fila 1: %d (%.0f ms de trabajo), fila 0: %d (%.0f ms), fila 2: %d (%.0f ms); %d se "
            "pasaron de la 1 a la 0 y %d a la 2 (de todos, %d texturas de %.0f ms en total); %d fallaron; %d seguían "
            "cargando",
            q[1].n, q[1].work, q[0].n, q[0].work, q[2].n, q[2].work, g_moved.load(), g_movedTwo.load(), generic,
            genericWork, failed, loading);
    for (const Load& l : slow)
      if (l.done)
        g_log("Fixes: de los más lentos: %s, %.0f ms (fila %d%s; esperó su turno %.0f ms, abrirlo %.0f, leerlo y "
              "armarlo %.0f)",
              l.name, l.done - l.start, l.queue, l.generic ? ", textura" : "", l.start - l.push,
              l.read ? l.read - l.start : 0, l.read ? l.done - l.read : 0);
    if (held || g_hits.load() || g_early.load() || g_win.asked)
      g_log("Fixes: mapa %d (%s): antes del cambio se pidieron %d archivos de su gente (%d ya estaban guardados); "
            "cuando la gente los pidió, %d ya estaban pedidos así y %d guardados de antes; se guardaron %d para la "
            "próxima (van %d de %d; el juego usa %.0f MB)",
            g_win.mapId, g_win.area[0] ? g_win.area : "?", g_win.asked, g_win.wereHeld, g_early.load(), g_hits.load(), held,
            g_heldCount.load(), kMaxHeld, MemoryMb());
    if (remembered >= 0)
      g_log("Fixes: mapa %d (%s): se apuntaron %d archivos de su gente para pedirlos antes del cambio la próxima vez",
            g_win.mapId, g_win.area[0] ? g_win.area : "?", remembered);
    if (g_win.otherWay)
      g_log("Fixes: mapa %d: %d archivos de la gente se pidieron con una función que no se reconoce (la que los arma "
            "está en exe+0x%llX); esos no se piden antes",
            g_win.mapId, g_win.otherWay,
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_win.otherOnLoad) - ExeBase()));
  }
  if (g_win.pending) {
    double t[kMaxPending];
    int n = 0;
    for (int i = 0; i < g_win.pending; ++i)
      if (g_win.at[i]) t[n++] = std::max(0.0, g_win.at[i] - g_win.ready);
    std::sort(t, t + n);
    char when[128] = {};
    if (n > 8) {
      snprintf(when, sizeof when, "entre +%.0f y +%.0f ms (la mitad a los +%.0f)", t[0], t[n - 1], t[n / 2]);
    } else {
      size_t used = 0;
      for (int i = 0; i < n; ++i)
        used += static_cast<size_t>(snprintf(when + used, sizeof when - used, "%s+%.0f", i ? ", " : "a los ", t[i]));
      snprintf(when + used, sizeof when - used, " ms");
    }
    if (n)
      g_log("Fixes: de los %d que faltaban, %d tuvieron todo %s %s; %d cuadros, el más largo de %.0f ms%s%s%s%s",
            g_win.pending, n, when, g_win.map ? "del mapa" : "del fundido", g_win.frames, g_win.longestFrame,
            g_win.pending > n ? "; a los demás no les llegó todo" : "", cut ? " (se dejó de medir: " : "",
            cut ? cut : "", cut ? ")" : "");
    else
      g_log("Fixes: de los %d que faltaban, a ninguno le llegó todo (se dejó de medir: %s)", g_win.pending,
            cut ? cut : "sin cuadros");
  }
}

void CloseWindow(const char* cut) {
  if (!g_win.open) return;
  g_win.open = false;
  g_spreadUntil = 0;
  g_recording = false;
  const bool on = g_on.load(std::memory_order_relaxed);
  const int held = on && g_findFile ? HoldLate() : 0;
  const int remembered = on && g_win.map && g_win.mapId >= 0 && g_askCount ? Remember() : -1;
  if (g_log) Summary(cut, held, remembered);
}

void OpenWindow(bool map) {
  CloseWindow("empezó otra carga");
  g_win = Window{};
  g_win.open = true;
  g_win.map = map;
  g_win.opened = g_win.ready = NowMs();
  g_moved = 0;
  g_movedTwo = 0;
  g_hits = 0;
  g_early = 0;
  g_windowSerial.fetch_add(1);
  g_winPeople.clear();
  if (!g_loadHooks) return;
  AcquireSRWLockExclusive(&g_loadsLock);
  g_loadCount = 0;
  ReleaseSRWLockExclusive(&g_loadsLock);
  g_recording = true;
  if (map && g_on.load(std::memory_order_relaxed)) g_spreadUntil = 1e300;
}

// Desde aquí se cuenta a la gente que falta.
void Watch(uint8_t* characters) {
  g_win.characters = characters;
  g_win.pending = 0;
  if (characters)
    ForEach(characters, [](uint8_t* c) {
      if (!c[kDone] && g_win.pending < kMaxPending) g_win.who[g_win.pending++] = c;
    });
}

// Una vez por cuadro, desde el primer sondeo: ¿quién ya tiene todo?
void Tick() {
  if (!g_win.open || !g_win.pending) return;
  const double now = NowMs();
  if (now - g_win.lastTick < kFrameMs) return;
  if (g_win.frames) g_win.longestFrame = std::max(g_win.longestFrame, now - g_win.lastTick);
  g_win.lastTick = now;
  ++g_win.frames;
  if (*g_characters != g_win.characters) return CloseWindow("se fue el mapa");
  int left = 0;
  ForEach(g_win.characters, [&](uint8_t* c) {
    for (int i = 0; i < g_win.pending; ++i)
      if (g_win.who[i] == c) {
        if (!g_win.at[i]) {
          if (c[kDone] || (Polled(c) && Arrived(c)))
            g_win.at[i] = now;
          else
            ++left;
        }
        break;
      }
  });
  g_win.left = left;
  if (!left) return CloseWindow(nullptr);
  if (now - g_win.ready >= kGiveUpMs) CloseWindow("pasaron 3 s");
}

uint64_t HkWait(uint8_t* file) {
  if (GetCurrentThreadId() != g_mainThread.load(std::memory_order_relaxed) || !g_inChange) return g_origWait(file);
  const double start = NowMs();
  const uint64_t r = g_origWait(file);
  const double ms = NowMs() - start;
  if (ms >= 0.05) {
    ++g_win.waits;
    g_win.waitMs += ms;
    if (ms > g_win.longestWait) {
      g_win.longestWait = ms;
      NameOf(file, g_win.longestName, sizeof g_win.longestName);
    }
  }
  return r;
}

// Solo el hilo principal: el cambio de mapa, los fundidos y los sondeos son suyos.
struct Gathering {
  uint8_t* characters = nullptr;  // nullptr = no se está juntando a nadie
  double start = 0, asked = 0;
};
Gathering g_gather;
// Los que se sueltan con la pantalla todavía negra: su sondeo de ese cuadro los termina sin desvanecido.
struct NoFade {
  uint8_t* characters = nullptr;
  int count = 0;
  uint8_t* who[kMaxPending] = {};
};
NoFade g_noFade;

void Gather() {
  g_gather = {*g_characters, NowMs(), -1e9};
  g_noFade.count = 0;
}

bool TakeNoFade(uint8_t* character) {
  if (!g_noFade.count) return false;
  if (*g_characters != g_noFade.characters) {
    g_noFade.count = 0;
    return false;
  }
  for (int i = 0; i < g_noFade.count; ++i)
    if (g_noFade.who[i] == character) {
      g_noFade.who[i] = g_noFade.who[--g_noFade.count];
      return true;
    }
  return false;
}

// ¿Sigue apagado quien ya llegó? Se pregunta a todos una vez por cuadro, en el
// primer sondeo de alguien sin terminar; si dicen que sí, se suelta a todos antes
// de que el juego sondee a ninguno más en ese cuadro.
bool StillGathering() {
  if (!g_gather.characters) return false;
  if (!g_on.load(std::memory_order_relaxed) || *g_characters != g_gather.characters) {
    g_gather.characters = nullptr;
    return false;
  }
  const double now = NowMs();
  if (now - g_gather.asked < kFrameMs) return true;
  g_gather.asked = now;
  int waiting = 0, ready = 0;
  ForEach(g_gather.characters, [&](uint8_t* c) {
    if (c[kDone] || !Polled(c)) return;
    if (Arrived(c))
      ++ready;
    else
      ++waiting;
  });
  const double ms = now - g_gather.start;
  if (waiting && ms < kGiveUpMs) return true;
  uint8_t* const characters = g_gather.characters;
  g_gather.characters = nullptr;
  g_noFade.count = 0;
  if (!waiting && ms < kCoveredMs) {
    g_noFade.characters = characters;
    ForEach(characters, [](uint8_t* c) {
      if (!c[kDone] && Polled(c) && g_noFade.count < kMaxPending) g_noFade.who[g_noFade.count++] = c;
    });
  }
  if (g_log) {
    if (waiting)
      g_log("Fixes: a los %.0f ms todavía faltaban %d; salen los %d que ya estaban y los demás como en el juego", ms,
            waiting, ready);
    else if (ready)
      g_log("Fixes: los %d que faltaban salen juntos, %.0f ms después%s", ready, ms,
            g_noFade.count ? ", sin desvanecido (la pantalla apenas se aclara)" : "");
  }
  return false;
}

bool HkPoll(uint8_t* character, float dt) {
  if (g_dropHeld.load(std::memory_order_relaxed)) DropAll();
  Tick();
  if (!character[kDone] && StillGathering()) {
    // Lo mismo que hace el juego con quien no ha llegado: la pregunta (que
    // también le avisa al hilo de carga) y apagado en este cuadro.
    Arrived(character);
    character[kOff] = 0;
    character[kActive] = 0;
    return true;
  }
  if (!character[kDone] && TakeNoFade(character) && Arrived(character)) {
    // Lo mismo que hace su sondeo al terminarlo, pero sin desvanecido.
    character[kOff] = 0;
    character[kActive] = 1;
    reinterpret_cast<FinishFn>(Vt(character)[kFinish])(character, true);
    if (!character[kActive]) return true;  // igual que el juego: terminarlo lo dejó apagado
  }
  return g_origPoll(character, dt);
}

bool HkChangeMap(void* field, void* where) {
  g_mainThread = GetCurrentThreadId();
  if (g_dropHeld.load(std::memory_order_relaxed)) DropAll();
  OpenWindow(true);
  const double start = NowMs();
  if (where) std::memcpy(&g_win.mapId, where, sizeof g_win.mapId);  // el juego lo lee igual, sin revisar
  if (g_on.load(std::memory_order_relaxed) && g_askCount && g_loadHooks) Prefetch();
  g_inChange = true;
  const bool ok = g_origChange(field, where);
  g_inChange = false;
  g_peopleAhead = false;
  const double end = NowMs();
  g_win.ready = end;
  g_win.mapMs = end - start;
  const Tally t = Count();
  g_gather.characters = nullptr;
  if (t.pending && g_on.load(std::memory_order_relaxed)) Gather();
  if (g_log && t.total)
    g_log("Fixes: mapa listo en %.0f ms; %d de %d personajes y objetos seguían cargando%s", end - start, t.pending,
          t.total, t.pending ? Then() : "");
  Watch(*g_characters);
  if (!g_win.pending)
    CloseWindow(nullptr);
  else if (g_spreadUntil.load(std::memory_order_relaxed) > end)
    g_spreadUntil = end + kGiveUpMs;
  return ok;
}

void HkFade(void* contrast, int mode, float seconds) {
  if (mode >= 0 && mode < kFadeModes && g_modes[mode].from[3] >= 1 && g_modes[mode].to[3] < 1) {
    const Tally t = Count();
    if (t.pending && g_on.load(std::memory_order_relaxed) && !g_gather.characters) Gather();
    if (g_log && t.pending)
      g_log("Fixes: antes de aclarar la pantalla, %d de %d personajes y objetos seguían cargando%s", t.pending,
            t.total, Then());
    if (t.pending && !g_win.open) {  // al acabar una escena; si viene de un cambio de mapa ya se está midiendo
      g_mainThread = GetCurrentThreadId();
      OpenWindow(false);
      Watch(*g_characters);
      if (!g_win.pending) CloseWindow(nullptr);
    }
  }
  g_origFade(contrast, mode, seconds);
}

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

// Un reloj fino por hilo (Windows 10 de 2018 en adelante).
struct FineTimer {
  HANDLE h = nullptr;
  bool tried = false;
  ~FineTimer() {
    if (h) CloseHandle(h);
  }
};
thread_local FineTimer tl_timer;

bool FineSleep() {
  if (!tl_timer.tried) {
    tl_timer.tried = true;
    tl_timer.h = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  }
  LARGE_INTEGER due;
  due.QuadPart = -1000;  // 0.1 ms, en unidades de 100 ns
  return tl_timer.h && SetWaitableTimer(tl_timer.h, &due, 0, nullptr, nullptr, FALSE) &&
         WaitForSingleObject(tl_timer.h, 100) == WAIT_OBJECT_0;
}

void HkSleep(const void* until) {
  if (g_on.load(std::memory_order_relaxed)) {
    const void* const from = _ReturnAddress();
    for (const void* w : g_waits)
      if (w == from) {
        if (FineSleep()) return;
        break;  // sin reloj fino: como el juego
      }
  }
  g_origSleep(until);
}

// Opcional: sin esto el arreglo funciona igual, pero no mide ni reparte.
bool FindLoads() {
  uint8_t* request = aob::FindUnique(kRequest);
  uint8_t* table = request ? aob::FindIn(request, 0x800, kQueueTable) : nullptr;
  uint8_t* read = aob::FindUnique(kRead);
  uint8_t* setState = aob::FindUnique(kSetState);
  uint8_t* done = aob::FindUnique(kThreadDone);
  uint8_t* wait = aob::FindUnique(kWait);
  if (!table || !read || !setState || !done || !wait || aob::Rel32(done + kThreadDoneCall + 1) != setState)
    return false;
  g_generic = aob::FindUnique(kGeneric);
  uint8_t* findFile = aob::FindUnique(kFindFile);
  uint8_t* releaseFile = aob::FindUnique(kReleaseFile);
  const uint8_t* lock = aob::Rel32(request + kRequestLock);
  if (findFile && releaseFile && aob::Rel32(findFile + kFindFileLock) == lock &&
      aob::Rel32(releaseFile + kReleaseFileLock) == lock) {
    g_findFile = reinterpret_cast<FindFileFn>(findFile);
    g_releaseFile = reinterpret_cast<ReleaseFileFn>(releaseFile);
  }
  g_askCount = 0;
  for (const AskShape& shape : kAskShapes)
    for (uint8_t* at : aob::FindAll(shape.pattern))
      if (g_askCount < kMaxAsks && at[shape.onLoad] == 0x4C && at[shape.onLoad + 1] == 0x8D &&
          at[shape.onLoad + 2] == 0x05 && at[shape.call] == 0xE8 && aob::Rel32(at + shape.call + 1) == request)
        g_asks[g_askCount++] = {aob::Rel32(at + shape.onLoad + 3), reinterpret_cast<AskFn>(at), shape.value, nullptr};
  if (uint8_t* with = aob::FindUnique(kAskWithMaker); with && g_askCount < kMaxAsks) {
    uint8_t* const twin = aob::Rel32(with + kAskWithMakerMake);
    uint8_t* const make = aob::FindUnique(kMakeModelData);
    if (make && aob::Rel32(with + kAskWithMakerCall + 1) == request && aob::FindIn(twin, 0x60, kMakeDefault) == twin &&
        aob::Rel32(twin + kMakeFlag) == aob::Rel32(make + kMakeFlag))
      g_asks[g_askCount++] = {aob::Rel32(with + kAskWithMakerOnLoad), nullptr, kModelA,
                              reinterpret_cast<MakeDataFn>(make)};
  }
  g_request = request;
  g_queues = aob::Rel32(table + kQueueTableAt);
  g_push = aob::Rel32(table + kPushAt);
  g_read = read;
  g_setState = setState;
  g_wait = wait;
  return true;
}

}  // namespace

bool Find() {
  uint8_t* change = aob::FindUnique(kChangeMap);
  uint8_t* fade = aob::FindUnique(kFade);
  uint8_t* table = fade ? aob::FindIn(fade, 0x60, kFadeTable) : nullptr;
  uint8_t* people = aob::FindUnique(kPeople);
  uint8_t* poll = aob::FindUnique(kPoll);
  if (!change || !table || !people || !poll || !aob::FindIn(people, 0x400, kEnemies) ||
      !aob::FindIn(people, 0x400, kObjects))
    return false;
  // Sin las tres esperas finas el mapa tardaría más en abrir: entonces no se pone.
  uint8_t* sleep = aob::FindUnique(kThreadSleep);
  const void* waits[kWaits] = {};
  size_t found = 0;
  for (uint8_t* w : aob::FindAll(kTenMicro))
    if (sleep && aob::Rel32(w + kTenMicroCall + 1) == sleep) {
      if (found < kWaits) waits[found] = w + kTenMicroCall + 5;
      ++found;
    }
  if (found != kWaits) return false;
  // Modos 2 y 3: a negro y de negro.
  const auto* modes = reinterpret_cast<const FadeMode*>(aob::Rel32(table + 3));
  if (modes[2].from[3] != 0 || modes[2].to[3] != 1 || modes[3].from[3] != 1 || modes[3].to[3] != 0) return false;
  g_change = change - 5;
  g_fade = fade - 6;
  g_poll = poll;
  g_modes = modes;
  g_characters = reinterpret_cast<uint8_t**>(aob::Rel32(change + kCharactersAt));
  g_sleep = sleep;
  for (size_t i = 0; i < kWaits; ++i) g_waits[i] = waits[i];
  FindLoads();
  return true;
}

bool Install(bool on, LogFn log, const wchar_t* gameDir) {
  if (!g_change) return false;
  g_log = log;
  g_on = on;
  if (g_askCount && g_findFile) LoadPeople(gameDir);  // antes de enganchar: luego solo la toca el hilo principal
  const struct {
    uint8_t* at;
    void* hook;
    void** original;
  } hooks[] = {
      {g_fade, reinterpret_cast<void*>(&HkFade), reinterpret_cast<void**>(&g_origFade)},
      {g_change, reinterpret_cast<void*>(&HkChangeMap), reinterpret_cast<void**>(&g_origChange)},
      {g_poll, reinterpret_cast<void*>(&HkPoll), reinterpret_cast<void**>(&g_origPoll)},
      {g_sleep, reinterpret_cast<void*>(&HkSleep), reinterpret_cast<void**>(&g_origSleep)},
  };
  bool ok = true;
  for (const auto& h : hooks) ok = ok && MH_CreateHook(h.at, h.hook, h.original) == MH_OK;
  for (const auto& h : hooks) ok = ok && MH_EnableHook(h.at) == MH_OK;
  if (!ok)
    for (const auto& h : hooks) MH_RemoveHook(h.at);
  if (ok && log) {
    HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (t)
      log("Fixes: las 3 esperas de carga revisan cada 0.1 ms en lugar de cada 15.6 ms");
    else
      log("Fixes: este Windows no tiene reloj fino; las esperas de carga quedan como en el juego (error %lu)",
          GetLastError());
    if (t) CloseHandle(t);
  }
  if (ok && g_request) {
    const struct {
      uint8_t* at;
      void* hook;
      void** original;
    } loads[] = {
        {g_request, reinterpret_cast<void*>(&HkRequest), reinterpret_cast<void**>(&g_origRequest)},
        {g_push, reinterpret_cast<void*>(&HkPush), reinterpret_cast<void**>(&g_origPush)},
        {g_read, reinterpret_cast<void*>(&HkRead), reinterpret_cast<void**>(&g_origRead)},
        {g_setState, reinterpret_cast<void*>(&HkSetState), reinterpret_cast<void**>(&g_origSetState)},
        {g_wait, reinterpret_cast<void*>(&HkWait), reinterpret_cast<void**>(&g_origWait)},
    };
    bool hooked = true;
    for (const auto& h : loads) hooked = hooked && MH_CreateHook(h.at, h.hook, h.original) == MH_OK;
    for (const auto& h : loads) hooked = hooked && MH_EnableHook(h.at) == MH_OK;
    if (!hooked)
      for (const auto& h : loads) MH_RemoveHook(h.at);
    g_loadHooks = hooked;
    if (!hooked) g_findFile = nullptr;  // sin medir no se sabe qué llegó tarde
    if (!g_findFile) g_askCount = 0;     // lo pedido de antemano se suelta como lo guardado
  }
  if (ok && log)
    log(!g_loadHooks ? "Fixes: no se reconoció la carga de archivos; no se mide y cada archivo va en su fila de siempre"
        : g_findFile ? "Fixes: cada carga queda medida en el log; con el arreglo prendido, mientras carga un mapa, la "
                       "fila de carga 0 le ayuda a la 1, modelos incluidos, y se guardan los archivos de la gente para "
                       "cuando regreses a la zona"
                     : "Fixes: cada carga queda medida en el log; con el arreglo prendido, mientras carga un mapa, la "
                       "fila de carga 0 le ayuda a la 1, modelos incluidos; no se reconoció cómo guardar archivos, así "
                       "que la gente se vuelve a cargar cada vez");
  if (ok && log && g_loadHooks)
    if (g_askCount)
      log("Fixes: la gente de cada mapa se pide antes del cambio de mapa, con lo que pidió la vez pasada (%zu mapas "
          "apuntados en SophieFixes-gente.txt; %d funciones para pedir reconocidas)",
          g_areas.size(), g_askCount);
    else
      log("Fixes: no se reconoció cómo pide el juego a la gente; se sigue pidiendo al final del cambio de mapa");
  return ok;
}

bool ChainRead(void* hook, void** game) {
  if (!g_loadHooks) return false;
  *game = reinterpret_cast<void*>(g_origRead);
  std::atomic_thread_fence(std::memory_order_seq_cst);
  g_origRead = reinterpret_cast<decltype(g_origRead)>(hook);
  return true;
}

void Enable(bool on) {
  g_on = on;
  if (!on) g_spreadUntil = 0;
  g_dropHeld = !on;  // los suelta el hilo principal en su siguiente sondeo o cambio de mapa
}

}  // namespace nopopin
