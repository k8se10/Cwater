// What water is at a given temperature. Viscosity: IAPWS R12-08, equation 7 (liquid water at 0.1 MPa); surface tension: IAPWS R1-76(2014); density: Kell 1975; vapour over water: Magnus. See docs/SCIENCE.md for where each number comes from.
#pragma once
#include <cmath>
namespace cwater::matter {
inline double Viscosity(double c) { const double t = (c + 273.15) / 300; return 1e-6 * (280.68 * std::pow(t, -1.9) + 511.45 * std::pow(t, -7.7) + 61.131 * std::pow(t, -19.6) + .45903 * std::pow(t, -40)); } // Pa s
inline double Tension(double c) { const double t = 1 - (c + 273.15) / 647.096; return .2358 * std::pow(t, 1.256) * (1 - .625 * t); } // N/m
inline double Density(double c) { return (999.83952 + 16.945176 * c - 7.9870401e-3 * c * c - 46.170461e-6 * c * c * c + 105.56302e-9 * c * c * c * c - 280.54253e-12 * c * c * c * c * c) / (1 + 16.879850e-3 * c); } // kg/m3
inline double Vapour(double c) { return 610.94 * std::exp(17.625 * c / (c + 243.04)); } // Pa, when the air is full of it
inline double AirDensity(double c) { return 101325 / (287.05 * (c + 273.15)); } inline double AirViscosity(double c) { const double T = c + 273.15; return 1.458e-6 * std::pow(T, 1.5) / (T + 110.4) / AirDensity(c); } // kinematic (Sutherland)
// Steam: warm damp air from the water mixes with the cold air above; where the mixture holds more than it can, it turns to mist. How much too much, at the worst mixture (0: none to be seen)
inline double Steam(double water, double air, double humid) { double most = 0; for (int i = 1; i < 20; ++i) { const double k = i / 20., c = air + (water - air) * k, e = humid * Vapour(air) * (1 - k) + Vapour(water) * k; most = std::fmax(most, e / Vapour(c) - 1); } return most; }
struct Now { float tension, viscosity, density, airDensity, airViscosity, steam, dry; }; // dry: how fast the square of a drop's width shrinks, m2/s (9.2e-10 at 20 C and half full air)
inline Now At(double water, double air, double humid) { return { float(Tension(water)), float(Viscosity(water)), float(Density(water)), float(AirDensity(air)), float(AirViscosity(air)), float(Steam(water, air, humid)), float(9.2e-10 * (1 - humid) / .5 * Vapour(air) / Vapour(20)) }; }
} // namespace cwater::matter
