// The ground of a whole map, once and for all: in squares of 12.5 cm, from rays (walk.hpp's Surface). First on foot, outwards from where somebody stands, over steps and kerbs, under arches, along every street; then from
// above, whatever could not be reached that way: roofs, cars, crates, the tops of walls. So each place has one height, nothing is left out, and water that lands on a roof runs off it. It is worked out beside everything else, nearest
// first, and can be kept in a file: the next time it is there at once.
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
#include "mesh.hpp"
#include "walk.hpp"
namespace cwater::ground {
class Chart
{
public:
    static constexpr float kCell = .125f; static constexpr int kTile = 64, kTiles = 160; // tiles of 8 m, 1,280 m from one side to the other
    struct Tile { float z[kTile * kTile]; uint8_t kind[kTile * kTile], made[kTile * kTile]; }; // kind: 0 not known, 1 something stands in the way, 2 reached on foot, 3 seen from above
    std::atomic<float> near_{ 0 }; std::atomic<bool> done{ false }, quit{ false }; std::atomic<int> cells{ 0 }, above{ 0 }; std::string file; double took = 0; bool fromFile = false, drawn = false; /* it is known as its triangles */ float start[3] = {};
    ~Chart() { quit = true; if (t_.joinable()) t_.join(); }
    // Begins: from where somebody stands (metres). path: where it is kept, or nothing; stamp: what has to be the same for a kept one to be right
    void Begin(const Surface& s, const float* stands, const std::string& path = {}, uint64_t stamp = 0) { memcpy(start, stands, 12); west_ = int(std::floor(stands[0] / 8)) - kTiles / 2; south_ = int(std::floor(stands[1] / 8)) - kTiles / 2; file = path; stamp_ = stamp; for (auto& q : tile_) q = nullptr; t_ = std::thread([this, &s] { const auto a = std::chrono::steady_clock::now(); { auto m = std::make_unique<Mesh>(); if (m->Build(s, quit)) { mesh_ = std::move(m); drawn = true; } } if (quit || drawn) ; else if (Load()) fromFile = true; else { Foot(s); if (!quit) Above(s); if (!quit) Save(); } took = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count(); if (!quit) near_ = 1e9f; done = true; }); }
    // How high it is there, and what is known about the place; 0 for what is not known (yet)
    int At(float x, float y, float& z, uint8_t& made) const { return Cell(int(std::floor(x / kCell)), int(std::floor(y / kCell)), z, made); }
    const Mesh* Whole() const { return done && drawn ? mesh_.get() : nullptr; }
    // For a map known as triangles: works the ground of this piece out; At, Cell and Square then speak of it
    void Prepare(const float* box, const float* stands) const { const Mesh* m = Whole(); if (!m) return; auto l = m->Rounds(box[0], box[1], std::max(box[2] - box[0], box[3] - box[1]), stands, kLevels); std::shared_ptr<const Mesh::Patch> p = l->p[0]; m->Forget((box[0] + box[2]) / 2, (box[1] + box[3]) / 2, std::max(box[2] - box[0], box[3] - box[1]) * 2); { std::lock_guard<std::mutex> g(patchLock_); patch_ = p; levels_ = l; } ++turn_; }
    static constexpr int kLevels = 3; /* floors above each other in one place */ std::shared_ptr<const Mesh::Levels> All() const { std::lock_guard<std::mutex> g(patchLock_); return levels_; }
    std::shared_ptr<const Mesh::Patch> Last() const { std::lock_guard<std::mutex> g(patchLock_); return patch_; }
    int Cell(int X, int Y, float& z, uint8_t& made) const { if (drawn) { static thread_local std::shared_ptr<const Mesh::Patch> p; static thread_local const Chart* whose = nullptr; static thread_local unsigned had = 0; if (whose != this || had != turn_) { had = turn_; whose = this; p = Last(); } if (!p || !p->In(X, Y)) return 0; const size_t k = size_t(Y - p->Y0) * p->n + (X - p->X0); z = p->z[k]; made = p->made[k]; return p->kind[k]; } const Tile* t = Of(X, Y); if (!t) return 0; const int k = In(X, Y); z = t->z[k]; made = t->made[k]; return t->kind[k]; }
    bool Known(float x, float y, float r) const { if (done) return true; return std::max(std::fabs(x - start[0]), std::fabs(y - start[1])) + r < near_; } // is all of it known for so far round?
    // One square of a field: four of ours. Where a good part of it is high it is high; otherwise as high as the lower ones are on average
    float Square(int X, int Y, uint8_t& made, uint8_t& kind, const Mesh::Patch* of = nullptr) const { float z[4]; int n = 0; kind = 0; for (int i = 0; i < 4; ++i) { uint8_t m = 0; float q = 0; int k; if (of) { const int x = X + (i & 1), y = Y + (i >> 1); if (!of->In(x, y)) continue; const size_t c = size_t(y - of->Y0) * of->n + (x - of->X0); k = of->kind[c]; q = of->z[c]; m = of->made[c]; if (k < 2) continue; } else k = Cell(X + (i & 1), Y + (i >> 1), q, m); if (!k) continue; z[n++] = q; made = m; kind = std::max<uint8_t>(kind, uint8_t(k)); } if (!n) return -1e9f; std::sort(z, z + n); const float low = z[0], high = z[n - 1]; if (high - low < .25f) { float s = 0; for (int i = 0; i < n; ++i) s += z[i]; return s / n; } float s = 0; int c = 0; const bool up = n >= 2 && z[n - 2] > low + .25f; for (int i = 0; i < n; ++i) if (up ? z[i] > high - .25f : z[i] < low + .25f) s += z[i], ++c; return s / c; }
private:
    std::unique_ptr<Mesh> mesh_; mutable std::shared_ptr<const Mesh::Patch> patch_; mutable std::shared_ptr<const Mesh::Levels> levels_; mutable std::mutex patchLock_; mutable std::atomic<unsigned> turn_{ 1 };
    std::thread t_; std::atomic<Tile*> tile_[kTiles * kTiles] = {}; std::vector<std::unique_ptr<Tile>> own_; int west_ = 0, south_ = 0; uint64_t stamp_ = 0;
    static int Fl(int a) { return a >= 0 ? a / kTile : -((-a + kTile - 1) / kTile); } static int In(int X, int Y) { return (Y & (kTile - 1)) * kTile + (X & (kTile - 1)); }
    Tile* Of(int X, int Y) const { const int a = Fl(X) - west_, b = Fl(Y) - south_; return a < 0 || b < 0 || a >= kTiles || b >= kTiles ? nullptr : tile_[b * kTiles + a].load(std::memory_order_acquire); }
    Tile* Have(int X, int Y) { const int a = Fl(X) - west_, b = Fl(Y) - south_; if (a < 1 || b < 1 || a >= kTiles - 1 || b >= kTiles - 1) return nullptr; auto& q = tile_[b * kTiles + a]; if (!q.load(std::memory_order_relaxed)) { own_.push_back(std::make_unique<Tile>()); memset(own_.back().get(), 0, sizeof(Tile)); q.store(own_.back().get(), std::memory_order_release); } return q; }
    template <class F> void All(size_t n, F&& f) const // f(i) for each of them, on all the threads one can spare
    {
        const int hands = n < 64 ? 1 : std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 8); std::atomic<size_t> next{ 0 }; const auto work = [&] { for (;;) { const size_t a = next.fetch_add(32); if (a >= n) return; for (size_t i = a; i < std::min(n, a + 32); ++i) f(i); } }; std::vector<std::thread> t; for (int k = 1; k < hands; ++k) t.emplace_back([&] {
#ifdef _WIN32
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
            work(); }); work(); for (auto& q : t) q.join();
    }
    // How high it is there, as seen from that height: the highest of three places in the square, so that what is thin is not missed
    static bool Below(const Surface& s, float x, float y, float from, float reach, float& z, uint8_t& m) { static const float o[3][2] = { { 0, 0 }, { .04f, .035f }, { -.035f, -.04f } }; bool is = false; z = -1e9f; for (const auto& q : o) { float h; uint8_t n; if (s.Down(x + q[0], y + q[1], from, reach, h, n) && h > z) z = h, m = n, is = true; } return is; }
    static bool Over(const Surface& s, float ax, float ay, float az, float bx, float by, float& z, uint8_t& m) // from ground to the square beside it: two rays next to each other, at three heights
    {
        const float sx = (by - ay) / kCell * .035f, sy = (ax - bx) / kCell * .035f; for (float up : Walk::kHigh) { bool free_ = true; for (int k = -1; k < 2 && free_; k += 2) { const float a[3] = { ax + sx * k, ay + sy * k, az + up }, b[3] = { bx + sx * k, by + sy * k, az + up }; free_ = s.Way(a, b) >= 1; } if (!free_ || !Below(s, bx, by, az + up, 60, z, m)) continue; if (z > az + up - .01f) return false; /* (that would be inside something) */ for (float high : { .12f, .45f }) for (int k = 0; k < 2; ++k) { const float a[3] = { bx - (k ? 0 : .06f), by - (k ? .06f : 0), z + high }, b[3] = { bx + (k ? 0 : .06f), by + (k ? .06f : 0), z + high }; if (s.Way(a, b) < 1) return false; } /* something thin stands in the square: it is taken from above, as high as it is */ return true; }
        return false;
    }
    void Foot(const Surface& s)
    {
        struct New { int X, Y; float z; uint8_t m, is; }; const int SX = int(std::floor(start[0] / kCell)), SY = int(std::floor(start[1] / kCell)); float z; uint8_t m = 0; if (!Below(s, (SX + .5f) * kCell, (SY + .5f) * kCell, start[2] + .5f, 60, z, m)) z = start[2]; Tile* t = Have(SX, SY); if (!t) return; t->z[In(SX, SY)] = z; t->made[In(SX, SY)] = m; t->kind[In(SX, SY)] = 2; std::vector<std::pair<int, int>> now{ { SX, SY } }, next; std::vector<New> found; static const int kX[] = { 1, -1, 0, 0 }, kY[] = { 0, 0, 1, -1 }; int many = 1;
        while (!now.empty() && !quit) { found.assign(now.size() * 4, New{}); All(now.size(), [&](size_t i) { const auto [X, Y] = now[i]; float az; uint8_t am; Cell(X, Y, az, am); for (int k = 0; k < 4; ++k) { const int x = X + kX[k], y = Y + kY[k]; float bz; uint8_t bm; if (Cell(x, y, bz, bm) == 2) continue; New& o = found[i * 4 + k]; o.X = x; o.Y = y; o.m = 0; o.is = Over(s, (X + .5f) * kCell, (Y + .5f) * kCell, az, (x + .5f) * kCell, (y + .5f) * kCell, o.z, o.m) ? 2 : 1; } });
            next.clear(); int close = 1 << 30; for (const New& o : found) { if (!o.is) continue; Tile* q = Have(o.X, o.Y); if (!q) continue; const int k = In(o.X, o.Y); if (q->kind[k] == 2) continue; if (o.is == 2) { q->z[k] = o.z; q->made[k] = o.m; q->kind[k] = 2; next.push_back({ o.X, o.Y }); ++many; } else q->kind[k] = 1; } for (const auto& q : next) close = std::min(close, std::max(std::abs(q.first - SX), std::abs(q.second - SY))); if (!next.empty()) near_ = std::max(near_.load(), close * kCell); cells = many; now.swap(next); }
    }
    void Above(const Surface& s) // what is left, from above: everywhere within the tiles one has come to, and a tile further
    {
        std::vector<std::pair<int, int>> tiles; for (int b = 1; b < kTiles - 1; ++b) for (int a = 1; a < kTiles - 1; ++a) { bool is = false; for (int j = -1; j <= 1 && !is; ++j) for (int i = -1; i <= 1 && !is; ++i) if (const Tile* t = tile_[(b + j) * kTiles + a + i]) for (int k = 0; k < kTile * kTile && !is; k += 7) is = t->kind[k] == 2; if (is) tiles.push_back({ a, b }); } float top = start[2]; for (const auto& q : own_) for (int k = 0; k < kTile * kTile; k += 5) if (q->kind[k] == 2) top = std::max(top, q->z[k]);
        for (const auto& q : tiles) Have((q.first + west_) * kTile, (q.second + south_) * kTile); std::atomic<int> many{ 0 }; All(tiles.size(), [&](size_t i) { if (quit) return; Tile& t = *tile_[tiles[i].second * kTiles + tiles[i].first]; const int X = (tiles[i].first + west_) * kTile, Y = (tiles[i].second + south_) * kTile; for (int y = 0; y < kTile; ++y) for (int x = 0; x < kTile; ++x) { const int k = y * kTile + x; if (t.kind[k] == 2) continue; float z; uint8_t m = 0; if (!Below(s, (X + x + .5f) * kCell, (Y + y + .5f) * kCell, top + 45, 120, z, m)) { t.kind[k] = 0; continue; } t.z[k] = z; t.made[k] = m; t.kind[k] = 3; ++many; } }); above = many.load();
    }
    static constexpr uint32_t kSign = 0x31544843; // CHT1
    void Save() const { if (file.empty()) return; const std::string part = file + ".part"; FILE* f = fopen(part.c_str(), "wb"); if (!f) return; uint32_t n = 0; for (const auto& q : tile_) n += q != nullptr; fwrite(&kSign, 4, 1, f); fwrite(&stamp_, 8, 1, f); fwrite(&n, 4, 1, f); const int32_t at[2] = { west_, south_ }, much[2] = { cells.load(), above.load() }; fwrite(at, 4, 2, f); fwrite(much, 4, 2, f); for (int i = 0; i < kTiles * kTiles; ++i) if (const Tile* t = tile_[i]) { fwrite(&i, 4, 1, f); fwrite(t, sizeof(Tile), 1, f); } const bool good = !ferror(f); fclose(f); if (good) { remove(file.c_str()); rename(part.c_str(), file.c_str()); } else remove(part.c_str()); }
    bool Load() { if (file.empty()) return false; FILE* f = fopen(file.c_str(), "rb"); if (!f) return false; uint32_t sign = 0, n = 0; uint64_t stamp = 0; int32_t at[2] = {}, much[2] = {}; bool good = fread(&sign, 4, 1, f) == 1 && sign == kSign && fread(&stamp, 8, 1, f) == 1 && stamp == stamp_ && fread(&n, 4, 1, f) == 1 && n <= kTiles * kTiles && fread(at, 4, 2, f) == 2 && fread(much, 4, 2, f) == 2; if (good) { west_ = at[0]; south_ = at[1]; for (uint32_t k = 0; k < n && good; ++k) { int i = -1; good = fread(&i, 4, 1, f) == 1 && i >= 0 && i < kTiles * kTiles; if (!good) break; own_.push_back(std::make_unique<Tile>()); good = fread(own_.back().get(), sizeof(Tile), 1, f) == 1; if (good) tile_[i].store(own_.back().get(), std::memory_order_release); } } fclose(f); if (!good) { for (auto& q : tile_) q = nullptr; own_.clear(); west_ = int(std::floor(start[0] / 8)) - kTiles / 2; south_ = int(std::floor(start[1] / 8)) - kTiles / 2; return false; } cells = much[0]; above = much[1]; return true; }
};
} // namespace cwater::ground
