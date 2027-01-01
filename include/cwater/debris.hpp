// Things in a fluid: they float or sink by their weight, are carried along, strike the ground and each other, and break where they are bent too far; the pieces go on. Boxes of any size, turned any way.
// Lift: as heavy as the fluid they push aside (Archimedes), worked out at 27 places of each, so that they tip and right themselves. Drag: 2.0 on what stands against the flow (FEMA P-646, 2012). What they break at: bending strength.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>
namespace cwater::debris {
struct Kind { const char* name; float density, breaks /* Pa, bent */, drinks /* kg/m3 it takes up in a minute */; unsigned colour; unsigned char dust; /* what its crumbs are: sediment.hpp */ };
inline const Kind kKinds[] = { { "wood", 600, 4.0e7f, 6, 0x34587f, 0 }, { "concrete", 2400, 3.5e6f, 0, 0x8c929a, 1 }, { "brick wall", 1900, .5e6f, 20, 0x2f4a9a, 2 }, { "plaster", 900, 1.5e6f, 60, 0xd0d8dc, 3 }, { "steel", 7850, 4.0e8f, 0, 0x6a6460, 0 }, { "car", 260, 9.0e6f, 70, 0x9a4a20, 0 }, { "foam", 35, .4e6f, 0, 0xe0e4e8, 0 }, { "glass", 2500, 4.5e7f, 0, 0x9c967e, 0 }, { "ice", 917, 1.0e6f, 0, 0xf0e4d0, 0 } };
struct V { float x = 0, y = 0, z = 0; V operator+(V o) const { return { x + o.x, y + o.y, z + o.z }; } V operator-(V o) const { return { x - o.x, y - o.y, z - o.z }; } V operator*(float k) const { return { x * k, y * k, z * k }; } void operator+=(V o) { x += o.x; y += o.y; z += o.z; } };
inline float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; } inline V Cross(V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; } inline float Len(V a) { return std::sqrt(Dot(a, a)); }
struct Body {
    V at, goes, spins; float q[4] = { 0, 0, 0, 1 }; V half; int kind = 0; float soaked = 0, strained = 0; uint32_t id = 0; float still = 0; bool asleep = false; // half: half its size; soaked: kg/m3 taken up
    V ax[3]; float mass = 0; V ease; // its axes, its mass, one over how hard it is to turn
    float Volume() const { return 8 * half.x * half.y * half.z; }
    void Settle() { const float x = q[0], y = q[1], z = q[2], w = q[3]; ax[0] = { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w) }; ax[1] = { 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w) }; ax[2] = { 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) }; mass = Volume() * (kKinds[kind].density + soaked); const float k = 3 / mass; ease = { k / (half.y * half.y + half.z * half.z), k / (half.x * half.x + half.z * half.z), k / (half.x * half.x + half.y * half.y) }; }
    V Turn(V t) const { return ax[0] * (Dot(t, ax[0]) * ease.x) + ax[1] * (Dot(t, ax[1]) * ease.y) + ax[2] * (Dot(t, ax[2]) * ease.z); } // what a twist does to it
    V Place(float a, float b, float c) const { return at + ax[0] * (a * half.x) + ax[1] * (b * half.y) + ax[2] * (c * half.z); } V Going(V p) const { return goes + Cross(spins, p - at); } void Push(V j, V p) { goes += j * (1 / mass); spins += Turn(Cross(p - at, j)); }
};
struct Around { // what lies round about: the ground's height, and the fluid at a place
    std::function<float(float, float)> ground; std::function<bool(float, float, float&, float&, float&, float&)> fluid; /* surface, depth, east, north */ float density = 1000, gravity = 9.81f;
};
class Heap {
public:
    std::vector<Body> all; size_t most = 4000; int broke = 0; float least = .012f; // how many pieces at most; what is smaller than this (m3) does not break any further
    struct Crumbs { float x, y, much; unsigned char kind; }; std::vector<Crumbs> crumbs; // m3 that went to dust
    uint32_t Add(int kind, V at, V half, const float* q = nullptr, V goes = {}) { if (all.size() >= most) return 0; Body b; b.kind = kind; b.at = at; b.half = half; b.goes = goes; if (q) std::copy(q, q + 4, b.q); b.id = ++ids_; b.Settle(); all.push_back(b); return b.id; }
    void Step(float dt, const Around& w)
    {
        for (Body& b : all) { if (b.asleep) { if (Wakes(b, w)) b.asleep = false, b.still = 0; else continue; } Move(b, dt, w); } Meet(dt); std::vector<Body> born; for (size_t i = 0; i < all.size();) { Body& b = all[i]; if (b.strained > 1 && b.Volume() > least && all.size() + born.size() + 1 < most) { Break(b, born); all[i] = all.back(); all.pop_back(); continue; } b.strained = 0; ++i; } for (Body& b : born) all.push_back(b);
    }
private:
    uint32_t ids_ = 0, seed_ = 17; float Rnd() { seed_ = seed_ * 1664525u + 1013904223u; return float(seed_ >> 8) / 16777216.f; }
    static bool Wakes(const Body& b, const Around& w) { float s, d, e, n; return w.fluid(b.at.x, b.at.y, s, d, e, n) && d > .03f && s > b.at.z - b.half.z && (e * e + n * n > .04f || s > b.at.z); }
    void Move(Body& b, float dt, const Around& w)
    {
        b.Settle(); b.goes.z -= w.gravity * dt; const float part = b.Volume() / 27, area[3] = { 4 * b.half.y * b.half.z, 4 * b.half.x * b.half.z, 4 * b.half.x * b.half.y }; const float layer = (std::fabs(b.ax[0].z) * b.half.x + std::fabs(b.ax[1].z) * b.half.y + std::fabs(b.ax[2].z) * b.half.z) / 3; /* each place stands for a layer this thick, half of it */ float under_ = 0; int under = 0; V lift[27], where[27], runs[27]; float bend = 0; const int longest = b.half.x >= b.half.y && b.half.x >= b.half.z ? 0 : b.half.y >= b.half.z ? 1 : 2;
        for (int k = 0; k < 27; ++k) { const V p = b.Place((k % 3 - 1) * .667f, (k / 3 % 3 - 1) * .667f, (k / 9 - 1) * .667f); float s, d, e, n; if (!w.fluid(p.x, p.y, s, d, e, n) || d < .01f || p.z > s + layer || p.z < s - d - .5f) continue; const float in = std::min(1.f, .5f + (s - p.z) / (2 * layer + 1e-4f)); where[under] = p; runs[under] = { e, n, in }; under_ += in; lift[under++] = { 0, 0, part * w.density * w.gravity * in }; }
        if (under) {
            // drag, against what moves past each place of it; never more than would bring it to rest there
            V push{}, twist{}; for (int k = 0; k < under; ++k) { const float in = runs[k].z; const V r = V{ runs[k].x, runs[k].y, 0 } - b.Going(where[k]); const float fast = Len(r); V f = lift[k]; if (fast > 1e-4f) { const V u = r * (1 / fast); const float stands = std::fabs(Dot(u, b.ax[0])) * area[0] + std::fabs(Dot(u, b.ax[1])) * area[1] + std::fabs(Dot(u, b.ax[2])) * area[2]; const float full = .5f * 2.0f * w.density * stands * fast * fast / 27, rest = (b.mass + .5f * b.Volume() * w.density) / 27 * fast / dt * .6f; f += u * (std::min(full, rest) * in); } push += f; twist += Cross(where[k] - b.at, f); const float arm = Dot(where[k] - b.at, b.ax[longest]); bend += std::fabs(arm) * Len(f - lift[k]) * .5f; }
            const float heavy = b.mass / (b.mass + .5f * b.Volume() * w.density * under_ / 27); // it has to move some of the fluid along with it
            b.goes += push * (dt / b.mass * heavy); b.goes.z += w.gravity * dt * (1 - heavy) * 1.f; b.spins += b.Turn(twist) * (dt * heavy); b.spins = b.spins * std::exp(-dt * .8f * under_ / 27); b.soaked = std::min(b.soaked + kKinds[b.kind].drinks / 60 * dt * under_ / 27, kKinds[b.kind].drinks * 8);
            Strain(b, bend, longest);
        }
        // the ground: each corner that would go into it is stopped there, and rubs
        for (int turn = 0; turn < 2; ++turn) for (int k = 0; k < 8; ++k) { const V p = b.Place(k & 1 ? 1.f : -1.f, k & 2 ? 1.f : -1.f, k & 4 ? 1.f : -1.f), n_ = p + b.Going(p) * dt; const float g = w.ground(n_.x, n_.y); if (n_.z >= g) continue; V n{ 0, 0, 1 }; const float e = .15f, a = w.ground(n_.x + e, n_.y) - w.ground(n_.x - e, n_.y), c = w.ground(n_.x, n_.y + e) - w.ground(n_.x, n_.y - e); if (g - n_.z > .5f) { const float l = std::hypot(a, c); n = l > .05f ? V{ -a / l, -c / l, 0 } : V{ 0, 0, 1 }; } else { const float l = std::sqrt(a * a + c * c + 4 * e * e); n = { -a / l, -c / l, 2 * e / l }; } // a wall, or a slope
            const V v = b.Going(p); const float into = Dot(v, n), deep = n.z > .5f ? g - p.z : 0; if (into >= 0 && deep <= 0) continue; const V arm = p - b.at; const float eff = 1 / (1 / b.mass + Dot(n, Cross(b.Turn(Cross(arm, n)), arm))); float j = std::max(0.f, -into * (into < -1 ? 1.15f : 1.f) + std::max(0.f, deep) * 4) * eff * .5f; b.Push(n * j, p); V t = v - n * into; const float slides = Len(t); if (slides > 1e-3f) b.Push(t * (-std::min(.5f * j, slides * eff * .5f) / slides), p); if (into < -1.6f) Strain(b, j / .006f * std::fabs(Dot(arm, b.ax[longest])) * .5f, longest); }
        b.at += b.goes * dt; const V s = b.spins * (dt * .5f); const float x = b.q[0], y = b.q[1], z = b.q[2], q = b.q[3]; b.q[0] += s.x * q + s.y * z - s.z * y; b.q[1] += s.y * q + s.z * x - s.x * z; b.q[2] += s.z * q + s.x * y - s.y * x; b.q[3] += -s.x * x - s.y * y - s.z * z; const float l = 1 / std::sqrt(b.q[0] * b.q[0] + b.q[1] * b.q[1] + b.q[2] * b.q[2] + b.q[3] * b.q[3]); for (float& c : b.q) c *= l;
        b.still = Len(b.goes) < .08f && Len(b.spins) < .15f ? b.still + dt : 0; if (b.still > 1.5f && !under) { b.asleep = true; b.goes = b.spins = {}; }
    }
    // bent by so much (N m) over its longest way: more than its strength, and it breaks
    void Strain(Body& b, float moment, int longest) { const float h[3] = { b.half.x, b.half.y, b.half.z }, wide = 2 * std::max(h[(longest + 1) % 3], h[(longest + 2) % 3]), thin = 2 * std::min(h[(longest + 1) % 3], h[(longest + 2) % 3]); b.strained = std::max(b.strained, 6 * moment / (wide * thin * thin) / kKinds[b.kind].breaks); }
    void Break(const Body& b, std::vector<Body>& born)
    {
        const float h[3] = { b.half.x, b.half.y, b.half.z }; const int way = h[0] >= h[1] && h[0] >= h[2] ? 0 : h[1] >= h[2] ? 1 : 2; const float cut = .35f + .3f * Rnd(), lost = .01f; ++broke; crumbs.push_back({ b.at.x, b.at.y, b.Volume() * lost, kKinds[b.kind].dust });
        for (int k = 0; k < 2; ++k) { Body c = b; const float part = (k ? 1 - cut : cut) * (1 - lost); float n[3] = { h[0], h[1], h[2] }; n[way] *= part; c.half = { n[0], n[1], n[2] }; c.at = b.at + b.ax[way] * ((k ? cut : cut - 1) * h[way]); c.goes = b.Going(c.at); c.spins += V{ Rnd() - .5f, Rnd() - .5f, Rnd() - .5f } * .8f; c.strained = 0; c.still = 0; c.id = ++ids_; c.Settle(); born.push_back(c); }
    }
    // each against those next to it: as balls as wide as they are thin, strung along them
    void Meet(float dt)
    {
        struct Ball { V p; float r; int who; }; static thread_local std::vector<Ball> balls; balls.clear(); float widest = .1f; for (int i = 0; i < int(all.size()); ++i) { const Body& b = all[i]; const float h[3] = { b.half.x, b.half.y, b.half.z }; const int a = h[0] >= h[1] && h[0] >= h[2] ? 0 : h[1] >= h[2] ? 1 : 2; int m = (a + 1) % 3, t = (a + 2) % 3; if (h[m] < h[t]) std::swap(m, t); const float r = std::max(h[t], h[m] * .5f); const int n = std::min(6, 1 + int((h[a] - r) / r + .5f)), o = std::min(3, 1 + int((h[m] - r) / r + .5f)); for (int x = 0; x < n; ++x) for (int y = 0; y < o; ++y) balls.push_back({ b.at + b.ax[a] * ((n > 1 ? 2.f * x / (n - 1) - 1 : 0) * (h[a] - r)) + b.ax[m] * ((o > 1 ? 2.f * y / (o - 1) - 1 : 0) * (h[m] - r)), r, i }); widest = std::max(widest, r); }
        const float cell = 2 * widest; static thread_local std::unordered_multimap<uint64_t, int> in; in.clear(); const auto key = [&](int x, int y, int z) { return uint64_t(uint32_t(x) & 0x1fffff) << 42 | uint64_t(uint32_t(y) & 0x1fffff) << 21 | (uint32_t(z) & 0x1fffff); }; const auto of = [&](float v) { return int(std::floor(v / cell)); };
        for (int i = 0; i < int(balls.size()); ++i) { const Ball& a = balls[i]; for (int x = -1; x <= 1; ++x) for (int y = -1; y <= 1; ++y) for (int z = -1; z <= 1; ++z) { const auto r = in.equal_range(key(of(a.p.x) + x, of(a.p.y) + y, of(a.p.z) + z)); for (auto k = r.first; k != r.second; ++k) { const Ball& c = balls[k->second]; if (c.who == a.who) continue; Body &p = all[a.who], &q = all[c.who]; if (p.asleep && q.asleep) continue; const V t = c.p - a.p; const float l = Len(t), deep = a.r + c.r - l; if (deep <= 0 || l < 1e-4f) continue; const V n = t * (1 / l), m = a.p + n * (a.r - deep * .5f); const float into = Dot(q.Going(m) - p.Going(m), n), j = std::max(0.f, -into * 1.1f + std::min(deep * 3, .6f)) / (1 / p.mass + 1 / q.mass + Dot(n, Cross(p.Turn(Cross(m - p.at, n)), m - p.at)) + Dot(n, Cross(q.Turn(Cross(m - q.at, n)), m - q.at))); if (j <= 0) continue; p.Push(n * -j, m); q.Push(n * j, m); if (into < -.1f) p.asleep = q.asleep = false; if (into < -1) for (Body* b : { &p, &q }) { const float h[3] = { b->half.x, b->half.y, b->half.z }; const int w = h[0] >= h[1] && h[0] >= h[2] ? 0 : h[1] >= h[2] ? 1 : 2; Strain(*b, j / .006f * std::max(std::fabs(Dot(m - b->at, b->ax[w])), h[w] * .25f) * .5f, w); } } } in.emplace(key(of(a.p.x), of(a.p.y), of(a.p.z)), i); } (void)dt;
    }
};
} // namespace cwater::debris
