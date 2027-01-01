// What a fluid gives off into the air (docs/SCIENCE.md, "What each of them gives off"), and the air it goes into: nine boxes, one in the other, in cells of 5 cm to 12.8 m (6.4 to 1640 metres across), worked out on the
// graphics card, 30 steps a second, and only where something is going on (drops.comp, PASS 24 to 28 and 31 to 33). Warm air rises, damp air is lighter, what condenses gives its heat back, walls and ceilings (walls.hpp) turn it
// aside; where there is more water in it than it can hold, one sees steam, and no longer where it has thinned out.
#pragma once
#include <cmath>
#include "fluid.hpp"
namespace cwater::gas {
constexpr int kX = 128, kY = 128, kZ = 64, kLevels = 9, kBlocks = 2048; constexpr float kCells[kLevels] = { .05f, .1f, .2f, .4f, .8f, 1.6f, 3.2f, 6.4f, 12.8f }, kStep = 1 / 30.f;
struct Fume {
    float from, full;      // C: when it begins to smoke, and when it does so as much as it can. 1e4: never
    float much;            // kg/(m2 s) of smoke then
    float stops;           // m2/kg: how much light a kilogram of it stops
    float colour[3];       // linear light
    float heavy;           // how much heavier than air the gas is that comes with it, as a share of its own weight: above nought it sinks
    float steams;          // how much of it is water that can evaporate, 0 to 1
};
inline const Fume kFumes[] = {
    /* water        */ { 1e4f, 1e4f, 0, 0, { 1, 1, 1 }, 0, 1 },
    /* river water  */ { 1e4f, 1e4f, 0, 0, { 1, 1, 1 }, 0, 1 },
    /* blood        */ { 160, 320, .0006f, 4500, { .42f, .30f, .20f }, 0, .8f },
    /* mud          */ { 1e4f, 1e4f, 0, 0, { 1, 1, 1 }, 0, .6f },
    /* oil          */ { 170, 330, .0016f, 5500, { .66f, .70f, .78f }, .3f, 0 },     // a mist of fine drops: bluish white
    /* crude oil    */ { 90, 300, .0022f, 7500, { .16f, .13f, .10f }, .5f, 0 },
    /* milk         */ { 170, 300, .0006f, 4500, { .55f, .45f, .33f }, 0, .87f },
    /* honey        */ { 165, 260, .0012f, 5000, { .50f, .38f, .24f }, 0, .17f },
    /* ketchup      */ { 165, 280, .0009f, 5000, { .42f, .30f, .20f }, 0, .7f },
    /* cornstarch   */ { 200, 320, .0007f, 4500, { .6f, .52f, .4f }, 0, .5f },
    /* wax          */ { 150, 260, .0030f, 5000, { .86f, .86f, .84f }, .4f, 0 },     // tiny drops of wax
    /* slime        */ { 180, 320, .0007f, 4500, { .5f, .48f, .42f }, 0, .95f },
    /* acid         */ { 180, 330, .0040f, 4500, { .88f, .88f, .88f }, .7f, 0 },     // sulfur trioxide and water: a dense white mist
    /* lava         */ { 700, 1150, .00010f, 3500, { .55f, .60f, .70f }, 0, 0 },     // nearly all steam, unseen in the heat; a bluish haze of sulfuric acid is what one sees
    /* molten steel */ { 1000, 1600, .00045f, 3000, { .34f, .17f, .08f }, 0, 0 },    // iron oxide: rust
    /* mercury      */ { 1e4f, 1e4f, 0, 0, { 1, 1, 1 }, 0, 0 } };
static_assert(sizeof(kFumes) / sizeof(kFumes[0]) == sizeof(fluid::kFluids) / sizeof(fluid::kFluids[0]));
inline float Smokes(const Fume& f, float C) { const float u = std::fmin(1.f, std::fmax(0.f, (C - f.from) / (f.full - f.from + 1e-3f))); return f.much * u * u; } // kg/(m2 s) at this warmth
inline double Vapour(double C) { return 611.2 * std::exp(17.62 * C / (243.12 + C)); } // Pa: as much as air can hold (Magnus)
inline double Holds(double C) { const double p = std::min(9e4, Vapour(C)); return .622 * p / (101325 - .378 * p); } // the same in kg for each kg of air
inline double Evaporates(double C, double air, double humid) { const double h = 10 + 2 * std::cbrt(std::max(0., C - air)); return std::max(0., .0164 * h * (Vapour(std::min(C, 100.)) - humid * Vapour(air))) / 2.26e6; } // kg/(m2 s) from open water (Dalton, Lewis), as heat.hpp has it
} // namespace cwater::gas
