# Using Cwater

Everything is in `include/cwater`; include `cwater/session.hpp`. Metres, seconds, z up. There is one session in a program, in the namespace `cwater`; what begins with `g_` is yours to set. [examples/standalone.cpp](../examples/standalone.cpp) does all of this in one file.

## 1. The world

Boxes, with planes that cut them where they are not boxes, and the fields in which fluids are calculated:

```cpp
#include "cwater/session.hpp"
using namespace cwater;
static const ground::Solid solids[] = {
    { 7u << 24 | 0x9fa6a8, false, { -4, -4, -3, 24, 20, 0 } },   // colour (0xBBGGRR, top byte: material), hangs free?, west south bottom east north top
};
static const ground::Field fields[] = {
    { "yard", { 0, 0, 22, 15 },                                  // west south east north
      .013f,                                                     // roughness (Manning)
      0,                                                         // seconds to let taps run before it is ready
      99, -99, 1e6f,                                             // what is higher than this is no ground; filled up to here; up to this x
      false, {}, 0, 0, {}, {} } };                               // a gate, and taps and drains
ground::g_world = { solids, std::size(solids), fields, std::size(fields) };
```

The materials (concrete, metal, glass, wood, sand, grass, stone, tile, mud) are in `ground.hpp`: how rough each is, what it drinks, how long it stays wet.

## 2. Open

```cpp
g_log = [](const char* s) { puts(s); };
if (!Open(instance, physicalDevice, device, vkGetInstanceProcAddr, width, height)) return;   // g_say.wrong says why
```

Call it again when the picture changes its size. It needs no extensions, only compute, and timestamps.

## 3. For every picture

```cpp
View view;                                       // origin, forward, right, up, tangents of half the field of view, sizes of the pictures
const Work todo = Advance(view, secondsSinceTheLast);
// into the command buffer, after the world is drawn and before the HUD:
//   your picture (BGRA, 8 bits each)              -> g_engine->buf[19].b
//   its distances (one float each, straight ahead) -> g_engine->buf[20].b     view.depthToMetres makes metres of them, 0 is the sky
//   white where something is held before the eye   -> g_engine->buf[21].b     only if view.maskWidth is set
if (g_fresh || g_clear) g_engine->Fresh(cmd);
g_fresh = g_clear = false;
g_engine->Steps(cmd, todo.steps, todo.fresh);
g_engine->Draw(cmd);
//   g_engine->buf[g_engine->shows].b              -> your picture
// submit it, then:
Done();
```

Before the next `Advance` the card has to be through with this one (wait for its fence); then `g_engine->Times()` says what it cost (`g_engine->ms`).

## What to play with

| | |
|---|---|
| `g_set.liquid` | which fluid: its line in `fluid::kFluids` |
| `g_set.warm`, `air`, `humid`, `gravity`, `slow` | warmth of the water, of the air, how damp it is, weight, how fast time goes |
| `g_set.glass` | drops on the glass before the eye |
| `g_spring` | what pours: `Jet`, `Shower`, `Fall`, `Rain`; m3 a second, speed, size of the drops |
| `g_ball`, `g_blast` | a ball of it let fall; a blast |
| `g_pull` | pulls, pushes, whirls, swallows |
| `g_limb`, `g_body` | the joints of a person, before every picture; `g_wade` says how deep they stand in it and how it runs there |
| `g_wind` | m/s, for drops in the air and on the glass |
| `g_fire` | heat the ground |
| `g_clear` | take everything away |
| `g_say` | how many drops, what they cost, how much lies in the pool |

## A fluid of your own

Add a line to `fluid::kFluids` (how it flows) and one in the same place to `fluid::kLooks` (how it looks). Both tables say what each number is. There is room for 20.

## The parts by themselves

`flow.hpp` (shallow water over a grid), `heat.hpp`, `clot.hpp`, `debris.hpp`, `glass.hpp`, `fluid.hpp` and `looks.hpp` need no graphics card. `drops.hpp` is the part on the card; its shaders are in `shaders/drops.comp`, and `python shaders/make.py` compiles them into `include/cwater/shaders.h`.
