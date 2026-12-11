# REALISM — Visuals & Lighting (Area 3)

Rendering-only pass on The Powder Toy v100.1 (`~/workspace/tpt-realistic/`).
No simulation, element-update or particle-data code was changed; nothing here
writes back to `graphicscache` or to any `Particle`. The whole project was
**not** built by this area — a separate build agent compiles it.

## Toggle

`RendererSettings::realisticVisuals`, default `true`
(`src/graphics/RendererSettings.h`). `Renderer::ApplySettings()` copies the
whole struct, so the flag propagates everywhere settings are applied
(GameView, RenderView, thumbnails, `PowderToyRenderer`). To restore the
original v100.1 look, set `rendererSettings.realisticVisuals = false` before
`ApplySettings()` (or set the field to `false` in the header). There is no
GUI checkbox: adding one would mean editing `gui/render/RenderView.*`,
which is outside this pass's file ownership. Render presets do not touch
the flag.

## What changed

### 1. Fire / hot-particle glow falloff

**`src/graphics/Renderer.cpp` — `Renderer::prepare_alpha()`**
The fire splat kernel was already a Gaussian, `exp(-0.10 * r^2)` (sigma
≈ 2.24 px), but the constant was an unnamed magic number. It is now
`realistic::kFireAlphaFalloff = 0.12f` (sigma ≈ 2.04 px): the core stays
hot, the skirt falls off faster. `render_fire()` itself is unchanged — it
already splats `fire_alpha` over a 3×CELL area; the tighter kernel is what
changes its look.

**`src/graphics/Renderer.cpp` — `Renderer::render_parts()`, `PMODE_GLOW` block**
Vanilla drew the halo at one constant alpha (`5 * cola / 255`) out to
Manhattan distance 7 — a flat disc. The halo now uses
`realistic::GlowHaloAlpha(cola, dist)`: base alpha 12 (slightly brighter
near the core, so the falloff is visible) multiplied by a Gaussian
permille table, sigma ≈ 2.5 px — 1000, 923, 726, 487, 278, 135, 56, 20 for
distances 0–7 (Chebyshev distance, `max(|x|, |y|)`, for the diagonal arms).
Centre (192) and immediate neighbours (96) keep their vanilla weights.
`PMODE_BLUR` was left alone: it already has stepped alphas (30/20/10).

### 2. Lava glow scaled by temperature

**`src/graphics/Renderer.cpp` — `Renderer::render_parts()`, new block after
the colour-clamping block, before the finding-element highlight**
`LAVA::graphics()` returns a constant `firea = 40` and a life-driven body
colour that saturates, so temperature is the honest signal. Glow factor
`= clamp((temp − 700 K) / (2000 K − 700 K), 0.10, 1.0)`:
- 700 K is where LAVA's own life formula, `(temp − 700) / 7`, reaches 0 —
  dull-red floor, and the glow never fully vanishes (floor 0.10) so cooling
  lava does not pop to black.
- 2000 K is the full-glow ceiling; freshly placed lava (~1795 K) keeps
  ≈ 84% of its vanilla glow.
- `firea` and `firer/fireg/fireb` are multiplied by the factor; the body
  colour is multiplied by `0.35 + 0.65 * factor`, so a cooling crust dims
  less than its glow and stays readable as dark rock.

### 3. Liquid surface highlight / depth darkening

**Same new block in `Renderer::render_parts()`** — applies to any element
with `TYPE_LIQUID` in its `Properties`, except `PT_LAVA` (handled above).
- Surface: the `pmap` cell directly above is empty (`sim->pmap[ny-1][nx] == 0`,
  or the particle is on the top row) → each channel `+20`, capped at 255.
  Water `(32, 48, 208)` becomes `(52, 68, 228)` at the surface.
- Otherwise: count the run of same-type cells below (max 6) and darken
  3% per cell (max 18% darker at 6 deep). Cost is at most 6 `pmap` reads
  per liquid particle, only for liquids.
- This is a depth *proxy*, not Beer–Lambert absorption: there is no true
  per-cell depth, no light transport, and a surface under another liquid
  (e.g. water under oil) is not highlighted — only air above counts.

### 4. Smoke dissipation

**Same new block in `Renderer::render_parts()`** — `PT_SMKE` only.
`SMKE::graphics()` returns 1 (static, cached in `graphicscache` with
`firea = 75`, `FIRE_BLEND` only), so per-particle fading can only happen
here, on the local `firea`, after the cache lookup. Smoke with remaining
life fades over its last 90 frames (`kSmokeFadeLife`, ≈ 1.5 s):
`firea *= min(1, life / 90)`. Fire-created smoke starts at life 250–269,
so it holds full opacity for ~160 frames, then fades instead of popping
out when life hits 0.

**Caveat — `life == 0` smoke is left at full opacity.** Brush-drawn smoke
has `life == 0` (no `Create` function, default `life` is 0) and survives
indefinitely, because SMKE has `PROP_LIFE_KILL_DEC` but not
`PROP_LIFE_KILL` (the kill-on-zero branch requires the latter). Treating
`life == 0` as "about to die" would have made all brush-drawn smoke
invisible, so `life == 0` is treated as indefinite.

### 5. Heat shimmer — explicitly skipped

Not implemented. It would need a time-varying, per-pixel displacement of
the finished frame driven by the air-heat field (`sim->hv`), i.e. a
full-screen resample every frame. The renderer has a warp path
(`render_gravlensing`, `DISPLAY_WARP`), but it is driven by gravity, not
heat, and repurposing it was not trivial within this pass. No shimmer
code exists anywhere in this change.

## Constants (all in `src/graphics/RealisticVisuals.h`)

| Constant | Value | Why |
|---|---|---|
| `kFireAlphaFalloff` | `0.12f` (was unnamed `0.10f`) | Gaussian fire-splat exponent; sigma ≈ 2.04 px |
| `kGlowHaloBaseAlpha` / `kGlowHaloPermille[8]` | `12`, `{1000,923,726,487,278,135,56,20}` | Halo falloff ≈ Gaussian, sigma ≈ 2.5 px |
| `kLavaGlowTempMin` / `kLavaGlowTempMax` | `700 K` / `2000 K` | Glow floor = LAVA life-zero temp; ceiling near spawn temp |
| `kLavaGlowMinFactor` / `kLavaBodyMinFactor` | `0.10` / `0.35` | Cooling lava stays faintly visible / readable |
| `kSmokeFadeLife` | `90` frames | Fade-out tail, ≈ 1.5 s |
| `kLiquidSurfaceHighlight` | `+20` / channel | Subtle surface lift |
| `kLiquidDepthMax` / `kLiquidDepthDarkenPerCell` | `6` cells / `3%` | Max 18% darker at depth |

## Scope / gating

The new per-particle block runs only when `realisticVisuals` is on **and**
`colorMode == COLOUR_DEFAULT`. `COLOUR_HEAT`, `COLOUR_LIFE`,
`COLOUR_GRAD` and `COLOUR_BASC` already remap colour by temperature/life
and are not double-scaled. The finding-element highlight still dominates
(the block runs before it). `PowderToyRenderer.cpp` was **not** changed:
it default-constructs `RendererSettings`, so it gets `realisticVisuals =
true` automatically. `Renderer.h` was **not** changed — no new members
were needed.

## Files changed / created (this area only)

- Edited: `src/graphics/Renderer.cpp` (include, `prepare_alpha` constant,
  `PMODE_GLOW` falloff, new lava/smoke/liquid block in `render_parts()`),
  `src/graphics/RendererSettings.h` (`realisticVisuals` flag).
- Created: `src/graphics/RealisticVisuals.h` (constants + `GlowHaloAlpha()`),
  this file.
- Not changed: `src/PowderToyRenderer.cpp`, `src/graphics/Renderer.h`,
  `src/graphics/Graphics.cpp`, anything under `src/simulation/`,
  `~/workspace/powder-toy/`, `~/workspace/tpt-rust/`. No GitHub repo created.
  (Note: the working fork already contains other areas' uncommitted work —
  e.g. `src/simulation/elements/{ACID,CO2,O2}.cpp`,
  `src/simulation/RealisticChemistry.h`, `RealisticLiquids.h` — that is
  not this area's work and was not touched.)

## Still simplified

No ray tracing, no real shadows, no global illumination, no refraction,
no specular model, no heat shimmer. Fire falloff is a 2-D Gaussian splat,
not volumetric emission; lava "temperature glow" is a linear ramp between
two chosen temperatures, not black-body radiation; liquid shading is a
top-surface test plus a same-type run count, not a depth buffer or
light-transport model; smoke fading keys off `life`, which for
brush-drawn smoke is 0 (indefinite) rather than a real age.

## Expected visual outcomes

- Fire: hot core with a halo that visibly fades with distance instead of
  a uniform bright disc; overlapping flames still accumulate.
- Lava: freshly placed lava looks near-vanilla; as it cools its glow
  shrinks faster than its body colour, ending as a faintly glowing dark
  crust rather than a uniformly bright orange pool.
- Water/oil pools: a slightly lighter top line and a gentle darkening
  with depth (up to ~18%); single particles and thin films are almost
  unchanged.
- Smoke: fire-generated smoke thins and fades over its last ~1.5 s
  instead of vanishing in one frame; brush-drawn smoke is unchanged.
- Cost: a handful of integer ops per particle plus ≤ 6 `pmap` reads per
  liquid particle; the glow loop does one table lookup per halo pixel
  instead of reusing a constant. No new allocations, no new passes.

## API uncertainties (for the build agent)

- `PT_LAVA` / `PT_SMKE` / `TYPE_LIQUID` / `TYP()` / `sim->pmap` are used
  exactly as existing code in the same function uses `PT_SOAP`, `PT_STKM`,
  `TYP(sim->pmap[…])` and `elements[t].Properties`; they come from the
  generated element-numbers header and `simulation/ElementDefs.h`, both
  already included. No new includes beyond `RealisticVisuals.h` (same
  directory as `Renderer.cpp`, found via the quoted-include search path,
  like `Gradient.h`).
- `realistic::GlowHaloAlpha()` returns `int`; it is passed as the alpha
  argument of `RGBA(colr, colg, colb, alpha)` exactly as the old constant
  `cola1` was.
- The new header was syntax-checked standalone with
  `g++ -std=c++17 -fsyntax-only`; the full project was **not** built here.
- The smoke `life == 0` behaviour (brush-drawn smoke never dies) was
  verified by reading `Simulation.cpp`'s life-decay block
  (`PROP_LIFE_KILL_DEC` vs `PROP_LIFE_KILL`) and `SMKE`'s element
  definition, not by running the game.

## v0.4 — heat shimmer: honest alternative, not the real pass

Outcome: **ALTERNATIVE** (per-particle heat glow wobble on LAVA only).
This is **not** a full heat shimmer, and it must not be described as
one. The full resample pass remains undone, for a file-scope reason,
not for lack of trying — see §v0.4.1.

### v0.4.1 Why the real resample pass cannot be done in the default view (yet)

The v0.3 analysis (`REALISM-visuals-v03.md` §1, `RealisticVisuals.h`
§ Heat shimmer) still holds, and this worker verified each point
against the current tree:

- A real shimmer displaces the air *above* a heat source. It needs a
  resample pass over a **retained pre-shimmer frame**: render the frame
  once, keep the copy, then re-sample each pixel from a horizontally
  offset position driven by the heat below it
  (`HeatShimmerOffsetX(x, y, tick)`, offsets in [−2, +2] px, 800 K
  threshold — the table and predicate are ready in
  `RealisticVisuals.h` and are left in place for the worker that wires
  the pass in).
- Today only `DISPLAY_WARP` keeps such a copy (`warpVideo` in
  `Renderer::RenderSimulation()`, `src/graphics/Renderer.cpp:45`), and
  the only resample pass in the renderer is `render_gravlensing()`,
  which warps by the *gravity* field — it cannot express a heat-driven
  warp, and it only runs under `DISPLAY_WARP`, while shimmer must also
  run in the default view.
- `render_parts()` draws one particle pixel at a time and never sees a
  resample target, so no per-particle code can displace the air above a
  heat source — displacing a hot particle's own pixel would be a wobble
  of the flame itself, not shimmer.
- The pass needs, concretely: (a) a new `Renderer::render_heatshimmer()`
  method plus a retained-frame member in `Renderer.h`, (b) the call site
  in `Renderer::RenderSimulation()` after `render_fire()` and before
  `draw_other()`, gated on `realisticVisuals && heatShimmer &&
  colorMode == COLOUR_DEFAULT && !(displayMode & DISPLAY_WARP)`, and
  (c) a per-CELL "hottest particle below" map built from the hot
  particles. All of that lives in `Renderer.cpp` / `Renderer.h`,
  which are outside this worker's file scope (element files,
  `RealisticThermal.h`, `RealisticVisuals.h`, docs only). A warp-mode
  variant (heat-driven offset inside `render_gravlensing()`) would need
  the same files, so it was equally out of scope.
- **Estimated cost of the real pass (not measured — it was not built):**
  one extra full-frame copy per frame plus one full-frame resample over
  612×384 ≈ 235k px, the same order as `render_gravlensing()` — i.e.
  roughly double the cost of the warp path when active. The task's
  early-out is straightforward and should be kept: scan for hot
  particles first (or maintain a hot-particle count in the sim) and skip
  both the copy and the resample entirely when no particle above 800 K
  is on screen, so the cost is ~0 in ordinary scenes. The offset lookup
  itself is already table-driven (`HeatShimmerOffsetX`, no per-pixel
  `sin()`).

### v0.4.2 What was done instead: heat glow wobble (LAVA only)

- `RealisticVisuals.h`: new `realistic::HeatGlowWobblePermille(x, y, tick)`,
  1000 ± 100 permille — the same travelling diagonal wave as
  `HeatShimmerOffsetX` (phase `(x + 2y + 2·tick) / 256` of a cycle),
  read as a glow factor instead of a pixel offset. It reuses the shared
  `SinTablePermille`, so there is no libm call per particle.
- `LAVA.cpp` `graphics()` only: while the lava is hotter than the 800 K
  shimmer threshold (`HeatShimmerActive(cpart->temp)`), `firea` (40) is
  scaled by the wobble factor — the glow above hot lava breathes ±10%
  as the wave passes (36–44 alpha). The body colour is untouched, so the
  crust/temperature colouring from v0.1–v0.3 is unaffected.
- Gating: `realisticVisuals && heatShimmer` (read via `gfctx.ren`, the
  same path other elements use — precedent: `EMBR.cpp`, `GRAV.cpp` for
  `gfctx.sim->currentTick`). `heatShimmer` defaults OFF
  (`RendererSettings.h:48`) and previously gated nothing; it now gates
  something real for the first time, and the full pass can reuse the same
  toggle later. With the toggle off (the default) there is no behaviour
  change at all.
- Verified by a standalone check (`/tmp/v04-check.cpp`, compiled
  against the real headers): wobble range exactly 900..1100 permille
  over a 64×64×64 (x, y, tick) sample; threshold behaviour
  `active(800) = false`, `active(801) = true`.
- Cost: one sine-table lookup per hot LAVA particle per frame, only when
  gated on. No new allocations, no new passes, no `pow()`/`exp()`/`sqrt()`.

### v0.4.3 What is still missing (for the renderer worker)

- The real resample pass (§v0.4.1): retained pre-shimmer frame,
  `render_heatshimmer()`, per-CELL heat map, early-out.
- FIRE and every other hot element: `FIRE.cpp` is outside this worker's
  scope, so the wobble does not apply to flames — the most visible heat
  source. The wobble helper is element-agnostic, so a later worker can
  wire the same one-line pattern into `FIRE.cpp` `graphics()` (or, much
  better, into the real pass, which covers all hot particles at once).
- No GUI checkbox for `heatShimmer` (still `gui/` out of scope, as in
  v0.3); the flag is flipped via `RendererSettings` / presets.
- The "Still simplified" section above still applies: no refraction, no
  light transport — and now, explicitly, no spatial heat shimmer either.
  The wobble is a glow pulsation, not refraction.
