// Ground one can only ask by rays: a map of a game, a scan, anything drawn in triangles. From where somebody stands it is walked outwards square by square, as a person (or water) gets on: over kerbs and steps, up and down
// slopes, under arches and bridges, and not through walls. What cannot be reached that way is wall. So water stays in the street, and out of the houses whose inside was never built.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <thread>
#include <vector>
namespace cwater::ground {
struct Surface { // metres, z up; asked from several threads at once
    virtual ~Surface() = default;
    virtual bool Down(float x, float y, float from, float reach, float& z, uint8_t& made) const = 0; // what is below a place: how high it is, and what it is made of (kMaterials)
    const class Chart* chart = nullptr;                                                             // the whole of it, once it is known (chart.hpp)
    virtual int Triangles(int (*take)(const float* corners, const uint8_t* made, int count, void* user), void* user) const { (void)take; (void)user; return 0; } // all of it, nine floats (metres) for each triangle and what it is made of (kMaterials; may be nullptr): then nothing has to be felt out by rays (mesh.hpp)
    virtual float Way(const float* a, const float* b) const = 0;                                   // how much of the way from a to b is free, 0 to 1
};
struct Walk {
    static constexpr float kHigh[3] = { 1.7f, .9f, .3f }, kWall = 3; // as high as one reaches over, tried from the top; how high a wall counts
    int w = 0, h = 0; float cell = .25f, x0 = 0, y0 = 0, rest = 0; std::vector<float> ground; std::vector<uint8_t> made, kind; // kind: 0 never reached, 1 wall, 2 ground; rest: as high as one stood
    size_t At(int x, int y) const { return size_t(y) * w + x; }
    bool Over(const Surface& s, float ax, float ay, float az, float bx, float by, float& z, uint8_t& m) const // from ground to the place beside it
    {
        for (float up : kHigh) { const float a[3] = { ax, ay, az + up }, b[3] = { bx, by, az + up }; if (s.Way(a, b) >= 1 && s.Down(bx, by, az + up, 60, z, m)) return true; }
        return false;
    }
    void Go(const Surface& s, const float* box, const float* stands, float cell_ = .25f)
    {
        cell = cell_; x0 = box[0]; y0 = box[1]; w = int((box[2] - box[0]) / cell + .5f); h = int((box[3] - box[1]) / cell + .5f); ground.assign(size_t(w) * h, 0.f); made.assign(ground.size(), 0); kind.assign(ground.size(), 0); rest = stands[2];
        const int sx = std::clamp(int((stands[0] - x0) / cell), 1, w - 2), sy = std::clamp(int((stands[1] - y0) / cell), 1, h - 2); float z = stands[2]; uint8_t m = 0; if (!s.Down(x0 + (sx + .5f) * cell, y0 + (sy + .5f) * cell, stands[2] + .5f, 60, z, m)) z = stands[2];
        rest = z; std::vector<int> now{ int(At(sx, sy)) }, next; ground[now[0]] = z; made[now[0]] = m; kind[now[0]] = 2; static const int kX[] = { 1, -1, 0, 0 }, kY[] = { 0, 0, 1, -1 };
        while (!now.empty()) { // ring by ring, so that every square is reached the short way
            next.clear(); for (int c : now) { const int x = c % w, y = c / w; for (int k = 0; k < 4; ++k) { const int X = x + kX[k], Y = y + kY[k]; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; const size_t i = At(X, Y); if (kind[i] == 2) continue; if (Over(s, x0 + (x + .5f) * cell, y0 + (y + .5f) * cell, ground[c], x0 + (X + .5f) * cell, y0 + (Y + .5f) * cell, z, m)) { ground[i] = z; made[i] = m; kind[i] = 2; next.push_back(int(i)); } else if (!kind[i]) { ground[i] = ground[c] + kWall; kind[i] = 1; } } }
            now.swap(next);
        }
        for (size_t i = 0; i < kind.size(); ++i) if (!kind[i]) ground[i] = rest + kWall * 2;
        // a wall thinner than a square, with ground on both sides that is reached round it: the square nearer to it becomes wall
        std::vector<size_t> shut; for (int y = 1; y < h - 1; ++y) for (int x = 1; x < w - 1; ++x) for (int k = 0; k < 3; k += 2) { const size_t i = At(x, y), o = At(x + kX[k], y + kY[k]); if (kind[i] != 2 || kind[o] != 2) continue; const float top = std::max(ground[i], ground[o]) + .3f, a[3] = { x0 + (x + .5f) * cell, y0 + (y + .5f) * cell, top }, b[3] = { a[0] + kX[k] * cell, a[1] + kY[k] * cell, top }; if (const float t = s.Way(a, b); t < 1) { const float a2[3] = { a[0], a[1], top + .6f }, b2[3] = { b[0], b[1], top + .6f }; if (s.Way(a2, b2) < 1) shut.push_back(t < .5f ? i : o); } }
        for (size_t i : shut) { if (kind[i] == 2) ground[i] += kWall; kind[i] = 1; }
    }
    // A finer piece of it, for drops: each place from the square it lies in, or from one beside it if that is wall. Out of what was walked: what lies below the height one stood at
    void Fine(const Surface& s, float fx, float fy, float fine, int n, std::vector<float>& land, std::vector<uint32_t>& paint, int hands = 3) const
    {
        land.assign(size_t(n) * n, rest); paint.assign(size_t(n) * n, 0x404040); const auto strip = [&](int from) { for (int y = from; y < n; y += hands) for (int x = 0; x < n; ++x) {
            const float X = fx + (x + .5f) * fine, Y = fy + (y + .5f) * fine; const int cx = int(std::floor((X - x0) / cell)), cy = int(std::floor((Y - y0) / cell)); float z = rest; uint8_t m = 0; float& q = land[size_t(y) * n + x]; if (cx < 1 || cy < 1 || cx >= w - 1 || cy >= h - 1) { if (s.Down(X, Y, rest + 3, 60, z, m)) q = z, paint[size_t(y) * n + x] |= uint32_t(m) << 24; continue; }
            const size_t c = At(cx, cy); bool is = false; if (kind[c] == 2) is = Over(s, x0 + (cx + .5f) * cell, y0 + (cy + .5f) * cell, ground[c], X, Y, z, m); q = ground[c] + (kind[c] == 2 ? kWall : 0);
            if (!is) { const int dx = X > x0 + (cx + .5f) * cell ? 1 : -1, dy = Y > y0 + (cy + .5f) * cell ? 1 : -1; for (const auto& o : { std::pair<int, int>{ dx, 0 }, { 0, dy }, { dx, dy } }) { const size_t i = At(cx + o.first, cy + o.second); if (kind[i] != 2 || !Over(s, x0 + (cx + o.first + .5f) * cell, y0 + (cy + o.second + .5f) * cell, ground[i], X, Y, z, m)) continue; is = true; break; } }
            if (is) q = z, paint[size_t(y) * n + x] |= uint32_t(m) << 24; } };
        std::vector<std::thread> t; for (int k = 1; k < hands; ++k) t.emplace_back(strip, k); strip(0); for (auto& q : t) q.join();
    }
};
} // namespace cwater::ground
