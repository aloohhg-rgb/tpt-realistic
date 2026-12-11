#pragma once
// RealisticSPHIntegration.h — Bounded SPH integration for the
// tpt-realistic fork (v0.6). The header-only prototype in
// RealisticSPH.h is a standalone WCSPH cloud with no coupling to the
// game; this header is the ONLY integration point, and it is
// deliberately narrow:
//
//   * SPH runs ONLY for small liquid volumes — splash droplets and
//     small puddles — never for the bulk. The guard is the engine's
//     own elementCount (maintained incrementally on every create /
//     kill / type change, plus a full recount every 180 frames):
//     WATR + DSTW + SLTW + OIL <= kSphMaxParticles (1000). Above
//     that, StepBoundedSPH returns immediately and the existing
//     cellular liquid update is the whole physics — the fallback is
//     the default, and the standard v1/v0.5 scenes (several thousand
//     liquid particles) never activate SPH at all. A second check
//     during the gather aborts if the live scan finds more than the
//     threshold, so a fast-growing pool cannot overshoot the guard
//     between recounts.
//   * The SPH pass runs in Simulation::AfterSim, AFTER the cellular
//     update has already moved every particle this frame. It is a
//     post-step shaping pass, not a replacement: gravity is 0 in the
//     SPH params because the cellular update already applied gravity
//     this frame (running it twice would double-fall droplets), and
//     temperature / phase change / chemistry are untouched — SPH
//     only adds pressure, viscosity and cohesion shaping to the
//     droplets' positions and velocities. A droplet that SPH cannot
//     move (blocked cell, wall) simply stays where the cellular
//     update put it.
//   * Softer equation of state than the prototype: Tait gamma = 1
//     (linear, p = B (rho/rho0 - 1)) instead of 7, sound speed
//     120 px/s instead of 250, maxSubsteps capped at 8. The gamma=7
//     prototype needed 14 adaptive substeps/frame at 1,200 particles
//     (18.7 ms/frame — too slow); the linear EOS is far less stiff,
//     so the adaptive step stays large and the substep count stays
//     low. Measured numbers are in the v0.6 report / EFFICIENCY.md,
//     not in this header — do not quote the prototype's 18.7 ms
//     for this path.
//   * Write-back is pmap-safe: positions go through
//     Simulation::do_move (the engine's own try_move + move path,
//     which updates pmap and handles swaps), targets are clamped
//     inside the border walls so move() can never kill a particle,
//     and velocities are written back only when the move succeeded.
//     Particles whose type is not a supported liquid are never
//     gathered; only WATR/DSTW/SLTW (water) and OIL are supported —
//     the new v0.3-v0.5 liquids (ETOH, GLYC, SODA, ...) stay fully
//     cellular, as do all solids, powders and gases.
//   * Cost when INACTIVE (the normal case): one elementCount sum
//     per frame — O(1). Cost when ACTIVE: one O(parts.active) gather
//     scan + one SPH step over <= 1000 particles. The Cloud is kept
//     in a function-local static and cleared (not reallocated) every
//     frame, so there is no per-frame heap allocation in the steady
//     state. StepBoundedSPH is called only from AfterSim, which
//     runs only on frames the sim actually updated (GameController
//     calls UpdateUpTo only when the sim is running), so a paused
//     sim costs nothing.
//
// HONEST LIMITS (same as the prototype, plus integration ones):
//   * No coupling to pmap obstacles beyond do_move blocking: SPH
//     does not know about walls except through the flat domain
//     clamp and the engine's own collision test, so a droplet SPH
//     pushes into a wall just stops there instead of flowing
//     around it. No ghost particles, no terrain pressure.
//   * No temperature, evaporation, mixing or chemistry inside SPH;
//     a hot droplet and a cold droplet behave identically here.
//   * The SPH velocity is re-initialised from the game velocity
//     every frame, so SPH has no memory across frames beyond what
//     the game velocity carries — this bounds error accumulation
//     (a bad SPH step can only disturb one frame) at the price of
//     some physical continuity.

#include <chrono>
#include <vector>

#include "RealisticSPH.h"
#include "ElementClasses.h" // PT_* constants (enumerated here from ElementNumbers.h)
#include "Simulation.h"

namespace realistic
{

// ---- Guard ----------------------------------------------------------------
// Hard ceiling on the liquid volume SPH will touch. 1000 particles is
// a small puddle / a splash (a 32x32 block; the v0.5 scene carries
// several thousand liquid particles, so it stays cellular). The
// number is a performance guard, not a physical constant: the
// measured soft-EOS cost is ~0.0025 ms/particle/frame on the build
// VM (300 particles 0.7 ms, 1200 particles 3.0 ms, 2000 particles
// 4.8 ms — median of 3x60 frames, clean re-measurement; the first
// measurement, taken while a sibling build and Xvfb runs contended
// for the same 1.5 shared CPUs, read ~6x higher: 4.5 / 18.0 /
// 27.9 ms, so the guard is set from the contended numbers and is
// conservative), so 1000 caps the worst case at ~2.5 ms/frame
// clean (~15 ms/frame under full contention) and the cellular
// update — which is O(particles) with a tiny constant — handles
// everything above it. A typical splash (a few hundred particles)
// costs ~1 ms/frame clean.
constexpr int kSphMaxParticles = 1000;

// ---- Softened SPH parameters for the bounded droplet path -----------------
// gamma = 1 (linear EOS) is the main softening vs the prototype's
// gamma = 7: pressure grows linearly with compression instead of
// (rho/rho0)^7, so the adaptive CFL step stays large. soundSpeed 120
// px/s is ~2x the fastest plausible droplet speed in game units
// (a droplet falling 384 px reaches ~370 px/s; the 600 px/s clamp in
// the prototype still applies inside the cloud). gravity 0: see the
// header note — the cellular update already applied gravity.
// cohesion halved to 10: the full 20 was tuned for a free-standing
// pool, and droplets here are already held together by the cellular
// update; 10 keeps them rounded without clumping.
inline RealisticSPH::Params SphDropletParams()
{
	RealisticSPH::Params p;
	p.domainW = float(XRES);
	p.domainH = float(YRES);
	p.smoothingLength = 2.0f;
	p.particleSpacing = 1.0f;
	p.particleMass = 1.0f;
	p.restDensity = 0.0f; // measured from the rest lattice at construction
	p.soundSpeed = 120.0f;
	p.artificialViscosity = 0.5f;
	p.cflSafety = 2.0f;
	p.adaptiveDt = true;
	p.cflFactor = 0.25f;
	p.taitGamma = 1.0f; // linear EOS — the softening (see above)
	p.gravity = 0.0f;   // cellular update already applied gravity
	p.viscosityWater = 0.01004f;
	p.viscosityOil = 0.502f;
	p.densityOil = 0.8717f;
	p.cohesion = 10.0f;
	p.wallDamping = 0.5f;
	p.maxVelocity = 600.0f;
	p.maxSubsteps = 8; // hard cap: the step never eats the frame
	return p;
}

struct BoundedSphStats
{
	bool active = false;       // true if SPH stepped this frame
	bool enabled = true;       // master toggle (Lua sim.sphEnabled)
	int liquidCount = 0;       // WATR+DSTW+SLTW+OIL from elementCount
	int sphParticles = 0;      // particles actually stepped
	int substeps = 0;          // adaptive substeps used by the step
	bool cflClamped = false;   // true if maxSubsteps capped the step
	float stepMs = 0.0f;       // wall time of the SPH step (not the gather)
};

// Master toggle, default ON: the guard (not the toggle) is what keeps
// the normal game cellular, so ON is safe. sim.sphEnabled(false)
// turns the droplet path off entirely (e.g. for A/B timing).
inline bool &SphEnabledFlag()
{
	static bool enabled = true;
	return enabled;
}

inline BoundedSphStats &LastSphStats()
{
	static BoundedSphStats stats;
	return stats;
}

// Map a game element type to an SPH fluid, or -1 if unsupported.
// Only the two classic liquids: water-likes and oil.
inline int SphFluidForType(int type)
{
	switch (type)
	{
	case PT_WATR:
	case PT_DSTW:
	case PT_SLTW:
		return int(RealisticSPH::Fluid::Water);
	case PT_OIL:
		return int(RealisticSPH::Fluid::Oil);
	default:
		return -1;
	}
}

// One bounded SPH step, called from Simulation::AfterSim after the
// cellular update. Returns the stats for this frame (also kept in
// LastSphStats() for the Lua sim.sphStats() accessor).
inline BoundedSphStats StepBoundedSPH(Simulation &sim)
{
	BoundedSphStats stats;
	stats.enabled = SphEnabledFlag();
	stats.liquidCount = sim.elementCount[PT_WATR] + sim.elementCount[PT_DSTW]
		+ sim.elementCount[PT_SLTW] + sim.elementCount[PT_OIL];
	LastSphStats() = stats;
	if (!stats.enabled || stats.liquidCount <= 0 || stats.liquidCount > kSphMaxParticles)
		return stats; // inactive: cellular update is the whole physics

	// The cloud persists across frames (function-local static) so its
	// grid/particle vectors are allocated once; ClearParticles keeps
	// the capacity. AfterSim runs on the sim thread only.
	static RealisticSPH::Cloud cloud(SphDropletParams());
	cloud.ClearParticles();
	static std::vector<int> indices;
	indices.clear();

	// Gather: one scan over the live particle slots. The second guard
	// aborts if the live scan disagrees with elementCount (e.g. a pool
	// grew past the threshold since the last recount) — nothing is
	// stepped, nothing is written back.
	for (int i = 0; i < sim.parts.active; i++)
	{
		int t = sim.parts[i].type;
		if (!t)
			continue;
		int f = SphFluidForType(t);
		if (f < 0)
			continue;
		if ((int)indices.size() >= kSphMaxParticles)
		{
			cloud.ClearParticles();
			indices.clear();
			LastSphStats() = stats; // inactive; stats.liquidCount already set
			return stats;
		}
		// Game velocity is px/frame; SPH works in px/s (60 fps).
		cloud.AddParticle(sim.parts[i].x, sim.parts[i].y,
			sim.parts[i].vx * 60.0f, sim.parts[i].vy * 60.0f,
			RealisticSPH::Fluid(f));
		indices.push_back(i);
	}
	if (indices.empty())
		return stats;

	auto t0 = std::chrono::steady_clock::now();
	cloud.Step(1.0f / 60.0f);
	auto t1 = std::chrono::steady_clock::now();
	stats.stepMs = std::chrono::duration<float, std::milli>(t1 - t0).count();
	stats.active = true;
	stats.sphParticles = (int)indices.size();
	stats.substeps = cloud.GetStats().substepsPerFrame;
	stats.cflClamped = cloud.GetStats().cflClamped;

	// Write-back through the engine's own pmap-safe move. Targets are
	// clamped inside the border walls so move() can never kill a
	// particle for being out of bounds; a blocked target just leaves
	// the particle where the cellular update put it, and its velocity
	// is then left alone too (a stale SPH velocity must not push a
	// stuck particle into a wall every frame).
	const auto &sphParts = cloud.Particles();
	for (size_t k = 0; k < indices.size(); k++)
	{
		int i = indices[k];
		if (sim.parts[i].type <= 0 || SphFluidForType(sim.parts[i].type) < 0)
			continue; // type changed (should not happen mid-frame; be safe)
		float nx = sphParts[k].x;
		float ny = sphParts[k].y;
		if (nx < float(CELL))
			nx = float(CELL);
		if (nx > float(XRES - CELL - 1))
			nx = float(XRES - CELL - 1);
		if (ny < float(CELL))
			ny = float(CELL);
		if (ny > float(YRES - CELL - 1))
			ny = float(YRES - CELL - 1);
		int ox = int(sim.parts[i].x + 0.5f);
		int oy = int(sim.parts[i].y + 0.5f);
		if (sim.do_move(i, ox, oy, nx, ny))
		{
			sim.parts[i].vx = sphParts[k].vx / 60.0f;
			sim.parts[i].vy = sphParts[k].vy / 60.0f;
		}
	}
	LastSphStats() = stats;
	return stats;
}

} // namespace realistic
