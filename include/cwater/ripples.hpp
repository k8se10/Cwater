// The surface of a fluid as a thing of its own. What flows (flow.hpp) moves as one from the ground to the top; small waves do not: they live in the uppermost part of it, as deep as half their length, run at a speed that depends on
// how long they are, and know nothing of what goes on further down. So the two are kept apart, as Jeschke and Wojtan do (2023): the body by shallow water, and what rides on it by the theory of small waves (Airy), here with
// surface tension as well, which rules everything shorter than some centimetres. Three fields of 512 squares round the eye, each for waves of 4 to 12 of its squares: 4 to 12 cm, 12 to 36 cm, 36 cm to a metre; the body itself has the longer ones.
//     every step:  rate -= dt * (K * height);  height += dt * rate          K: 7 x 7 numbers that do to each wave what omega squared does (the idea of iWave, Tessendorf 2004), and cure what the steps in time get wrong
#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
namespace cwater::ripples {
constexpr int kLevels = 3, kSize = 512, kDepths = 5, kTaps = 10; constexpr float kCell[kLevels] = { .010f, .030f, .090f }, kStep = 1 / 60.f;
constexpr int kX[kTaps] = { 0, 1, 1, 2, 2, 2, 3, 3, 3, 3 }, kY[kTaps] = { 0, 0, 1, 0, 1, 2, 0, 1, 2, 3 }, kMany[kTaps] = { 1, 4, 4, 4, 8, 4, 4, 8, 8, 4 }; // one of each that are alike
// omega squared of a wave (1/s2): k = 2 pi over its length; deep: how deep the water is; over: tension over density (m3/s2)
inline double Omega2(double k, double deep, double gravity, double over) { return std::max(0., gravity * k + over * k * k * k) * std::tanh(std::min(20., k * deep)); }
// How fast a wave of this length dies away (1/s): by its own friction, 2 nu k2 (Lamb), and by the skin that is on every water that is not freshly poured, which drags at it (k sqrt(nu omega) / 2 sqrt 2 when it cannot be stretched; two thirds of that here)
inline double Dies(double k, double omega, double nu) { return 2 * nu * k * k + .66 * k * std::sqrt(nu * omega) / 2.828; }
inline double Symbol(const float* w, double a, double b) { double s = 0; for (int i = 0; i < kTaps; ++i) { const auto one = [&](double x, double y) { return std::cos(a * x) * std::cos(b * y); }; s += w[i] * kMany[i] * .5 * (one(kX[i], kY[i]) + one(kY[i], kX[i])); } return s; } // what the numbers do to a wave, a and b: its phase from square to square
// The numbers for squares of this size over this depth. Right to 5 % for waves of 4 to 10 squares, to 8 % at 12. Fitted (least squares of what is relatively wrong) over every direction and length; the lengths this field is there for count most
inline void Fit(float cell, float deep, float gravity, float over, float dt, float* w)
{
    constexpr int N = kTaps - 1, S = 36; double A[N][N + 1] = {}; gravity = std::max(.05f, gravity);
    for (int i = 1; i <= S; ++i) for (int j = 0; j <= i; ++j) { const double a = 3.14159265 * i / S, b = 3.14159265 * j / S, p = std::hypot(a, b), om = std::sqrt(Omega2(p / cell, deep, gravity, over)), t = 2 * (1 - std::cos(std::min(om * dt, 1.8))) / (dt * dt), len = 6.2831853 / p, much = (len >= 3.8 && len <= 12.5 ? 1. : len > 12.5 ? .01 : .006) / p * (j && j < i ? 2 : 1) / (t * t); double f[N]; for (int n = 0; n < N; ++n) f[n] = kMany[n + 1] * (.5 * (std::cos(a * kX[n + 1]) * std::cos(b * kY[n + 1]) + std::cos(a * kY[n + 1]) * std::cos(b * kX[n + 1])) - 1); for (int n = 0; n < N; ++n) { for (int m = 0; m < N; ++m) A[n][m] += much * f[n] * f[m]; A[n][N] += much * f[n] * t; } }
    for (int n = 0; n < N; ++n) A[n][n] *= 1 + 1e-9; for (int n = 0; n < N; ++n) { int best = n; for (int m = n + 1; m < N; ++m) if (std::fabs(A[m][n]) > std::fabs(A[best][n])) best = m; if (best != n) for (int q = 0; q <= N; ++q) std::swap(A[n][q], A[best][q]); for (int m = 0; m < N; ++m) { if (m == n) continue; const double c = A[m][n] / A[n][n]; for (int q = n; q <= N; ++q) A[m][q] -= c * A[n][q]; } }
    double sum = 0; for (int n = 0; n < N; ++n) { w[n + 1] = float(A[n][N] / A[n][n]); sum += double(w[n + 1]) * kMany[n + 1]; } w[0] = float(-sum); // a flat surface stays flat
    double most = 0, least = 1e9; for (int i = 0; i <= S; ++i) for (int j = 0; j <= i; ++j) { if (!i) continue; const double t = Symbol(w, 3.14159265 * i / S, 3.14159265 * j / S); most = std::max(most, t); least = std::min(least, t); } const double top = 3.6 / (dt * dt); if (most > top) for (int i = 0; i < kTaps; ++i) w[i] *= float(top / most); if (least < 0) { const double lift = -least * 1.05 / 8; w[0] += float(lift * 4); w[1] -= float(lift); } // (no wave may ever grow by itself)
}
inline double Speed(const float* w, float cell, float dt, double length, double way) { const double k = 6.2831853 / length, t = Symbol(w, k * cell * std::cos(way), k * cell * std::sin(way)); return std::acos(std::clamp(1 - t * dt * dt / 2, -1., 1.)) / dt / k; } // how fast a wave really runs with them, m/s
inline float Depth(int level, int i) { return kCell[level] * float(1 << i) * .75f; } // the depths the numbers are worked out for: from three quarters of a square to twelve; deeper is the same to them
struct Table { float w[kLevels * kDepths * kTaps]; float die[kLevels]; }; // die: what is left of a wave after a step
inline void Make(Table& t, float gravity, float over, float nu) { for (int l = 0; l < kLevels; ++l) { for (int d = 0; d < kDepths; ++d) Fit(kCell[l], d == kDepths - 1 ? 50.f : Depth(l, d), gravity, over, kStep, t.w + (l * kDepths + d) * kTaps); const double k = 6.2831853 / (kCell[l] * 7); t.die[l] = float(std::exp(-Dies(k, std::sqrt(Omega2(k, 50, std::max(.05f, gravity), over)), nu) * kStep)); } }
} // namespace cwater::ripples
