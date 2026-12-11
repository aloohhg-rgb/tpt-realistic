# REALISM-visuals-v03.md — worker C (visuals + efficiency), v0.3

All items are rendering-only: nothing here writes to `graphicscache` or
to particle data. Every wired-in effect is gated by
`RendererSettings::realisticVisuals` (verified: it already exists in
`src/graphics/RendererSettings.h`, default ON) **and** by
`colorMode == COLOUR_DEFAULT` — heat/life/gradient/basic colour modes
remap colour already and must not be double-scaled. No `gui/` files were
touched; there is no new GUI checkbox (RenderView is outside this
worker's scope).

## Status

| Item | Status | Where |
|---|---|---|
| Heat shimmer | **Helper-only** — table + predicate + documented integration point; nothing on screen shimmers yet | `RealisticVisuals.h` (§ Heat shimmer); gate `RendererSettings::heatShimmer` (dormant, default OFF) |
| Lava crust darkening with age | **Done, wired in** | `Renderer.cpp`, `render_parts()`, realistic block, `PT_LAVA` branch |
| Fire glow flicker | **Done, wired in** | `Renderer.cpp`, `render_parts()`, realistic block, new `PT_FIRE` branch |
| Liquid bottom shadow / depth darkening | **Done, wired in** (reuses the existing depth scan; zero extra `pmap` lookups) | `Renderer.cpp`, `render_parts()`, realistic block, `TYPE_LIQUID` branch |
| Smoke thinning with age | **Done, wired in** (extends the v0.2 fade) | `Renderer.cpp`, `render_parts()`, realistic block, `PT_SMKE` branch |
| `realisticVisuals` toggle | **Verified existing**; all new effects wired behind it | `RendererSettings.h:43` |
| GUI toggle | **Not added** — deliberately; a one-line `RendererSettings.h` field exists for shimmer (see below), `gui/` is out of scope | — |

## 1. Heat shimmer — helper-only (not wired in)

Previous rounds explicitly skipped this, and it stays unwired in v0.3 —
deliberately, not for lack of trying. What exists:

- `realistic::kHeatShimmerTempThreshold` = 800 K; `HeatShimmerActive(temp)`
  (`temp > 800`).
- `realistic::HeatShimmerOffsetX(x, y, tick)`: 256-entry sine table,
  offsets in [−2, +2] px, travelling diagonal wave
  (`(x + 2y + 2·tick) & 255`), no per-pixel `sin()`. Verified in the
  micro-benchmark: observed offsets −2..+2, `active(800) = false`,
  `active(801) = true`.
- `RendererSettings::heatShimmer` (default OFF): the future gate. It
  currently gates nothing — documented as dormant at the declaration.

Why not wired in:

- The existing distortion path, `Renderer::render_gravlensing()`, warps
  by the *gravity* field and only runs under `DISPLAY_WARP`; it cannot
  express a heat-driven warp, and shimmer must also run in the default
  view.
- A real shimmer displaces the air *above* a heat source.
  `render_parts()` draws one particle pixel at a time and never sees a
  resample target, so displacing a hot particle's own pixel there would
  be a wobble of the flame itself, not shimmer — a hack, not the effect.
- What it needs is a resample pass over a retained pre-shimmer frame.
  Today only `DISPLAY_WARP` keeps such a copy (`warpVideo`); adding one
  for the default view costs one extra full-frame copy per frame plus one
  full-frame resample (~235k px, same order as `render_gravlensing`).
  That is a renderer change, not a table change, and it was not made here.

Exact integration point (for the worker that wires it in): a new
`Renderer::render_heatshimmer()` in `Renderer::RenderSimulation()`,
called after `render_fire()` and before `draw_other()`, gated on
`realisticVisuals && heatShimmer && colorMode == COLOUR_DEFAULT &&
!(displayMode & DISPLAY_WARP)`. It needs (a) a retained copy of the
frame before shimmer, and (b) a per-CELL "hottest particle below" map
built from the hot particles, so each pixel's horizontal offset comes
from `HeatShimmerOffsetX(x, y, sim->currentTick)` keyed on the heat in
its column. `sim->currentTick` is the clock (it lives on
`RenderableSimulation`, so the renderer can read it; `frameCount` cannot
— it is on `Simulation` only).

## 2. Lava crust darkening with age — done

Extends the v0.1/v0.2 glow/body scaling. As lava cools, the body colour
is pulled toward dark basalt crust (48, 36, 30) and darkened further:
`crustMix = (1 − glowFactor) × 0.45`, applied after the existing
`bodyFactor`. Fresh lava is untouched; lava at the glow floor is ~40%
crust-coloured.

Worked example (from the existing constants: glow floor 700 K, ceiling
2000 K, body floor 0.35): fresh lava at 1795 K → `glowFactor` 0.84,
`crustMix` 0.07 (negligible); lava cooled to 800 K → `glowFactor` 0.10
(floor), `bodyFactor` 0.42, `crustMix` 0.41.

Age proxy — verified, not assumed: neither `life` nor `tmp` is free for
LAVA.

- `life` is recomputed from temperature every frame in
  `Simulation::TransitionPhase` (`life = (temp−700)/7`, clamped 0..400),
  and LAVA's own `graphics()` uses it for colour — it *is* temperature,
  not age.
- `tmp` is the THRM/PLUT fuel counter: `Element_FIRE_update` (LAVA case)
  decrements it while the lava is a heat source (`ctype == PT_THRM /
  PT_PLUT && tmp > 0` → `temp = 3500 / MAX_TEMP`).

So temperature, via the existing `glowFactor`, is the age proxy. No
particle field is read or written beyond what the v0.2 code already
read.

## 3. Fire glow flicker — done

`PT_FIRE` branch in the realistic block. `firea` is scaled by
`realistic::FireFlickerPermille(sim->currentTick, nx, ny)`: a 64-entry
table, 880..1120 permille (±12%, all 64 entries sampled in the
micro-benchmark: observed 887..1119), built once from a fixed LCG seed
so it is identical on every run and platform. The phase mixes the sim
tick with position, so neighbouring flames flicker out of phase and one
flame's brightness wanders with a ~1 s period at 60 fps.

Only `firea` is scaled: FIRE draws no body pixel (`PMODE_NONE` +
`FIRE_ADD`), so its whole visual is the glow splat. The result is
clamped at 255 (the table tops out at 1120 permille), so `firea` stays
in 224..255 — flicker mostly dims, occasionally full bright. The clock
is `sim->currentTick` (`RenderableSimulation`, incremented once per sim
tick; already used as a time source by GRAV's `graphics()`).

## 4. Liquid bottom shadow — done

In the `TYPE_LIQUID` non-surface branch, after the existing depth scan
(same-type cells below, capped at 6): if the scan stopped before the
cap, the cell below is not the same liquid (or is the screen edge) —
the bottom of the body — so the colour keeps only 90% more
(`kLiquidBottomShadowKeep = 90`). It reuses the depth scan; **zero extra
`pmap` lookups**. Net effect for water (32, 48, 208): a bottom cell at
depth 0 keeps 90% (~29, 43, 187); a bottom cell at depth 3 keeps
(100−9)×90% = 81% (~26, 39, 169); deep interior (depth 6, scan hit the
cap) gets no shadow, as before. LAVA is unaffected — it takes the glow
branch above, not the liquid branch.

## 5. Smoke thinning with age — done

Extends the v0.2 fade (remaining life < 90 frames fades `firea` to 0;
`life == 0` smoke is indefinite brush smoke and stays at full opacity):
the glow colour (`firer/fireg/fireb`, constant 55 from SMKE's static
`graphics()`) now dims with the same fade factor, so a dying puff greys
out instead of keeping a constant-colour halo while its alpha falls.
`cola` is untouched — SMKE draws no body pixel (`PMODE_NONE`), its
opacity lives in `firea`.

## 6. What was deferred

- **Heat-shimmer wiring** (see §1): needs a retained pre-shimmer frame
  + a resample pass; helper + integration point only in v0.3.
- **GUI checkbox** for `realisticVisuals` / `heatShimmer`: `gui/` is
  out of scope for this worker. Both flags exist in
  `RendererSettings.h` and can be flipped by GameModel / presets; the
  shimmer flag is dormant until the pass exists.
- **Per-cell liquid-depth cache** and other renderer restructures: see
  `EFFICIENCY-v03.md` §5.

## 7. Verification

- `g++ -fsyntax-only -std=c++20 -I src -I /tmp/gen
  src/graphics/Renderer.cpp` — exit 0, no output (`/tmp/gen` holds
  `ElementNumbers.h` / `ToolNumbers.h` generated from the meson
  templates + element/tool lists, read-only, only so the syntax check
  could run without a configured build dir). Same for
  `RealisticVisuals.h` and `RendererSettings.h` (exit 0).
- Table behaviour checked by the standalone micro-benchmark
  (`/tmp/v03-bench.cpp`): shimmer offsets −2..+2, threshold behaviour at
  800/801 K, flicker range 887..1119 over all 64 entries.
- The game was never run by this worker (no full build); the visual
  effects above were verified by code inspection + the table checks, not
  by screenshots. Xvfb visual confirmation is still open — see the
  integration-risk note in the handoff report.
