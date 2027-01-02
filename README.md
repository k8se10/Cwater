<p align="center">
<img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/hero.svg" width="100%" alt="Cwater: fluids for games, each with its real properties. One fluid after another is poured into the letters, in its real colour, with its weight and how thick it is. A line of live data shows the checks, the drops and the commits.">
</p>

<p align="center">
<a href="https://github.com/k8se10/Cwater/actions/workflows/readme-live.yml"><img src="https://img.shields.io/github/actions/workflow/status/k8se10/Cwater/readme-live.yml?style=for-the-badge&labelColor=0f1214&label=Checks" alt="Checks"></a>
<a href="https://github.com/k8se10/Cwater/commits/main"><img src="https://img.shields.io/github/last-commit/k8se10/Cwater?style=for-the-badge&labelColor=0f1214&label=Last%20commit&color=a78bfa" alt="Last commit"></a>
<a href="https://github.com/k8se10/Cwater/stargazers"><img src="https://img.shields.io/github/stars/k8se10/Cwater?style=for-the-badge&labelColor=0f1214&label=Stars&color=3ad6e0" alt="Stars"></a>
<a href="LICENSE"><img src="https://img.shields.io/github/license/k8se10/Cwater?style=for-the-badge&labelColor=0f1214&label=License&color=35d07f" alt="License"></a>
<a href="https://ko-fi.com/officialk8"><img src="https://img.shields.io/badge/Support_on_Ko--fi-ffb52e?style=for-the-badge&logo=kofi&logoColor=0f1214" alt="Support on Ko-fi"></a>
</p>

<p align="center">
<a href="#get-started"><img src="https://img.shields.io/badge/Get_started-3ad6e0?style=for-the-badge" alt="Get started"></a>
<a href="#any-fluid"><img src="https://img.shields.io/badge/Fluids-0f1214?style=for-the-badge" alt="Fluids"></a>
<a href="docs/USING.md"><img src="https://img.shields.io/badge/In_your_game-0f1214?style=for-the-badge" alt="In your game"></a>
<a href="docs/SCIENCE.md"><img src="https://img.shields.io/badge/The_science-0f1214?style=for-the-badge" alt="The science"></a>
<a href="#status"><img src="https://img.shields.io/badge/Known_gaps-0f1214?style=for-the-badge" alt="Known gaps"></a>
<a href="https://github.com/k8se10/Cwater/issues"><img src="https://img.shields.io/badge/Issues-0f1214?style=for-the-badge&logo=github&logoColor=f1f3ee" alt="Issues"></a>
</p>

**Cwater puts real fluids into games.** Water, blood, honey, mud, lava, mercury: each falls, splashes, creeps, heaps up, glows or sets by its own measured properties. It is C++20 and Vulkan compute, header only, and free for any game.

The name stands for *Call of Duty water*. It began in Call of Duty: Modern Warfare 3 (2011), whose engine is from before such things, and is its own project now. It is inspired by GWater for Garry's Mod; none of GWater's code is in it.

<p align="center">
<img src="docs/pictures/fluids.jpg" width="100%" alt="A curtain of molten steel, a jet of lava, honey, blood, milk and slime in the same small yard">
</p>
<p align="center"><sub>Made by <a href="examples/standalone.cpp">examples/standalone.cpp</a>: no game, no engine, one file.</sub></p>

<p align="center">
<a href="#any-fluid"><img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/card-fluids.svg" width="49%" alt="Any fluid. Each is one line in a table of real properties."></a>
<a href="#drops-pools-and-rivers"><img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/card-flow.svg" width="49%" alt="Drops and rivers. They fall, join, tear, pool, flood and push back."></a>
</p>
<p align="center">
<a href="#real-colours"><img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/card-colour.svg" width="49%" alt="Real colours. From the light it swallows and scatters, never a tint."></a>
<a href="#on-your-glass"><img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/card-glass.svg" width="49%" alt="On your glass. Drops run, swing and tear as you look and move."></a>
</p>

<p align="center">
<img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/numbers.svg" width="100%" alt="Cwater in numbers, updated every hour: fluids, checks against reality, drops at a time, the smallest drop on the glass, lines of code and commits.">
</p>

<a id="get-started"></a>

## Get started

You need C++20, CMake 3.20, the Vulkan SDK (1.2 or later) and a processor with AVX2.

```
cmake -S . -B build
cmake --build build --config Release
build/standalone honey 16 honey.ppm jet
build/standalone "molten steel" 9 steel.ppm fall
```

The example takes a fluid, how many seconds to let it flow, the picture to write, and how it comes: `jet`, `fall`, `ball`, `rain`, `pool`, `wade`, `heat` or `embers`. Add part of a graphics card's name to pick one.

> [!TIP]
> **Want it in your own game?** Add `include/` to your project and follow [Using Cwater](docs/USING.md). You say what the world is made of, open it on your Vulkan device, and hand over the camera, the picture and its distances each frame. You get the picture back with the fluid in it. A Direct3D 9 game can do the same through DXVK, which is how this started.

<a id="any-fluid"></a>

## Any fluid

<p align="center">
<img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/fluids.svg" width="100%" alt="Every fluid in a tub of its own, with its weight, how thick it is compared with water, and its warmth if it is hot. Thin ones drip and ripple, thick ones come down as a thread and heap up.">
</p>

A fluid is one line in [`fluid.hpp`](include/cwater/fluid.hpp): how heavy it is, how thick, the push it holds still against, its surface tension, its warmth, when it boils and when it sets. Everything else follows from that line, so your own fluid is one line too.

Many fluids change as you push them. Ketchup gives way, cornstarch goes hard when it is struck, mud stands in a heap, and blood sets after some minutes. That is in the table as well.

<a id="real-colours"></a>

## Real colours

<p align="center">
<img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/colours.svg" width="100%" alt="The colour of each fluid on a white tile, from a hundredth of a millimetre to a metre deep. Blood goes from pink through red to nearly black, honey from clear through gold to dark brown, water turns blue only after a metre.">
</p>

What a fluid swallows and scatters decides how it looks at every depth. So blood is nearly black in a pool and red at its rim, and water only turns blue when there is a lot of it. What is hot glows by its temperature.

<a id="drops-pools-and-rivers"></a>

## Drops, pools and rivers

- **Drops** live on the graphics card. They join, tear, swing and splash by the numbers of their fluid, and a sheet that gets too thin breaks open. Far away one drop stands for many, and no water is lost by it.
- **Pools, rivers and floods** run on processor threads of their own, over any ground you give them: fronts, waves, dams, narrow gaps, rough ground, and ground that drinks and dries.
- **The surface** has waves of its own, with surface tension: rings from every raindrop, a wake behind whoever wades, echoes from the walls. What moves deep down hardly stirs it, as in reality.
- **Heat** boils water where it touches hot ground, and it steams. Lava gets a skin, glows through its cracks and ends as rock.
- **Steam and smoke** are air that is calculated: warm air rises, what condenses gives its heat back, and walls, ceilings and doorways turn it aside. Nine boxes, one in the other, with cells from 5 cm to 12.8 m, reach 800 metres to each side. Weaker cards leave out the finest.
- **Ice** grows from the surface, as fast as real cold lets it: 4 cm in a day at -10 °C. It stills the waves, catches drops, and breaks under whatever is heavy or fast enough. A dial makes time run faster.
- **Thickness changes:** fluids stiffen as they cool, and what has something stirred into it stiffens as it dries.
- **Things that drive through it** take their room, push a bow wave, throw spray, part the smoke, and are held back by the drag.
- **Splashes** follow how fast and how large a thing is: a crown of water with fingers, a hole behind it, and a column when the hole closes. Before a leg that wades the water piles up as high as its speed lifts it.
- **Sound** is recorded water, blended the way games do an engine: from a trickle to a torrent, by the power the water loses there, and deeper the stronger it is.
- **Gaps** let it through: between pickets, under doors, through slits, also askew to everything, and a sheet of metal as thin as nothing holds it. Every wall and every thing in a map is searched for ways through at points 3 cm apart.
- **Edges** count, also finer than the squares the pool is worked out in: a thin wall holds water back as high as it is, and what runs over a ledge leaves it as drops and threads at the true edge. Where water ends is decided by the thing it stands at, round or askew, for each point of the picture, not by the squares it is worked out in.
- **Every floor** has water of its own: a tunnel, the platform beside it, the street above and a roof, up to three over each other at one place, joined wherever a way really leads through.
- **What drives** has water under it, between its wheels, and a bow wave before it.
- **A whole map** is under water, not only the place where one stands: squares of 25 cm round whoever looks, squares of two metres for all the rest, up to 1.5 km across. Both are one body of water. What runs over the border between them is handed on, to the last litre, and waves go through. Rain falls on all of it that lies under the open sky.
- **People and things** push it aside and are pushed back. Debris floats, drifts and breaks (`debris.hpp`; not drawn here).

<a id="on-your-glass"></a>

## On your glass

What hits the glass in front of the eye stays its own fluid. It runs, is thrown about when you look round or sprint, and is torn by wind into ever smaller drops.

## Held against reality

<p align="center">
<img src="https://raw.githubusercontent.com/k8se10/Cwater/readme-live/checks.svg" width="100%" alt="One square for each check of the last run, green if it holds. Below them, some of the checks by name.">
</p>

Every hour, a clean machine builds Cwater and compares it with formulas and measurements: how fast a film of honey runs down a slope, where mud stops, how waves die in something thick, the colours of ketchup and milk as they were measured. What is measured, what is a formula and what is only a good guess is written down in [The science](docs/SCIENCE.md).

<a id="status"></a>

## Status

**Early, and moving fast.** Names may still change.

| Known gap | Impact | Notes |
|---|---|---|
| Standing and flowing water is worked out as heights over the ground, not in three dimensions | <img src="https://img.shields.io/badge/High-e5484d?style=flat-square" alt="High"> | It can't fill a pipe or a tunnel to the roof, and edges look square. Its replacement is being built: [`space.hpp`](include/cwater/space.hpp) works liquid and air out together in three dimensions, in any shape. It runs on the processor, far slower than real time, and nothing uses it yet |
| Only the nearest pool is calculated and drawn in full | <img src="https://img.shields.io/badge/Medium-ffb52e?style=flat-square" alt="Medium"> | Others wait until you come near |
| One fluid at a time | <img src="https://img.shields.io/badge/Medium-ffb52e?style=flat-square" alt="Medium"> | Two different ones can't meet yet |
| The new air has only been timed on a small graphics chip | <img src="https://img.shields.io/badge/Medium-ffb52e?style=flat-square" alt="Medium"> | A step takes up to 110 ms there with the finest cells, so it drops them by itself. Larger cards have not been timed yet |
| No water runs down walls, and at most three floors lie over each other at one place | <img src="https://img.shields.io/badge/Low-66727a?style=flat-square" alt="Low"> | Run-off falls as drops |
| Steep sides of a heap look coarse | <img src="https://img.shields.io/badge/Low-66727a?style=flat-square" alt="Low"> | The pool is worked out in squares of 25 cm |
| Far from whoever looks there are no single drops, and nothing freezes, boils or sets | <img src="https://img.shields.io/badge/Medium-ffb52e?style=flat-square" alt="Medium"> | Out there water is worked out in squares of two metres |
| Reflections of what is outside the picture | <img src="https://img.shields.io/badge/Low-66727a?style=flat-square" alt="Low"> | They are a guess |
| No shadows through it; every fluid sounds like water, thick ones softer; boiling is still silent | <img src="https://img.shields.io/badge/Low-66727a?style=flat-square" alt="Low"> | Still to come |
| Drawing is tried on Windows only, with an NVIDIA and an AMD card | <img src="https://img.shields.io/badge/Unknown-4d9dff?style=flat-square" alt="Unknown"> | Everything builds on Linux too. [Tell us](https://github.com/k8se10/Cwater/issues) how it runs on yours |

<details>
<summary><b>What is in the repository</b></summary>

| Path | What it is |
|---|---|
| [`include/cwater/session.hpp`](include/cwater/session.hpp) | Where a game comes in: open, advance, draw |
| [`fluid.hpp`](include/cwater/fluid.hpp), [`looks.hpp`](include/cwater/looks.hpp) | The fluids, and how they look |
| [`drops.hpp`](include/cwater/drops.hpp), [`shaders/`](shaders/) | The drops and all the drawing, on the graphics card |
| [`flow.hpp`](include/cwater/flow.hpp), [`pond.hpp`](include/cwater/pond.hpp) | Pools, rivers and floods |
| [`ripples.hpp`](include/cwater/ripples.hpp) | The small waves on their surface |
| [`mesh.hpp`](include/cwater/mesh.hpp) | Ground and walls of a whole map, however large, out of its triangles: a million of them in a tenth of a second |
| [`sound.hpp`](include/cwater/sound.hpp), [`sound_windows.hpp`](include/cwater/sound_windows.hpp) | Where water is to be heard and how strong, and the mixer for it; the second plays it on Windows. The recordings are free for any use: [`CREDITS.md`](sounds/CREDITS.md) |
| [`walk.hpp`](include/cwater/walk.hpp), [`chart.hpp`](include/cwater/chart.hpp) | Ground taken from any map by asking it with rays, for when there are no triangles |
| [`heat.hpp`](include/cwater/heat.hpp), [`clot.hpp`](include/cwater/clot.hpp) | Boiling and setting; blood that clots |
| [`glass.hpp`](include/cwater/glass.hpp), [`debris.hpp`](include/cwater/debris.hpp) | Drops on the glass; things that float and break |
| [`tests/`](tests/) | The checks against reality |
| [`tools/readme/`](tools/readme/) | Draws the pictures on this page from live data |

</details>

## Build on it

Reports, ideas and measurements are welcome, also a single number that is better than ours.

<a href="docs/USING.md"><img src="https://img.shields.io/badge/Using_Cwater-3ad6e0?style=for-the-badge" alt="Using Cwater"></a> <a href="docs/SCIENCE.md"><img src="https://img.shields.io/badge/The_science-0f1214?style=for-the-badge" alt="The science"></a> <a href="https://github.com/k8se10/Cwater/issues"><img src="https://img.shields.io/badge/Open_an_issue-0f1214?style=for-the-badge&logo=github&logoColor=f1f3ee" alt="Open an issue"></a>

## Credits

With thanks to GWater for the idea, and to everybody whose measurements are in [The science](docs/SCIENCE.md). The pictures are set in [Isotherm Sans](https://github.com/k8se10/isotherm-sans) (SIL Open Font License 1.1).

## License

[MIT](LICENSE): use it, change it, sell your game with it. Keep the licence text; a mention is nice.

Not affiliated with or endorsed by Activision. Call of Duty and Modern Warfare are trademarks of Activision Publishing, Inc.
