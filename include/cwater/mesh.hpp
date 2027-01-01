// A whole map as its triangles, however large: kept as they are, sorted into tiles of 8 m, and what fills each column of 12.5 cm is worked out for a tile when somebody asks for it (after Mononen's Recast). Out of that come the
// ground round any place (Patch: on foot from where somebody stands, and what cannot be reached that way from above), and for the air what is wall and what is not.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <vector>
#include "walk.hpp"
namespace cwater::ground {
class Mesh
{
public:
    static constexpr float kCell = .125f, kTileM = 8; static constexpr int kTile = 64;
    struct Span { float lo, hi; uint8_t made, thin; }; // from where to where something is; what its top is made of; thin: less than 5 cm of it in this column (a bar, or the corner of a wall)
    struct Columns { uint32_t first[kTile * kTile + 1]; std::vector<Span> span; };
    struct Patch { int X0 = 0, Y0 = 0, n = 0, foot = 0, above = 0; std::vector<float> z; std::vector<uint8_t> kind, made; bool In(int X, int Y) const { return X >= X0 && Y >= Y0 && X < X0 + n && Y < Y0 + n; } }; // kind as Chart has it: 1 in the way, 2 on foot, 3 from above
    size_t Count() const { return made_.size(); }
    float low[3] = { 1e9f, 1e9f, 1e9f }, high[3] = { -1e9f, -1e9f, -1e9f };
    bool Build(const Surface& s, const std::atomic<bool>& quit)
    {
        if (s.Triangles([](const float* q, const uint8_t* m, int n, void* u) { auto& me = *static_cast<Mesh*>(u); me.xyz_.insert(me.xyz_.end(), q, q + size_t(n) * 9); if (m) me.made_.insert(me.made_.end(), m, m + n); else me.made_.insert(me.made_.end(), size_t(n), uint8_t(0)); return 1; }, this) < 1 || quit) return false;
        for (size_t i = 0; i < xyz_.size(); i += 3) for (int k = 0; k < 3; ++k) { const float v = xyz_[i + k]; if (!(std::fabs(v) < 2e4f)) continue; low[k] = std::min(low[k], v); high[k] = std::max(high[k], v); }
        a0_ = Tile_(low[0]); b0_ = Tile_(low[1]); na_ = Tile_(high[0]) - a0_ + 1; nb_ = Tile_(high[1]) - b0_ + 1; if (na_ < 1 || nb_ < 1 || double(na_) * nb_ > 4e7) return false;
        // which triangles reach into which tile: counted first, then put there
        from_.assign(size_t(na_) * nb_ + 1, 0); const auto each = [&](auto f) { for (size_t t = 0; t < made_.size(); ++t) { const float* p = &xyz_[t * 9]; const float lx = std::min({ p[0], p[3], p[6] }), hx = std::max({ p[0], p[3], p[6] }), ly = std::min({ p[1], p[4], p[7] }), hy = std::max({ p[1], p[4], p[7] }); if (!(std::fabs(lx) < 2e4f && std::fabs(hx) < 2e4f && std::fabs(ly) < 2e4f && std::fabs(hy) < 2e4f)) continue; const int a = Tile_(lx) - a0_, b = Tile_(hx) - a0_, c = Tile_(ly) - b0_, d = Tile_(hy) - b0_; for (int y = c; y <= d; ++y) for (int x = a; x <= b; ++x) if ((a == b && c == d) || Touches(p, x + a0_, y + b0_)) f(size_t(y) * na_ + x, uint32_t(t)); } };
        each([&](size_t k, uint32_t) { ++from_[k + 1]; }); for (size_t k = 1; k < from_.size(); ++k) from_[k] += from_[k - 1]; if (quit) return false; list_.resize(from_.back()); std::vector<uint32_t> at(from_.begin(), from_.end() - 1); each([&](size_t k, uint32_t t) { list_[at[k]++] = t; }); cols_.assign(size_t(na_) * nb_, nullptr); return true;
    }
    // What fills the columns of a tile (numbered from the middle of the world); nothing where the map has nothing
    std::shared_ptr<const Columns> Tile(int a, int b) const
    {
        a -= a0_; b -= b0_; if (a < 0 || b < 0 || a >= na_ || b >= nb_) return nullptr; const size_t k = size_t(b) * na_ + a; if (from_[k] == from_[k + 1]) return nullptr; { std::shared_lock<std::shared_mutex> g(m_); if (cols_[k]) return cols_[k]; } auto made = Draw(a + a0_, b + b0_, k); std::unique_lock<std::shared_mutex> g(m_); if (!cols_[k]) cols_[k] = std::move(made); return cols_[k];
    }
    void Forget(float x, float y, float r) const { std::unique_lock<std::shared_mutex> g(m_); for (int b = 0; b < nb_; ++b) for (int a = 0; a < na_; ++a) { auto& c = cols_[size_t(b) * na_ + a]; if (c && std::max(std::fabs((a + a0_ + .5f) * kTileM - x), std::fabs((b + b0_ + .5f) * kTileM - y)) > r) c = nullptr; } } // (the triangles stay: it is there again in a moment)
    struct Eye // asks for many columns beside each other
    {
        const Mesh& m; int a = 1 << 30, b = 0; std::shared_ptr<const Columns> c; explicit Eye(const Mesh& q) : m(q) {}
        template <class F> bool Any(int X, int Y, F f) { const int A = X >> 6, B = Y >> 6; if (A != a || B != b) { a = A; b = B; c = m.Tile(A, B); } if (!c) return false; const int k = (Y & 63) * kTile + (X & 63); for (uint32_t i = c->first[k]; i < c->first[k + 1]; ++i) if (f(c->span[i])) return true; return false; }
        // Something stands there at that height. What is thin counts only where it goes on beside it: so a wall has no gap at its corner, and water runs between the bars of a railing
        bool Stops(int X, int Y, float z) { bool thin = false; if (Any(X, Y, [&](const Span& s) { if (s.lo <= z && z <= s.hi) { if (!s.thin) return true; thin = true; } return false; })) return true; if (!thin) return false; for (int j = -1; j < 2; ++j) for (int i = -1; i < 2; ++i) if ((i || j) && Any(X + i, Y + j, [&](const Span& s) { return !s.thin && s.lo <= z && z <= s.hi; })) return true; return false; }
        bool Filled(float x, float y, float z) { return Stops(int(std::floor(x / kCell)), int(std::floor(y / kCell)), z); }
        float Under(int X, int Y, float z, uint8_t* made = nullptr) { float q = -1e9f; Any(X, Y, [&](const Span& o) { if (o.hi < z && o.hi > q) { q = o.hi; if (made) *made = o.made; } return false; }); return q; } // the nearest ground below a height
    };
    // Exactly how high it is there: the highest thing below a height, straight from the triangles
    float Height(float x, float y, float below) const { const int a = Tile_(x) - a0_, b = Tile_(y) - b0_; if (a < 0 || b < 0 || a >= na_ || b >= nb_) return -1e9f; const size_t k = size_t(b) * na_ + a; float best = -1e9f; for (uint32_t q = from_[k]; q < from_[k + 1]; ++q) { const float* p = &xyz_[size_t(list_[q]) * 9]; const float d = (p[3] - p[0]) * (p[7] - p[1]) - (p[6] - p[0]) * (p[4] - p[1]); if (std::fabs(d) < 1e-9f) continue; const float U = x - p[0], V = y - p[1], s = (U * (p[7] - p[1]) - (p[6] - p[0]) * V) / d, t = ((p[3] - p[0]) * V - U * (p[4] - p[1])) / d; if (s < -1e-4f || t < -1e-4f || s + t > 1.0001f) continue; const float z = p[2] + s * (p[5] - p[2]) + t * (p[8] - p[2]); if (z < below && z > best) best = z; } return best; }
    // Cells of any size with something in them: what three lines through the middle of each, one along each axis, would meet. o: the lowest corner of n by n by n cells of h metres
    template <class F> void Cells(const float* o, float h, int n, F set) const
    {
        const float e[3] = { o[0] + n * h, o[1] + n * h, o[2] + n * h }; for (int b = std::max(b0_, Tile_(o[1])); b <= std::min(b0_ + nb_ - 1, Tile_(e[1])); ++b) for (int a = std::max(a0_, Tile_(o[0])); a <= std::min(a0_ + na_ - 1, Tile_(e[0])); ++a) { const size_t k = size_t(b - b0_) * na_ + (a - a0_); for (uint32_t q = from_[k]; q < from_[k + 1]; ++q) {
            const float* p = &xyz_[size_t(list_[q]) * 9]; float lo[3], hi[3]; bool out = false; for (int i = 0; i < 3; ++i) { lo[i] = std::min({ p[i], p[3 + i], p[6 + i] }); hi[i] = std::max({ p[i], p[3 + i], p[6 + i] }); out |= hi[i] < o[i] || lo[i] >= e[i]; } if (out) continue;
            for (int ax = 0; ax < 3; ++ax) { const int u = (ax + 1) % 3, v = (ax + 2) % 3; const float d = (p[3 + u] - p[u]) * (p[6 + v] - p[v]) - (p[6 + u] - p[u]) * (p[3 + v] - p[v]); if (std::fabs(d) < 1e-9f) continue; const int i0 = std::max(0, int(std::ceil((lo[u] - o[u]) / h - .5f))), i1 = std::min(n - 1, int(std::floor((hi[u] - o[u]) / h - .5f))), j0 = std::max(0, int(std::ceil((lo[v] - o[v]) / h - .5f))), j1 = std::min(n - 1, int(std::floor((hi[v] - o[v]) / h - .5f)));
                for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { const float U = o[u] + (i + .5f) * h - p[u], V = o[v] + (j + .5f) * h - p[v], s = (U * (p[6 + v] - p[v]) - (p[6 + u] - p[u]) * V) / d, t = ((p[3 + u] - p[u]) * V - U * (p[3 + v] - p[v])) / d; if (s < -1e-4f || t < -1e-4f || s + t > 1.0001f) continue; const int c = int(std::floor((p[ax] + s * (p[3 + ax] - p[ax]) + t * (p[6 + ax] - p[ax]) - o[ax]) / h)); if (c < 0 || c >= n) continue; int w[3]; w[ax] = c; w[u] = i; w[v] = j; set(w[0], w[1], w[2]); } } } }
    }
    // The ground of a square piece of the map, from where somebody stands in it
    std::shared_ptr<const Patch> Round(float west, float south, float size, const float* stands) const
    {
        auto o = std::make_shared<Patch>(); Patch& p = *o; p.X0 = int(std::lround(west / kCell)); p.Y0 = int(std::lround(south / kCell)); p.n = int(std::lround(size / kCell)); const size_t all = size_t(p.n) * p.n; p.z.assign(all, 0); p.kind.assign(all, 0); p.made.assign(all, 0);
        { // its tiles, on all the cores one can spare
            const int a0 = (p.X0 >> 6) - 1, b0 = (p.Y0 >> 6) - 1, a1 = ((p.X0 + p.n) >> 6) + 1, b1 = ((p.Y0 + p.n) >> 6) + 1, many = (a1 - a0 + 1) * (b1 - b0 + 1); std::atomic<int> next{ 0 }; const auto work = [&] { for (int i; (i = next++) < many;) Tile(a0 + i % (a1 - a0 + 1), b0 + i / (a1 - a0 + 1)); }; std::vector<std::thread> t; for (int i = 1; i < std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 8); ++i) t.emplace_back(work); work(); for (auto& q : t) q.join(); }
        Eye e(*this), e2(*this); struct At { int X, Y; float z; }; std::vector<At> now, next; const int SX = std::clamp(int(std::floor(stands[0] / kCell)), p.X0, p.X0 + p.n - 1), SY = std::clamp(int(std::floor(stands[1] / kCell)), p.Y0, p.Y0 + p.n - 1); const auto at = [&](int X, int Y) { return size_t(Y - p.Y0) * p.n + (X - p.X0); };
        { uint8_t m = 0; float z = e.Under(SX, SY, stands[2] + .5f, &m); if (z < stands[2] - 60) z = stands[2]; p.z[at(SX, SY)] = z; p.kind[at(SX, SY)] = 2; p.made[at(SX, SY)] = m; now.push_back({ SX, SY, z }); p.foot = 1; } static const int kX[] = { 1, -1, 0, 0 }, kY[] = { 0, 0, 1, -1 };
        while (!now.empty()) { next.clear(); for (const At& a : now) { float roof = 1e9f; e.Any(a.X, a.Y, [&](const Span& s) { if (!s.thin && s.lo > a.z + .05f) roof = std::min(roof, s.lo); return false; }); for (int k = 0; k < 4; ++k) { const int X = a.X + kX[k], Y = a.Y + kY[k]; if (!p.In(X, Y)) continue; const size_t i = at(X, Y); if (p.kind[i] == 2) continue; bool is = false; for (float up : Walk::kHigh) { const float L = a.z + up; if (L > roof || e2.Stops(X, Y, L)) continue; uint8_t m = 0; const float z = e2.Under(X, Y, L, &m); if (z < a.z - 60) continue; p.z[i] = z; p.made[i] = m; is = true; break; } if (!is) { p.kind[i] = 1; continue; } p.kind[i] = 2; next.push_back({ X, Y, p.z[i] }); ++p.foot; } } now.swap(next); }
        for (int y = 0; y < p.n; ++y) for (int x = 0; x < p.n; ++x) { const size_t i = size_t(y) * p.n + x; if (p.kind[i] == 2) continue; uint8_t m = 0; const float z = e.Under(p.X0 + x, p.Y0 + y, stands[2] + 120, &m); if (z < -1e8f) { p.kind[i] = 0; continue; } p.z[i] = z; p.made[i] = m; p.kind[i] = 3; ++p.above; } return o;
    }
private:
    std::vector<float> xyz_; std::vector<uint8_t> made_; std::vector<uint32_t> from_, list_; int a0_ = 0, b0_ = 0, na_ = 0, nb_ = 0; mutable std::vector<std::shared_ptr<const Columns>> cols_; mutable std::shared_mutex m_;
    static int Tile_(float v) { return int(std::floor(v / kTileM)); }
    static bool Touches(const float* p, int a, int b) { const float cx = (a + .5f) * kTileM, cy = (b + .5f) * kTileM, h = kTileM / 2 + .01f; for (int i = 0, j = 2; i < 3; j = i++) { const float nx = p[j * 3 + 1] - p[i * 3 + 1], ny = p[i * 3] - p[j * 3], k = 3 - i - j, d0 = nx * (p[int(k) * 3] - p[i * 3]) + ny * (p[int(k) * 3 + 1] - p[i * 3 + 1]), c = nx * (cx - p[i * 3]) + ny * (cy - p[i * 3 + 1]), r = (std::fabs(nx) + std::fabs(ny)) * h; if (d0 >= 0 ? c < -r : c > r) return false; } return true; } // (the edges of a triangle against a square; that their boxes meet is known)
    static int Cut(const float (*in)[3], int n, float (*out)[3], int axis, float at, float side) { int m = 0; for (int i = 0, j = n - 1; i < n; j = i++) { const float a = (in[j][axis] - at) * side, b = (in[i][axis] - at) * side; if ((a >= 0) != (b >= 0)) { const float t = a / (a - b); for (int q = 0; q < 3; ++q) out[m][q] = in[j][q] + (in[i][q] - in[j][q]) * t; ++m; } if (b >= 0) memcpy(out[m++], in[i], 12); } return m; }
    std::shared_ptr<const Columns> Draw(int A, int B, size_t k) const
    {
        struct Bit { uint32_t cell; float lo, hi; uint8_t made, thin; }; std::vector<Bit> bits; bits.reserve(12000); const int X0 = A * kTile, Y0 = B * kTile; float a[9][3], b[9][3], c[9][3], d[9][3];
        for (uint32_t i = from_[k]; i < from_[k + 1]; ++i) { memcpy(a, &xyz_[size_t(list_[i]) * 9], 36); const float ly = std::min({ a[0][1], a[1][1], a[2][1] }), hy = std::max({ a[0][1], a[1][1], a[2][1] }); const int ya = std::max(Y0, int(std::floor(ly / kCell))), yb = std::min(Y0 + kTile - 1, int(std::floor(hy / kCell)));
            for (int Y = ya; Y <= yb; ++Y) { int n = Cut(a, 3, b, 1, Y * kCell, 1); if (n) n = Cut(b, n, c, 1, (Y + 1) * kCell, -1); if (n < 1) continue; float lx = c[0][0], hx = lx; for (int q = 1; q < n; ++q) lx = std::min(lx, c[q][0]), hx = std::max(hx, c[q][0]); const int xa = std::max(X0, int(std::floor(lx / kCell))), xb = std::min(X0 + kTile - 1, int(std::floor(hx / kCell)));
                for (int X = xa; X <= xb; ++X) { int m = Cut(c, n, b, 0, X * kCell, 1); if (m) m = Cut(b, m, d, 0, (X + 1) * kCell, -1); if (m < 1) continue; float lo = d[0][2], hi = lo, x0 = d[0][0], x1 = x0, y0 = d[0][1], y1 = y0; for (int q = 1; q < m; ++q) { lo = std::min(lo, d[q][2]); hi = std::max(hi, d[q][2]); x0 = std::min(x0, d[q][0]); x1 = std::max(x1, d[q][0]); y0 = std::min(y0, d[q][1]); y1 = std::max(y1, d[q][1]); } const float wide = std::max(x1 - x0, y1 - y0); if (wide < .002f && hi - lo < .002f) continue; bits.push_back({ uint32_t((Y - Y0) * kTile + X - X0), lo, hi, made_[list_[i]], uint8_t(wide < .05f) }); } } }
        std::sort(bits.begin(), bits.end(), [](const Bit& p, const Bit& q) { return p.cell != q.cell ? p.cell < q.cell : p.thin != q.thin ? p.thin < q.thin : p.lo < q.lo; }); auto o = std::make_shared<Columns>(); size_t i = 0; for (uint32_t cell = 0; cell < kTile * kTile; ++cell) { o->first[cell] = uint32_t(o->span.size()); while (i < bits.size() && bits[i].cell == cell) { Span s{ bits[i].lo, bits[i].hi, bits[i].made, bits[i].thin }; for (++i; i < bits.size() && bits[i].cell == cell && bits[i].thin == s.thin && bits[i].lo <= s.hi + .02f; ++i) if (bits[i].hi > s.hi) s.hi = bits[i].hi, s.made = bits[i].made; o->span.push_back(s); } } o->first[kTile * kTile] = uint32_t(o->span.size()); o->span.shrink_to_fit(); return o;
    }
};
} // namespace cwater::ground
