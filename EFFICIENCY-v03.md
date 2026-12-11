# EFFICIENCY-v03.md — worker C (visuals + efficiency), v0.3

Scope: renderer + simulation hot paths as they affect rendering, in
`src/graphics/Renderer.cpp`, `src/graphics/RealisticVisuals.h`,
`src/graphics/RendererSettings.h` only. No full build was run (a full
meson build takes ~10 min and other workers are building); profiling is
by code reading, plus one standalone micro-benchmark in `/tmp`
(`v03-bench.cpp`, not in the repo). Nothing below claims a measured
frame-time improvement — see §5.

## 1. Profiling method

Read `Renderer::render_parts()` (the per-particle loop, ~700 lines),
`Renderer::render_fire()`, `Renderer::prepare_alpha()`,
`Renderer::render_gravlensing()`, and the `RGB::Add`/`Blend` fast paths
in `src/graphics/Pixel.h`. Ranked per-particle costs by operation count
and by whether the work is done for every particle or only a subset:

| Hot spot | Who pays | Cost |
|---|---|---|
| `PROP_HOT_GLOW` tint, `Renderer.cpp` | every hot particle (temp > HighTemp − 800) | 3× libm `sin()` (double) per particle per frame |
| `PMODE_GLOW` halo, `Renderer.cpp` | every glowing particle | up to 96 `AddPixel` calls (each: clip check + unpack + add + pack + write) |
| Liquid depth scan, realistic block | every non-surface liquid particle | up to 6 `pmap` reads |
| `COLOUR_LIFE` / `COLOUR_GRAD` | only in those colour modes | `sqrt` + `sin` per particle |
| `prepare_alpha()` | once per settings change / construction | `expf` per kernel cell — not per frame, not per particle |
| `render_fire()` | every frame | full `XCELLS × YCELLS` loop, but skips cells with no fire (`if (r \|\| g \|\| b)`) |

## 2. Win 1 — hot-glow `sin()` → table lookup (Renderer.cpp + RealisticVisuals.h)

The `PROP_HOT_GLOW` tint computed `sin(θ)`, `sin(4.55θ)`,
`sin(2.22θ)` per hot particle, where `θ = π·caddress / (HighTemp+800)`.
Replaced with `realistic::SinTablePermille()`: one 2048-entry table,
sin × 1000, built once on first use (static init, `std::sin` at build
time only — never per particle).

```cpp
colr += realistic::SinTablePermille(theta) * 226 / 1000;
colg += -realistic::SinTablePermille(theta * 4.55) * 34 / 1000;
colb += -realistic::SinTablePermille(theta * 2.22) * 64 / 1000;
```

Correctness bound (checked, not assumed): nearest-entry error is at
most ~0.0016 in sin, so a tint channel differs from the libm value by
**at most 1 LSB**. Over 1,000,000 random (HighTemperature, temp) samples
(620,589 hot), 214,104 differed in at least one channel, always by
exactly 1. The simulation is untouched — rendering only, no particle
data written. This is the one win that is not bit-identical; everything
else below is.

Micro-benchmark (`/tmp/v03-bench.cpp`, g++ 13.3.0, `-O2 -std=c++20`,
20M iterations × 3 reps, this VM — 1.5 shared CPUs):

| | ns per hot particle (3 trig ops) |
|---|---|
| old: 3× `sin()` | 58.78 (first run 61.03) |
| new: 3× table lookup | 6.23 (first run 6.30) |
| speedup | **9.44×** (first run 9.69×) |

At, say, 5,000 hot particles/frame that is ~0.29 ms/frame saved in
this cost alone. No frame time was measured (no build/run available to
this worker), so that is arithmetic on the micro-benchmark, not a
frame-time claim.

## 3. Win 2 — skip zero-alpha glow-halo pixels (Renderer.cpp)

In the `PMODE_GLOW` halo loop, each x-slice now starts with
`if (haloAlpha == 0) continue;`. This is **bit-identical**: `RGB::Add`
with alpha 0 adds `0 * channel / 0xFF` (`Pixel.h`), i.e. the identity,
and the diagonal alpha for an x-slice never exceeds the cardinal
`haloAlpha` (it uses `max(x, y) ≥ x` and the falloff table is
non-increasing), so a zero cardinal alpha means the whole slice is
no-ops. The loop does up to 96 `AddPixel` calls per glowing particle;
the skip fraction (counted by replicating the loop exactly in the
micro-benchmark) is:

| cola | halo AddPixels skipped |
|---|---|
| 0–42 | 96/96 (100%) — the whole halo |
| 43–63 | 48/96 (50%) |
| 100–150 | 12/96 (12%) |
| 200–255 | 0/96 (0%) |

Dim glows (the common case for embers, sparks, faint elements) skip
most or all of the halo; bright glows pay one integer compare per
x-slice and nothing else. No timing was measured for this win — it is a
proven no-op elimination, not a measured speedup.

## 4. Cost audit of the v0.3 visual additions

No new per-particle `exp()` / `pow()` / `sin()` anywhere. Per-particle
added cost, all behind `realisticVisuals && colorMode == COLOUR_DEFAULT`:

- LAVA crust: a few float multiplies per lava particle.
- FIRE flicker: one table lookup + one integer multiply per fire particle.
- SMKE thinning: three integer multiplies per fading smoke particle.
- Liquid bottom shadow: one integer multiply, reusing the existing depth
  scan — zero extra `pmap` lookups.
- Heat shimmer: zero per-frame cost — helper-only, not wired in.

## 5. What was NOT changed, and why

- **`COLOUR_LIFE` / `COLOUR_GRAD` trig (`sqrt` + `sin` per particle).**
  Those run only in non-default colour modes, i.e. not on the default
  path, and the table swap would change their output values. Left for a
  round that owns those modes.
- **`prepare_alpha()` `expf`.** Runs once per construction / settings
  change, not per frame. Not hot.
- **`render_fire()` full-cell loop.** Already skips empty cells
  (`if (r || g || b)`); the remaining work is the splat itself.
  Restructuring it (e.g. a sparse cell list) would be a renderer
  rewrite for an unmeasured gain.
- **Per-cell liquid-depth cache.** Considered: caching the depth scan
  per cell per frame would save up to 6 L1-hot `pmap` reads per
  non-surface liquid particle, but the saving is microseconds (the reads
  are cache-hot integers), and it needs renderer state — a
  `Renderer.h` change, which is outside this worker's files — or a
  function-local static with a frame stamp. Rejected as poor
  value/risk. The bottom shadow instead reuses the existing scan.
- **Off-screen / settled-particle early-outs.** Off-screen particles
  are already skipped at the top of the loop (bounds check on `nx, ny`).
  There is no renderer-visible "settled" flag; inventing one would mean
  sim-side state, outside this worker's scope.
- **No full build, no frame-time measurement.** `g++ -fsyntax-only`
  passed on all three touched files (see §6); the game was never run by
  this worker, so no fps / frame-time number is claimed anywhere in
  this file.

## 6. Verification

- `g++ -fsyntax-only -std=c++20 -I src -I /tmp/gen
  src/graphics/Renderer.cpp` — exit 0, no output. (`/tmp/gen` holds
  `ElementNumbers.h` / `ToolNumbers.h` generated from the meson
  templates + element/tool lists, read-only, only so the syntax check
  could run without a configured build dir.)
- `g++ -fsyntax-only` on `RealisticVisuals.h` and `RendererSettings.h`
  — exit 0 (only the benign `#pragma once in main file` warning from
  compiling a header standalone).
- Micro-benchmark source: `/tmp/v03-bench.cpp`, binary `/tmp/v03-bench`
  (ephemeral; rerun with `g++ -O2 -std=c++20 /tmp/v03-bench.cpp -o
  /tmp/v03-bench && /tmp/v03-bench`).
- `git status` confirms only the three owned files were modified by
  this worker; no other worker's files were touched.
