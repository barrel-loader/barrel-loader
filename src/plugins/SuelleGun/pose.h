// Mezcla de poses: el torso de apuntar sobre las piernas de caminar.
#pragma once

namespace sg::pose {

// Como las guarda el juego: un vector es un renglón (v' = v * M) y el lugar va
// en el último renglón.
struct Mat {
  float m[4][4];
};

constexpr int kMaxBones = 256;

// Los primeros huesos son los mismos en todos los trajes: 1 esqueleto, 2 cadera,
// 3 a 8 piernas, 9 y 10 columna, 23 y 24 dedos de los pies.
bool KnownSkeleton(const int* parent, int count);

struct Mix {
  float legs = 0;    // 0 = piernas de la pose de apuntar, 1 = las de caminar
  float legYaw = 0;  // hacia dónde dan los pasos, desde donde mira (radianes, + = su izquierda)
  float pitch = 0;   // + = apunta hacia arriba
};

// `local`: huesos de la pose de apuntar, cada uno en su papá; ahí queda la mezcla.
// `walk`: los de caminar, o null. La cadera nunca se aleja del pecho más de lo que
// se puede torcer; lo que falte para ir hacia `legYaw` lo giran los muslos. Regresa
// cómo se movió su pecho (en el modelo), para llevar con él lo que va en las manos.
Mat Apply(Mat* local, const Mat* walk, const int* parent, int count, const Mix& mix);

// Lleva cada hueso de `a` hacia el de `b` (0 = a, 1 = b).
void BlendAll(Mat* a, const Mat* b, int count, float t);

}  // namespace sg::pose
