#pragma once
// RealisticSPH.h — Bounded SPH (Smoothed Particle Hydrodynamics) prototype
// for water / oil in the tpt-realistic fork (The Powder Toy v100.1 fork).
//
// STATUS: prototype only, NOT integrated into the simulation. It is
// header-only, self-contained (no SDL, no TPT headers, no allocations in
// the inner loop beyond the neighbour-grid buckets, which are allocated
// once), and is exercised by the standalone harness /tmp/sph_test.cpp.
//
// DESIGN: weakly compressible SPH (WCSPH) in 2D, after
//   [M03] Muller, Charypar & Gross, "Particle-Based Fluid Simulation for
//         Interactive Applications", SCA 2003 (poly6 / spiky / viscosity
//         kernels, symmetric pressure force, viscosity force).
//   [BT07] Becker & Teschner, "Weakly Compressible SPH for Free Surface
//         Flows", SCA 2007 (Tait equation of state, gamma = 7 for water).
//   [K06] Kelager, "Lagrangian Fluid Dynamics Using SPH", Univ. of
//         Copenhagen, 2006 (2D kernel normalisation constants).
//   [Mo94] Monaghan, "Simulating Free Surface Flows with SPH", JCP 1994
//         (Tait equation, sound-speed / compressibility argument).
//   [Mo92] Monaghan, "Smoothed Particle Hydrodynamics", ARAA 1992
//         (artificial viscosity Pi_ij for approaching pairs).
// Kernel constants below are the 2D versions; the 3D originals are in
// [M03]. All constants are verified by direct integration in the comments.
//
// UNITS (game units, documented so the numbers are traceable):
//   length: 1 px.  time: 1 s (one game frame = 1/60 s).  mass: 1 game
//   mass unit per particle. Scale anchor: 1 px = 1 cm, so a particle is
//   a 1 cm x 1 cm column of unit depth (1 cm); 1 game mass unit is then
//   rho_water * (0.01 m)^3 ~= 1e-3 kg (~1 g). Densities are therefore
//   mass per px^2 (2D density, unit depth implied), rest density ~1.
//   Gravity 360 px/s^2 is TPT's default (0.1 px/frame^2 at 60 fps).
//
// WHAT THIS PROTOTYPE DOES NOT DO (honest limits, see report):
//   * No coupling to the cellular grid (pmap), elements, temperature,
//     or the air/pressure system. Particles live in their own world.
//   * No solid boundaries except flat domain walls (reflect + damp).
//     No ghost particles, no boundary pressure force, no terrain.
//   * No phase change, no mixing/diffusion between water and oil beyond
//     the shared pressure field, no evaporation, no chemistry.
//   * Pressure is clamped >= 0 (no tensile instability handling);
//     surface tension is a pairwise cohesion term, not a curvature
//     (colour-field) model, and its coefficient is tuned, not derived.
//   * WCSPH is stiff: the sound speed forces substeps per frame
//     (CFL, see step()). Cost is reported including substeps.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace RealisticSPH
{

// ---------------------------------------------------------------------------
// 2D SPH kernels (h = smoothing length, r = pair distance).
// Normalisation is fixed by requiring int_0^h W(r) * 2*pi*r dr = 1.
//   poly6:  W = 4/(pi h^8) (h^2 - r^2)^3
//           check: int = 4/(pi h^8) * 2 pi * h^8/8 = 1.
//   spiky:  W = 10/(pi h^5) (h - r)^3  (only its gradient is used here)
//           grad W = -30/(pi h^5) (h - r)^2 * r_hat
//           check: int W dA = 20/h^5 * (h^5/4 - h^5/5) = 1.
//   viscosity Laplacian: nabla^2 W = 40/(pi h^5) (h - r)
//           (2D analogue of Muller's 45/(pi h^6) (h - r); [K06]).
// ---------------------------------------------------------------------------

inline float Poly6(float r2, float h)
{
	// r2 = r^2; returns 0 for r >= h.
	float h2 = h * h;
	if (r2 >= h2 || r2 < 0.0f)
		return 0.0f;
	float d = h2 - r2;
	// 4 / (pi h^8)
	float c = 4.0f / (3.141592653589793f * h2 * h2 * h2 * h2);
	return c * d * d * d;
}

inline float Poly6Zero(float h)
{
	// W_poly6(0, h), used for the self-density term and rest density.
	float h2 = h * h;
	float c = 4.0f / (3.141592653589793f * h2 * h2 * h2 * h2);
	return c * h2 * h2 * h2;
}

// Spiky gradient magnitude |grad W| = 30/(pi h^5) (h - r)^2, r < h.
// The vector gradient is -|grad W| * r_hat (points from j toward i).
inline float SpikyGradMag(float r, float h)
{
	if (r >= h || r < 0.0f)
		return 0.0f;
	float d = h - r;
	float c = 30.0f / (3.141592653589793f * h * h * h * h * h);
	return c * d * d;
}

// Viscosity-kernel Laplacian nabla^2 W = 40/(pi h^5) (h - r), r < h.
// Always >= 0 inside the support, which is what makes the viscosity
// force dissipative rather than oscillatory [M03].
inline float ViscosityLaplacian(float r, float h)
{
	if (r >= h || r < 0.0f)
		return 0.0f;
	float c = 40.0f / (3.141592653589793f * h * h * h * h * h);
	return c * (h - r);
}

// ---------------------------------------------------------------------------
// Fluids and parameters.
// ---------------------------------------------------------------------------

enum class Fluid : std::uint8_t
{
	Water = 0,
	Oil = 1
};

struct Params
{
	float domainW = 120.0f; // px, test domain width  (game: 612)
	float domainH = 80.0f;  // px, test domain height (game: 384)
	float smoothingLength = 2.0f; // h, px. h = 2 * spacing is standard:
	                              // ~13-20 neighbours in 2D at spacing 1.
	float particleSpacing = 1.0f; // rest lattice spacing, px
	                              // (1 particle per pixel, like pmap).
	float particleMass = 1.0f;    // game mass units (~1 g, see header).
	float restDensity = 0.0f;     // if <= 0, measured from the rest
	                              // lattice at construction (see below).
	float soundSpeed = 250.0f;    // c_s, px/s. Weak-compressibility rule
	                              // [BT07/Mo94]: c_s ~= 10 * v_max keeps
	                              // density variation ~ (v_max/c_s)^2 ~ 1%.
	                              // BUT the test showed the 10x rule is
	                              // unusable at game frame rates: with
	                              // c_s = 1000 px/s the Tait gamma = 7
	                              // stiffness blew the pool apart (density
	                              // deviation 73%, KE grew 5x, max speed
	                              // hit the clamp; see /tmp/sph_test.cpp
	                              // run 1). c_s = 250 (~2x the test's
	                              // impact velocity ~134 px/s) is stable
	                              // with artificial viscosity + 2x CFL
	                              // substeps, at the price of ~15-20%
	                              // density variation. This is the
	                              // standard game-SPH trade-off: a real
	                              // sound speed (1.5e5 px/s) would need
	                              // ~10^4 substeps/frame.
	float artificialViscosity = 0.5f; // Monaghan alpha [Mo92]: artificial
	                              // viscosity for approaching pairs, the
	                              // standard WCSPH shock stabiliser.
	                              // Damps the impact transient that the
	                              // stiff Tait EOS otherwise turns into
	                              // an energy-gaining oscillation. 0
	                              // disables it; 0.1-1.0 is typical.
	float cflSafety = 2.0f;       // (fixed-step path only; adaptiveDt
	                              // below is the default.) Substep count
	                              // = ceil(dt/dt_CFL) * cflSafety. The
	                              // plain CFL bound (0.4 h/c_s) proved
	                              // insufficient for the nonlinear Tait
	                              // stiffness at impact compression.
	bool adaptiveDt = true;       // If true, each substep's dt is set
	                              // from the CURRENT max compression:
	                              // dt <= cflFactor * h / c(ρ_max) with
	                              // c(ρ) = c_s (ρ/ρ0)^((γ-1)/2). This is
	                              // REQUIRED for γ = 7: the nominal CFL
	                              // (0.4 h/c_s) assumes small density
	                              // variation, but Tait stiffens as
	                              // (ρ/ρ0)^3, so a fixed dt that is
	                              // stable at ρ ≈ ρ0 goes unstable the
	                              // moment compression reaches ~40-50%
	                              // (measured: fixed-dt runs blew up
	                              // even with the block starting at rest
	                              // on the floor, KE growing 1000x).
	float cflFactor = 0.25f;      // CFL factor for the adaptive step
	                              // (0.4 is the textbook value; 0.25
	                              // buys margin against the stiffening).
	float taitGamma = 7.0f;       // Tait exponent for water [BT07].
	                              // Oil uses the same gamma (bounded
	                              // prototype; real oil gamma ~ 7-9).
	float gravity = 360.0f;       // px/s^2 = TPT 0.1 px/frame^2 at 60 fps.
	float viscosityWater = 0.01004f; // dynamic viscosity, game units.
	                              // Real water mu = 1.002 mPa*s [W1].
	                              // Kinematic nu = mu/rho = 1.004e-6 m^2/s.
	                              // At 1 px = 1 cm: nu = 1.004e-6/1e-4
	                              //   = 0.01004 px^2/s. With rest density
	                              //   ~1 mass/px^2, mu_sph = nu * rho0
	                              //   = 0.01004 game units.
	float viscosityOil = 0.502f;  // crude oil ~50x water [O1]
	                              // (0.01004 * 50 = 0.502).
	float densityOil = 0.8717f;   // oil rest density relative to water:
	                              // 870/998 kg/m^3 [O1]/[W1]. Oil
	                              // particles carry mass = densityOil *
	                              // particleMass at the same spacing, so
	                              // buoyancy (oil floats) emerges from
	                              // the pressure field, not a hack.
	float cohesion = 20.0f;       // pairwise surface-tension coefficient,
	                              // game units. TUNED, not derived: the
	                              // real sigma_water = 0.0728 N/m [W1]
	                              // does not map cleanly onto a pairwise
	                              // SPH coefficient (see header limits).
	                              // Gated to free-surface particles only
	                              // (rho < 0.95 rho0) to avoid bulk
	                              // clumping. 0 disables it.
	float wallDamping = 0.5f;     // wall reflection is inelastic; walls
	                              // absorb energy (honest loss, not a bug).
	float maxVelocity = 600.0f;   // px/s stability clamp (2x the fastest
	                              // plausible game velocity). Non-physical;
	                              // only triggers on instability.
	int maxSubsteps = 64;         // CFL substep cap per frame.
};

struct Particle
{
	float x = 0.0f, y = 0.0f;   // px (y down, like TPT)
	float vx = 0.0f, vy = 0.0f; // px/s
	float rho = 0.0f;           // density, mass/px^2
	float pressure = 0.0f;      // pressure, game units
	float mass = 1.0f;          // game mass units (oil: 0.8717)
	float restDensity = 1.0f;   // own rest density: water = rho0,
	                            // oil = 0.8717 * rho0 (each fluid's Tait
	                            // equation uses its OWN rho0; using the
	                            // water rho0 for oil would force oil to
	                            // compress to water density).
	Fluid fluid = Fluid::Water;
};

struct Stats
{
	int substepsPerFrame = 0;
	bool cflClamped = false;   // true if maxSubsteps capped the CFL count
	float avgNeighbours = 0.0f;
	float maxDensityDev = 0.0f; // max |rho - rho0| / rho0 over the step
	float maxRatio = 1.0f;      // max rho/rho0 (compression) in last pass
	float maxSpeed = 0.0f;      // max |v| in last density pass, px/s
};

// ---------------------------------------------------------------------------
// Cloud: the particle set plus its neighbour grid.
// ALLOCATION POLICY (documented, as required):
//   * Construction: head/next grid arrays + particle vector (once).
//   * step(): ZERO heap allocations. The grid is rebuilt in place each
//     substep (std::fill of head + linked-list insert), and the
//     acceleration arrays are allocated once at construction and reused.
//     All per-particle temporaries (density, pressure, force) live in
//     the Particle struct, the acceleration arrays, or on the stack.
//     Adding particles after construction reallocates the particle
//     vector (and the next/acceleration arrays) once per growth, as
//     usual for std::vector; the test adds all particles before stepping.
//   * Forces are accumulated into separate acceleration arrays and
//     integrated in a second pass. This is REQUIRED, not cosmetic: an
//     earlier version updated positions inside the force loop, so pair
//     (i, j) was evaluated at different separations for i and j --
//     Newton's third law broke, the pairwise forces stopped cancelling,
//     and a tall column under gravity gained energy monotonically and
//     exploded (measured: KE 1000x in 20 frames). The two-pass form
//     restores exact pairwise antisymmetry (up to float rounding).
// ---------------------------------------------------------------------------
class Cloud
{
public:
	explicit Cloud(const Params &p) : params(p)
	{
		cellsX = std::max(1, (int)std::ceil(params.domainW / params.smoothingLength));
		cellsY = std::max(1, (int)std::ceil(params.domainH / params.smoothingLength));
		head.assign((size_t)cellsX * (size_t)cellsY, -1);
		if (params.restDensity <= 0.0f)
			params.restDensity = MeasureRestDensity();
		// Tait stiffness B_i = rho0_i * c_s^2 / gamma [BT07, eq. 3] is
		// per-particle (oil's rho0 differs); computed where needed.
	}

	void AddParticle(float x, float y, Fluid f)
	{
		AddParticle(x, y, 0.0f, 0.0f, f);
	}

	// v0.6 bounded integration: add a particle with an initial
	// velocity (px/s), taken from the game particle's velocity
	// (px/frame * 60) so the SPH pass continues the motion the
	// cellular update already gave it instead of starting at rest.
	void AddParticle(float x, float y, float vx, float vy, Fluid f)
	{
		Particle pt;
		pt.x = x;
		pt.y = y;
		pt.vx = vx;
		pt.vy = vy;
		pt.mass = (f == Fluid::Oil) ? params.densityOil * params.particleMass
		                            : params.particleMass;
		pt.restDensity = (f == Fluid::Oil) ? params.densityOil * params.restDensity
		                                   : params.restDensity;
		pt.fluid = f;
		pt.rho = params.restDensity;
		parts.push_back(pt);
		next.push_back(-1);
		accX.push_back(0.0f);
		accY.push_back(0.0f);
	}

	// v0.6 bounded integration: drop all particles but keep the
	// allocated capacity (head/next/acc vectors are reused), so the
	// per-frame gather in the game loop does not reallocate. The
	// neighbour grid is rebuilt by BuildGrid() on the next Step().
	void ClearParticles()
	{
		parts.clear();
		next.clear();
		accX.clear();
		accY.clear();
	}

	// Advance one game frame (dtFrame seconds, normally 1/60).
	// Adaptive path (default): each substep's dt is limited by the
	// current max compression AND the current max speed:
	//   dt <= cflFactor * h / c(ρ_max),
	//   c(ρ) = c_s (ρ/ρ0)^((γ-1)/2), and dt <= 0.4 h / v_max.
	// The substep count is the main cost driver; see the test report.
	// Fixed path (adaptiveDt = false): uniform substeps from the
	// nominal CFL bound, kept for comparison -- it is UNSTABLE for
	// γ = 7 (measured blow-up; see Params.adaptiveDt).
	void Step(float dtFrame)
	{
		stats.avgNeighbours = 0.0f;
		stats.maxDensityDev = 0.0f;
		stats.cflClamped = false;
		int used = 0;
		if (!params.adaptiveDt)
		{
			float dtCfl = 0.4f * params.smoothingLength / params.soundSpeed;
			int nSub = (int)std::ceil(dtFrame / dtCfl * params.cflSafety);
			if (nSub > params.maxSubsteps)
			{
				nSub = params.maxSubsteps;
				stats.cflClamped = true;
			}
			if (nSub < 1)
				nSub = 1;
			float dt = dtFrame / (float)nSub;
			for (int s = 0; s < nSub; s++)
			{
				BuildGrid();
				ComputeDensityPressure();
				ComputeForces();
				Integrate(dt);
			}
			used = nSub;
		}
		else
		{
			float remaining = dtFrame;
			float gammaExp = (params.taitGamma - 1.0f) * 0.5f;
			while (remaining > 1e-9f)
			{
				BuildGrid();
				ComputeDensityPressure();
				float cmax = params.soundSpeed *
				             std::pow(stats.maxRatio, gammaExp);
				float dt = params.cflFactor * params.smoothingLength / cmax;
				if (stats.maxSpeed > 0.0f)
				{
					float dtV = 0.4f * params.smoothingLength / stats.maxSpeed;
					if (dtV < dt)
						dt = dtV;
				}
				if (dt > remaining)
					dt = remaining;
				if (used >= params.maxSubsteps)
				{
					// Cap hit: spend the rest of the frame in one
					// step (time stays exact; stability is no longer
					// guaranteed -- flagged via cflClamped).
					dt = remaining;
					stats.cflClamped = true;
					ComputeForces();
					Integrate(dt);
					remaining = 0.0f;
					used++;
					break;
				}
				ComputeForces();
				Integrate(dt);
				remaining -= dt;
				used++;
			}
		}
		stats.substepsPerFrame = used;
		stats.avgNeighbours /= (float)(used * std::max<size_t>(parts.size(), 1));
	}

	const std::vector<Particle> &Particles() const { return parts; }
	const Params &GetParams() const { return params; }
	const Stats &GetStats() const { return stats; }
	float RestDensity() const { return params.restDensity; }
	// Tait stiffness for water's rest density (oil's is 0.8717x this).
	float TaitB() const
	{
		return params.restDensity * params.soundSpeed * params.soundSpeed / params.taitGamma;
	}
	size_t GridCells() const { return head.size(); }

	// Total kinetic / potential energy (game units), for the test's
	// conservation check. PE is m*g*y with y down (floor at domainH).
	void Energies(float &keOut, float &peOut) const
	{
		float ke = 0.0f, pe = 0.0f;
		for (const auto &pt : parts)
		{
			ke += 0.5f * pt.mass * (pt.vx * pt.vx + pt.vy * pt.vy);
			pe += pt.mass * params.gravity * (params.domainH - pt.y);
		}
		keOut = ke;
		peOut = pe;
	}
	void Momentum(float &pxOut, float &pyOut) const
	{
		float px = 0.0f, py = 0.0f;
		for (const auto &pt : parts)
		{
			px += pt.mass * pt.vx;
			py += pt.mass * pt.vy;
		}
		pxOut = px;
		pyOut = py;
	}

private:
	Params params;
	std::vector<Particle> parts;
	std::vector<int> head; // grid cell -> first particle index, or -1
	std::vector<int> next; // particle -> next particle in same cell, or -1
	std::vector<float> accX, accY; // per-particle accelerations (see header)
	int cellsX = 1, cellsY = 1;
	Stats stats;

	// Rest density from the kernel sum over a rest lattice: rho0 is
	// defined as the density a particle sees in an infinite regular
	// lattice at particleSpacing, so a settled pool sits at rho ~ rho0.
	// With h = 2, spacing = 1, mass = 1 this gives rho0 ~= 1.013.
	float MeasureRestDensity() const
	{
		float h = params.smoothingLength;
		float s = params.particleSpacing;
		int R = (int)std::ceil(h / s);
		float sum = 0.0f;
		for (int i = -R; i <= R; i++)
			for (int j = -R; j <= R; j++)
			{
				float r2 = (float)(i * i + j * j) * s * s;
				sum += Poly6(r2, h);
			}
		return sum * params.particleMass;
	}

	int CellIndex(float x, float y) const
	{
		int cx = (int)(x / params.smoothingLength);
		int cy = (int)(y / params.smoothingLength);
		if (cx < 0) cx = 0;
		if (cy < 0) cy = 0;
		if (cx >= cellsX) cx = cellsX - 1;
		if (cy >= cellsY) cy = cellsY - 1;
		return cy * cellsX + cx;
	}

	void BuildGrid()
	{
		std::fill(head.begin(), head.end(), -1);
		for (int i = 0; i < (int)parts.size(); i++)
		{
			int c = CellIndex(parts[i].x, parts[i].y);
			next[i] = head[c];
			head[c] = i;
		}
	}

	// Density rho_i = sum_j m_j W_poly6(r_ij) [M03, eq. 4], then the
	// Tait equation of state p = B_i ((rho/rho0_i)^gamma - 1) [BT07],
	// with EACH fluid's own rest density and stiffness B_i.
	// Pressure is clamped >= 0: a liquid at rho < rho0 would otherwise
	// pull particles together (tensile instability); clamping is the
	// standard WCSPH-game stabilisation and costs a little cohesion
	// physics at free surfaces.
	void ComputeDensityPressure()
	{
		float h = params.smoothingLength;
		float h2 = h * h;
		float cs2OverGamma = params.soundSpeed * params.soundSpeed / params.taitGamma;
		stats.maxDensityDev = 0.0f;
		stats.maxRatio = 1.0f;
		stats.maxSpeed = 0.0f;
		for (int i = 0; i < (int)parts.size(); i++)
		{
			Particle &pi = parts[i];
			float rho = pi.mass * Poly6Zero(h); // self contribution
			int cx = (int)(pi.x / h);
			int cy = (int)(pi.y / h);
			int neigh = 0;
			for (int gy = cy - 1; gy <= cy + 1; gy++)
			{
				if (gy < 0 || gy >= cellsY)
					continue;
				for (int gx = cx - 1; gx <= cx + 1; gx++)
				{
					if (gx < 0 || gx >= cellsX)
						continue;
					for (int j = head[gy * cellsX + gx]; j != -1; j = next[j])
					{
						if (j == i)
							continue;
						const Particle &pj = parts[j];
						float dx = pj.x - pi.x;
						float dy = pj.y - pi.y;
						float r2 = dx * dx + dy * dy;
						if (r2 >= h2 || r2 <= 0.0f)
							continue;
						rho += pj.mass * Poly6(r2, h);
						neigh++;
					}
				}
			}
			pi.rho = rho;
			float ratio = rho / pi.restDensity;
			float bi = pi.restDensity * cs2OverGamma;
			float p = bi * (std::pow(ratio, params.taitGamma) - 1.0f);
			pi.pressure = p > 0.0f ? p : 0.0f;
			stats.avgNeighbours += (float)neigh;
			float dev = std::fabs(ratio - 1.0f);
			if (dev > stats.maxDensityDev)
				stats.maxDensityDev = dev;
			if (ratio > stats.maxRatio)
				stats.maxRatio = ratio;
			float v = std::sqrt(pi.vx * pi.vx + pi.vy * pi.vy);
			if (v > stats.maxSpeed)
				stats.maxSpeed = v;
		}
	}

	// Forces (accumulated into accX/accY; positions and velocities are
	// NOT touched here -- see the header note on why the force pass and
	// the integration pass must be separate). Symplectic-Euler
	// integration happens in Integrate() below.
	//   pressure: a_i = -sum_j m_j (p_i/rho_i^2 + p_j/rho_j^2) grad W_spiky
	//             (symmetric form; conserves linear momentum exactly in
	//             the absence of walls/gravity [M03, eq. 10]).
	//   viscosity: a_i = (mu_i/rho_i) sum_j (m_j/rho_j)(v_j - v_i)
	//             nabla^2 W_visc  (Muller force divided by rho_i to make
	//             it an acceleration; mu is the dynamic viscosity).
	//             Mixed water/oil pairs use particle i's mu (bounded
	//             prototype simplification).
	//   cohesion: a_i += cohesion * sum_j (m_j/rho_j) (-grad W_spiky),
	//             same fluid only, free-surface particles only
	//             (rho_i < 0.95 rho0). -grad W_spiky points from i
	//             toward j, i.e. attractive. Tuned coefficient (see Params).
	//   gravity: a_y += g (added in Integrate()). Walls reflect with
	//             damping (see Params).
	//   artificial viscosity (Monaghan 1992, [Mo92]): for approaching
	//             pairs (v_ij . r_ij < 0), Pi_ij =
	//             (-alpha * c_s * mu_ij + beta * mu_ij^2) / rho_bar,
	//             mu_ij = h (v_ij . r_ij) / (r_ij^2 + 0.01 h^2),
	//             added as -sum_j m_j Pi_ij grad W_spiky. This is the
	//             standard shock stabiliser; without it the stiff Tait
	//             EOS turns the impact transient into an energy-gaining
	//             oscillation (measured: KE grew 5x). It also damps
	//             real sloshing -- a known SPH trade-off.
	void ComputeForces()
	{
		float h = params.smoothingLength;
		float h2 = h * h;
		float alpha = params.artificialViscosity;
		float epsH2 = 0.01f * h2;
		for (int i = 0; i < (int)parts.size(); i++)
		{
			const Particle &pi = parts[i];
			// fx/fy accumulate ACCELERATIONS (pressure, viscosity and
			// cohesion sums are accelerations by the SPH construction,
			// [M03] eq. 10-11).
			float fx = 0.0f;
			float fy = 0.0f;
			float mu = (pi.fluid == Fluid::Oil) ? params.viscosityOil
			                                     : params.viscosityWater;
			float piTerm = pi.pressure / (pi.rho * pi.rho);
			bool surface = pi.rho < 0.95f * pi.restDensity;
			int cx = (int)(pi.x / h);
			int cy = (int)(pi.y / h);
			for (int gy = cy - 1; gy <= cy + 1; gy++)
			{
				if (gy < 0 || gy >= cellsY)
					continue;
				for (int gx = cx - 1; gx <= cx + 1; gx++)
				{
					if (gx < 0 || gx >= cellsX)
						continue;
					for (int j = head[gy * cellsX + gx]; j != -1; j = next[j])
					{
						if (j == i)
							continue;
						const Particle &pj = parts[j];
						float dx = pj.x - pi.x;
						float dy = pj.y - pi.y;
						float r2 = dx * dx + dy * dy;
						if (r2 >= h2 || r2 <= 0.0f)
							continue;
						float r = std::sqrt(r2);
						float invR = 1.0f / r;
						float ux = dx * invR; // unit vector i -> j
						float uy = dy * invR;
						// --- pressure (spiky gradient) ---
						// grad W = -|grad W| * u_hat, so the acceleration
						// contribution is +m_j*(...)*|grad W|*u_hat with
						// an overall minus sign from the momentum eq.
						float gmag = SpikyGradMag(r, h);
						float pcoef = pj.mass * (piTerm + pj.pressure / (pj.rho * pj.rho));
						fx -= pcoef * gmag * ux;
						fy -= pcoef * gmag * uy;
						// --- artificial viscosity (Monaghan) ---
						// Only for approaching pairs. Monaghan's
						// mu_ij = h (v_ij . r_ij)/(r^2 + eps h^2) with
						// v_ij = v_i - v_j, r_ij = x_i - x_j; it is
						// NEGATIVE for approaching pairs, so
						// Pi_ij = -alpha * c_s * mu_ij / rho_bar > 0
						// and the -sum m_j Pi_ij grad W term below is
						// repulsive (decelerates the approach). The
						// beta * mu_ij^2 term is omitted (low Mach).
						// NOTE: vdotr here is -(v_ij . r_ij) because
						// dx,dy point from i to j, so muij = -h*vdotr/...
						if (alpha != 0.0f)
						{
							float vdotr = (pi.vx - pj.vx) * dx + (pi.vy - pj.vy) * dy;
							if (vdotr > 0.0f)
							{
								float muij = -h * vdotr / (r2 + epsH2);
								float rhobar = 0.5f * (pi.rho + pj.rho);
								float piij = -alpha * params.soundSpeed * muij / rhobar;
								float acoef = pj.mass * piij * gmag;
								fx -= acoef * ux;
								fy -= acoef * uy;
							}
						}
						// --- viscosity (Laplacian kernel) ---
						// (mu/rho_i) * (m_j/rho_j) (v_j - v_i) nabla^2 W
						float lap = ViscosityLaplacian(r, h);
						float vcoef = (mu / pi.rho) * (pj.mass / pj.rho) * lap;
						fx += vcoef * (pj.vx - pi.vx);
						fy += vcoef * (pj.vy - pi.vy);
						// --- cohesion (same fluid, surface only) ---
						if (surface && params.cohesion != 0.0f && pj.fluid == pi.fluid)
						{
							float ccoef = params.cohesion * (pj.mass / pj.rho) * gmag;
							fx += ccoef * ux;
							fy += ccoef * uy;
						}
					}
				}
			}
			// Store; integration is a separate pass (see header note).
			accX[i] = fx;
			accY[i] = fy;
		}
	}

	// Symplectic-Euler integration (velocity first, then position: the
	// semi-implicit form used by [M03]). Gravity is added here as an
	// acceleration. Flat walls reflect with damping (inelastic; the
	// walls absorb energy -- an honest loss, not a bug).
	void Integrate(float dt)
	{
		for (int i = 0; i < (int)parts.size(); i++)
		{
			Particle &pi = parts[i];
			pi.vx += accX[i] * dt;
			pi.vy += (accY[i] + params.gravity) * dt;
			// Stability clamp (documented, non-physical).
			float v2 = pi.vx * pi.vx + pi.vy * pi.vy;
			float vmax2 = params.maxVelocity * params.maxVelocity;
			if (v2 > vmax2)
			{
				float s = params.maxVelocity / std::sqrt(v2);
				pi.vx *= s;
				pi.vy *= s;
			}
			pi.x += pi.vx * dt;
			pi.y += pi.vy * dt;
			// Flat walls: reflect + damp (inelastic; absorbs energy).
			if (pi.x < 0.0f)
			{
				pi.x = 0.0f;
				if (pi.vx < 0.0f)
					pi.vx = -pi.vx * params.wallDamping;
			}
			else if (pi.x > params.domainW)
			{
				pi.x = params.domainW;
				if (pi.vx > 0.0f)
					pi.vx = -pi.vx * params.wallDamping;
			}
			if (pi.y < 0.0f)
			{
				pi.y = 0.0f;
				if (pi.vy < 0.0f)
					pi.vy = -pi.vy * params.wallDamping;
			}
			else if (pi.y > params.domainH)
			{
				pi.y = params.domainH;
				if (pi.vy > 0.0f)
					pi.vy = -pi.vy * params.wallDamping;
			}
		}
	}
};

} // namespace RealisticSPH
