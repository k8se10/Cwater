# What is known, and what Cwater does with it

"Source": read there. "Looked up": by the author. "General": textbook knowledge, not looked up.

| What | Number | From | In ours |
|---|---|---|---|
| Viscosity | IAPWS R12-08 eq. 7: 20 C 1.0016 mPa s, 0 C 1.79, 50 C 0.547 | Source: iapws.org/documents/release/LiquidWater.download | matter.hpp; drag between drops, how a shallow film creeps |
| Surface tension | IAPWS R1-76(2014): 20 C 72.74 mN/m; falls with heat | Source: iapws.org/relguide/Surf-H2O.html | size the air leaves whole, how drops swing, when one slides on glass |
| Density | Kell 1975: 998.2 kg/m3 at 20 C | General | weight, drag |
| Colour | absorption per metre: 450 nm 0.0092, 550 nm 0.0565, 620 nm 0.2755 | Source: Pope and Fry 1997, omlc.org/spectra/water/data/pope97.txt | what one sees of the bed, by depth |
| Refraction | 1.333 (1.343 at 400 nm, 1.331 at 700 nm) | Source (1.33), rest general | beads, pool, drops on the glass |
| A drop torn by air | Weber number 12 x (1 + 1.077 Oh^1.6), takes 5.5 x d/v x root(density ratio) | General | `drops.comp`: when and how fast a piece tears |
| Sheets, jets | gas Weber below 0.4 tension alone, 0.4 to 13 first waves, 13 to 40 spray at the edge | Looked up | pieces inside a sheet are left whole, loose ones are torn |
| Drop on dry ground | splashes when Oh Re^1.25 > 57.7 (Mundo, Sommerfeld, Tropea 1995) | Looked up | `drops.comp`, floor |
| Drop on a pool | We 100 to 300 one drop straight up, 300 to 2000 a crown, above a canopy | Source: Murphy et al. 2015 as cited in the search | `drops.comp`, pool |
| Raindrops | flatter the larger they are; they swing all the time | Source: Beard and Chuang | beads swing at root(8 tension / (density r^3)) (Rayleigh, general) |
| Evaporation | d2 law, 9.2e-10 m2/s at 20 C and 50 % humidity: 10 um 0.1 s, 100 um 11 s | Looked up | drops one sees do not vanish in the air |
| Bubbles | rise 0.2 to 0.3 m/s above 1 mm; larger than about 1 mm are broken by the turbulence | Source: arxiv.org/pdf/1906.11202 | flow.hpp: air in the water, 0.25 m/s |
| Air dragged in | from about 0.9 m/s | Source: core.ac.uk/83975982 | everything that falls in brings air |
| Foam | single bubbles in fresh water: under 0.01 s to 3 s; longer in salt water | Source: mdpi.com/2077-1312/5/3/41 | gone with 1/0.9 s |
| White water | bubbles of 1 mm throw light back: 112 x their share, per metre | General (Mie, asymmetry .85) | pool, below the surface |
| Steam | where warm damp air mixed with cold holds more than it can | Source: pa.uky.edu fog.htm | matter.hpp Steam(); not drawn yet |
| Friction of the bed | Manning: concrete 0.011 to 0.015, rivers 0.03 to 0.08 | Source: HDS 6 table and others | flow.hpp rough = .013; the river: .03 |
| Breaking | Froude number above 1 | Source | white water in flow.hpp |
| Ripples | slowest 23 cm/s at 1.7 cm; shorter ones are driven by tension | Source: arxiv.org/pdf/cond-mat/9909148 and others | the small waves' speed |
| A puddle's height | at most 2 x 2.7 mm x sin(half the rim's angle) | Source (2.7 mm), rest general | 2.5 mm on concrete |
| Drops on glass | slide when weight > width x tension x (cos back - cos front) | Source: Furmidge, PMC12080332 | glass.hpp; runs from about 3.5 mm across |
| Sound | a bubble rings at 3.3 / radius Hz | Source: Minnaert | `sound.hpp`: the stronger the water, the larger the bubbles and the deeper the recording is played |

Not built yet: mist that laser light shows up in, people and things that float, water running down walls, ripples of single drops on the pool.

## Any fluid

Water is one line of a table (`fluid.hpp`). What each needs: density, thickness at rest and when sheared fast, a push it holds against, surface tension, what it swallows and scatters of light, its usual
warmth, how it thickens as it cools, when it boils and sets.

| What | Number | From |
|---|---|---|
| Blood, thickness | 0.056 Pa s at rest, 0.00345 fast, 3.313 s, power 0.3568 (Carreau), at 37 C | Cho and Kensey 1991, as used in arXiv:2502.21168 and a COMSOL case. Here the same curve at about twice that, for blood that has cooled to 20 C (a guess) |
| Settling of sand and mud | (R g d2) / (18 v + sqrt(0.75 x 1.0 R g d3)) | Ferguson and Church 2004 (formula from secondary sources, the paper itself not read) |
| Drag on debris in a flood | 2.0 | FEMA P-646, second edition 2012 |
| Drag of a swimmer | 0.7 to 0.8 under water with the arms at the side, 0.4 to 0.5 stretched out; at the surface up to 2.4 times as much; swimming about 1.5 times gliding | towed mannequins; Vennell and others 2006; active drag studies |
| Erosion of mud | rate = M (push / threshold - 1) | Ariathurai and Partheniades |
| Skin on lava | 7.8 cm after an hour, by the root of time | Hon and others 1994 |
| Common brickwork, pulled | 0.35 MPa, hard bricks 2.8 | handbook table |
| Glow begins | 525 C | Draper |

**General knowledge, rounded, not looked up one by one:** the lines for mud, oils, honey, ketchup, slime, acid, wax, lava, steel and mercury; strengths of wood, concrete, glass, ice; the steps of boiling (a few degrees, 30, 200 over the boiling point).

Checks: `suite fluids`, `suite heat`, `suite debris`.

## How they look

Every fluid but water is drawn by its own optics (`looks.hpp`, one line each). Water and river water have a way of their own.

- **Colour**: what a fluid swallows and what it scatters, for red, green and blue (1/m). The colour of a layer of any thickness over any ground follows from the two: Kubelka and Munk 1931, with the surface's mirror as Saunderson 1942 has it. `looks` holds the formula against the reflectances Jensen, Marschner, Levoy and Hanrahan measured in 2001 (figure 5): ketchup, whole and skimmed milk, potato, marble, all within .07 (most within .03).
- **Measured**: milk and ketchup: Jensen 2001. Blood: absorption of whole blood, 45 % cells: Bosschaart and others 2014 (appendix, as read out by a program, not checked against the printed table), for blood that has kept about two thirds of its oxygen, as it is once it has been shed (the share is a guess); its scattering, about 13/cm all over what one sees: Saiko and others 2025. Crude oil: between Petrobaltic (5,000/m) and Romashkino (150,000/m), after Otremba in Fingas 2021; refractive index 1.47 to 1.51. Honey: absorbance at 560 nm of .24 to .33 per cm (light amber, Pfund 50 to 85 mm). Motor oil: 93 mm2/s at 40 C, 868 kg/m3 (Mobil, Anton Paar). Sulfuric acid 98 %: 1,840 kg/m3, 26.7 mPa s, 1.43. Slime (PVA and borax): 425 Pa s at rest, gives way after .4 s: Ramlawi and others 2024. Wet ground about half as bright as dry: Angstrom; Lekner and Dorf 1988. Molten steel: emissivity .28 to .37 clean, .72 with oxide on it (IFRF, Omega). Lava: eruption 1,140 to 1,150 C, hottest visible skin just under 900 C, ropes between 700 and 800 C, brittle below 700 C (USGS; Kauahikaua and others 2003).
- **Glow**: Planck's law at 630, 550 and 465 nm against a white wall in full sun, three times over, with an eye that closes down before something very bright. Red to green is about 5 at 1,200 C and 27 at 600 C, as Clark measured it. So lava in daylight is a deep orange, never white.
- **General knowledge, not looked up**: blue of honey and motor oil, colour of toy slime, how rough each surface is, how thick a coat stays, how high each lies before it runs apart (from tension and contact angle where there is one), how quickly each dries on glass, how much mercury bounces off. Mud's colour is chosen to be as bright as wet loam.
- **In the air**: what has a high Ohnesorge number neither tears nor splashes: it falls as a thread that gets thinner, and heaps up where it lands. Waves are smoothed away by viscosity (Lamb: 2 nu k2).
- **On the glass before the eye**: each drop stays of its own fluid. Blood runs and dries to a stain, mud and lava stay where they hit, honey and oil creep (speed a part of tension over viscosity: Podgorski and others 2001), most mercury bounces off.
- **Thick fluids in pools**: they now rub against themselves sideways (waves die by 2 nu k2, Lamb; `flow.hpp` Rub), swinging fluid drags along a thin layer at the ground (Stokes), and heaps are checked against Huppert 1982 (honey) and the standing profile of what holds itself (mud). Mud is a thick one (130 Pa, 7 Pa s, 1,700 kg/m3) and the crude oil a heavy one (.9 to 5 Pa s): both within what exists, chosen by us. Worth knowing: a metre of honey really does slosh much like water; blood, milk, acid, hot wax and mercury are as thin as water or nearly.
- **What acts on the lens** (`glass.hpp` Acts): weight, the head speeding up, stopping and turning (the glass .17 m before the neck), what turning throws outwards, and the air that goes by (running, falling, wind, blasts). A drop is held by its rim (Furmidge 1962), slowed by friction below it, rocks on its foot, sheds drops behind it, and a strong wind tears pieces off down to 1 mm. `suite glass`.
- **From within**: light from above is lost by diffusion, root of 3a(a+s); the eye adapts, so the dark is shown much brighter than it is, with its true hue. That adaptation is a choice of ours, no measurement.
- **Body and fluid**: a wading leg throws up a bow wave as high as its speed can lift it (v2/2g), jumping in makes a crown, and the fluid's drag and buoyancy are there for the game to act on (`g_wade`). How much water each throws is a guess.
- **Known to be missing**: no colours of thin oil films; two fluids cannot meet; a stain goes when another fluid is chosen.
- **Shapes**: only the smallest drops are round. Larger ones in the air swing in two to five lobes at once (Rayleigh: n (n - 1) (n + 2) tension / (density r3)); what has landed is ragged. How uneven, by size, is a guess.

## The surface

- **Two things, not one**: shallow water moves as one from the ground to the top, which is right for what is long against its depth and wrong for everything small. So the body and its surface are kept apart, as Jeschke and Wojtan do (2023, "Generalizing Shallow Water Simulations with Dispersive Surface Waves"), here with surface tension as well (`ripples.hpp`).
- **Speed of small waves**: omega2 = (g k + tension / density k3) tanh(k depth) (Airy, Kelvin). Waves from 3.5 cm to a metre run within 8 % of it, most within 5 %, in every direction. `suite ripples`. The 7 x 7 numbers that do this go back to an idea of Tessendorf's (iWave, 2004).
- **How they die**: 2 nu k2 (Lamb), and the drag of the skin that is on every water that is not freshly poured: k root(nu omega) / 2 root 2 if it cannot be stretched; two thirds of that here, a guess. In honey none lives for a tenth of a second.
- **Rings from drops**: the hole a drop makes is d (Fr / 3)^1/4 deep (Pumphrey and Elmore 1990, general knowledge); how much of it becomes waves, about half a percent of the drop's energy, is a guess.
- **Bodies**: what moves below the surface is felt by a wave as e^(-k depth): legs near the ground make only long waves, near the surface also short ones. The surface runs about 1.17 times as fast as the water as a whole (a seventh-root profile; the USGS uses .85 the other way round).
- **Wind**: mean square of the slope .003 + .0051 times the wind's speed (Cox and Munk 1954). Still water without wind is a mirror.
- **Boiling**: where water touches ground that is hotter than it boils at, at once, not when all of it is hot. How high the bubbles get in colder water is a guess. Ground at 900 C gives about a thousandth of the light of a sunlit wall: by day one hardly sees it.
- **Thick fluids on the glass**: sheared over by what pulls at them (stress over viscosity), drawn back by tension over viscosity; they run at a film's speed, rho g h2 / 3 mu.

## What each of them gives off

Researched for the simulation of the air over the fluids (`gas.hpp`, `walls.hpp`, passes 24 to 28 and 31 to 33 of `drops.comp`). The air is incompressible, on a staggered grid, carried along by third-order curves that never go beyond their neighbours, with pressure by red-black relaxation. Water vapour is kept as one sum with the drops in it: how much is drops follows from how warm it is, and condensing gives back 2,500 K for each kilogram in a kilogram of air. Not built yet: gases that burn, poison or put out fires. "Looked up": read in a source on 1 January 2027. "General": textbook knowledge, not looked up.

| Fluid | What comes off it | When | How it leaves, how it looks |
|---|---|---|---|
| Water, river water | water vapour | always; seen from some 30 C over the air's warmth, and when boiling | evaporates from the surface (Dalton: by the difference in vapour pressure); seen only where the damp warm air meets cold and drops form, gone again when it has thinned out (general) |
| Mud | water vapour; marsh gas: methane, some hydrogen sulfide | always, more when it is stirred or the pressure changes (looked up) | in bubbles: 34 to 45 % of what a marsh gives off; the gas itself cannot be seen |
| Blood, milk, ketchup, cornstarch, slime | water vapour, they are mostly water; smoke once dry | as water; blood curdles at 60 to 70 C, milk foams over, thick ones spit: each bubble has to lift a lid (general) | steam; later brown, pungent smoke |
| Honey | water vapour (a sixth of it is water); smoke | foams above 100 C, caramel from about 160, smokes near 190 C (general) | foam with large slow bubbles, then brown smoke |
| Motor oil | oil mist | flash point 210 to 240 C for 10W-40 (looked up: Mobil, Motul) | bluish white smoke, thick; may catch fire |
| Crude oil | light fractions: petrol, benzene | always: .165 x (share that boils below 180 C) x ln(minutes) percent (Fingas, looked up), whatever the wind | unseen, heavier than air, creeps along the ground and shimmers; dark smoke when hot |
| Wax | wax vapour | flash point about 199 C (looked up: NIOSH) | dense white smoke of tiny wax drops; burns |
| Sulfuric acid, 98 % | nothing at room temperature (looked up); sulfur trioxide and water | above 300 C; boils at 337 C | together they make a dense white mist of acid, heavier than air |
| Lava | water vapour, carbon dioxide, sulfur dioxide, hydrogen chloride | always | nearly all of it steam: one volcano gives 224 kg of water a second, 5.9 of carbon dioxide, 4.2 of sulfur dioxide (Yasur, looked up); bubbles burst and throw spatter; a bluish haze in air that shimmers with heat. Into water: a white plume of steam with acid and splinters of glass (USGS, looked up) |
| Molten steel | iron oxide dust (looked up: main part of a converter's fume), carbon monoxide | always | rust-brown smoke, sparks |
| Mercury | mercury vapour | always, more when warm; boils at 357 C (general) | cannot be seen |

## Cold: ice, and what thickens

General knowledge, not looked up for this: the numbers are the usual textbook ones.

| What | Number | Here |
| --- | --- | --- |
| Ice grows from below as fast as the heat of freezing gets out through it (Stefan) | 334 kJ/kg, 917 kg/m3, 2.2 W/(m K) | `heat.hpp`, Ice; 3.8 cm after a day at -10 C with next to no wind |
| The air takes the heat from its surface | 11 + 4 x wind, W/(m2 K) | the same |
| Below 4 C the coldest water stays on top | 30 cm of it are cooled | the same |
| What dries thickens by how close together what is in it has come (Krieger and Dougherty) | (1 - share / 0.68) to the power of -2.5 | `heat.hpp`, Step, with a guessed share of solids for each fluid |

Not there: ice that carries a person, floes that drift, snow, salt.

## Blood that sets

Blood in the open begins to set after 3 to 15 minutes (a general-audience article; depends on how much, where and how warm) and is a jelly soon after: here from 4 to 8 minutes. A normal clot ends at 40 to 60 % of the blood's room, most of it within four hours; the rest is serum, which stands at the rim. Dried blood turns from red to brown as its haemoglobin oxidises. What holds a set clot still (about 50 Pa) and how it thickens before it sets are guesses. `suite clot`.

## Splashes, wakes, climbing and sound

Looked up on 1 January 2027, unless it says otherwise.

- **Crowns**: how high one gets grows with the Weber number (We^4/5 in one study of a drop on a deep pool, We^5/7 in another: the sources do not agree), how deep the hole is with We^1/5 T^2/5. At a high Froude number the column that follows is thick and slow. What is used here is simpler: the sheet leaves at up to 1.2 times the speed of what fell in, slower later, and no higher than a few times its width.
- **Going in**: a smooth wetted ball only pulls air in behind it from about 7 m/s on; below that the splash stays with it.
- **Waves round what moves**: below 23 cm/s it makes no steady waves at all. Above that, short ripples stand before it and the long ones trail behind in a wedge of 19.5 degrees to each side. Before a round post the water stands higher with its speed, by its Froude number.
- **Running up a slope**: without friction to U^2 / 2g; in the laboratory on average about 60 percent of that (bores from a broken dam on a plane beach). The thin tongue is braked with a friction factor of .02 to .06, several times as much as a deep stream.
- **Falling over a ledge**: drops and threads that leave it at the true edge with the speed of the water, and fall as anything falls. A closed sheet was tried and taken out again: at these amounts it looked like glass.
- **A whole map**: the same shallow water equations in squares of two metres, with Manning's friction. Through a gate goes what goes over a broad weir, 1.7 b h^1.5 (checked: 1.88 percent of the water in a minute, 1.85 by the formula).
- **Lumps in smoke**: smoke is never spread evenly in a cell, and that is why it has an edge (general). How large the lumps are and how clear it is between them is chosen by eye.
- **Sound**: a bubble rings at 3.26 / radius (Minnaert). How loud a stream is for the power it loses is a guess.
