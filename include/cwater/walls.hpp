// What stands in the way of the air (gas.hpp): walls, ceilings, doorways, in every size of cells it comes in, asked by rays along all three axes (walk.hpp's Surface), or taken from solids. In blocks of 16 cells across, each worked out once,
// beside everything else, nearest first, and then kept.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>
#include "gas.hpp"
#include "chart.hpp"
#include "walk.hpp"
namespace cwater::gas {
class Walls
{
public:
    static constexpr int kB = 16; struct Block { uint16_t row[kB * kB] = {}; }; // one bit for each cell
    const ground::Surface* surface = nullptr; float (*top)(const ground::Solid&, float, float) = nullptr; // rays, or solids with what says how high one is there
    ~Walls() { Stop(); }
    void Stop() { { std::lock_guard g(m_); quit_ = true; } cv_.notify_all(); for (auto& t : t_) if (t.joinable()) t.join(); t_.clear(); quit_ = false; }
    void Forget(const ground::Surface* s) { Stop(); had_.clear(); want_.clear(); surface = s; ++made; } // another map
    std::atomic<uint32_t> made{ 1 }; // goes up whenever something new is known
    // The cells of a level's box, for the graphics card: x fastest, a bit each, every cell at its own place whatever box it is in (drops.comp, Gas)
    void Box(int level, const int* at, uint32_t* out)
    {
        if (t_.empty()) for (int i = 0; i < 3; ++i) t_.emplace_back([this] { Work(); }); std::lock_guard g(m_); memset(out, 0, kX * kY * kZ / 8); std::vector<std::pair<float, uint64_t>> need;
        for (int z = 0; z < kZ / kB; ++z) for (int y = 0; y < kY / kB; ++y) for (int x = 0; x < kX / kB; ++x) { const int b[3] = { (at[0] >> 4) + x, (at[1] >> 4) + y, (at[2] >> 4) + z }; const uint64_t k = Key(level, b); const auto q = had_.find(k); if (q == had_.end()) { const float d = std::hypot(x + .5f - kX / kB / 2, y + .5f - kY / kB / 2, z + .5f - kZ / kB / 2); need.push_back({ d, k }); continue; } const Block& w = *q->second; for (int j = 0; j < kB; ++j) for (int i = 0; i < kB; ++i) { const int Z = ((b[2] * kB + j) & (kZ - 1)), Y = ((b[1] * kB + i) & (kY - 1)), X = (b[0] * kB) & (kX - 1); out[((Z * kY + Y) * kX + X) >> 5] |= uint32_t(w.row[j * kB + i]) << (X & 31); } }
        std::sort(need.begin(), need.end(), [](const auto& a, const auto& b) { return a.first > b.first; }); auto& q = want_[level]; q.clear(); for (const auto& n : need) q.push_back(n.second); if (!q.empty()) cv_.notify_all();
    }
    bool Ready() { std::lock_guard g(m_); for (auto& q : want_) if (!q.second.empty()) return false; return busy_ == 0; }
    void Make(int level, const int* b, Block& w) const // one block of cells
    {
        const float h = kCells[level], o[3] = { b[0] * kB * h, b[1] * kB * h, b[2] * kB * h }; const auto set = [&](int x, int y, int z) { w.row[z * kB + y] |= uint16_t(1u << x); };
        if (!surface) { for (const auto& s : ground::g_world) { float e[3]; for (int i = 0; i < 3; ++i) e[i] = std::max(0.f, (h - (s.box[i + 3] - s.box[i])) * .5f); int lo[3], hi[3]; bool any = true; for (int i = 0; i < 3; ++i) { lo[i] = std::max(0, int(std::ceil((s.box[i] - e[i] - o[i]) / h - .5f))); hi[i] = std::min(kB - 1, int(std::floor((s.box[i + 3] + e[i] - o[i]) / h - .5f))); any &= lo[i] <= hi[i]; } if (!any) continue; for (int y = lo[1]; y <= hi[1]; ++y) for (int x = lo[0]; x <= hi[0]; ++x) { const float t = s.cuts && top ? top(s, o[0] + (x + .5f) * h, o[1] + (y + .5f) * h) : 1e9f; for (int z = lo[2]; z <= hi[2]; ++z) if (o[2] + (z + .5f) * h < t) set(x, y, z); } } return; }
        if (const ground::Mesh* whole = surface->chart ? surface->chart->Whole() : nullptr) { if (h < 5) { whole->Cells(o, h, kB, set); return; } /* cells as large as houses: a street would be shut by the walls along it. Only the ground counts there, the lowest of what one sees from above */ for (int y = 0; y < kB; ++y) for (int x = 0; x < kB; ++x) { float low = 1e9f; for (int i = 0; i < 9; ++i) { const float z = whole->Height(o[0] + (x + (i % 3 + .5f) / 3) * h, o[1] + (y + (i / 3 + .5f) / 3) * h, 1e8f); if (z > -1e8f) low = std::min(low, z); } if (low < 1e8f) for (int z = 0; z < kB; ++z) if (o[2] + (z + 1) * h < low + h * .25f) set(x, y, z); } return; }
        for (int axis = 0; axis < 3; ++axis) for (int j = 0; j < kB; ++j) for (int i = 0; i < kB; ++i) { const int u = (axis + 1) % 3, v = (axis + 2) % 3; float a[3], e[3]; a[u] = e[u] = o[u] + (i + .5f) * h; a[v] = e[v] = o[v] + (j + .5f) * h; const float all = kB * h; e[axis] = o[axis] + all; float gone = 0; for (int n = 0; n < 40 && gone < all - .001f; ++n) { a[axis] = o[axis] + gone; const float t = surface->Way(a, e); if (t >= 1) break; const float hit = gone + t * (all - gone); int c[3]; c[u] = i; c[v] = j; c[axis] = std::min(kB - 1, int((hit + .004f) / h)); set(c[0], c[1], c[2]); gone = std::max(hit + .02f, (c[axis] + 1) * h + .0005f); } }
    }
private:
    static uint64_t Key(int l, const int* b) { return uint64_t(l) << 60 | uint64_t(b[0] & 0xfffff) << 40 | uint64_t(b[1] & 0xfffff) << 20 | uint64_t(b[2] & 0xfffff); }
    void Work() { for (;;) { uint64_t k = 0; { std::unique_lock g(m_); cv_.wait(g, [&] { if (quit_) return true; for (auto& q : want_) if (!q.second.empty()) return true; return false; }); if (quit_) return; for (int l = 0; l < kLevels; ++l) if (auto& q = want_[l]; !q.empty()) { k = q.back(); q.pop_back(); break; } ++busy_; } int b[3]; for (int i = 0; i < 3; ++i) { b[i] = int(k >> (40 - 20 * i) & 0xfffff); if (b[i] & 0x80000) b[i] -= 0x100000; } auto w = std::make_unique<Block>(); Make(int(k >> 60), b, *w); { std::lock_guard g(m_); had_[k] = std::move(w); --busy_; } ++made; } }
    std::unordered_map<uint64_t, std::unique_ptr<Block>> had_; std::unordered_map<int, std::vector<uint64_t>> want_; std::mutex m_; std::condition_variable cv_; std::vector<std::thread> t_; bool quit_ = false; int busy_ = 0;
};
} // namespace cwater::gas
