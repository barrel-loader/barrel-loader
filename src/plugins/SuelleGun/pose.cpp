#include "pose.h"

#include <algorithm>
#include <cmath>

namespace sg::pose {
namespace {

constexpr int kSkeleton = 1, kHips = 2, kThighL = 3, kThighR = 4, kSpine = 9, kChest = 10;
// Lo más que se tuerce entre la cadera y el pecho, y lo más que giran los muslos
// por su cuenta (radianes).
constexpr float kTwist = 1.05f, kSplay = 0.8f;

struct Quat {
  float x, y, z, w;
};

Mat Mul(const Mat& a, const Mat& b) {
  Mat r;
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < 4; ++j)
      r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + a.m[i][3] * b.m[3][j];
  return r;
}

// Solo giro y lugar.
Mat Inverse(const Mat& a) {
  Mat r{};
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j) r.m[i][j] = a.m[j][i];
  for (int j = 0; j < 3; ++j)
    r.m[3][j] = -(a.m[3][0] * r.m[0][j] + a.m[3][1] * r.m[1][j] + a.m[3][2] * r.m[2][j]);
  r.m[3][3] = 1;
  return r;
}

Mat Turn(float yaw) {  // su frente (+z) hacia su izquierda (+x)
  const float c = std::cos(yaw), s = std::sin(yaw);
  return {{{c, 0, -s, 0}, {0, 1, 0, 0}, {s, 0, c, 0}, {0, 0, 0, 1}}};
}
Mat Lean(float pitch) {  // su frente (+z) hacia arriba (+y)
  const float c = std::cos(pitch), s = std::sin(pitch);
  return {{{1, 0, 0, 0}, {0, c, -s, 0}, {0, s, c, 0}, {0, 0, 0, 1}}};
}

// Hacia dónde ve un hueso del tronco: en todos sus trajes, su frente es su eje y.
float Front(const Mat& a) { return std::atan2(a.m[1][0], a.m[1][2]); }
float Wrap(float a) { return std::remainder(a, 6.2831853f); }

// El giro `r` con el lugar del renglón `at` de `p`, pasado por `parent`.
Mat At(Mat r, const Mat& p, const Mat& parent) {
  for (int j = 0; j < 4; ++j)
    r.m[3][j] = p.m[3][0] * parent.m[0][j] + p.m[3][1] * parent.m[1][j] + p.m[3][2] * parent.m[2][j] + parent.m[3][j];
  return r;
}

Quat ToQuat(const Mat& a) {
  const auto& m = a.m;
  const float t = m[0][0] + m[1][1] + m[2][2];
  if (t > 0) {
    const float s = std::sqrt(t + 1) * 2;
    return {(m[1][2] - m[2][1]) / s, (m[2][0] - m[0][2]) / s, (m[0][1] - m[1][0]) / s, s / 4};
  }
  if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
    const float s = std::sqrt(1 + m[0][0] - m[1][1] - m[2][2]) * 2;
    return {s / 4, (m[0][1] + m[1][0]) / s, (m[2][0] + m[0][2]) / s, (m[1][2] - m[2][1]) / s};
  }
  if (m[1][1] > m[2][2]) {
    const float s = std::sqrt(1 + m[1][1] - m[0][0] - m[2][2]) * 2;
    return {(m[0][1] + m[1][0]) / s, s / 4, (m[1][2] + m[2][1]) / s, (m[2][0] - m[0][2]) / s};
  }
  const float s = std::sqrt(1 + m[2][2] - m[0][0] - m[1][1]) * 2;
  return {(m[2][0] + m[0][2]) / s, (m[1][2] + m[2][1]) / s, s / 4, (m[0][1] - m[1][0]) / s};
}

Mat FromQuat(const Quat& q) {
  const float x = q.x, y = q.y, z = q.z, w = q.w;
  return {{{1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 0},
           {2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 0},
           {2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y), 0},
           {0, 0, 0, 1}}};
}

Mat Blend(const Mat& a, const Mat& b, float t) {
  if (t >= 1) return b;
  const Quat p = ToQuat(a);
  Quat q = ToQuat(b);
  if (p.x * q.x + p.y * q.y + p.z * q.z + p.w * q.w < 0) q = {-q.x, -q.y, -q.z, -q.w};
  Quat r{p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, p.z + (q.z - p.z) * t, p.w + (q.w - p.w) * t};
  const float n = 1 / std::max(std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w), 1e-6f);
  Mat m = FromQuat({r.x * n, r.y * n, r.z * n, r.w * n});
  for (int j = 0; j < 3; ++j) m.m[3][j] = a.m[3][j] + (b.m[3][j] - a.m[3][j]) * t;
  return m;
}

// Cuelga de la cadera sin pasar por la columna: piernas y lo que las acompaña.
bool Lower(const int* parent, int bone) {
  for (int i = bone, steps = 0; i > kHips && steps < kMaxBones; i = parent[i], ++steps) {
    if (i == kSpine) return false;
    if (parent[i] == kHips) return true;
  }
  return false;
}

}  // namespace

void BlendAll(Mat* a, const Mat* b, int count, float t) {
  for (int i = 0; i < count; ++i) a[i] = Blend(a[i], b[i], t);
}

bool KnownSkeleton(const int* parent, int count) {
  constexpr int kParents[][2] = {{1, 0}, {2, 1}, {3, 2}, {4, 2}, {5, 3}, {6, 4}, {7, 5}, {8, 6}, {9, 2}, {10, 9}};
  if (count < 25 || count > kMaxBones) return false;
  for (const auto& p : kParents)
    if (parent[p[0]] != p[1]) return false;
  return parent[23] == 7 && parent[24] == 8;
}

Mat Apply(Mat* local, const Mat* walk, const int* parent, int count, const Mix& mix) {
  const Mat hips = Mul(local[kHips], local[kSkeleton]);
  const Mat spine = Mul(local[kSpine], hips), chest = Mul(local[kChest], spine);
  const bool walks = walk && mix.legs > 0;
  const float front = Front(chest);  // al apuntar se pone de lado: 88 grados a su izquierda
  if (walks) {
    const float turn = std::clamp(mix.legYaw, front - kTwist, front + kTwist);
    const Mat splay = Turn(std::clamp(mix.legYaw - turn, -kSplay, kSplay));
    const Mat walkHips = Mul(walk[kHips], walk[kSkeleton]);
    local[kSkeleton] = Blend(local[kSkeleton], Mul(walk[kSkeleton], Turn(turn)), mix.legs);
    local[kHips] = Blend(local[kHips], walk[kHips], mix.legs);
    for (int i = kHips + 1; i < count; ++i) {
      if (i == kSpine || !Lower(parent, i)) continue;
      Mat leg = walk[i];
      if (i == kThighL || i == kThighR) leg = Mul(At(Mul(Mul(leg, walkHips), splay), leg, walkHips), Inverse(walkHips));
      local[i] = Blend(local[i], leg, mix.legs);
    }
  }
  // El pecho sigue viendo a donde veía, más lo que se incline; solo cambia de lugar
  // con la cadera. La columna queda a la mitad entre los dos, para que la cintura no
  // se tuerza toda en un punto.
  const Mat newHips = Mul(local[kHips], local[kSkeleton]);
  const float hipsAt = Front(newHips);
  const float ease = walks ? Wrap(hipsAt + Wrap(front - hipsAt) * 0.5f - Front(spine)) * mix.legs : 0;
  const Mat newSpine = At(Mul(Mul(spine, Turn(ease)), Lean(mix.pitch * 0.5f)), local[kSpine], newHips);
  const Mat newChest = At(Mul(chest, Lean(mix.pitch)), local[kChest], newSpine);
  local[kSpine] = Mul(newSpine, Inverse(newHips));
  local[kChest] = Mul(newChest, Inverse(newSpine));
  return Mul(Inverse(chest), newChest);
}

}  // namespace sg::pose
