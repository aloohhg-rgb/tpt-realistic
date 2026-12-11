#pragma once
#include "SimulationConfig.h"

class Simulation;
struct RenderableSimulation;

// Air grid resolution (see src/SimulationConfig.h): pressure, velocity and
// ambient-heat fields are simulated on a grid of CELL = 4 px per cell, i.e.
// XCELLS = 153 by YCELLS = 96 cells for the 612x384 px simulation area.
// One air cell therefore covers 4x4 = 16 particle pixels, so pressure and
// wind cannot resolve features smaller than ~4 px, and particle-scale
// temperature detail is averaged into the cell's hv value. The explicit
// pressure/velocity update also sustains a grid-scale (checkerboard)
// pressure mode as noise; Air::update_air damps it with a small
// neighbour-mean blend (AIR_PRESSURE_SMOOTH in Air.cpp). Pressure is no
// longer purely advected: Air::update_air ends with an ideal-gas
// relaxation step (v0.3, RealisticPhysics.h) that moves pv toward
// P0 * (T / T_ref - 1) with a 0.05/frame factor, gated to cells more
// than 5 K from ambient, at fixed (assumed uniform) molar density —
// a pV = nRT approximation, not a full gas law with a density field.
// v0.6 adds the density field: Air::update_air counts gas particles
// per cell into gasCount[] first (TYPE_GAS, one pass over the live
// particles), and the relaxation target becomes
// P0 * ((1 + count/8) * T / T_ref - 1), so a dense gas pocket
// pressurises even at ambient temperature. See RealisticPhysics.h
// (GasLawDensityFactor) for the calibration and the stability
// argument; the constant-density form is the count == 0 case.
// There is no radiation model in this class; radiation is a particle
// heat term in Simulation::TransitionPhase (v0.3) — see REALISM-heat-air.md.
//
// Continuous O2 concentration field (v0.5): one float per air cell on
// the same 153x96 grid as pv/vx/vy/hv, holding the mole fraction of
// oxygen in the background air of that cell (dimensionless, 0..1;
// ambient dry air is ~0.2095, stored as 0.21 — CRC Handbook). This is
// a GAME-SCALE PROXY, not a molar concentration measured from gas
// particles: there is no per-species particle count, and one cell
// covers 16 particle pixels, so it cannot resolve sub-cell oxygen
// gradients. In v0.6 it IS coupled to pressure/density via the
// fixed-N2 mole factor (RealisticPhysics.h §2b).
// Particle-based O2 remains the PRIMARY reagent: O2 particles are
// still consumed by combustion (O2.cpp) and still feed flames
// (FIRE.cpp). The field is the continuous background — it lets a fire
// suffocate in a sealed room (the field drains faster than diffusion
// + slow replenishment can restore it) while a fire in plain air
// burns normally, which particle O2 alone cannot express because
// plain air contains no O2 particles at all.
//   * Diffusion: each frame Air::update_o2 moves every non-blocked
//     cell kO2Diffusion (5%) of the way toward the mean of its four
//     neighbours, the same neighbour-mean blend as the pressure
//     smoothing (AIR_PRESSURE_SMOOTH) — O2 flows in from surrounding
//     cells, so a fire draws on the neighbourhood, not just its cell.
//   * Replenishment: non-blocked cells also relax toward ambient at
//     kO2Replenish (0.0005/frame, ~2000-frame time constant). This is
//     a slow leak/ventilation proxy, NOT a source: it is far too slow
//     to sustain a burning fire on its own, so a sealed room still
//     drains; open air is held near ambient mainly by diffusion from
//     the large surrounding reservoir. Blocked-air cells (inside
//     walls) are skipped for both steps, like pressure.
//   * Depletion: a burning FIRE particle removes kO2BurnDepletion
//     from its cell per frame (FIRE.cpp); O2.cpp should do the same
//     when it consumes an O2 particle (hook documented in Air.h,
//     not yet wired — O2.cpp is outside this worker's scope).
//   * Sources: PLNT photosynthesis should add kO2PhotosynthesisSource
//     to its cell when it releases an O2 particle (PLNT.cpp hook,
//     likewise not yet wired — see AddO2 below).
//   * Starvation: FIRE.cpp reads the field when no O2 particle is
//     adjacent; below kO2StarveThreshold the flame starves exactly
//     like in near-vacuum. The field is NOT saved in files: a fresh
//     Air starts at ambient everywhere (constructor / ClearO2), which
//     is the correct state for plain air.
class Air
{
public:
	// O2 field constants (v0.5) — see the class comment above.
	static constexpr float kAmbientO2 = 0.21f;             // O2 mole fraction in dry air (~20.95%, CRC Handbook)
	static constexpr float kO2Diffusion = 0.05f;           // fraction toward the 4-neighbour mean per frame
	static constexpr float kO2Replenish = 0.0005f;         // relaxation toward ambient per frame, open air only
	static constexpr float kO2StarveThreshold = 0.05f;     // below this, a flame with no O2 particle adjacent starves
	static constexpr float kO2BurnDepletion = 0.001f;      // field O2 removed per burning FIRE particle per frame
	static constexpr float kO2PhotosynthesisSource = 0.002f; // field O2 added per PLNT O2 release (PLNT.cpp hook)
	static constexpr float kO2PressureDilution = 0.02f;    // (v0.6) relaxation of the field toward ambient per unit of positive gauge pressure per frame — overpressure is inflow of ambient-composition gas; see RealisticPhysics.h §2b. Capped in update_o2 so the rate never exceeds 0.08/frame.
	Simulation & sim;
	int airMode;
	float ambientAirTemp;
	float edgePressure;
	float edgeVelocityX;
	float edgeVelocityY;
	float vorticityCoeff;
	int convectionMode;
	float ovx[YCELLS][XCELLS];
	float ovy[YCELLS][XCELLS];
	float opv[YCELLS][XCELLS];
	float ohv[YCELLS][XCELLS]; // Ambient Heat
	float ovort[YCELLS][XCELLS]; // scratch: vorticity of (vx, vy), recomputed each frame in update_air when vorticityCoeff > 0; fully written before it is read
	float o2[YCELLS][XCELLS]; // Continuous background O2 concentration, mole fraction 0..1 (ambient 0.21); see the class comment above. Particle O2 stays the primary reagent.
	float oo2[YCELLS][XCELLS]; // scratch for the O2 diffusion step in update_o2; fully written before it is read back
	unsigned char gasCount[YCELLS][XCELLS]; // v0.6: gas particles (TYPE_GAS) per air cell, counted fresh each frame in update_air for the density-weighted gas law; one cell holds at most 16 particles, so unsigned char cannot overflow. Zeroed and fully rewritten before it is read.
	unsigned char bmap_blockair[YCELLS][XCELLS];
	unsigned char bmap_blockairh[YCELLS][XCELLS];
	float kernel[9];
	void make_kernel(void);
	static float vorticity(const RenderableSimulation & sm, int y, int x);
	void update_airh(void);
	void update_air(void);
	void update_o2(void); // O2 field diffusion + replenishment, called at the end of update_air
	float O2At(int cx, int cy) const; // O2 mole fraction in one air cell; out of bounds reads as ambient
	float O2Moles(int cx, int cy) const; // (v0.6) O2 moles per air cell, normalised so ambient air = 0.21: x * (n/n0) under the fixed-N2 model (RealisticPhysics.h §2b). A mole-count PROXY derived from the field, not a particle count. Out of bounds reads as ambient (0.21).
	float TotalMolesFactor(int cx, int cy) const; // (v0.6) total gas moles per air cell relative to ambient air (n/n0): 1.0 at ambient, 0.79 fully O2-depleted, up to 3.0 (cap) O2-rich. Out of bounds reads as 1.0.
	void AddO2(int cx, int cy, float amount); // Add (or, with a negative amount, remove) O2 in one air cell, clamped to [0, 1]. Combustion calls this with -kO2BurnDepletion; PLNT.cpp should call it with +kO2PhotosynthesisSource when it releases an O2 particle.
	void ClearO2(); // Reset the whole field to ambient (fresh air)
	void Clear();
	void ClearAirH();
	void Invert();
	void ApproximateBlockAirMaps(Rect<int> targetBlocks);
	Air(Simulation & sim);
};
