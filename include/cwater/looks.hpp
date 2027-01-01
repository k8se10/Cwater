// How each fluid looks, and how it sits on glass: one line for each line of fluid.hpp, in the same order. Light in a fluid is swallowed (fluid.hpp "soak" was for clear ones only; here it is for all) and scattered; what
// comes back out of a thick or a thin layer follows from the two (Kubelka and Munk 1931, with the surface's own mirror as Saunderson 1942 puts it). Checked against what Jensen and others measured in 2001: looks_test.cpp.
// All of it in linear light, for red, green and blue (about 610, 550 and 465 nm). Where the numbers are from: docs/SCIENCE.md, "How they look".
#pragma once
#include <algorithm>
#include <cmath>
#include "fluid.hpp"
namespace cwater::fluid {
struct Look {
    float soak[3], scatter[3];  // 1/m; scatter is the reduced one: what really changes direction
    float n;                    // how strongly it bends light: 1.333 water
    float metal[3];             // what a metal mirrors; 0: no metal
    float rough;                // 0 a mirror, 1 dull
    float froth;                // how much it foams, water 1
    float solid;                // once it has set: what scatters in it (1/m)
    float coats;                // m: how thick a coat stays where it ran
    float stands;               // m: how high it lies before it runs apart; 0: like water on that ground
    float dries;                // s: on the glass, until it is dry (45 for water: quicker than real); 0: it never dries
    float stain;                // how much of its thickness is left when it is
    float rim;                  // cos(receding) - cos(advancing) on glass: what holds a drop there; less: it slides
    float sticks;               // how much of what hits the glass stays there
};
inline const Look kLooks[] = {
    /* water        */ { { .28f, .057f, .0092f }, { 0, 0, 0 }, 1.333f, {}, 0, 1, 0, 0, 0, 45, 0, .30f, 1 },
    /* river water  */ { { .5f, .22f, .35f }, { 1, 1, 1 }, 1.333f, {}, 0, 1, 0, 0, 0, 45, .02f, .30f, 1 },
    /* blood        */ { { 2700, 24000, 24000 }, { 1300, 1300, 1300 }, 1.36f, {}, .02f, .55f, 0, .00010f, .0030f, 60, .30f, .35f, 1 },          // Bosschaart and others 2014 (45 % cells), as it is when it has been shed: two thirds of its oxygen left, seen between 590 and 640 nm. So it is nearly black where it is deep, and red where it is thin
    /* mud          */ { { 11000, 21000, 42000 }, { 16000, 15000, 14000 }, 1.38f, {}, .55f, .05f, 0, .0015f, .007f, 60, .8f, .6f, 1 },       // so that it is as bright as wet loam: half of dry (Angstrom; Lekner and Dorf 1988)
    /* oil          */ { { 12, 45, 260 }, { 1, 1, 1.4f }, 1.47f, {}, 0, .1f, 0, .00003f, .0018f, 0, 1, .12f, 1 },                                // fresh motor oil
    /* crude oil    */ { { 9000, 25000, 90000 }, { 0, 0, 0 }, 1.49f, {}, 0, .1f, 0, .0001f, .002f, 0, 1, .15f, 1 },                           // between Petrobaltic and Romashkino (Otremba)
    /* milk         */ { { 1.1f, 2.4f, 14 }, { 2550, 3210, 3770 }, 1.35f, {}, .01f, 1.3f, 0, .00004f, .0024f, 50, .12f, .30f, 1 },            // whole milk, Jensen and others 2001
    /* honey        */ { { 18, 65, 420 }, { 2.5f, 2.5f, 2.5f }, 1.49f, {}, 0, .03f, 0, .0008f, .0045f, 0, 1, .25f, 1 },                       // light amber: absorbance .24 to .33 per cm at 560 nm (Pfund 50 to 85 mm)
    /* ketchup      */ { { 61, 970, 1450 }, { 180, 70, 30 }, 1.34f, {}, .30f, .02f, 0, .002f, .007f, 90, .7f, .6f, 1 },                       // Jensen and others 2001
    /* cornstarch   */ { { 3, 4, 9 }, { 9000, 9000, 9000 }, 1.36f, {}, .12f, .05f, 0, .0006f, .004f, 50, .6f, .4f, 1 },
    /* wax          */ { { .5f, .9f, 2.5f }, { 0, 0, 0 }, 1.43f, {}, .05f, .02f, 900, .0006f, .002f, 0, 1, .2f, 1 },                          // clear as water when it is hot, white when it has set
    /* slime        */ { { 1500, 40, 1900 }, { 600, 600, 600 }, 1.36f, {}, .03f, .05f, 0, .001f, .007f, 90, .8f, .5f, 1 },
    /* acid         */ { { .6f, 1, 3.5f }, { 0, 0, 0 }, 1.43f, {}, 0, .2f, 0, .00003f, .002f, 0, 1, .15f, 1 },                                // oil of vitriol: clear, a little yellow when there is a lot of it
    /* lava         */ { { 26000, 27000, 29000 }, { 1500, 1500, 1550 }, 1.58f, {}, .35f, 0, 1500, .01f, .06f, 0, 1, 3, .5f },
    /* molten steel */ { { 1e5f, 1e5f, 1e5f }, { 0, 0, 0 }, 2.5f, { .62f, .59f, .55f }, .04f, 0, 2500, .001f, .0086f, 0, 1, 3, .12f },        // what it does not radiate (emissivity .35 to .4), it mirrors
    /* mercury      */ { { 1e5f, 1e5f, 1e5f }, { 0, 0, 0 }, 2.5f, { .78f, .78f, .77f }, 0, 0, 0, 0, .0036f, 0, 1, .05f, .10f } };
static_assert(sizeof(kLooks) / sizeof(kLooks[0]) == sizeof(kFluids) / sizeof(kFluids[0]));
constexpr int kLookRows = 4; // as the shader has them: soak and n; scatter and rough; metal and froth; its heat's light and what scatters once it has set
inline void Rows(const Look& l, float warm, float (*o)[4])
{
    for (int i = 0; i < 3; ++i) { o[0][i] = l.soak[i]; o[1][i] = l.scatter[i]; o[2][i] = l.metal[i]; } o[0][3] = l.n; o[1][3] = l.rough; o[2][3] = l.froth; o[3][0] = l.coats; o[3][1] = warm; o[3][2] = l.stands; o[3][3] = l.solid;
}
// What comes back from a layer this deep (m) over something that sends back "bed"; light 1. The shader's Layer() is the same
inline float Layer(float soak, float scatter, float deep, float bed)
{
    const float K = 2 * soak, S = .75f * scatter + 1e-3f, a = 1 + K / S, b = std::sqrt(std::max(a * a - 1, 1e-8f)), x = std::min(b * S * deep, 30.f), sh = std::sinh(x), ch = std::cosh(x), d = a * sh + b * ch, R = sh / d, T = b / d; return .485f * R / (1 - .5f * R) + T * T * bed / (1 - .5f * R * std::min(1.f, bed));
}
} // namespace cwater::fluid
