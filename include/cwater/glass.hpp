// Drops on the glass before the eye. Each one really flew there (drops.comp says where it hit, how large it was and how fast). From then on it is water on glass: it sticks, joins what it touches, runs when it has become
// heavy, leaves a thin trail, is pulled along when one turns or runs, and dries. Metres on the glass, x right, y up, nought in the middle.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "looks.hpp"
namespace cwater::glass {
struct Drop { float x, y, r, vx, vy, hold, age, len; int kind = 0; float thin = 1, glow = 0, dx = 0, dy = -1, lx = 0, ly = 0, lvx = 0, lvy = 0, ragged = 0; int self = 0; /* how uneven its rim is, and what makes it itself */ /* (which way it goes; how far it leans over its foot, and how fast that changes) which fluid; how much of its thickness is left; how much it still glows */ };
inline float Push(const fluid::Fluid& f, float speed, float high) { return fluid::Of(f, .0013f, 998).At(std::max(.5f, speed / high)) * (f.density > 0 ? f.density : 998); } /* Pa s, when it slides that fast */ inline std::vector<Drop> g_all; inline unsigned g_seed = 1; inline float Rnd() { g_seed = g_seed * 1664525 + 1013904223; return float(g_seed >> 8) / 16777216.f; }
constexpr float kFar = .10f, kDry = 45; // (really many minutes; nobody wants to look through drops for that long)
constexpr float kSmallest = .0005f; /* neither a splash nor the wind makes them smaller than a millimetre across */ constexpr float kSame = 1; constexpr size_t kMost = 900;
inline float Wide(float r) { return r * 1.45f; } // a drop that lands runs out flat: same water, wider
inline void Hit(float u, float v, float r, float speed, float halfW, float halfH, int kind = 0) // u, v: 0 to 1, v up
{
    const float x = (u * 2 - 1) * halfW, y = (v * 2 - 1) * halfH; r = std::min(r, .009f); const fluid::Fluid& f = fluid::kFluids[kind]; const fluid::Look& k = fluid::kLooks[kind]; if (k.sticks < 1 && Rnd() > k.sticks) return; /* most mercury bounces off */ const float glow = f.warm > 480 ? 1.f : 0.f, oh = kind < 2 ? 0 : Push(f, 1, .002f) / std::sqrt(f.density * f.tension * r * 2), spread = k.metal[0] > 0 ? 1.05f : kind < 2 ? 1.45f : 1.45f + .25f * std::min(1.f, speed / 6); const int off = r > .0012f && oh < .6f ? std::min(7, int(speed * r * 260)) : 0; float left = 1; for (int i = 0; i < off && g_all.size() < kMost; ++i) { const float a = Rnd() * 6.2831853f, q = std::max(kSmallest / 1.45f, r * (.12f + .2f * Rnd())), d = Wide(r) * (1.2f + 1.6f * Rnd()); left -= q * q * q / (r * r * r); g_all.push_back({ x + std::cos(a) * d, y + std::sin(a) * d, q * spread, 0, 0, .8f + .9f * Rnd(), Rnd() * 3, 1, kind, 1, glow }); }
    const float burst = std::clamp((r - .0006f) / .0026f, 0.f, 1.f) * std::min(.55f, .16f + .035f * speed) / (1 + oh * .5f); /* the smallest stay round; a large one that hit fast is a ragged splat */
    if (g_all.size() < kMost) { g_all.push_back({ x, y, r * std::cbrt(std::max(left, .3f)) * spread, 0, 0, .7f + .9f * Rnd(), 0, 1, kind, 1, glow }); g_all.back().ragged = burst; g_all.back().self = int(Rnd() * 4000); }
}
// What acts on the drops, all along the glass, x right and y up. pull: weight, and what the head's own speeding up, stopping and turning do (m/s2). spinX, spinY: how fast it turns, sideways and up and down (1/s):
// that throws them outwards. wind: the air that goes by (m/s), into: and how much of it comes straight at the glass: it parts in the middle and runs to the rims
struct Acts { float pullX = 0, pullY = -9.81f, spinX = 0, spinY = 0, windX = 0, windY = 0, into = 0; };
inline void Step(float all, const Acts& o, float halfW, float halfH)
{
    std::vector<Drop> more; const int steps = std::clamp(int(all / .004f) + 1, 1, 12); const float dt = all / steps;
    for (Drop& d : g_all) {
        d.age += all; if (d.r > .0045f) d.r += (.0045f - d.r) * std::min(1.f, all * 30); const fluid::Fluid& f = fluid::kFluids[d.kind]; const fluid::Look& k_ = fluid::kLooks[d.kind]; const float rho = f.density > 0 ? f.density : 998, gamma = f.tension > 0 ? f.tension : .0728f;
        if (d.kind < 2) d.r *= 1 - all * (.02f + .0001f / d.r) / kDry * 2; else { d.glow *= std::exp(-all * .0016f / std::max(d.r, .0006f)); if (k_.dries > 0 && d.age > 3) d.thin += (k_.stain - d.thin) * std::min(1.f, all * 2.5f / k_.dries); if (d.age > (k_.dries > 0 ? k_.dries * 1.6f : 75)) d.r -= all * .0006f; } // what dries leaves its solids where it was; oil and honey stay. In the end it is taken off: nobody wants to look through it for ever
        const bool stuck = (k_.stain > 0 && k_.stain < 1 && d.thin < .6f) || (d.glow < .6f && f.sets > 400); const float high = d.r * .35f, w0 = std::sqrt(gamma / (rho * d.r * d.r * d.r)); // how fast it rocks on its foot: some 8 a second at 3 mm, 40 at 1 mm
        const float wx = o.windX + o.into * .9f * d.x / halfW, wy = o.windY + o.into * .9f * d.y / halfH, w = std::hypot(wx, wy), low = std::min(1.f, high / .0015f), drag = .64f * low * w / (rho * d.r); /* the air's push on a cap, over its mass; right at the glass the air is slow, so the small ones stay */
        const float ax = o.pullX + o.spinX * o.spinX * d.x + drag * wx, ay = o.pullY + o.spinY * o.spinY * d.y + drag * wy, a = std::hypot(ax, ay) + 1e-6f;
        float heavy = 1.374f * d.r * d.r * a * rho / (2 * gamma * k_.rim * d.hold); if (f.holds > 0 && rho * a * high < f.holds) heavy = 0; if (stuck) heavy = 0; // what pulls against what its rim can hold: 2 R x tension x (cos of the rim behind - cos of the rim in front), Furmidge 1962; glass: about 20 and 50 degrees
        const float mu = d.kind < 2 ? .0011f : Push(f, std::hypot(d.vx, d.vy) + .0005f, high), slows = high * high * rho / (mu * 25); // seconds in which friction below it takes its speed
        for (int n = 0; n < steps; ++n) {
            const float s = std::hypot(d.vx, d.vy), holds = s > .015f ? .7f : 1.f; // once it runs it is held less
            if (heavy > holds) { const float e = 1 - holds / heavy; d.vx = (d.vx + ax * e * dt) / (1 + dt / slows); d.vy = (d.vy + ay * e * dt) / (1 + dt / slows); } else { const float e = std::exp(-dt * (45 + 1 / slows)); d.vx *= e; d.vy *= e; }
            const float fast = std::hypot(d.vx, d.vy); if (fast > 2.5f) { d.vx *= 2.5f / fast; d.vy *= 2.5f / fast; } d.x += d.vx * dt; d.y += d.vy * dt;
            if (!stuck) { const float tx = std::clamp(ax / (w0 * w0 * d.r), -.6f, .6f), ty = std::clamp(ay / (w0 * w0 * d.r), -.6f, .6f); if (w0 * dt > .9f) { d.lx = tx; d.ly = ty; } else { const float z = 2 * (.10f + std::min(3.f, mu / (rho * d.r * d.r * w0) * 4)) * w0; d.lvx = (d.lvx + (tx - d.lx) * w0 * w0 * dt) / (1 + z * dt); d.lvy = (d.lvy + (ty - d.ly) * w0 * w0 * dt) / (1 + z * dt); d.lx = std::clamp(d.lx + d.lvx * dt, -.7f, .7f); d.ly = std::clamp(d.ly + d.lvy * dt, -.7f, .7f); } } // it leans over its foot and swings back
        }
        if (heavy > 1 && Rnd() < all * 1.6f) d.hold = .7f + .9f * Rnd();
        const float s = std::hypot(d.vx, d.vy); if (!d.self) d.self = 1 + int(Rnd() * 4000); if (s > .01f) d.ragged += (.12f * std::min(1.f, d.r / .003f) - d.ragged) * std::min(1.f, all * s * 40); /* one that runs pulls itself together */ if (s > .006f) { const float q = std::min(1.f, all * 25); d.dx += (d.vx / s - d.dx) * q; d.dy += (d.vy / s - d.dy) * q; const float l = std::hypot(d.dx, d.dy); if (l > .05f) { d.dx /= l; d.dy /= l; } } d.len += (1 + std::min(s * (d.kind < 2 ? 6 : 60), d.kind < 2 ? 1.1f : 1.6f) - d.len) * std::min(1.f, all * 9);
        // It leaves some of itself behind as it runs; and a wind that is strong against its tension tears pieces off it (Weber number), which fly ahead. What is thick does neither
        const float oh = mu / std::sqrt(rho * gamma * d.r * 2), we = 1.2f * w * w * 2 * d.r / gamma; if (d.r > kSmallest * 2.2f && !stuck && g_all.size() + more.size() < kMost) {
            if (s > .008f && Rnd() < s * all / (d.r * 1.3f)) { const float q = std::max(kSmallest, d.r * (.12f + .22f * Rnd())); more.push_back({ d.x - d.dx * d.r * d.len + (Rnd() - .5f) * d.r * .8f * d.dy, d.y - d.dy * d.r * d.len - (Rnd() - .5f) * d.r * .8f * d.dx, q, 0, 0, 1.4f, 2, 1, d.kind, d.thin * (d.kind < 2 ? 1 : .6f), d.glow }); d.r = std::cbrt(std::max(d.r * d.r * d.r - q * q * q, 1e-12f)); }
            else if (we > 1.5f && Rnd() < all * std::min(30.f, (we - 1.5f) * 5) / (1 + oh * 12)) { const float q = std::max(kSmallest, d.r * (.25f + .3f * Rnd())), side = (Rnd() - .5f) * 1.4f, ex = wx / w, ey = wy / w; more.push_back({ d.x + (ex - side * ey) * d.r * 1.2f, d.y + (ey + side * ex) * d.r * 1.2f, q, std::min(w * .06f, .8f) * (ex - side * ey), std::min(w * .06f, .8f) * (ey + side * ex), .5f + .4f * Rnd(), 2, 1, d.kind, d.thin, d.glow, ex, ey }); d.r = std::cbrt(std::max(d.r * d.r * d.r - q * q * q, 1e-12f)); } }
    }
    g_all.insert(g_all.end(), more.begin(), more.end()); std::sort(g_all.begin(), g_all.end(), [](const Drop& a, const Drop& b) { return a.y < b.y; });
    for (size_t i = 0; i < g_all.size(); ++i) { Drop& a = g_all[i]; if (a.r <= 0) continue; for (size_t k = i + 1; k < g_all.size() && g_all[k].y - a.y < .03f; ++k) { Drop& b = g_all[k]; if (b.r <= 0 || b.kind != a.kind || a.thin < .6f || b.thin < .6f) continue; const float q = (a.r + b.r) * .82f; if ((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) > q * q) continue; Drop &g = a.r > b.r ? a : b, &s = a.r > b.r ? b : a; const float V = g.r * g.r * g.r, W = s.r * s.r * s.r; g.x = (g.x * V + s.x * W) / (V + W); g.y = (g.y * V + s.y * W) / (V + W); g.vx = (g.vx * V + s.vx * W) / (V + W); g.vy = (g.vy * V + s.vy * W) / (V + W); g.r = std::cbrt(V + W); g.ragged = std::min(.55f, g.ragged + .5f * std::cbrt(W / (V + W)) * std::clamp((g.r - .0008f) / .002f, 0.f, 1.f)); /* two that join are no circle */ g.age = std::min(g.age, s.age); s.r = 0; if (a.r <= 0) break; } }
    std::erase_if(g_all, [&](const Drop& d) { return d.r < .00028f || d.y < -halfH - .03f || std::fabs(d.x) > halfW + .03f || d.y > halfH + .03f; });
}
} // namespace cwater::glass
