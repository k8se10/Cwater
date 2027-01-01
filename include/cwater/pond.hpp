// A piece of the world with a fluid in it: the calculation (flow.hpp) over the ground one gives it (ground.hpp), on a thread of its own. Nothing here knows of a graphics card or a game.
#pragma once
#ifdef _WIN32
#include <windows.h>
#endif
#include <chrono>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <thread>
#include "flow.hpp"
#include "heat.hpp"
#include "clot.hpp"
#include "looks.hpp"
#include "ground.hpp"
#include "walk.hpp"
#ifndef CWATER_LAND
#define CWATER_LAND 960
#endif
namespace cwater {
struct Blast { float at[3], reach, power; };
inline void Quietly(bool yes) { (void)yes;
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), yes ? THREAD_PRIORITY_BELOW_NORMAL : THREAD_PRIORITY_NORMAL);
#endif
} // a river that has to fill first does not take the processor from anybody
// ---- the pool, on its own thread: each picture it is handed what fell, and hands over how it stands
struct Pond {
    flow::Water w; std::vector<float> shown; struct Came { uint32_t i; float metres, east, north, down; }; std::vector<Came> fell; std::vector<flow::Push> in; std::vector<flow::Water::Shove> shove; std::vector<Blast> blast; float lowest = 0, highest = 0, step = 0, ms = 0, gravity = 9.81f, pour = 0, drainR = 2; fluid::Thick thick; heat::Layer heat; clot::Layer clot; float clots = 1; /* how many times as fast as it really does */ int which = 0, was_ = -1; float warmth = 15, warmthWas = 15; bool hot = false; struct Fire { float x, y, r, C; }; std::vector<Fire> fires; std::vector<uint32_t> glows; double volume = 0; bool running = true; bool empty = false; int dirt = 0, dirtWas = -1; std::vector<flow::Pour> pours; struct Twist { float x, y, r, speed; }; std::vector<Twist> twist;
    std::thread t; std::mutex m; std::condition_variable go, done; bool work = false, quit = false;
    static uint32_t Half(float v) { union { float f; uint32_t u; } q{ v }; const uint32_t s = q.u >> 16 & 0x8000; const int e = int(q.u >> 23 & 255) - 112; return e <= 0 ? s : e >= 31 ? s | 0x7bff : s | uint32_t(e) << 10 | (q.u >> 13 & 1023); }
    const ground::Field* field = nullptr; bool shut = false, waves = false; double lived = 0; std::atomic<bool> ready{ false }, asked{ false };
    static float Under(const ground::Solid& s, float X, float Y) { return s.hangs ? -99.f : Top(s, X, Y); } // (what hangs above the water is no ground for it)
    static float Thin(const ground::Solid& s, float X, float Y, float cell) { if (s.box[3] - s.box[0] < cell && std::fabs(X - (s.box[0] + s.box[3]) / 2) <= cell / 2 + .001f) X = (s.box[0] + s.box[3]) / 2; if (s.box[4] - s.box[1] < cell && std::fabs(Y - (s.box[1] + s.box[4]) / 2) <= cell / 2 + .001f) Y = (s.box[1] + s.box[4]) / 2; return Under(s, X, Y); } // a wall thinner than a square is a wall all the same
    void Lay(const ground::Field& f) // the ground of this field, and what each square of it is made of
    {
        if (f.surface) { walk.Go(*f.surface, f.box, f.stands); w.ground = edge = walk.ground; for (size_t i = 0; i < w.ground.size(); ++i) { const auto& m = ground::kMaterials[std::min<size_t>(walk.made[i], std::size(ground::kMaterials) - 1)]; w.Made(i, std::max(m.manning, f.rough), m.drinks, m.dry); } Show(); return; }
        field = &f; const float* b = f.box; const float cell = .25f; w.rough = f.rough; w.Make(int((b[2] - b[0]) / cell + .5f), int((b[3] - b[1]) / cell + .5f), cell, b[0], b[1]); std::fill(w.ground.begin(), w.ground.end(), -4.f); std::vector<uint8_t> made(w.ground.size(), 0);
        for (const auto& s : ground::g_world) { if (s.box[0] > b[2] || s.box[3] < b[0] || s.box[1] > b[3] || s.box[4] < b[1]) continue; const int x0 = std::max(0, int((s.box[0] - b[0]) / cell)), x1 = std::min(w.w - 1, int((s.box[3] - b[0]) / cell)), y0 = std::max(0, int((s.box[1] - b[1]) / cell)), y1 = std::min(w.h - 1, int((s.box[4] - b[1]) / cell)); for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) { const float z = Thin(s, b[0] + (x + .5f) * cell, b[1] + (y + .5f) * cell, cell); float& g = w.ground[w.At(x, y)]; if (z > g) { g = z; made[w.At(x, y)] = uint8_t(s.colour >> 24); } } }
        for (size_t i = 0; i < made.size(); ++i) { const auto& m = ground::kMaterials[made[i]]; w.Made(i, std::max(m.manning, made[i] ? 0.f : f.rough), m.drinks, m.dry); } Gaps(f); edge = w.ground; if (f.level > -50) for (int y = 1; y < w.h - 1; ++y) for (int x = 1; x < w.w - 1; ++x) if (w.x0 + (x + .5f) * cell < f.upto) { const size_t i = w.At(x, y); w.depth[i] = std::max(0.f, f.level - w.ground[i]); } if (f.gated) Gate(true); shown.assign(w.ground.size() * 4, 0); Show();
    }
    void Gaps(const ground::Field& f) // an opening narrower than a square is one all the same: between two walls, where the middle of a square is in the wall but a good part of it is free. It stays a square wide and gets as much rougher as it is really narrower (as much runs through by Manning)
    {
        const float* b = f.box; const float cell = w.cell; std::vector<const ground::Solid*> near_; for (const auto& s : ground::g_world) if (!s.hangs && s.box[0] < b[2] && s.box[3] > b[0] && s.box[1] < b[3] && s.box[4] > b[1]) near_.push_back(&s);
        std::vector<std::vector<const ground::Solid*>> in(size_t(w.w / 8 + 1) * (w.h / 8 + 1)); const int A = w.w / 8 + 1, B = w.h / 8 + 1; for (const auto* s : near_) for (int j = std::max(0, int((s->box[1] - b[1]) / cell / 8)); j <= std::min(B - 1, int((s->box[4] - b[1]) / cell / 8)); ++j) for (int i = std::max(0, int((s->box[0] - b[0]) / cell / 8)); i <= std::min(A - 1, int((s->box[3] - b[0]) / cell / 8)); ++i) in[size_t(j) * A + i].push_back(s);
        struct Gap { size_t i; float z, open; }; std::vector<Gap> gaps; const auto was = w.ground;
        for (int y = 2; y < w.h - 2; ++y) for (int x = 2; x < w.w - 2; ++x) { const size_t i = w.At(x, y); const float g = was[i]; for (int way = 0; way < 2; ++way) { const size_t o = way ? size_t(w.w) : 1; if (std::max(was[i - o], was[i - 2 * o]) < g - .5f && std::max(was[i + o], was[i + 2 * o]) < g - .5f) continue; if (was[i - o] < g - .5f || was[i + o] < g - .5f) continue; // (walls on both sides)
                float low = 1e9f; int free = 0; const auto& list = in[size_t(y / 8) * A + x / 8]; for (int k = 0; k < 10; ++k) { const float a = (k + .5f) / 10, X = b[0] + (x + (way ? .5f : a)) * cell, Y = b[1] + (y + (way ? a : .5f)) * cell; float z = -4; for (const auto* s : list) z = std::max(z, Thin(*s, X, Y, cell)); if (z < g - .5f) { ++free; low = std::min(low, z); } } if (free >= 3) { if (low < -3.9f) continue; gaps.push_back({ i, low, free / 10.f }); break; } } }
        for (const auto& k : gaps) { w.ground[k.i] = k.z; w.bed[k.i] /= k.open * k.open; } narrow = int(gaps.size());
    }
    int narrow = 0;
    void Gate(bool close) { if (!field->gated || close == shut) return; shut = close; for (int y = 0; y < w.h; ++y) for (int x = 0; x < w.w; ++x) { const float X = w.x0 + (x + .5f) * w.cell, Y = w.y0 + (y + .5f) * w.cell; if (X < field->gate[0] || X > field->gate[2] || Y < field->gate[1] || Y > field->gate[3]) continue; const size_t i = w.At(x, y); if (close) { w.depth[i] = 0; w.ground[i] = .6f; } else w.ground[i] = edge[i]; } }
    void Taps(float seconds) { for (int k = 0; k < field->taps; ++k) { const auto& t = field->tap[k]; w.Add({ t.x, t.y, t.r, t.rate }, seconds); } for (int k = 0; k < field->sinks; ++k) { const auto& t = field->sink[k]; w.Add({ t.x, t.y, t.r, -t.rate }, seconds); } }
    // Heat is worked out only where there is any: a hot fluid, or ground that was made hot
    void Warm()
    {
        if (which != was_ || std::fabs(warmth - warmthWas) > .5f) { auto f = fluid::kFluids[which]; const bool other = which != was_ && was_ >= 0; was_ = which; warmthWas = warmth; f.warm = warmth; const auto under = heat.under; heat.Start(w, f); if (under.size() == heat.under.size()) heat.under = under; w.stiff.assign(w.stiff.size(), 1.f); { const float s = fluid::kLooks[which].stain; w.stays = which > 1 && s > .25f ? .3f : 0.f; /* what has colour leaves a stain that does not go */ } clot.Start(w.depth.size()); hot = hot || warmth > 45 || f.sets > 100; if (other) { heat.Clear(w); std::fill(w.wet.begin(), w.wet.end(), 0.f); } }
        for (const auto& q : fires) { if (heat.warm.empty()) break; hot = true; const float R = q.r / w.cell; for (int y = std::max(1, int((q.y - w.y0) / w.cell - R)); y <= std::min(w.h - 2, int((q.y - w.y0) / w.cell + R)); ++y) for (int x = std::max(1, int((q.x - w.x0) / w.cell - R)); x <= std::min(w.w - 2, int((q.x - w.x0) / w.cell + R)); ++x) { const float l = std::hypot(x + .5f - (q.x - w.x0) / w.cell, y + .5f - (q.y - w.y0) / w.cell) / R; if (l < 1) { float& g = heat.under[w.At(x, y)]; g = std::max(g, heat.air + (q.C - heat.air) * std::min(1.f, 1.6f * (1 - l * l))); } } } fires.clear();
        steams = 0; if (hot && heat.f.boils < 1000) for (size_t i = 0; i < w.depth.size(); ++i) if (w.depth[i] > .0008f) steams = std::max(steams, std::max(heat.warm[i] - heat.air - 12, heat.boil[i] * 60)); /* is there any steam to see */
        glows.resize(w.depth.size()); if (which == clot::kBlood && !hot) { for (size_t i = 0; i < glows.size(); ++i) glows[i] = w.depth[i] > .0002f && i < clot.age.size() ? 400u | uint32_t(clot.set[i] * 254) << 16 | uint32_t(clot.Late(i) * 255) << 24 : 0u; return; } if (!hot) { std::fill(glows.begin(), glows.end(), 0u); return; } for (size_t i = 0; i < glows.size(); ++i) { const float C = w.depth[i] > .0008f ? heat.warm[i] : heat.under[i]; glows[i] = uint32_t(std::min(65535.f, std::max(0.f, C * 20))) | (which < 2 && w.depth[i] > .0008f ? uint32_t(std::min(255.f, std::max(0.f, heat.under[i]) / 6)) /* water has no skin: how hot the ground under it is */ : uint32_t((heat.rock[i] > .001f && w.depth[i] < .003f ? 1.f : std::min(.89f, heat.skin[i] * 12)) * 255)) << 16 | uint32_t(heat.boil[i] * 255) << 24; } // warmth in twentieths of a degree, skin, how hard it boils
    }
    void Live(float seconds) { const int n = std::min(8, w.Steps(seconds)); for (int s = 0; s < n; ++s) w.Step(seconds / n); w.Slump(); w.Foam(seconds); if (!field->level_or_taps()) w.RunOff(seconds, 20); if (hot) heat.Step(w, seconds); if (which == clot::kBlood) { clot.faster = clots; clot.Step(w, seconds, hot); } lived += seconds; } // one picture's worth
    float steams = 0; ground::Walk walk; // (ground that is only asked by rays)
    ~Pond() { { std::lock_guard<std::mutex> k(m); quit = true; } go.notify_one(); if (t.joinable()) t.join(); if (lander.joinable()) lander.join(); }
    void Make(const ground::Field& f) { field = &f; if (f.surface) { const float* b = f.box; w.rough = f.rough; w.Make(int((b[2] - b[0]) / .25f + .5f), int((b[3] - b[1]) / .25f + .5f), .25f, b[0], b[1]); edge = w.ground; shown.assign(w.ground.size() * 4, 0); } else Lay(f); t = std::thread([this] { if (field->surface) { Quietly(true); Lay(*field); Quietly(false); } if (field->warm > 0) { Quietly(true); while (lived < field->warm && !quit) { Taps(1 / 60.f); Live(1 / 60.f); } Quietly(false); Show(); } ready = true; Loop(); }); }
    std::vector<float> edge; // (the calculation makes walls of the outermost squares; what one sees there is the floor)
    void Show() { lowest = 1e9f; highest = -1e9f; for (size_t i = 0; i < w.depth.size(); ++i) { float* q = &shown[i * 4]; const bool high = edge[i] > field->roof; const float d = w.depth[i] + w.Filled(i) + (heat.rock.size() == w.depth.size() ? heat.rock[i] : 0.f); /* (what has set is seen as well) */ q[0] = edge[i] + (high ? 0 : d); q[1] = high ? 0 : d; const uint32_t uv = Half(w.u[i]) | Half(w.v[i]) << 16, f = uint32_t(std::min(1.f, w.foam[i]) * 255) | uint32_t(std::min(1.f, w.air[i] * 2) * 255) << 8 | uint32_t(std::min(1.f, w.wet[i]) * 254 + (w.wet[i] > 0 ? float((i * 2654435761u >> 20) & 255) / 256 : 0)) << 16 | uint32_t(std::min(1.f, w.mud[i] / 9) * 255) << 24; memcpy(q + 2, &uv, 4); memcpy(q + 3, &f, 4); if (q[1] > .0008f) { lowest = std::min(lowest, q[0]); highest = std::max(highest, q[0]); } } if (highest < lowest) lowest = highest = -100; }
    void Loop()
    {
        for (;;) { { std::unique_lock<std::mutex> k(m); go.wait(k, [this] { return work || quit; }); if (quit) return; } const auto a = std::chrono::steady_clock::now(); Land(); if (dirt != dirtWas) { static const float much[] = { 0, .25f, 1.1f, 4 }; w.Dirt(much[dirt]); dirtWas = dirt; } if (empty) { for (auto* q : { &w.depth, &w.u, &w.v, &w.foam, &w.air, &w.wet }) std::fill(q->begin(), q->end(), 0.f); heat.Clear(w); empty = false; }
            for (const auto& q : fell) if (edge[q.i] < field->roof) clot.Fresh(w, q.i, q.metres), w.Hit(q.i, q.metres, q.east, q.north, q.down); fell.clear(); for (const auto& q : blast) w.Blast(q.at[0], q.at[1], q.reach, q.power); blast.clear(); w.thick = thick; Warm(); w.gravity = std::max(.2f, gravity); w.Bodies(in.data(), int(in.size())); if (step > 0) { for (const auto& q : pours) { if (which == clot::kBlood && q.rate > 0) { const float r_ = std::max(q.r, w.cell), m_ = q.rate * step / (r_ * r_ * 1.05f); for (int y = int((q.y - r_ - w.y0) / w.cell); y <= int((q.y + r_ - w.y0) / w.cell); ++y) for (int x = int((q.x - r_ - w.x0) / w.cell); x <= int((q.x + r_ - w.x0) / w.cell); ++x) if (x > 0 && y > 0 && x < w.w - 1 && y < w.h - 1) clot.Fresh(w, w.At(x, y), m_); } w.Add(q, step); } if (running) Taps(step); for (const auto& q : twist) w.Turn(q.x, q.y, q.r, q.speed, step); for (const auto& q : shove) w.Drag(q, step); Live(step); pours.clear(); } Show(); volume = w.Volume(); ms += (std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - a).count() - ms) * .05f; { std::lock_guard<std::mutex> k(m); work = false; } done.notify_one(); }
    }
    void Wait() { std::unique_lock<std::mutex> k(m); done.wait(k, [this] { return !work; }); } void Start() { { std::lock_guard<std::mutex> k(m); work = true; } go.notify_one(); }
    bool In(float x, float y) const { return x > w.x0 && y > w.y0 && x < w.x0 + w.w * w.cell && y < w.y0 + w.h * w.cell; }
    // how high the ground is round the player, 96 metres across: made afresh when one has gone far enough
    std::vector<float> land; std::vector<uint32_t> paint; float landAt[2] = { 1e9f, 1e9f }; bool newLand = false; static constexpr float kCell = .1f; float want[2] = { 1e9f, 1e9f };
    static float Top(const ground::Solid& s, float X, float Y) { if (X < s.box[0] || X > s.box[3] || Y < s.box[1] || Y > s.box[4]) return -99; float z = s.box[5]; for (int k = 0; k < s.cuts; ++k) { const float* c = s.cut[k]; if (std::fabs(c[2]) < 1e-6f) { if (c[0] * X + c[1] * Y > c[3]) return -99; } else if (c[2] > 0) z = std::min(z, (c[3] - c[0] * X - c[1] * Y) / c[2]); } return z >= s.box[2] ? z : -99; }
    std::thread lander; std::atomic<int> laying{ 0 }; std::vector<float> land2; std::vector<uint32_t> paint2; float at2[2] = {}; // asked by rays it takes a while: beside everything else
    void Land() { if (field->surface) { if (laying == 2) { lander.join(); land.swap(land2); paint.swap(paint2); for (int i = 0; i < 2; ++i) landAt[i] = at2[i], from[i] = std::floor(at2[i] - CWATER_LAND * kCell / 2); newLand = true; laying = 0; } if (laying == 0 && (std::fabs(want[0] - landAt[0]) > 16 || std::fabs(want[1] - landAt[1]) > 16)) { laying = 1; at2[0] = want[0]; at2[1] = want[1]; lander = std::thread([this] { Quietly(true); walk.Fine(*field->surface, std::floor(at2[0] - CWATER_LAND * kCell / 2), std::floor(at2[1] - CWATER_LAND * kCell / 2), kCell, CWATER_LAND, land2, paint2); laying = 2; }); } return; }
        if (std::fabs(want[0] - landAt[0]) < 16 && std::fabs(want[1] - landAt[1]) < 16) return; const int n = CWATER_LAND; const float half = n * kCell / 2, x0 = std::floor(want[0] - half), y0 = std::floor(want[1] - half); land.assign(size_t(n) * n, -4.f); paint.assign(size_t(n) * n, 0x404040); for (const auto& s : ground::g_world) { const int a = std::max(0, int((s.box[0] - x0) / kCell)), b = std::min(n - 1, int((s.box[3] - x0) / kCell)), c = std::max(0, int((s.box[1] - y0) / kCell)), d = std::min(n - 1, int((s.box[4] - y0) / kCell)); for (int y = c; y <= d; ++y) for (int x = a; x <= b; ++x) { float& q = land[size_t(y) * n + x]; const float z = Top(s, x0 + (x + .5f) * kCell, y0 + (y + .5f) * kCell); if (z > q) { q = z; paint[size_t(y) * n + x] = s.colour; } } } landAt[0] = want[0]; landAt[1] = want[1]; from[0] = x0; from[1] = y0; newLand = true; } float from[2] = {};
};
} // namespace cwater
