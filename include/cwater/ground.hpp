// What a fluid can meet, in metres, z up: solids (boxes, with planes that cut them), what each is made of, and the fields: rectangles of the world in which fluids are calculated.
#pragma once
#include <cstddef>
namespace cwater::ground {
struct Solid { unsigned colour; /* and in the top byte the material */ bool hangs; float box[6]; int cuts; float cut[15][4]; };
struct Tap { float x, y, r, rate; };
struct Material { const char* name; float manning, stands, drinks, dry, dark, gloss; };
inline const Material kMaterials[] = { { "concrete", 0.013f, 0.0025f, 2e-05f, 240.f, 0.52f, 0.6f }, { "metal", 0.012f, 0.0031f, 0.f, 150.f, 0.88f, 1.f }, { "glass", 0.01f, 0.0012f, 0.f, 120.f, 0.95f, 1.f }, { "wood", 0.015f, 0.0027f, 1e-05f, 420.f, 0.6f, 0.45f }, { "sand", 0.025f, 0.f, 0.0008f, 600.f, 0.58f, 0.05f }, { "grass", 0.035f, 0.001f, 0.0001f, 480.f, 0.74f, 0.08f }, { "stone", 0.02f, 0.0021f, 4e-06f, 300.f, 0.62f, 0.7f }, { "tile", 0.011f, 0.0023f, 0.f, 150.f, 0.84f, 1.f }, { "mud", 0.03f, 0.f, 1e-06f, 900.f, 0.6f, 0.35f } };
struct Field { const char* name; float box[4], rough, warm, roof, level, upto; bool gated; float gate[4]; int taps, sinks; Tap tap[2], sink[2]; const struct Surface* surface = nullptr; float stands[3] = {}; /* ground one can only ask by rays (walk.hpp), walked from where somebody stands on it: then solids count for nothing here */ bool level_or_taps() const { return sinks > 0 || level > -50; } };
// The world, given by whoever uses this: set it before the first Pond is made, and keep it
struct World { const Solid* solid = nullptr; size_t solids = 0; const Field* field = nullptr; size_t fields = 0; const Solid* begin() const { return solid; } const Solid* end() const { return solid + solids; } }; inline World g_world;
} // namespace cwater::ground
