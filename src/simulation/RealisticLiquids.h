#pragma once
#include "simulation/Particle.h"    // Particle (Parts converts implicitly to Particle*)
#include "simulation/ElementDefs.h" // TYP, XRES, YRES

// RealisticLiquids.h — Area 1 (Liquids & Fire Physics)
//
// Central, data-driven table of real physical properties for the liquids
// and fire-related elements, plus the small game-scale helpers that turn
// those values into per-frame behaviour. Self-contained: it includes
// Particle.h (Parts) and ElementDefs.h (TYP, XRES/YRES) itself, so it can
// be included from any element file, before or after ElementCommon.h.
//
// SCOPE NOTE: real viscosities span ~6 orders of magnitude (water ~1 mPa*s
// vs basalt lava ~10^2-10^6 Pa*s). No linear mapping of those numbers onto
// the game's per-frame velocity retention ("Loss", applied as
// vx *= Loss every frame in Simulation::update_particles) can preserve the
// real ratios without freezing lava solid or making water explode, so the
// values below are GAME-SCALE approximations that preserve the ORDERING
// (water fastest, oil slower, lava slowest) and the TEMPERATURE TREND
// (hot lava/oil flow, cold lava/oil stiffen). They are NOT lab values and
// must not be presented as such. Real values are cited in the comments
// for traceability.
//
// Sources (textbook / reference values):
//   [W1] Water at 20 C: density 998 kg/m3, dynamic viscosity 1.002 mPa*s,
//        specific heat 4186 J/kg/K, surface tension 0.0728 N/m.
//        (e.g. CRC Handbook of Chemistry and Physics; NIST WebBook.)
//   [W2] Seawater (~35 g/kg salt) at 20 C: density ~1025 kg/m3,
//        viscosity ~1.08 mPa*s, freezing point ~-2 C (271 K).
//        (UNESCO / Millero & Poisson equation of state.)
//   [O1] Crude oil: density ~850-900 kg/m3 (light crude ~830, heavy
//        >900); dynamic viscosity ~10 mPa*s (light crude) to >1000 mPa*s
//        (heavy crude) at 20 C, i.e. ~10-100x water for typical crude;
//        viscosity roughly halves for every ~25-30 C of heating.
//        (Speight, "Handbook of Petroleum Product Analysis"; API data.)
//   [L1] Basalt lava: density ~2600-2800 kg/m3; viscosity ~10^2 Pa*s at
//        ~1200 C falling to ~10^5-10^6 Pa*s near the solidus (~1000 C),
//        i.e. strongly temperature-dependent (Arrhenius-like).
//        Solidus / glass transition for basalt ~700-900 C.
//        (Kilburn, "Lava Flows"; Cashman & Sparks, J. Volcanol.)
//        The Powder Toy already solidifies lava below 973 K (700 C) into
//        STNE in Simulation::TransitionPhase — consistent with [L1].
//   [A1] Concentrated sulfuric acid (the closest real analogue of ACID):
//        density ~1840 kg/m3, viscosity ~24 mPa*s at 25 C.
//        (CRC Handbook.) ACID is left as a table entry only; its
//        dissolving chemistry belongs to Area 4.
//   [I1] Liquid iron: melting point 1538 C (1811 K), liquid density
//        ~7000 kg/m3, viscosity ~6 mPa*s at the melting point,
//        specific heat ~830 J/kg/K. (CRC Handbook.)
//        NOTE: the game melts solid IRON at 1687 K (upstream value),
//        so MIRON solidifies at 1687 K to stay consistent with
//        IRON.cpp; the real 1811 K melting point is a known gap
//        (see REALISM.md).
//   [B1] Saturated NaCl brine at 20 C: ~26 % salt, density
//        ~1200 kg/m3, viscosity ~1.9 mPa*s, eutectic freezing point
//        -21.1 C (252 K), boiling point ~108.7 C (382 K).
//        (CRC Handbook; UNESCO seawater tables.)
//   [G1] Soda-lime glass: density ~2500 kg/m3 molten, specific heat
//        ~1200 J/kg/K, thermal conductivity ~1 W/m/K; softens over
//        ~1400-1600 C with no sharp melting point.
//        (Glass-technology references; CRC Handbook.)
//        pyrolysis begins ~200-300 C. (Babrauskas, "Ignition Handbook".)
//   [F2] Black powder (GUNP analogue) carries its own oxidiser (KNO3),
//        so it deflagrates without atmospheric oxygen; ignition ~300 C.
//        (Urbanski, "Chemistry and Technology of Explosives".)

namespace RealisticLiquids
{

// ---------------------------------------------------------------------------
// Real values (SI), for documentation and for the game-scale mapping below.
// ---------------------------------------------------------------------------
namespace Real
{
	// --- Water (WATR / DSTW) [W1] ---
	constexpr float WaterDensityKgM3      = 998.0f;   // ~1000 kg/m3 at 20 C
	constexpr float WaterViscosityMPaS    = 1.002f;   // ~1 mPa*s at 20 C
	constexpr float WaterSpecificHeatJkgK = 4186.0f;  // J/kg/K
	constexpr float WaterSurfaceTensionNm = 0.0728f;  // N/m at 20 C

	// --- Seawater (SLTW) [W2] ---
	constexpr float SeawaterDensityKgM3   = 1025.0f;
	constexpr float SeawaterViscosityMPaS = 1.08f;    // ~8 % above fresh water
	constexpr float SeawaterFreezingK     = 271.15f;  // ~-2 C

	// --- Crude oil (OIL) [O1] ---
	constexpr float OilDensityKgM3        = 870.0f;   // typical crude, 850-900
	constexpr float OilViscosityMPaS      = 50.0f;    // mid-range crude at 20 C (~50x water)
	constexpr float OilSpecificHeatJkgK   = 1900.0f;  // ~1700-2100 J/kg/K

	// --- Basalt lava (LAVA) [L1] ---
	constexpr float LavaDensityKgM3       = 2700.0f;  // 2600-2800
	constexpr float LavaViscosityHotPaS   = 100.0f;   // ~10^2 Pa*s at ~1200 C
	constexpr float LavaViscosityColdPaS  = 1.0e5f;   // ~10^5 Pa*s near solidus
	constexpr float LavaSpecificHeatJkgK  = 1000.0f;  // ~840-1200 J/kg/K
	constexpr float LavaSolidusK          = 973.0f;   // 700 C; matches the engine's LAVA -> STNE threshold

	// --- Sulfuric acid (ACID, table only) [A1] ---
	constexpr float AcidDensityKgM3       = 1840.0f;
	constexpr float AcidViscosityMPaS     = 24.0f;

	// --- Saturated brine (BRIN) [B1] ---
	// Saturated NaCl brine at 20 C: ~26 % salt by mass, density
	// ~1200 kg/m3, viscosity ~1.9 mPa*s, eutectic freezing point
	// -21.1 C, boiling point ~108.7 C.
	constexpr float BrineDensityKgM3      = 1200.0f;
	constexpr float BrineViscosityMPaS    = 1.9f;
	constexpr float BrineFreezingK        = 252.05f; // -21.1 C
	constexpr float BrineBoilingK         = 381.85f; // ~108.7 C

	// --- Molten soda-lime glass (MGLS) [G1] ---
	// Density ~2500 kg/m3 molten, specific heat ~1200 J/kg/K,
	// thermal conductivity ~1 W/m/K; softens over ~1400-1600 C
	// (no sharp melting point). Game set point 1473 K (1200 C).
	constexpr float MoltenGlassDensityKgM3 = 2500.0f;
	constexpr float MoltenGlassSetK        = 1473.0f;

	// --- Liquid iron (MIRON) [I1] ---
	// Iron melts at 1538 C (1811 K); liquid density ~7000 kg/m3,
	// viscosity ~6 mPa*s at the melting point (flows almost like
	// water), specific heat ~830 J/kg/K. NOTE: this game melts
	// solid IRON at 1687 K (upstream value), so MIRON solidifies
	// at 1687 K to stay consistent; the real 1811 K is a known gap.
	constexpr float LiquidIronDensityKgM3  = 7000.0f;
	constexpr float LiquidIronViscosityMPaS = 6.0f;
	constexpr float IronMeltingK           = 1811.0f; // real; game uses 1687 K
}

// ---------------------------------------------------------------------------
// Game-scale mapping. Element::Loss is the per-frame velocity retention
// (vx *= Loss); the numbers below are the element-definition values that
// realise the real ordering. They live here as documentation; the actual
// assignments are in the element files.
//   WATR/DSTW Loss 0.95  (unchanged; reference)
//   SLTW      Loss 0.94  (seawater ~8 % more viscous [W2])
//   BRIN      Loss 0.93  (saturated brine ~1.9 mPa*s, ~2x water [B1])
//   OIL       Loss 0.88  + temperature drag below (crude ~50x water [O1])
//   LAVA      Loss 0.70  + temperature drag below (10^2-10^5 Pa*s [L1])
//   MGLS      Loss 0.65  (molten glass, extremely viscous [G1])
//   MIRON     Loss 0.90  (liquid iron ~6 mPa*s, flows like water [I1])
//   ACID      Loss 0.95  (unchanged; table entry only)
// HeatCapacity is the game's volumetric heat capacity (default 1.0).
// Real volumetric values are water 4.19, oil ~1.65, basalt ~2.7 MJ/m3/K;
// the game values below keep the same ratios but compressed towards 1.0
// so lava/water heat exchange does not stall the game:
//   WATR/DSTW/SLTW 2.0, OIL 0.8, LAVA 1.3, BRIN 1.8, MGLS 1.2, MIRON 0.9.
// ---------------------------------------------------------------------------

inline float Clamp01(float v)
{
	if (v < 0.0f) return 0.0f;
	if (v > 1.0f) return 1.0f;
	return v;
}

// Temperature-dependent viscosity drag for lava [L1].
// Hot, freshly erupted lava (~1400 C / 1673 K, ~10^2 Pa*s) still creeps,
// cooling lava (~750 C / 1023 K, approaching the 973 K solidus) barely
// moves. Returns an extra per-frame velocity multiplier applied in
// Element_FIRE_update (LAVA shares FIRE's update function); it compounds
// with the element Loss of 0.70, so cold lava is effectively ~0.39/frame.
inline float LavaViscosityDrag(float tempK)
{
	float f = Clamp01((tempK - 1023.0f) / (1673.0f - 1023.0f));
	return 0.55f + 0.43f * f; // 0.55 (near solidus) .. 0.98 (eruption-hot)
}

// Temperature-dependent viscosity drag for oil [O1].
// Cold crude is thick (~50x water at 20 C); heating thins it roughly
// twofold per ~25-30 C. Compounds with the element Loss of 0.88, so cold
// oil is effectively ~0.79/frame vs water's 0.95.
inline float OilViscosityDrag(float tempK)
{
	float f = Clamp01((tempK - 293.15f) / 80.0f); // 20 C .. 100 C
	return 0.90f + 0.09f * f; // 0.90 (cold) .. 0.99 (hot)
}

// Surface-tension-like cohesion heuristic for the cellular model.
// This is NOT real surface tension (which needs curvature / pressure and
// is not resolved on a 1-pixel grid). It is a cheap, documented stand-in:
// a liquid particle on the edge of a droplet or at a free surface (1-4
// same-type neighbours in its 3x3 neighbourhood) gets a small velocity
// nudge toward the centroid of its same-type neighbours, so small
// droplets hold together and free surfaces smooth out instead of
// spraying apart. Bulk particles (5+ neighbours) and lone particles
// (0 neighbours) are untouched. Cost: 8 pmap lookups per particle.
//   strength: 1.0 for water/seawater (0.073 N/m [W1]), 0.5 for oil
//   (crude ~0.025-0.030 N/m, lower than water).
// `parts` is a Particle* so this header stays light: callers pass their
// Parts& and it converts implicitly (Parts defines operator Particle*()).
inline void ApplyLiquidCohesion(Particle *parts, int i, int x, int y, int type, int pmap[YRES][XRES], float strength)
{
	int count = 0;
	float cx = 0.0f, cy = 0.0f;
	for (int rx = -1; rx <= 1; rx++)
	{
		for (int ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				int r = pmap[y + ry][x + rx];
				if (r && TYP(r) == type)
				{
					count++;
					cx += (float)rx;
					cy += (float)ry;
				}
			}
		}
	}
	if (count >= 1 && count <= 4 && (cx != 0.0f || cy != 0.0f))
	{
		// Nudge toward the neighbour centroid; 0.03 px/frame^2 is small
		// next to gravity (~0.1 px/frame^2) so it shapes surfaces without
		// fighting falling or pooling.
		parts[i].vx += 0.03f * strength * (cx / (float)count);
		parts[i].vy += 0.03f * strength * (cy / (float)count);
	}
}

} // namespace RealisticLiquids
