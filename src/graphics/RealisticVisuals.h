#pragma once
// RealisticVisuals.h — tuning constants for the realistic-rendering pass.
//
// Rendering only: nothing in here changes simulation, element update code or
// particle data. All of it is applied in Renderer::render_parts(),
// Renderer::render_fire() / Renderer::prepare_alpha() and is gated by
// RendererSettings::realisticVisuals (default ON; set it to false to restore
// the original v100.1 look). No ray tracing, no real shadows, no global
// illumination — the effects below are cheap per-particle / per-cell fakes.
//
// Notes on the data each effect relies on (all read-only here):
//  * FIRE: graphics() returns flameTableAt(life), life 120-169, dynamic
//    (not cached). Its glow reaches the screen through FIRE_ADD into the
//    fire_r/g/b cell buffers, splatted by render_fire() with fire_alpha.
//  * LAVA: graphics() returns life-driven colour (life is recomputed from
//    temperature every frame as (temp-700)/7, clamped 0..400) and a constant
//    firea = 40. Temperature itself is the honest signal, so the glow scale
//    below uses temp directly, not life.
//  * SMKE: graphics() returns 1 (static: cached in graphicscache, firea 75,
//    FIRE_BLEND only). Per-particle fading therefore has to happen in
//    render_parts() on the local firea, after the cache lookup, and must
//    never write back into graphicscache.
//    Caveat: brush-drawn smoke has life == 0 and survives indefinitely —
//    SMKE only has PROP_LIFE_KILL_DEC, not PROP_LIFE_KILL, so life == 0 is
//    never killed. life == 0 is therefore treated as "indefinite, full
//    opacity", and only life > 0 smoke (e.g. FIRE cooling down, which sets
//    life to 250-269) fades as its remaining life runs out.
//  * Liquids (WATR/DSTW/SLTW/OIL/...): no graphics() function, flat default
//    colour, pixel_mode PMODE_FLAT. Surface/depth is tested against
//    sim->pmap (0 = empty cell above => surface; same-type cells below =>
//    depth). This is a 1-frame, top-surface-only proxy, not a light model.
//    v0.3 adds a bottom shadow that reuses the same depth scan (no extra
//    pmap lookups): if the scan stops before the 6-cell cap, the cell
//    below is not the same liquid, i.e. the bottom of the body.
//  * Heat shimmer is a real resample pass since v0.5 (see the Heat
//    shimmer section): Renderer::render_heatshimmer() retains the
//    pre-shimmer frame and resamples the air above heat sources with a
//    travelling sine offset. The v0.4 lava glow wobble remains as a
//    separate, explicitly labelled effect.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace realistic
{

// ---- Shared sine table (efficiency v0.3) ---------------------------------
// One 2048-entry table, sin * 1000, built once on first use. It replaces
// the three libm sin() calls per hot particle in the PROP_HOT_GLOW tint
// (Renderer::render_parts); it is the only trig the renderer does per
// particle. Nearest-entry error is at most ~0.0016 in sin, so a tint
// channel differs from the libm value by at most 1 LSB (and only when the
// true value sits within that error of an integer boundary); the
// simulation is untouched — rendering only. Arguments are non-negative at
// all call sites; the index wrap (& 2047) is the 2*pi periodicity.
constexpr int kSinTableSize = 2048;
constexpr double kSinTableScale = kSinTableSize / (2.0 * std::numbers::pi);

inline int SinTablePermille(double radians)
{
	static const std::array<std::int16_t, kSinTableSize> table = [] {
		std::array<std::int16_t, kSinTableSize> t{};
		for (int i = 0; i < kSinTableSize; i++)
			t[i] = static_cast<std::int16_t>(std::lround(
				std::sin(2.0 * std::numbers::pi * i / kSinTableSize) * 1000.0));
		return t;
	}();
	return table[int(radians * kSinTableScale) & (kSinTableSize - 1)];
}

// ---- Fire glow flicker ----------------------------------------------------
// 64-entry table, permille 880..1120 (+/-12%), built once from a fixed LCG
// seed so it is identical on every run and platform. The phase mixes the
// sim tick with position, so neighbouring flames flicker out of phase and
// one flame's brightness wanders with a ~1 s period at 60 fps. Applied to
// FIRE's firea only (FIRE draws no body pixel; its whole visual is the
// glow splat), in Renderer::render_parts.
constexpr int kFireFlickerSize = 64;

inline int FireFlickerPermille(int tick, int x, int y)
{
	static const std::array<std::int16_t, kFireFlickerSize> table = [] {
		std::array<std::int16_t, kFireFlickerSize> t{};
		std::uint32_t state = 0x12345678u;
		for (int i = 0; i < kFireFlickerSize; i++)
		{
			state = state * 1664525u + 1013904223u;
			t[i] = static_cast<std::int16_t>(880 + (state >> 16) % 241);
		}
		return t;
	}();
	return table[(tick + 7 * x + 13 * y) & (kFireFlickerSize - 1)];
}

// ---- Heat shimmer (real resample pass since v0.5) -------------------------
// Renderer::render_heatshimmer() in Renderer::RenderSimulation(), called
// after render_fire() and before draw_other(), gated on
// realisticVisuals && heatShimmer && colorMode == COLOUR_DEFAULT &&
// !(displayMode & DISPLAY_WARP). It is a genuine resample, not a wobble
// of the hot particle:
//  * It retains the pre-shimmer frame in Renderer::shimmerVideo (one
//    full-frame copy per frame while gated on) and resamples it into
//    video, so what moves is the air *above* the heat source and the
//    background behind it. Pixels that hold a particle (sim->pmap != 0)
//    are never displaced, so the hot particle itself stays put.
//  * The per-cell amplitude map (Renderer::shimmerAmp) is the "hottest
//    particle below" map: each hot particle (temp > threshold) and each
//    hot air cell (sim->hv > threshold) stamps its heat factor upward
//    for kHeatShimmerHeightCells cells (~28 px), scaled by a linear
//    falloff with height, so the shimmer is strongest just above the
//    source and fades with height. Amplitude is capped at 2 px.
//  * The offset itself is horizontal only, from HeatShimmerWavePermille
//    below — a travelling sine wave. Its wavelength (64 px horizontal,
//    32 px vertical) is deliberately finer than HeatShimmerOffsetX's
//    256 px: with a 256 px wavelength a whole lava pool would drift as
//    one slab, while 64 px gives visible grain across a pool and about
//    one vertical cycle over the shimmer column, which reads as rising
//    heat haze. HeatShimmerOffsetX is kept for compatibility but is no
//    longer the pass's wave. Only COLOUR_DEFAULT: heat/life/gradient
//    colour modes remap colour already and must not be warped; under
//    DISPLAY_WARP the gravity warp already resamples the frame.
//  * Cost: one retained frame (Renderer::shimmerVideo, ~966 KB, owned
//    by the Renderer, allocated once) + one full-frame copy + one pass
//    over the 612x384 sim area per frame while gated on, plus one pass
//    over the active particles and one over the 153x96 cell grid to
//    build the amplitude map. Same order as render_gravlensing.
// RendererSettings::heatShimmer (default OFF) is the gate; it also
// gates the v0.4 lava glow wobble below.
//
// v0.4 outcome (history): the real resample pass was STILL not done in
// v0.4, because it needs Renderer.cpp / Renderer.h (a new
// render_heatshimmer() method, a retained-frame member, and the call
// site in RenderSimulation()) — all outside that worker's file scope,
// which covered only element files, RealisticThermal.h,
// RealisticVisuals.h and the docs. What v0.4 did instead is the honest
// alternative the task allowed: a per-particle HEAT GLOW WOBBLE
// (HeatGlowWobblePermille below), wired into LAVA::graphics() only.
// It is a glow pulsation, NOT a spatial shimmer: nothing is displaced,
// the air above the heat source does not refract, and FIRE / other hot
// elements are untouched (their files were outside that worker's
// scope). It is gated on the same heatShimmer toggle, and the full
// pass in v0.5 reuses the same gate. The offset table and predicate
// are left in place for compatibility. See REALISM-visuals.md §v0.4
// for the full reasoning and the cost note.
constexpr float kHeatShimmerTempThreshold = 800.0f; // K, cf. the task spec
constexpr float kHeatShimmerTempCeiling = 2000.0f; // K, full amplitude
constexpr int kHeatShimmerHeightCells = 7; // cells stamped upward (~28 px)
constexpr int kHeatShimmerAmpMaxPermille = 2000; // 2 px max horizontal offset
constexpr int kHeatShimmerSize = 256; // entries; offsets in [-2, +2] px

inline bool HeatShimmerActive(float temp)
{
	return temp > kHeatShimmerTempThreshold;
}

inline int HeatShimmerOffsetX(int x, int y, int tick)
{
	static const std::array<std::int8_t, kHeatShimmerSize> table = [] {
		std::array<std::int8_t, kHeatShimmerSize> t{};
		for (int i = 0; i < kHeatShimmerSize; i++)
			t[i] = static_cast<std::int8_t>(std::lround(
				2.0 * std::sin(2.0 * std::numbers::pi * i / kHeatShimmerSize)));
		return t;
	}();
	// Travelling diagonal wave: the offset varies smoothly in space and
	// time, 1-2 px, with no per-pixel sin(). x, y, tick are non-negative
	// at the intended call site (renderer coords, sim->currentTick).
	return table[(x + 2 * y + 2 * tick) & (kHeatShimmerSize - 1)];
}

// ---- Heat shimmer wave (v0.5 resample pass) -------------------------------
// Travelling sine wave for the resample pass, in permille [-1000, +1000].
// Wavelength 64 px horizontally and 32 px vertically, one full temporal
// cycle every 64 ticks (~1 s at 60 fps): slow enough to read as heat
// haze, fast enough to be visibly alive, and fine-grained enough that a
// lava pool shows varying distortion across its width instead of
// drifting as one slab (cf. HeatShimmerOffsetX's 256 px wavelength).
// Reuses SinTablePermille, so there is no libm call per pixel; it is
// only evaluated for pixels with a non-zero amplitude.
inline int HeatShimmerWavePermille(int x, int y, int tick)
{
	return SinTablePermille((x / 64.0 + y / 32.0 + tick / 64.0) * 2.0 * std::numbers::pi);
}

// ---- Heat glow wobble (v0.4 honest alternative to the shimmer) ------------
// Same travelling diagonal wave as HeatShimmerOffsetX — phase
// (x + 2y + 2*tick) / 256 of a cycle — read as a GLOW factor instead of
// a pixel offset: 1000 +/- 100 permille, i.e. the hot particle's glow
// breathes +/-10% as the wave passes. It reuses SinTablePermille, so
// there is no libm call per particle: one table lookup per hot particle
// per frame, only when the wobble is gated on. Wired into
// LAVA::graphics() only (the only hot element file in this worker's
// scope); FIRE and other hot elements are untouched. This is a glow
// pulsation, NOT a spatial shimmer — see the Heat shimmer section
// above. Do not describe it to the user as "heat shimmer"; it is the
// explicitly labelled alternative.
inline int HeatGlowWobblePermille(int x, int y, int tick)
{
	// SinTablePermille takes radians; the wave completes one cycle
	// every kHeatShimmerSize steps of (x + 2y + 2*tick).
	int s = SinTablePermille((x + 2 * y + 2 * tick) * (2.0 * std::numbers::pi / kHeatShimmerSize));
	return 1000 + s / 10;
}

// ---- Fire glow falloff (Renderer::prepare_alpha) --------------------------
// fire_alpha is a Gaussian splat kernel: exp(-kFireAlphaFalloff * r^2),
// summed over one CELL and normalised. Vanilla used an unnamed 0.10f, i.e.
// sigma = sqrt(1 / (2 * 0.10)) ~= 2.24 px. 0.12f tightens the core slightly
// (sigma ~= 2.04 px): the centre stays hot while the skirt falls off faster,
// so a fireball reads as a hot core with a fading halo instead of a flat
// bright blob of uniform radius.
constexpr float kFireAlphaFalloff = 0.12f;

// ---- Hot-particle halo falloff (PMODE_GLOW in Renderer::render_parts) -----
// Vanilla drew the halo at one constant alpha (5 * cola / 255) out to a
// Manhattan distance of 7 — a flat disc. The halo now falls off with
// (Chebyshev) distance, approximately a Gaussian with sigma ~= 2.5 px:
// exp(-d^2 / (2 * 2.5^2)) in permille: d=0:1000, 1:923, 2:726, 3:487,
// 4:278, 5:135, 6:56, 7:20. The near halo is a little brighter than vanilla
// (base 12 instead of 5) so the falloff itself is visible; the far halo
// fades to ~0 instead of stopping abruptly.
constexpr int kGlowHaloBaseAlpha = 12; // * cola / 255, before falloff
constexpr int kGlowHaloPermille[8] = { 1000, 923, 726, 487, 278, 135, 56, 20 };

inline int GlowHaloAlpha(int cola, int dist)
{
	dist = std::clamp(dist, 0, 7);
	return (cola * kGlowHaloBaseAlpha / 255) * kGlowHaloPermille[dist] / 1000;
}

// ---- Lava glow vs temperature ---------------------------------------------
// Lava glows visibly from roughly 700 K (dull red; also the temperature at
// which LAVA's own life formula (temp-700)/7 reaches 0) up to a bright
// molten ceiling near 2000 K (spawn temperature is ~1795 K, so freshly
// placed lava keeps ~84% of its vanilla glow). Below the floor the glow
// does not vanish entirely (min factor 0.10) so cooling lava stays faintly
// visible instead of popping to black. The particle body dims less than
// the glow (floor 0.35) so a cooling crust stays readable as dark rock.
constexpr float kLavaGlowTempMin = 700.0f;  // K, glow floor
constexpr float kLavaGlowTempMax = 2000.0f; // K, full glow
constexpr float kLavaGlowMinFactor = 0.10f;
constexpr float kLavaBodyMinFactor = 0.35f;

// ---- Lava crust (v0.3, extends the glow/body scaling above) ---------------
// As lava cools, its body colour is pulled toward dark basalt crust
// (48, 36, 30) and darkened further: crustMix = (1 - glowFactor) *
// kLavaCrustMix, so fresh lava (glowFactor ~ 1) is untouched and lava at
// the glow floor is ~40% crust-coloured. The age proxy is temperature via
// glowFactor: LAVA's life is recomputed from temperature every frame in
// Simulation::TransitionPhase (life = (temp-700)/7), so life cannot be an
// age proxy, and tmp is the THRM/PLUT fuel counter (decremented while the
// lava is a heat source), not free either. Verified in
// src/simulation/Simulation.cpp (TransitionPhase) and
// src/simulation/elements/FIRE.cpp (Element_FIRE_update, LAVA case).
constexpr float kLavaCrustMix = 0.45f;
constexpr int kLavaCrustRed = 48;
constexpr int kLavaCrustGreen = 36;
constexpr int kLavaCrustBlue = 30;

// ---- Smoke dissipation ----------------------------------------------------
// Smoke with remaining life fades out over its last kSmokeFadeLife frames
// (~1.5 s at 60 fps) instead of vanishing the frame life hits 0. life == 0
// smoke is indefinite (see header note) and is left at full opacity.
// v0.3 thinning: the glow colour (firer/fireg/fireb) dims with the same
// fade, so a dying puff greys out instead of keeping a constant-colour
// halo while its alpha falls. cola is untouched: SMKE draws no body pixel
// (PMODE_NONE), its opacity lives in firea.
constexpr int kSmokeFadeLife = 90; // frames of fade-out tail

// ---- Liquid surface highlight / depth darkening ---------------------------
// Surface cells (empty pmap cell directly above, or the top row) get a
// small white-ish lift; deeper cells darken 3% per same-type cell below,
// up to 6 cells (max 18% darker). Deliberately subtle: water is
// (32, 48, 208), so a surface cell becomes (52, 68, 228) and a cell 6 deep
// becomes ~(26, 39, 171). This is a depth proxy, not Beer-Lambert
// absorption — there is no true per-cell depth or light transport.
// v0.3 bottom shadow: a cell at the bottom of the body (the depth scan
// stopped before the 6-cell cap, so the cell below is not the same liquid
// or is the screen edge) keeps only kLiquidBottomShadowKeep percent of
// the depth-adjusted colour — an extra 10% darker, reusing the same scan.
constexpr int kLiquidSurfaceHighlight = 20; // added to each channel, cap 255
constexpr int kLiquidDepthMax = 6;          // cells counted below
constexpr int kLiquidDepthDarkenPerCell = 3; // percent per cell below
constexpr int kLiquidBottomShadowKeep = 90; // percent kept at the body bottom

} // namespace realistic
