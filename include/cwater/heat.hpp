// Heat in a fluid that runs over the ground (flow.hpp): it is carried along, goes off into the air and into the ground, comes out of hot ground, boils it away, and what gets too cold sets and is ground itself from then on.
// Numbers: radiation by Stefan and Boltzmann; the air takes 10 W/(m2 K) and, over water, what evaporates (Magnus, Lewis); skin on lava grows like the root of time (Hon and others 1994: 7.8 cm after an hour).
#pragma once
#include <cstring>
#include "flow.hpp"
#include "matter.hpp"
namespace cwater::heat {
struct Layer {
    fluid::Fluid f = fluid::kFluids[0]; float air = 15, humid = .7f, rho = 1000, water = 1e-3f; // the air's warmth and dampness; density and thickness of water where the fluid has none of its own
    std::vector<float> warm, under, skin, boil, steam, rock; /* rock: how much of it has set there, m */ // of the fluid; of the ground below it; how thick the skin on it is, m; how hard it boils, 0..1; what has gone off as steam, kg/m2
    std::vector<float> ice, cover, dry; float wind = 1, colder = 1; // how thick the ice on it is, m; how much of it is whole, 0 to 1; how many times as thick with what is dissolved or stirred into it as it was; m/s; how many times as fast as really it freezes and thaws
    float Freezes() const { return f.boils > 110 ? -1e4f : f.sets > -60 && f.sets <= 5 ? f.sets : -1.f; } // C: what is made of water freezes at about nought
    float Solids() const { static const struct { const char* n; float s; } k[] = { { "blood", .20f }, { "mud", .40f }, { "milk", .13f }, { "ketchup", .30f }, { "cornstarch", .50f }, { "slime", .05f } }; for (const auto& q : k) if (!std::strcmp(f.name, q.n)) return q.s; return 0; } // so much of it stays when the water has gone
    bool stays = false; // nothing goes out or in: to check the sums
    std::vector<float> next_; std::vector<double> rows_; double gone = 0, set = 0; // kg boiled away, m3 that have set
    void Start(const flow::Water& w, const fluid::Fluid& x) { f = x; const size_t n = w.depth.size(); warm.assign(n, x.warm); under.assign(n, air); skin.assign(n, 0); boil.assign(n, 0); steam.assign(n, 0); ice.assign(n, 0); cover.assign(n, 0); dry.assign(n, 1); gone = set = 0; if (rock.size() != n) rock.assign(n, 0); }
    void Clear(flow::Water& w) { for (size_t i = 0; i < rock.size(); ++i) { w.ground[i] -= rock[i]; rock[i] = 0; } } // the ground as it was
    float Density() const { return f.density > 0 ? f.density : rho; }
    // What leaves through the surface, W/m2
    float Off(float C, float skin_) const
    {
        const auto by = [&](float S) { const double T = S + 273.15, A = air + 273.15; double q = .95 * 5.67e-8 * (T * T * T * T - A * A * A * A) + (10 + 2 * std::cbrt(std::max(0.f, S - air))) * (S - air); if (f.boils <= 110 && S > 0) q += std::max(0., .0164 * (10 + 2 * std::cbrt(std::max(0.f, S - air))) * (matter::Vapour(std::min(S, 100.f)) - humid * matter::Vapour(air))); return q; };
        if (skin_ < 2e-4f) return float(by(C)); double lo = air, hi = C; for (int i = 0; i < 18; ++i) { const double S = (lo + hi) / 2; (by(float(S)) > f.holdsHeat * (C - S) / skin_ ? hi : lo) = S; } return float(by(float((lo + hi) / 2))); // through a skin: as much comes up through it as leaves
    }
    // Carried along with the flow: each square gets what was where its fluid comes from. Dry ground has no say in it
    void Drift(flow::Water& w, std::vector<float>& q, float seconds)
    {
        next_ = q; w.Bands([&](int ya, int yb) { for (int y = ya; y <= yb; ++y) for (int x = 1; x < w.w - 1; ++x) { const size_t i = w.At(x, y); if (w.depth[i] < 1e-5f) continue; const float a = .5f * (w.u[i] + w.u[i - 1]), b = .5f * (w.v[i] + w.v[i - w.w]); if (std::fabs(a) + std::fabs(b) < 1e-5f) continue; const float fx = std::min(std::max(x - a * seconds / w.cell, 0.f), w.w - 1.001f), fy = std::min(std::max(y - b * seconds / w.cell, 0.f), w.h - 1.001f); const int X = int(fx), Y = int(fy); const float p = fx - X, r = fy - Y; float sum = 0, all = 0; for (int k = 0; k < 4; ++k) { const size_t j = w.At(X + (k & 1), Y + (k >> 1)); if (w.depth[j] < 1e-5f) continue; const float m = (k & 1 ? p : 1 - p) * (k >> 1 ? r : 1 - r); sum += m * q[j]; all += m; } if (all > 1e-4f) next_[i] = sum / all; } }); q.swap(next_);
    }
    // Ice (Stefan): it grows from below, as fast as the heat of freezing gets out through what is there already, and is eaten from below by water that is warmer, the more the faster it runs; from above it thaws. Numbers: 2.2 W/(m K),
    // 334 kJ/kg, 917 kg/m3. Where the water runs fast no sheet forms; a sheet stills what is under it, and what runs under it too fast for its thickness breaks it
    void Ice(flow::Water& w, float real)
    {
        const float Tf = Freezes(), s = real * colder; if (Tf < -100 || ice.empty()) return; const float hs = 11 + 4 * wind, d = Density(), L = 917 * 3.34e5f, still = std::exp(-real * 1.2f);
        w.Bands([&](int ya, int yb) { for (int y = ya; y <= yb; ++y) for (int x = 1; x < w.w - 1; ++x) { const size_t i = w.At(x, y); float &H = ice[i], &h = w.depth[i]; if (H <= 0 && (air >= Tf || h < 2e-4f)) continue; const float a = .5f * (w.u[i] + w.u[i - 1]), b = .5f * (w.v[i] + w.v[i - w.w]), speed = std::sqrt(a * a + b * b);
            if (H <= 0) { if (warm[i] > Tf + .06f || speed > .6f) continue; H = std::min(5e-4f, h * d / 917); h -= H * 917 / d; cover[i] = std::max(cover[i], .3f); continue; }
            const float out = air < Tf ? (Tf - air) / (H / 2.2f + 1 / hs) : 0, top = air > Tf ? (air - Tf) * hs + 60 : 0, under_ = std::max(0.f, warm[i] - Tf) * (60 + 900 * speed), hold = d * f.heat * std::max(h, .001f), up = std::min(under_ * s, std::max(0.f, warm[i] - Tf) * hold); if (h > .001f) warm[i] -= up / hold; float more = (out * s - top * s - up) / L; more = std::min(more, h * d / 917); more = std::max(more, -H); H += more; h -= more * 917 / d; if (more > 0) cover[i] = std::min(1.f, cover[i] + more / .008f); else if (H < .004f) cover[i] = std::max(0.f, cover[i] - real * .2f);
            if (speed > .5f + H * 9) cover[i] = std::max(0.f, cover[i] - real * 1.5f * (speed - .5f - H * 9)); if (H < 2e-5f) H = 0, cover[i] = 0; else { const float k = 1 - (1 - still) * cover[i] * std::min(1.f, H / .03f); w.u[i] *= k; w.v[i] *= k; w.foam[i] *= k; } } });
    }
    void Break(flow::Water& w, float x, float y, float r, float upto) { if (ice.empty()) return; const int R = int(r / w.cell) + 1, X = int((x - w.x0) / w.cell), Y = int((y - w.y0) / w.cell); for (int j = std::max(1, Y - R); j <= std::min(w.h - 2, Y + R); ++j) for (int i = std::max(1, X - R); i <= std::min(w.w - 2, X + R); ++i) { const size_t k = w.At(i, j); if (ice[k] <= 0 || ice[k] > upto) continue; const float l = std::hypot(i + .5f - (x - w.x0) / w.cell, j + .5f - (y - w.y0) / w.cell) * w.cell / r; if (l < 1) cover[k] = std::min(cover[k], .25f * l); } } // ice up to so thick is broken there
    void Step(flow::Water& w, float seconds)
    {
        const float Tf_ = Freezes(), solids = Solids(), thick0 = solids > 0 ? 1 - solids / .68f : 1; if (solids > 0) Drift(w, dry, seconds); // (what has dried goes along)
        Drift(w, warm, seconds); if (f.sets > 100) Drift(w, skin, seconds); const float d = Density(), c = f.heat, ground = 2.2e6f * .06f; // the ground: its upper six centimetres
        rows_.assign(size_t(w.h) * 2, 0); w.Bands([&](int ya, int yb) { double gone = 0, set = 0; for (size_t i = w.At(0, ya == 1 ? 0 : ya), end_ = w.At(0, yb == w.h - 2 ? w.h : yb + 1); i < end_; ++i)
        {
            float& h = w.depth[i]; if (h < 1e-5f) { dry[i] = 1; boil[i] = 0; skin[i] = 0; warm[i] = f.warm; if (!stays && under[i] != air) under[i] += (air - under[i]) * std::min(1.f, seconds * (12 + 4 * .9f * 5.67e-8f * std::pow((under[i] + air) / 2 + 273.15f, 3.f)) / ground); continue; }
            const float hold = d * c * h; float T = warm[i];
            // into the ground or out of it. On very hot ground the liquid floats on its own steam, and takes up less (Leidenfrost: from about 200 C over its boiling point)
            const float more = under[i] - f.boils; float touch = 900; if (f.boils < 1000) { if (more > 200) touch = 250; else if (more > 5) touch = 900 + 9000 * std::min(1.f, more / 30) * (more > 120 ? (200 - more) / 80 : 1); } else touch = 2 * f.holdsHeat / std::max(.02f, h * .5f);
            boil[i] *= std::exp(-seconds * 3);
            { const float k = 1 / (1 / hold + 1 / ground), q = (under[i] - T) * k * (1 - std::exp(-touch * seconds / k)); under[i] -= q / ground; float stays_ = q;
                // It boils where it touches the ground, long before all of it is hot: bubbles rise, and go out again in what is cold. What gets to the top is steam: nearly all of it where it is shallow or nearly boiling, hardly any through a metre of cold water
                if (f.boils < 1000 && more > 5 && q > 0 && solids * dry[i] < .93f) { const float part = T / f.boils, up = std::exp(-h / (.12f + 1.1f * part * part * part)), hard = std::min(1.f, q / seconds / 2.5e5f), kg = std::min(d * h * .5f, q * up / f.boiling); if (solids > 0) dry[i] *= d * h / std::max(.05f * d * h, d * h - kg); h -= kg / d; gone += kg * w.cell * w.cell; steam[i] += kg; stays_ -= kg * f.boiling; boil[i] = std::max(boil[i], hard * (.12f + .88f * up)); w.air[i] = std::max(w.air[i], hard * .09f); w.foam[i] = std::max(w.foam[i], hard * up * .6f); }
                T += stays_ / hold; }
            if (!stays && ice[i] <= 0) { T -= Off(T, skin[i]) * seconds * (T < 6 && air < T ? colder : 1) / (T < 4 && f.boils <= 110 ? d * c * std::min(h, .3f) : hold); /* (below 4 C the cold water stays on top) */ T = std::max(T, std::min(air, warm[i])); if (T < Tf_) T = Tf_; if (solids > 0 && solids * dry[i] < .93f) { const float kg = std::min(d * h * .2f, float(.0164 * (10 + 2 * std::cbrt(std::max(0.f, T - air))) * std::max(0., matter::Vapour(std::min(T, 100.f)) - humid * matter::Vapour(air)) / 2.26e6) * seconds); dry[i] *= d * h / (d * h - kg); h -= kg / d; gone += kg * w.cell * w.cell; } }
            // more than it can hold: it boils away
            if (T > f.boils && solids * dry[i] < .93f) { const float kg = std::min(d * h, (T - f.boils) * hold / f.boiling); if (solids > 0) dry[i] *= d * h / std::max(.05f * d * h, d * h - kg); h -= kg / d; gone += kg * w.cell * w.cell; steam[i] += kg; T = f.boils; boil[i] = std::min(1.f, std::max(boil[i], kg / seconds * 8)); w.foam[i] = std::max(w.foam[i], boil[i] * .5f); w.air[i] = std::max(w.air[i], boil[i] * .4f); }
            // what is hot enough to set gets a skin; where it is torn along the skin breaks; what is cold right through is rock
            if (f.sets > 100) { const float speed = std::hypot(w.u[i], w.v[i]); if (T > f.sets && T - f.sets < 400) { skin[i] = std::min(h * .8f, std::sqrt(skin[i] * skin[i] + 2 * .35f * 9.6e-7f * seconds * 2.45f)); } if (speed > .4f) skin[i] *= std::exp(-seconds * (speed - .4f) * 2); }
            if (T < f.sets && f.sets > 40) { const float part = std::min(1.f, (f.sets - T) * c / f.setting + (h < .004f ? 1.f : 0.f)), q = h * part; w.ground[i] += q; rock[i] += q; h -= q; set += q * w.cell * w.cell; under[i] += (T - under[i]) * std::min(1.f, d * c * q / ground); T = std::min(f.sets, T + part * f.setting / c); if (h < 1e-4f) h = 0; }
            warm[i] = T; if (f.stiffens > 0) w.stiff[i] = std::pow(10.f, std::fmin(6.f, std::fmax(-2.5f, f.stiffens * (f.warm - T)))); if (solids > 0) { const float q = thick0 / std::max(.01f, 1 - solids * std::min(dry[i], .67f / solids) / .68f); w.stiff[i] = (f.stiffens > 0 ? w.stiff[i] : 1.f) * std::min(1e5f, q * q * std::sqrt(q)); } /* what dries thickens, by how close together what is in it has come (Krieger and Dougherty) */
        } rows_[size_t(ya) * 2] = gone; rows_[size_t(ya) * 2 + 1] = set; }); for (size_t i = 0; i < rows_.size(); i += 2) gone += rows_[i], set += rows_[i + 1];
    }
};
} // namespace cwater::heat
