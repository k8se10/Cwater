// What a fluid is: nothing but its properties. Everything that flows, splashes, sticks and swims here takes them from this table; water is one line of it.
// How thick it is depends for many on how fast it is sheared (Carreau 1972; the limit it holds still at: Bingham 1922, smoothed after Papanastasiou 1987). Where the numbers are from: docs/SCIENCE.md, "Any fluid".
#pragma once
#include <cmath>
#include <cstring>
namespace cwater::fluid {
struct Fluid {
    const char* name;
    float density;              // kg/m3; 0: water's, by its temperature
    float thin, slow, bend, power; // Pa s when it is sheared fast, and at rest; the time (s) and power with which it goes from one to the other. slow 0: always as thin; thin 0: water's
    float holds;                // Pa: below this push it does not flow at all
    float tension;              // N/m; 0: water's
    float soak[3];              // what a metre of it takes out of red, green and blue light (1/m)
    float glow[4], cloudy;      // light of its own (and its strength); what scatters in it (1/m)
    float boils;                // C at the pressure of the air; 1e4: never here
    float stains;               // how much of its colour stays where it has dried, 0..1
    float warm = 20;            // C: as it usually comes
    float stiffens = 0;         // so many powers of ten thicker for each degree cooler than that
    float sets = -1e4f;         // C: below this it is solid
    float heat = 4186, holdsHeat = .6f; // J/(kg K); and how well it conducts, W/(m K)
    float boiling = 2.257e6f, setting = 3.34e5f; // J/kg it takes to boil it away, and gives back when it sets
};
inline const Fluid kFluids[] = {
    { "water", 0, 0, 0, 0, 1, 0, 0, { .28f, .057f, .0092f }, {}, .12f, 100, 0, 15, 0, 0 },
    { "river water", 0, 0, 0, 0, 1, 0, 0, { .5f, .22f, .35f }, {}, 1.1f, 100, .15f, 12, 0, 0 },
    { "blood", 1060, .0062f, .13f, 3.313f, .3568f, .02f, .056f, { 2700, 24000, 24000 }, {}, 1300, 100, .95f, 20, .012f, -1, 3617, .52f }, // Carreau's curve: Cho and Kensey 1991 (.00345 and .056 Pa s at 37 C); here about twice that, as it is at 20 C with its cells sticking together
    { "mud", 1700, 7, 0, 0, 1, 130, .07f, { 800, 1250, 2000 }, {}, 1500, 100, .9f, 15, .004f, 0, 2500, 1 },
    { "oil", 868, .22f, 0, 0, 1, 0, .031f, { 12, 45, 260 }, {}, .01f, 300, .5f, 20, .022f, -30, 1900, .15f, 3e5f, 1.8e5f }, // SAE 10W-40: 93 mm2/s at 40 C (Mobil, Anton Paar), about .22 Pa s at 20
    { "crude oil", 950, .9f, 5, .8f, .5f, .4f, .029f, { 9000, 25000, 90000 }, {}, 1, 300, .9f, 20, .02f, -5, 1900, .13f, 3e5f, 1.5e5f },
    { "milk", 1030, .002f, 0, 0, 1, 0, .047f, { 2, 3, 9 }, {}, 1400, 100, .1f, 20, .014f, -.5f, 3900, .55f },
    { "honey", 1420, 10, 0, 0, 1, 0, .06f, { 18, 65, 420 }, {}, 2.5f, 1e4f, .3f, 20, .045f, -40, 2500, .5f },
    { "ketchup", 1140, .09f, 50, 30, .25f, 15, .05f, { 260, 4200, 5200 }, {}, 1200, 100, .8f, 20, .008f, -2, 3600, .55f },
    { "cornstarch", 1200, 1.2f, 0, 0, 1, 0, .06f, { 3, 4, 7 }, {}, 1300, 100, .3f, 20, .012f, 0, 3000, .5f, 2.2e6f, 3e5f }, // and the other way round: Thick::knock
    { "wax", 790, .004f, 0, 0, 1, 0, .026f, { 30, 60, 160 }, {}, 120, 370, 1, 80, .03f, 58, 2500, .2f, 3e5f, 2e5f },
    { "slime", 1020, .5f, 425, .4f, .15f, 0, .05f, { 1500, 40, 1900 }, {}, 600, 100, .4f, 20, .015f, -1, 4100, .6f }, // PVA and borax: 425 Pa s at rest, gives way after .4 s (Ramlawi and others 2024)
    { "sulfuric acid", 1840, .0267f, 0, 0, 1, 0, .055f, { .6f, 1, 3.5f }, {}, .01f, 337, .2f, 20, .012f, 3, 1380, .35f }, // 98 %: heavy, oily, clear
    { "lava", 2600, 60, 900, 2, .5f, 200, .35f, { 60, 90, 120 }, {}, 400, 1e4f, 1, 1150, .012f, 980, 1150, 1.5f, 5e6f, 4e5f }, // basalt: 1150 C and 60 Pa s as it comes out, rock below about 980
    { "molten steel", 7000, .006f, 0, 0, 1, 0, 1.7f, { 400, 400, 400 }, {}, 0, 2860, 1, 1600, .001f, 1450, 750, 30, 6e6f, 2.7e5f },
    { "mercury", 13534, .00155f, 0, 0, 1, 0, .485f, { 400, 400, 400 }, {}, 0, 357, 0 } };
inline constexpr int kFluidCount = int(sizeof(kFluids) / sizeof(kFluids[0]));
// As thick as it is when neighbouring layers pass each other this fast (1/s). Everything in Pa s, or everything divided by the density
struct Thick { float thin = 1e-6f, more = 0, bend = 0, power = 1, holds = 0, knock = 0; bool Simple() const { return more <= 0 && holds <= 0 && knock <= 0; }
    float At(float shear) const { float m = Runs(shear); if (holds > 0) m += holds * (1 - std::exp(-200 * shear)) / (shear + 1e-6f); return m; }
    float Runs(float shear) const { float m = thin; if (more > 0) m += more * std::pow(1 + bend * bend * shear * shear, (power - 1) * .5f); if (knock > 0) { const float k = shear / knock; m *= 1 + 120 * k * k * k / (1 + k * k * k); } return m; } };
inline Thick Of(const Fluid& f, float waterThick, float waterDensity, float C = -1e5f) // C: how warm it is; without it, as it usually comes
{
    const float d = f.density > 0 ? f.density : waterDensity, t = f.thin > 0 ? f.thin : waterThick, k = C < -1e4f || f.stiffens <= 0 ? 1 : std::pow(10.f, std::fmin(7.f, std::fmax(-2.5f, f.stiffens * (f.warm - C)))); Thick o{ t / d * k, f.slow > t ? (f.slow - t) / d * k : 0, f.bend, f.power, f.holds / d * k };
    if (!std::strcmp(f.name, "cornstarch")) o.knock = 10; return o;
}
// What glows by its heat alone: a black body, from a dull red at 525 C (Draper) on; seen by an eye or camera that is set for daylight
// Planck's law at 630, 550 and 465 nm, as a part of what a white wall in full sun sends back (430, 515 and 560 W/m2 sr um), three times over, as a camera opens for it. Linear. Red to green about 5 at 1200 C, 27 at 600 (Clark)
inline void Glow(float C, float* rgb) { const float T = C + 273.15f; const float nm[3] = { .630f, .550f, .465f }, sun[3] = { 430, 515, 560 }; for (int i = 0; i < 3; ++i) { const float w = nm[i]; rgb[i] = C < 400 ? 0.f : 3 * 1.191e8f / (w * w * w * w * w) * std::exp(-14388 / (w * T)) / sun[i]; } }
} // namespace cwater::fluid
