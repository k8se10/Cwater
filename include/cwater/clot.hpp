// Blood that has been shed sets. It starts after some minutes (3 to 15 in the open, depending on how much, where and how warm), is a jelly a few minutes later, and over the next hours draws together and presses out its serum
// (a normal clot ends at 40 to 60 % of the blood's room, most of it within four hours). What keeps moving fast does not set, and what has set can be torn. Sources: docs/SCIENCE.md, "Blood that sets".
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "flow.hpp"
namespace cwater::clot {
constexpr float kBegins = 240, kSet = 480, kSerum = 1800, kDone = 9000, kHolds = 4; /* ten to this many times as stiff as it ran: some 50 Pa held, 500 Pa s */ constexpr int kBlood = 2; // its place in fluid.hpp
inline float Smooth(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
struct Layer {
    std::vector<float> age, set; std::vector<float> next_; std::vector<uint8_t> was_; float faster = 1; bool any = false; // seconds since it was shed; how far it has set, 0..1
    void Start(size_t n) { age.assign(n, 0); set.assign(n, 0); was_.assign(n, 0); any = false; }
    void Fresh(const flow::Water& w, size_t i, float metres) { if (i < age.size()) { const float k = w.depth[i] / (w.depth[i] + metres + 1e-7f); age[i] *= k; } } // new blood on old: they mix. Call before it is added
    float Late(size_t i) const { return Smooth(kSerum, kDone, age[i]); }
    void Step(flow::Water& w, float seconds, bool stiffSet) // stiffSet: somebody else has just said how stiff each square is (heat.hpp), otherwise it starts from 1
    {
        if (age.size() != w.depth.size()) Start(w.depth.size()); any = false; const int W = w.w;
        for (auto* q : { &age, &set }) { next_ = *q; w.Bands([&](int ya, int yb) { for (int y = ya; y <= yb; ++y) for (int x = 1; x < W - 1; ++x) { const size_t i = w.At(x, y); if (w.depth[i] < 2e-4f) continue; const float a = .5f * (w.u[i] + w.u[i - 1]), b = .5f * (w.v[i] + w.v[i - W]); if (std::fabs(a) + std::fabs(b) < 1e-4f) continue; const float fx = std::clamp(x - a * seconds / w.cell, 0.f, W - 1.001f), fy = std::clamp(y - b * seconds / w.cell, 0.f, w.h - 1.001f); const int X = int(fx), Y = int(fy); float sum = 0, all = 0; for (int k = 0; k < 4; ++k) { const size_t j = w.At(X + (k & 1), Y + (k >> 1)); if (w.depth[j] < 2e-4f) continue; const float m = (k & 1 ? fx - X : 1 - fx + X) * (k >> 1 ? fy - Y : 1 - fy + Y); sum += m * (*q)[j]; all += m; } if (all > 1e-4f) next_[i] = sum / all; } }); q->swap(next_); } // it goes where the blood goes
        for (int y = 1; y < w.h - 1; ++y) for (int x = 1; x < W - 1; ++x) { const size_t i = w.At(x, y); if (w.depth[i] < 2e-4f || was_[i]) continue; size_t from = i; float most = 1e-5f; const auto look = [&](size_t j, float into) { if (was_[j] && into > most) { most = into; from = j; } }; look(i - 1, w.u[i - 1]); look(i + 1, -w.u[i]); look(i - W, w.v[i - W]); look(i + W, -w.v[i]); age[i] = age[from]; set[i] = set[from]; } /* ground it has just run onto: it is as old there as where it came from */
        std::atomic<bool> some{ false }; w.Bands([&](int ya, int yb) { bool any = false; for (size_t i = w.At(0, ya == 1 ? 0 : ya), end_ = w.At(0, yb == w.h - 2 ? w.h : yb + 1); i < end_; ++i) { was_[i] = w.depth[i] >= 2e-4f;
            if (w.depth[i] < 2e-4f) { age[i] = 0; set[i] = 0; if (!stiffSet) w.stiff[i] = 1; continue; } any = true; const float fast = std::hypot(.5f * (w.u[i] + (i ? w.u[i - 1] : 0.f)), .5f * (w.v[i] + (i >= size_t(W) ? w.v[i - W] : 0.f))); age[i] += seconds * faster;
            const float to = Smooth(kBegins, kSet, age[i]); if (to > set[i]) { if (fast < .12f) set[i] += (to - set[i]) * std::min(1.f, seconds * (.05f * faster + .2f)); } else set[i] = to; if (fast > .3f) set[i] *= std::exp(-seconds * std::min(6.f, (fast - .3f) * 5)); // torn
            w.stiff[i] = (stiffSet ? w.stiff[i] : 1.f) * std::pow(10.f, kHolds * set[i] + .7f * Smooth(20, kBegins, age[i]) * (1 - set[i])); } if (any) some = true; }); any = some; /* it thickens before it sets: five times, a guess */
    }
};
} // namespace cwater::clot
