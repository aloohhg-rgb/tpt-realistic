// RealisticPhysics.h — game-scale physics helpers for the realistic fork
// (v0.3, physics core). Explosion falloff, ideal-gas pressure, radiation.
//
// All helpers here are pure functions of their arguments (no simulation
// state), so they are unit-testable standalone; see the /tmp test noted in
// REALISM-core-v03.md. Latent-heat helpers live in RealisticThermal.h
// (they need the material table); this header includes it.
//
// GAME-SCALE COMPRESSION — read before tuning any constant:
//   The Powder Toy's pressure field (pv) is an arbitrary game unit
//   (clamped to +/-256), its particles are arbitrary parcels, and one
//   pixel has no defined real size. There is therefore NO meaningful
//   conversion from these numbers to pascals, joules or metres, and
//   none is claimed. Every constant below is calibrated so that the
//   TOTAL effect of one game event matches the vanilla game's total
//   effect (e.g. one BOMB still injects ~20 pressure units in total),
//   while the SPATIAL / TEMPERATURE distribution follows the real
//   functional form (exponential falloff, p ~ T, sigma*T^4). That is a
//   deliberate game-scale compression, not a real blast / gas /
//   radiation model.

#pragma once
#include "RealisticThermal.h"
#include "ElementDefs.h" // MAX_PRESSURE / MIN_PRESSURE for BlastAddPressure
#include <array>
#include <cmath>

namespace RealisticPhysics
{

// ---------------------------------------------------------------------------
// 1. Explosion pressure falloff
// ---------------------------------------------------------------------------
// Real blast overpressure (far field) falls off roughly as 1/r^3
// (Hopkinson-Cranz scaling; Kinney & Graham, "Explosive Shocks in
// Air", 1985: peak overpressure ~ W^(1/3)/r at intermediate range,
// steepening further out). A 1/r^3 law has an unusable singularity at
// r = 0 on a pixel grid and would make the centre cell dominate the
// whole blast, so the game uses an exponential falloff exp(-r/lambda),
// which is finite at r = 0, has the same qualitative shape (steep near
// the source, long thin tail), and is cheap to tabulate. TNT
// detonation pressure in reality is ~21 GPa (Cooper, "Explosives
// Engineering", 1996) — the game has no pascal scale, so the
// "TNT-equivalent" statement is only this: one BANG (TNT) injects
// ~1/3 of the total pressure impulse of one BOMB and a lower peak cell
// pressure, because a bomb is a bigger charge in game terms; both use
// the same functional form.
//
// Calibration (total impulse preserved vs vanilla, see test):
//   Vanilla BOMB added 0.1 pressure per pixel over the r <= 8 disc
//   (~201 px), i.e. ~20 pressure units in total. The new law adds
//   P0 * exp(-r/3) per pixel with P0 = 0.5: the disc integral is
//   0.5 * 2*pi * 9 * (1 - exp(-8/3)*(1 + 8/3)) ~= 21 units — the same
//   total, concentrated near the centre instead of spread flat.
//   Vanilla BANG added 0.5 at a single cell. The new law spreads
//   P0 = 0.3 * exp(-r/2) over r <= 4 (~50 px), total ~= 4.5 units:
//   a weaker, wider blast than BOMB, with a lower peak (0.3 vs 0.5
//   per cell) — BANG also destroys within r <= 4, which vanilla did
//   not; that is a deliberate behaviour change, clearly marked in
//   BANG.cpp.
//
// Kill probability: 1.0 inside the crater (r <= 1 px), then
// exp(-r/lambda_eff) with lambda_eff = lambda0 * (1 - 0.6*resistance),
// so hard materials have a SHORTER falloff length and survive further
// out. (v0.4 integrator fix: v0.3 used lambda0 + 6*resistance, which
// made hard materials MORE likely to die at distance — iron 0.76 vs
// soft 0.51 at r=2. Numbers now, lambda0 = 3: r = 2: 0.51 soft, 0.32
// iron; r = 8: 0.07 soft, 0.01 iron.)

constexpr float kBlastLambda = 3.0f;    // px, exponential falloff length (BOMB)
constexpr float kBlastLambdaBang = 2.0f; // px, falloff length (BANG / TNT)
constexpr float kBlastP0Bomb = 0.5f;    // peak pressure per pixel (BOMB)
constexpr float kBlastP0Bang = 0.3f;    // peak pressure per pixel (BANG)
constexpr int kBlastRadiusBomb = 8;     // px, same radius as vanilla BOMB
constexpr int kBlastRadiusBang = 4;     // px, BANG destruction/pressure radius
constexpr float kBlastCraterRadius = 1.0f; // px, r <= this always kills

// exp(-r/3) tabulated at 0.25 px steps over r = 0..12, linearly
// interpolated. One table serves every lambda: exp(-r/lambda) is the
// table evaluated at r * (3/lambda). Cost per call: two array reads
// and a lerp; no expf() in any loop. Worst interpolation error vs
// expf() is ~0.1% (step 0.25, curvature bounded); verified in the
// /tmp unit test.
inline float BlastExpFactor(float r)
{
	static const std::array<float, 49> table = [] {
		std::array<float, 49> t{};
		for (int i = 0; i < 49; ++i)
			t[i] = std::exp(-(i * 0.25f) / kBlastLambda);
		return t;
	}();
	if (!(r > 0.0f))
		return 1.0f;
	if (r >= 12.0f)
		return 0.0f;
	float pos = r * 4.0f;
	int i0 = int(pos);
	float frac = pos - float(i0);
	return table[i0] * (1.0f - frac) + table[i0 + 1] * frac;
}

// Blast resistance 0..1: how much further out a material survives.
// Values are gameplay judgements ordered by real toughness, not
// measured blast ratings: diamond is effectively unbreakable in game
// (it is also in the immune list below), titanium/iron/steel are the
// toughest ordinary solids, stone/brick are masonry, glass is brittle.
inline float BlastResistance(int type)
{
	switch (type)
	{
	case PT_DMND: return 0.95f;
	case PT_TTAN: return 0.80f;
	case PT_TUNG: return 0.75f;
	case PT_IRON:
	case PT_METL:
	case PT_BMTL: return 0.70f;
	case PT_BRMT: return 0.60f;
	case PT_STNE:
	case PT_BRCK: return 0.45f;
	case PT_GLAS:
	case PT_BGLA: return 0.30f;
	default: return 0.0f;
	}
}

// Types vanilla BOMB never destroys (and BANG now also spares).
inline bool BlastImmune(int type)
{
	return type == PT_DMND || type == PT_CLNE || type == PT_PCLN
	    || type == PT_BCLN || type == PT_VIBR;
}

// Kill probability for a particle of `type` at distance `r` (px) from
// the blast centre. lambda0 is the falloff length for soft material.
inline float BlastKillProbability(float r, int type, float lambda0 = kBlastLambda)
{
	if (r <= kBlastCraterRadius)
		return 1.0f;
	float lambdaEff = lambda0 * (1.0f - 0.6f * BlastResistance(type));
	if (lambdaEff < 1.0f)
		lambdaEff = 1.0f;
	// exp(-r/lambdaEff) via the exp(-r/3) table: argument scaled by 3/lambdaEff.
	float p = BlastExpFactor(r * (kBlastLambda / lambdaEff));
	if (p > 1.0f)
		p = 1.0f;
	return p;
}

// Pressure added to one air cell by one blasted pixel at distance r.
inline float BlastPressure(float r, float p0, float lambda)
{
	if (r <= 0.0f)
		return p0;
	return p0 * BlastExpFactor(r * (kBlastLambda / lambda));
}

// Add blast pressure to one air cell, clamped to the engine range
// [MIN_PRESSURE, MAX_PRESSURE] (v0.6: BOMB/BANG used to add
// unclamped, so overlapping blasts could push a cell past +/-256;
// Air::update_air clamps its own field, but the blast writes happen
// in the element update, before that pass).
inline void BlastAddPressure(float &cellPv, float amount)
{
	cellPv += amount;
	if (cellPv > MAX_PRESSURE)
		cellPv = MAX_PRESSURE;
	if (cellPv < MIN_PRESSURE)
		cellPv = MIN_PRESSURE;
}

// ---------------------------------------------------------------------------
// 1b. Explosion velocity impulse (v0.6 — the part of the blast v0.3
//     did NOT do)
// ---------------------------------------------------------------------------
// v0.3 gave the blast a pressure falloff and a kill falloff, but
// surviving particles got no direct velocity kick: their only push
// came indirectly, a frame later, via the pressure field's advection
// (AirLoss/Advection in Simulation::UpdateParticles), which is weak
// for heavy powders and zero for anything the pressure wave has
// already passed. A real blast throws material outward with a
// dynamic pressure that decays with distance like the overpressure
// itself (blast wind follows the same Hopkinson-Cranz scaling as
// peak overpressure, Kinney & Graham 1985 — see §1), so the kick
// uses the same exponential law and the same tabulated factor as
// the pressure: V(r) = V0 * exp(-r/lambda). Direction is radial,
// away from the blast centre; at r = 0 the direction is undefined
// and callers must pick one (in practice a particle at r = 0 is
// inside the crater and is killed with probability 1.0, so the
// r = 0 kick is almost never applied to a survivor).
//
// Calibration (game scale, same compression as §1): V0 = 20 px/frame
// for BOMB matches the random +/-20 px/frame the outer-ring EMBR
// already got in vanilla, so the fastest ejecta are no faster than
// before — they are now AIMED outward and graded by distance
// instead of random. BANG (TNT) gets V0 = 12: weaker, like its
// pressure (0.3 vs 0.5 peak). The kick is capped at 30 px/frame so
// a stacked/overlapping blast cannot accelerate a particle without
// bound in one frame. Total momentum is NOT conserved against
// anything (the blast is an external energy source, as in vanilla);
// what is preserved vs v0.3 is the kill/pressure behaviour — the
// kick is purely additive, applied only to survivors.

constexpr float kBlastV0Bomb = 20.0f; // px/frame peak radial kick (BOMB)
constexpr float kBlastV0Bang = 12.0f; // px/frame peak radial kick (BANG)
constexpr float kBlastVMax = 30.0f;   // hard cap on one kick

// Radial velocity kick (px/frame) for a particle at distance r.
inline float BlastVelocity(float r, float v0, float lambda)
{
	float v;
	if (!(r > 0.0f))
		v = v0;
	else
		v = v0 * BlastExpFactor(r * (kBlastLambda / lambda));
	if (v > kBlastVMax)
		v = kBlastVMax;
	return v;
}

// ---------------------------------------------------------------------------
// 2. Real gas law for air (pV = nRT, constant-volume approximation;
//    v0.6 adds the molar-density factor — see GasLawDensityFactor)
// ---------------------------------------------------------------------------
// Ideal gas law: p * V = n * R * T, R = 8.314 J/mol/K (CODATA 2018).
// The air grid has one pressure (pv) and one temperature (hv) per cell
// and NO molar-density field of its own, so the only usable form is
// the constant-density one: at fixed V and n, p is proportional to T.
// (v0.6: the density factor comes from counting gas particles per
// cell — see GasLawDensityFactor — the grid itself still has no
// density field.)
// Writing pv as a gauge pressure (0 = ambient) and P0 as the game
// pressure unit that stands for "1 atm at ambient temperature":
//     p_target = P0 * (T / T_ref - 1),   T_ref = 295.15 K (ambient).
// Each frame pv relaxes a little way toward p_target:
//     pv += kGasLawRelax * (p_target - pv).
// The relaxation form is unconditionally stable (convex combination;
// p_target is bounded because T is clamped to MAX_TEMP), and it is
// gated: cells within 5 K of ambient are skipped, so pressure
// anomalies in ambient-temperature air (wind, old explosions) are
// NOT damped away — only hot/cold regions gain/lose pressure.
// The gate also makes the pass nearly free in a cold scene: one
// subtraction and comparison per cell, early-out.
//
// Hot air rising is NOT done here: it is already in Air::update_airh
// (Boussinesq convection, weight proportional to hv - ambient). This
// step adds the pressure side that was missing: a hot region now
// pressurises (and a cold region depressurises) instead of pressure
// being purely advected. Numbers: lava-heated air at 1500 K targets
// pv ~= 4.1; a 9999 K plasma cell targets pv ~= 32.9 (inside the
// +/-256 clamp). With relax = 0.05/frame the time constant is ~20
// frames (~0.3 s at 60 fps) — fast enough to see, slow enough to
// stay stable next to the explicit pressure/velocity update.
//
// What is NOT modelled (documented limitation): there is still no
// independent molar-density field — the only density information is
// the gas-particle count per cell (v0.6, GasLawDensityFactor) and the
// O2 mole fraction (v0.6, section 2b below). A dense cold gas and a
// thin hot gas at the same temperature and the same O2 fraction still
// get the same pressure here.
//
// v0.6: that density field now exists in two parts — see
// GasLawDensityFactor() below and the gasCount pass in
// Air::update_air. The constant-density form above is kept as the
// gasCount == 0 and moleFactor == 1 special case (plain air, no gas
// particles in the cell), so ambient-air behaviour is bit-identical
// to v0.3.
//
// ---------------------------------------------------------------------------
// 2b. O2 composition <-> pressure / density coupling (v0.6, merged)
// ---------------------------------------------------------------------------
// The continuous O2 field (Air::o2, mole fraction x in [0, 1]) feeds
// the gas law above, and pressure feeds back onto the field. The
// model is a deliberate proxy — one float per cell cannot carry a
// composition vector — but it is derived, bounded, and has the right
// sign in both directions. It rests on one stated assumption:
//
//   FIXED-N2 ASSUMPTION: the non-O2 background gas (N2 + Ar, mole
//   fraction 0.79 at ambient) is inert: fire consumes O2, it does
//   not consume N2, and nothing in the game adds or removes N2.
//   So background moles per cell stay at ambient, n_nonO2 = 0.79*n0,
//   and n_total/n0 = 0.79/(1-x) (= O2MoleFactor),
//   n_O2/n0 = x*0.79/(1-x) (= O2MolesPerCell). Checks: x = 0.21 ->
//   n_total/n0 = 1.00, n_O2/n0 = 0.21 (ambient, exact). x = 0 ->
//   n_total/n0 = 0.79 (burning out the oxygen depressurises the
//   cell). x = 0.50 -> n_total/n0 = 1.58 (overpressure ~58% of an
//   atmosphere at ambient T). The formula is singular at x -> 1, so
//   the factor is clamped to [0.79, 3.0]; the cap bites at x ~= 0.74.
//   MERGE NOTE (v0.6 integrator): this mole factor MULTIPLIES the
//   particle-count density factor from GasLawDensityFactor() in the
//   combined target below — the two v0.6 workers each wrote a
//   two-argument GasLawTargetPv; the merged form is
//   p_target = P0 * (densityFactor * moleFactor * T/T_ref - 1),
//   clamped to [-1, +100]. Direction B (pressure -> composition):
//   overpressure relaxes the field toward ambient at
//   kO2PressureDilution per unit of positive gauge pressure per
//   frame (Air::update_o2); rarefaction does not change composition.
//
// Direction A (composition -> pressure): the gas-law target uses
// the mole factor; at ambient x and T the target is still 0; an
// O2-rich pocket at ambient T targets pv ~= +0.58 at x = 0.5, and a
// fully depleted cell targets pv ~= -0.21.
constexpr float kO2NonO2Fraction = 0.79f; // ambient non-O2 mole fraction (N2 + Ar), held fixed — see above
constexpr float kO2MoleFactorMin = 0.79f; // n_total/n0 with all O2 burnt (x = 0)
constexpr float kO2MoleFactorMax = 3.0f;  // cap; bites at x ~= 0.74, keeps p_target bounded
inline float O2MoleFactor(float xO2)
{
	if (xO2 < 0.0f)
		xO2 = 0.0f;
	if (xO2 > 1.0f)
		xO2 = 1.0f;
	float f = kO2NonO2Fraction / (1.0f - xO2);
	if (f < kO2MoleFactorMin)
		f = kO2MoleFactorMin;
	if (f > kO2MoleFactorMax)
		f = kO2MoleFactorMax;
	return f;
}
inline float O2MolesPerCell(float xO2)
{
	return xO2 * O2MoleFactor(xO2);
}

constexpr float kGasLawP0 = 1.0f;      // game pressure units standing for 1 atm
constexpr float kGasLawRefK = 295.15f; // ambient temperature, K (R_TEMP + 273.15)
constexpr float kGasLawRelax = 0.05f;  // fraction of the gap closed per frame
constexpr float kGasLawGateK = 5.0f;   // skip cells within this of ambient
constexpr float kGasLawEpsilon = 1e-4f; // skip cells already at target

// Density factor n/n0 for the gas law (v0.6). One air cell covers
// 4x4 = 16 particle pixels, so a full cell holds at most 16 gas
// particles. kGasLawRefCount = 8 (a half-full cell) is the count
// that doubles the molar density: n/n0 = 1 + count/8, i.e. a
// half-full cell counts as twice the background air's moles, a full
// cell three times. The factor is capped at 4 (a safety margin
// above the physical 3 for a full cell, in case CELL changes).
// Rationale: pV = nRT with n = n_background + n_particles; the
// background air contributes 1 unit of moles and each gas particle
// contributes 1/8. This is a proxy, not a mole count: particles
// are game parcels, not molecules, and different gases (H2 vs CO2)
// are not weighted by molar mass — that would need per-type masses
// in the count pass. The factor multiplies T/T_ref inside the
// gauge-pressure target (see GasLawTargetPv), so a dense gas pocket
// at ambient temperature still pressurises (more moles at the same
// T and V), a dense cold gas roughly cancels (cold + dense), and a
// dense hot gas pressurises most — the correct signs in all three
// cases. Stability is unchanged: the relaxation is still a convex
// combination toward a bounded target (target in [-1, ~135] with
// the factor capped at 4 and T clamped to MAX_TEMP).
constexpr float kGasLawRefCount = 8.0f;      // gas particles/cell doubling n
constexpr float kGasLawMaxDensityFactor = 4.0f; // cap on n/n0

inline float GasLawDensityFactor(int gasCount)
{
	if (gasCount <= 0)
		return 1.0f;
	float f = 1.0f + float(gasCount) / kGasLawRefCount;
	if (f > kGasLawMaxDensityFactor)
		f = kGasLawMaxDensityFactor;
	return f;
}

inline float GasLawTargetPv(float tempK, float densityFactor, float moleFactor)
{
	float target = kGasLawP0 * (densityFactor * moleFactor * tempK / kGasLawRefK - 1.0f);
	// T is clamped to [MIN_TEMP, MAX_TEMP] = [0, 9999] K upstream and
	// both factors are capped (density <= 4, mole <= 3.0), so the
	// target is bounded to about [-1, +100] after the clamp below.
	if (target > 100.0f)
		target = 100.0f;
	if (target < -1.0f)
		target = -1.0f;
	return target;
}

inline float GasLawTargetPv(float tempK, float densityFactor)
{
	return GasLawTargetPv(tempK, densityFactor, 1.0f);
}

inline float GasLawTargetPv(float tempK)
{
	return GasLawTargetPv(tempK, 1.0f, 1.0f);
}

constexpr float kGasLawMoleGate = 0.01f; // mole factor must differ by this much to open the gate (v0.6)

// Pressure change to apply to one air cell this frame (0 when gated).
// Callers add the return value to pv and clamp to [MIN_PRESSURE,
// MAX_PRESSURE] as usual. The gate opens on temperature, on gas
// particle count, or on O2 mole factor — a dense pocket or an
// O2-rich pocket at ambient temperature still pressurises.
inline float GasLawDeltaPv(float pv, float tempK, int gasCount, float moleFactor)
{
	float dT = tempK - kGasLawRefK;
	bool tempGated = dT < kGasLawGateK && dT > -kGasLawGateK;
	bool densityGated = gasCount <= 0;
	bool moleGated = moleFactor < 1.0f + kGasLawMoleGate && moleFactor > 1.0f - kGasLawMoleGate;
	if (tempGated && densityGated && moleGated)
		return 0.0f;
	float gap = GasLawTargetPv(tempK, GasLawDensityFactor(gasCount), moleFactor) - pv;
	if (gap < kGasLawEpsilon && gap > -kGasLawEpsilon)
		return 0.0f;
	return kGasLawRelax * gap;
}

inline float GasLawDeltaPv(float pv, float tempK, int gasCount)
{
	return GasLawDeltaPv(pv, tempK, gasCount, 1.0f);
}

inline float GasLawDeltaPv(float pv, float tempK, float moleFactor)
{
	return GasLawDeltaPv(pv, tempK, 0, moleFactor);
}

inline float GasLawDeltaPv(float pv, float tempK)
{
	return GasLawDeltaPv(pv, tempK, 0, 1.0f);
}

// ---------------------------------------------------------------------------
// 3. Radiation heat transfer (Stefan-Boltzmann, game scale)
// ---------------------------------------------------------------------------
// Stefan-Boltzmann law: radiated power per unit area
//     P/A = epsilon * sigma * (T^4 - T_ambient^4),
// sigma = 5.670374419e-8 W/m^2/K^4 (CODATA 2018, exact).
// A game particle has no defined area, so the law enters as a
// temperature loss per frame:
//     dT_loss = kRadGame * epsilon * (T^4 - T_amb^4) / c_vol,
// where c_vol is the particle's volumetric heat capacity (J/m^3/K)
// and kRadGame absorbs area, frame time and the pixel-to-metre scale.
// Calibration (v0.3 integration, after the v1-scene test): kRadGame =
// 1.5e-7, ten times smaller than the worker's first 1.5e-6. At 1.5e-6
// an iron particle at 2000 K lost ~2 K/frame and a lava pool
// (emissivity 0.85, ~1600 K) lost ~3 K/frame, so the whole lava pool
// in the v1 test scene had solidified by frame 1200 (LAVA 0, STNE
// 7737), while v0.1 still had LAVA 3556 at frame 1200. A real lava
// pool does not freeze in ~20 game-seconds: a pixel has no bulk
// beneath it to feed heat back, so the game-scale factor must be
// smaller. At 1.5e-7 an iron particle at 2000 K loses ~0.2 K/frame,
// ~0.005 K/frame at 800 K, and ~1.9 K/frame at 3500 K (thermite
// lava) — visible cooling for very hot material, negligible for
// warm material, and lava pools persist for hundreds of frames.
// The loss is clamped to 50 K/frame so a MAX_TEMP plasma
// particle cannot freeze in a few frames. Only a small share of the
// max ~24%) is given to the 8 neighbouring particles as reabsorbed
// radiation; the rest is treated as lost to the air / out of the
// scene (a real enclosure would reabsorb more; the game has no
// enclosure). Early-out below 600 K: at 600 K an iron particle
// would lose ~0.0004 K/frame, below the temperature noise floor.
//
// T^4 is tabulated in 100 K steps (0..10000 K) with linear
// interpolation, so the hot path is two array reads and a lerp — no
// pow() per particle. Interpolation error vs pow() is < 4% (verified
// in the /tmp unit test); the table itself is exact at the knots.

constexpr float kStefanBoltzmann = 5.670374419e-8f; // W/m^2/K^4, CODATA 2018
constexpr float kRadGame = 1.5e-7f;     // game-scale factor, see calibration above (v0.3 integration: 10x smaller than first draft)
constexpr float kRadEarlyOutK = 600.0f; // skip radiation below this temperature
constexpr float kRadMaxLossK = 50.0f;  // max K lost per frame (stability clamp)
constexpr float kRadNeighbourShare = 0.03f; // fraction of the loss each neighbour gains

// T^4 (K^4) at temperature T, linearly interpolated from a 100 K table.
inline float T4Approx(float tempK)
{
	static const std::array<float, 101> table = [] {
		std::array<float, 101> t{};
		for (int i = 0; i < 101; ++i)
		{
			float T = float(i * 100);
			t[i] = T * T * T * T;
		}
		return t;
	}();
	if (!(tempK > 0.0f))
		return 0.0f;
	if (tempK >= 10000.0f)
		return table[100];
	float pos = tempK * 0.01f;
	int i0 = int(pos);
	float frac = pos - float(i0);
	return table[i0] * (1.0f - frac) + table[i0 + 1] * frac;
}

// Emissivity epsilon (0..1). Polished metals are poor radiators
// (epsilon ~0.05-0.3), oxidised metal ~0.8, most non-metals ~0.85-0.95
// (Incropera & DeWitt, "Fundamentals of Heat and Mass Transfer").
// Values here are coarse mid-range picks, not per-sample measurements.
inline float EmissivityFor(int type)
{
	switch (type)
	{
	case PT_DMND: return 0.15f;
	case PT_IRON:
	case PT_METL:
	case PT_BMTL:
	case PT_BRMT: return 0.30f;
	case PT_TTAN:
	case PT_TUNG: return 0.40f;
	default: return 0.85f;
	}
}

// Kelvin lost by one particle to radiation this frame (0 below 600 K).
// cVol is the particle's volumetric heat capacity (J/m^3/K) — callers
// pass RealisticThermal::CachedPropsAtTemp(type, temp).volHeatCapacity.
inline float RadiativeLossK(float tempK, float cVol, float emissivity)
{
	if (tempK < kRadEarlyOutK || !(cVol > 0.0f))
		return 0.0f;
	float dT4 = T4Approx(tempK) - T4Approx(kGasLawRefK);
	if (!(dT4 > 0.0f))
		return 0.0f;
	float loss = kRadGame * emissivity * dT4 / cVol;
	if (loss > kRadMaxLossK)
		loss = kRadMaxLossK;
	return loss;
}

} // namespace RealisticPhysics
