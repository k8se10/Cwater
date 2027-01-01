# Cwater

**Fluids for games: water, blood, honey, mud, lava, mercury and ten more, each with its own real properties.** C++20 and Vulkan compute, header only, MIT.

Cwater stands for *Call of Duty water*. It began in Call of Duty: Modern Warfare 3 (2011), an engine from before such things, and is its own project now, so that any game can use it. It is inspired by GWater for Garry's Mod; none of GWater's code is in it.

![A curtain of molten steel, a jet of lava, honey, blood, milk, slime](docs/pictures/fluids.jpg)

*Every picture on this page was made by [examples/standalone.cpp](examples/standalone.cpp): no game, no engine, one file.*

## What it does

- **Drops**: up to half a million at a time on the graphics card. They fall, join, tear, swing and splash by the numbers of their fluid, and a sheet that gets too thin breaks open. Far away one drop stands for many, and no water is lost by it.
- **Pools, rivers and floods**: a shallow-water calculation on processor threads of its own, over whatever ground you give it: fronts, jumps, waves, dams, narrow gaps, rough and smooth ground, ground that drinks and dries.
- **Any fluid**: one line of a table. Density, thickness (also of those that get thinner or thicker when they are pushed), the push a fluid holds still against, surface tension, heat, colour. Honey falls as a thread and creeps, mud stands in a heap, cornstarch turns hard when it is struck, blood sets after some minutes.
- **Colour from optics, not from a tint**: what a fluid swallows and scatters decides how it looks at every thickness. So blood is nearly black in a pool and red at its rim, and milk is milk.
- **Heat**: hot ground boils water away, lava gets a skin, glows through the cracks and ends as rock.
- **The glass before the eye**: what hits it stays its own fluid, runs, is thrown about when one looks round or runs, and is torn by wind down to drops of a millimetre.
- **People in it**: give it the joints of a body and the fluid runs off it, is pushed aside and thrown up by it, and tells you how hard it pushes back.
- **Floating and breaking things** (`debris.hpp`): buoyancy, drag, contacts, pieces that break. Works by itself; not drawn here.

## How it compares with reality

`suite` and `looks` hold it against formulas and measurements: films of honey and blood running down a slope, how wide a heap of honey gets (Huppert), where mud stops, how waves die in something thick, how fast lava grows a skin, the colours of ketchup, milk, potato and marble as measured in 2001, and more. 69 checks; all of them pass. What is measured, what is a formula and what is only a good guess is written down in [docs/SCIENCE.md](docs/SCIENCE.md).

## Try it

```
cmake -S . -B build
cmake --build build --config Release
build/standalone honey 16 honey.ppm jet
build/standalone "molten steel" 9 steel.ppm fall
```

Needs C++20, CMake 3.20, the Vulkan SDK (1.2 or later) and a processor with AVX2. The fluids: water, river water, blood, mud, oil, crude oil, milk, honey, ketchup, cornstarch, wax, slime, sulfuric acid, lava, molten steel, mercury.

On an RTX 2080 Ti the yard above costs about 3 ms a picture at 1600x1000 with 160,000 drops in the air, and 170 MB of its memory.

## Put it into a game

[docs/USING.md](docs/USING.md) goes through it step by step. In short: say what the world is made of, open it on your Vulkan device, and for every picture hand over the camera, the finished picture and its distances; you get the picture back with the fluid in it. A game that draws with Direct3D 9 can do the same through DXVK; that is how it started.

## Where it stands

Early, and it moves fast: names may still change. Known to be missing or rough:

- only the pool one is nearest to is calculated and drawn in full
- two different fluids cannot be there at once
- no water under roofs or running down walls; steep sides of a heap look coarse
- reflections come from the picture itself, so what is outside it is a guess
- nothing casts a shadow through it, and there is no sound
- tried on Windows with an NVIDIA card only. It should build elsewhere; please tell if it does not

Reports and ideas are welcome in the issues.

## Licence

[MIT](LICENSE): use it, change it, sell your game with it. A mention is nice, keeping the licence text is the only thing you have to do.

With thanks to GWater and to everybody whose measurements are in [docs/SCIENCE.md](docs/SCIENCE.md).
