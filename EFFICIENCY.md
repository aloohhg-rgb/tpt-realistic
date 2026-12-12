# EFFICIENCY.md — Core-physics efficiency round (2026-12-11)

Scope: `src/simulation/Simulation.cpp` (heat conduction in
`TransitionPhase` + the `UpdateParticles` loop only),
`src/simulation/Air.cpp`, `src/simulation/Air.h`, and
`src/simulation/RealisticThermal.h` (cached tables). Element files,
`RealisticChemistry.h`, `RealisticLiquids.h` and `Renderer.cpp` were
not touched (other workers own them).

**Headline: no behaviour change.** Every optimisation in this round
returns bit-identical values to the code it replaced — verified by a
standalone test that compares the new cached tables against the old
per-pair evaluation for all 512 types and all 262,144 type pairs
(see §4). Temperatures, phase transitions, pressure and wind are
unchanged; only the per-frame cost changes. No new allocations, no
new passes over particles or air cells, no parallelism, no change to
the 4-phase / double-buffer logic.

## 1. Profiling note (what was measured or reasoned, before optimising)

No full-game frame-rate measurement was possible in this round (see
§5: the VM no longer has meson/ninja/SDL/jsoncpp installed, only
~330 MB free RAM, and another worker is building/running in
parallel). The hot paths below were identified by reading the code
and confirmed with targeted microbenchmarks of the exact old vs new
code paths (§4), compiled with the project's own flags
(`g++ 13.3.0 -std=c++20 -O2`).

Per-frame work, in cost order (reasoned from the code; grid sizes
are XCELLS = 153, YCELLS = 96, so NCELL = 14,688 air cells):

1. **`Simulation::TransitionPhase` heat conduction**
   (`Simulation.cpp`, pairwise exchange block). Runs for every
   non-insulator particle, every frame (v0.1 removed the vanilla
   `HeatConduct/250` chance gate for neighbour conduction). Per
   particle it did:
   - `RealisticThermal::PropsForType(t)` — a **linear search over
     the 15-entry material table**, plus `ThermalDiffusivity()`
     (a division) and `VolumetricHeatCapacity()` (a multiply).
   - Per conducting neighbour (up to 8): the same linear search
     again, a second `ThermalDiffusivity()` division, a harmonic
     mean (another division), and `ExchangeFraction()` — a **`sqrt`
     per pair per frame**. In a hot, dense scene that is up to ~9
     linear searches and ~8 sqrt/divide pairs per particle per
     frame, for inputs that never change during a run: a pair's
     exchange fraction depends only on the two element types
     (material properties are temperature-independent in this fork,
     and the fallback depends only on the static per-type
     `HeatConduct`).
   - The `|dt| < 0.01 K` early-out already ran *before* the
     neighbour lookup, so pairs at (near-)equal temperature were
     already cheap. The remaining cost was concentrated in pairs
     with a real temperature difference — exactly the hot scenes.
2. **`Simulation::UpdateParticles`** (`Simulation.cpp`). The main
   loop reads `elements[t]` (~20 times per particle: `Properties`,
   `AirLoss`, `AirDrag`, `HotAir`, `Loss`, `Advection`,
   `Diffusion`, `Update`). `elements` is
   `std::array<Element, PT_NUM>` and `Element` is a large struct,
   so each access is an address computation plus a load; the
   compiler cannot freely hoist it across the calls in the loop
   (`GetNeighbourhood`, `TransitionPhase`, the element `Update`
   function). No per-particle heap allocation exists anywhere in
   this loop — `Neighbourhood` is a stack struct with a
   `std::array<int, 8>` — so there was nothing to fix there.
   `GetNeighbourhood` does one 3×3 `pmap` scan per particle; that
   scan is also consumed by `TransitionPhase` and `MovementPhase`,
   so it is not redundant work, just inherent.
3. **`Air::update_air` final advection loop** (`Air.cpp`). Per cell:
   a 3×3 kernel convolution (9 taps × 3 fields) with **four bounds
   comparisons per tap**, the far-away advection walk, and — when
   `vorticityCoeff > 0` (default 0.1) — **five `vorticityBmap()`
   calls per cell** (centre + 4 neighbours), each re-reading the
   same velocity cells and re-testing `bmap_blockair`. That is
   ~73,000 `vorticityBmap` calls per frame, ~5× the work needed:
   vorticity is a pure function of `(vx, vy, bmap_blockair)`.
4. **`Air::update_airh`** (`Air.cpp`). Same 3×3 kernel with the
   same per-tap bounds checks, plus a `GetGravityField()` call per
   interior cell (needed — the Newtonian-gravity term reads the
   per-cell `gravOut.force` arrays, so it cannot be hoisted; see
   §6) and the far-away walk.
5. **Fork-added pressure smoothing pass** (`Air.cpp`, v0.1). One
   extra pass over interior cells plus a row `memcpy` (~58 KB).
   Measured by reasoning only: ~14,688 cells × ~6 flops plus one
   memcpy — negligible next to the two 3×3 convolutions, and it
   cannot be fused into the pressure or velocity loops without
   changing Jacobi → Gauss-Seidel semantics (the smoothing must
   read the fully-updated `pv`). Left as is.
6. **`sd.IsHeatInsulator()`** (per particle + per neighbour) is a
   real (non-inline) call in `SimulationData.cpp`, but its body is
   three cheap comparisons; inlining it would require editing
   `SimulationData.h`, which is outside this round's file scope.
   Left as is; cost is small next to (1).

Deliberately **not** attempted this round: settled/inactive-chunk
skipping (TPT has no per-chunk activity tracking for particles or
air; adding it would be a large, invasive change to `pmap`/air
bookkeeping), and any SPH / Navier–Stokes rewrite (explicitly out
of scope for this round).

## 2. Optimisations made

### 2.1 Cached thermal tables — `RealisticThermal.h`

- `CachedProps(type)` → `CachedThermal { diffusivity, volHeatCapacity }`:
  one `std::array<CachedThermal, PT_NUM>` (512 × 8 B), built once
  on first use from `PropsForType()` / `FallbackProps()` via the
  same `ThermalDiffusivity()` / `VolumetricHeatCapacity()` calls.
- `PairExchangeFraction(t1, t2)`: one
  `std::array<std::array<float, PT_NUM>, PT_NUM>` (512² × 4 B =
  **1 MiB static storage**), built once on first use by evaluating
  the exact old expression (harmonic-mean diffusivity, then
  `ExchangeFraction()`) for every type pair.
- Both are function-local statics: initialisation is thread-safe,
  they are read-only after construction, and they are
  deterministic (built from compile-time constants plus the static
  element definitions, which never change at runtime).
- The GEL insulation factor is **not** baked in: it varies per
  particle (`tmp` 0–100), so `Simulation.cpp` still multiplies the
  cached pair fraction by `gel_factor` per particle, as before.
- Consequence for future work: if temperature-dependent k/cp are
  ever added, the pair table must go (a pair's fraction would then
  depend on both particles' temperatures) and only the per-type
  cache can stay. See `REALISM-core-physics.md`.

### 2.2 Conduction loop uses the caches — `Simulation.cpp`, `TransitionPhase`

- The per-particle `PropsForType(t)` + fallback + `ThermalDiffusivity`
  + `VolumetricHeatCapacity` block is now one call:
  `RealisticThermal::CachedProps(t).volHeatCapacity`.
- The per-neighbour `PropsForType(rt)` + fallback + `ThermalDiffusivity`
  + harmonic mean + `ExchangeFraction()` is now one call:
  `RealisticThermal::PairExchangeFraction(t, rt)`.
- Everything else is untouched: the vanilla conduction gating
  rules, the `|dt| < 0.01 K` early-out, the pair-equilibrium
  temperature `(c_i·T_i + c_n·T_n)/(c_i + c_n)`, the `frac <= 0`
  skip, the `restrict_flt(..., MIN_TEMP, MAX_TEMP)` clamps, and
  the GEL factor. `a_i` / `a_n` are no longer computed in this
  function at all — they live in the tables.
- Net effect per particle: 1 array index instead of a linear search
  + division. Per conducting neighbour pair: 1 array index instead
  of a linear search + 2 divisions + a sqrt.

### 2.3 Element-definition caching — `Simulation.cpp`, `UpdateParticles`

- `auto *el = &elements[t];` once per particle, after the
  `!t` check; all ~20 `elements[t].X` reads below
  (`Properties`, `AirLoss`, `AirDrag`, `HotAir`, `Loss`,
  `Advection`, `Diffusion`, `Update`) now use `el->X`.
- Re-fetched (`el = &elements[t];`) after `TransitionPhase` when
  `transitionOccurred`, because the type may have changed. The
  `!parts[i].type` check before the re-fetch guarantees the
  particle is still alive. `elements` is the static element array
  and is never invalidated, so the pointer stays valid.
- Reversible: delete the pointer and restore `elements[t]`; the
  change is purely mechanical.

### 2.4 Vorticity precompute — `Air.cpp`, `Air::update_air`

- New scratch array `float ovort[YCELLS][XCELLS]` in `Air.h`
  (~58 KB, same pattern as the existing `ovx`/`ovy`/`opv`/`ohv`).
- Before the final advection loop, when `vorticityCoeff > 0`,
  one pass computes `ovort[y][x] = vorticityBmap(sim, y, x)` for
  all cells. The loop below previously called `vorticityBmap`
  five times per cell (centre + 4 neighbours); it now reads the
  scratch array.
- Exactness: `vorticityBmap` is a pure function of `(vx, vy,
  bmap_blockair)`; the final loop writes only `ovx`/`ovy`/`opv`,
  never `vx`/`vy`/`bmap_blockair`, and the precompute runs after
  the velocity-adjustment loop (the last code that modifies
  `vx`/`vy`). Values are therefore identical, including at the
  borders (`vorticityBmap` returns 0 outside the interior, and the
  precompute stores exactly that). `ovort` is fully written before
  it is read whenever `vorticityCoeff > 0`, and never read
  otherwise, so it needs no constructor initialisation.
- Saves ~4 `vorticityBmap` calls per cell per frame (~58,000
  calls/frame at default settings).

### 2.5 Kernel bounds-check hoisting — `Air.cpp`, `update_airh` + `update_air`

- Both 3×3 kernel convolutions now compute once per cell
  `interior = (y >= 2 && y < YCELLS-2 && x >= 2 && x < XCELLS-2)`
  and use `(interior || (per-tap bounds test)) && !blocked` per
  tap. Interior cells have all taps in bounds by construction
  (taps land in `[1, YCELLS-2] × [1, XCELLS-2]`, which satisfies
  the original `> 0` / `< YCELLS-1` tests); border cells keep the
  original per-tap test. Same values; ~4 fewer comparisons per tap
  for ~93% of cells (the interior is 149 × 92 of 153 × 96 cells).
- The `bmap_blockair[h]` test is unchanged and still per tap.

### 2.6 What was NOT changed (and why)

- **No latent heat, no temperature-dependent k/cp, no gas-law
  pressure coupling** this round. Each needs behaviour changes
  whose validation cost exceeds this round: latent heat needs
  per-material latent-heat values plus edits to the phase-transition
  chain in `TransitionPhase`; temperature-dependent properties
  would invalidate the pair table in §2.1; an ideal-gas pressure
  term (`pV = nRT`) in `update_air` would change the feel of every
  hot scene and risks pressure/velocity oscillation with the
  existing explicit update. All three are costed as next steps in
  `REALISM-core-physics.md`.
- **No change to the pressure-smoothing pass, `GetGravityField`
  per-cell calls, `IsHeatInsulator`, or the air edge-damping
  loops** — see §1 (5)–(6) for why each was left alone.
- **No parallelism, no atomics, no chunk-activity tracking.**
  Determinism is preserved by construction (see §4).

## 3. Files changed / added

| File | Change |
|---|---|
| `src/simulation/RealisticThermal.h` | + cached per-type table + per-pair exchange-fraction table (§2.1); `#include <array>` |
| `src/simulation/Simulation.cpp` | conduction block uses the caches (§2.2); `UpdateParticles` caches `elements[t]` (§2.3) |
| `src/simulation/Air.cpp` | vorticity precompute (§2.4); kernel bounds hoist in `update_airh` and `update_air` (§2.5) |
| `src/simulation/Air.h` | + `ovort[YCELLS][XCELLS]` scratch array (§2.4) |
| `EFFICIENCY.md` | this file |
| `REALISM-core-physics.md` | core-physics realism status, deferred items with costs |
| `REALISM.md` | short §6 subsection + updated §7 performance bullet (no behaviour change) |

Not touched: `src/simulation/elements/*.cpp`,
`RealisticChemistry.h`, `RealisticLiquids.h`, `Renderer.cpp`,
`~/workspace/powder-toy/` (original, untouched),
`~/workspace/tpt-rust/` (abandoned, untouched). Nothing committed.

## 4. Measurements

**No full-game frame rate was measured** — see §5. What was
measured, honestly, is below. All microbenchmarks were run on this
VM (4 vCPU shared, ~330 MB free RAM) with `g++ 13.3.0 -std=c++20
-O2`, using the real `RealisticThermal.h` and a fake element table
(only `HeatConduct` matters for the fallback path).

### 4.1 Bit-identity of the cached tables (correctness, not speed)

Standalone test (`/tmp/test-bitidentity.cpp`, kept out of the repo):
compares `CachedProps(t)` against direct
`PropsForType`/`FallbackProps` + `ThermalDiffusivity` +
`VolumetricHeatCapacity`, and `PairExchangeFraction(a, b)` against
direct harmonic-mean + `ExchangeFraction`, for all types and pairs,
comparing raw float bits.

```
iron-iron frac = 0.25 (expect 0.25)
wood-wood  frac = 0.0186542
iron-wood  frac = 0.026308
water-water frac = 0.0198921
BIT-IDENTICAL: all 512 types, all 262144 pairs
```

So conduction results are unchanged by construction *and* by test.

### 4.2 One-time table-build cost (`/tmp/test-timing.cpp`)

| Step | Time |
|---|---|
| Per-type table build (first `CachedProps`) | 0.013 ms |
| Pair table build (first `PairExchangeFraction`, 262,144 sqrt evaluations) | 2.3 ms |
| Steady-state cached pair lookup | ~6.5 ns each |

The ~2.3 ms pair-table build happens once, on the first frame
that conducts heat. Memory: 1 MiB static (pair table) + 4 KiB
(per-type table) + 58 KB (`ovort` scratch in `Air`).

### 4.3 Old vs new per-pair / per-particle cost (`/tmp/test-timing2.cpp`)

Same machine/flags, 1M iterations each, identical type sequences:

| Path | Time / 1M | Per call |
|---|---|---|
| OLD pair evaluation (`PropsForType` ×2 + 2 divisions + harmonic mean + `sqrt`) | 31.1 ms | ~31 ns |
| NEW pair lookup (`PairExchangeFraction`) | 7.5 ms | ~7.5 ns |
| OLD self props (`PropsForType` + `ThermalDiffusivity`) | 8.9 ms | ~9 ns |
| NEW self cached props (`CachedProps`) | 7.5 ms | ~7.5 ns |

The loop overhead itself is ~7 ns, so the real saving is
**~24 ns per conducting neighbour pair** (the linear searches,
divisions and sqrt are gone) and ~1–2 ns per particle for the
self-props lookup. The self-props gain is small because the
15-entry linear search usually hits early; the pair gain is the
material one.

### 4.4 What this implies for frame time (estimate, NOT measured)

Frame-time saving ≈ 24 ns × (conducting neighbour pairs per
frame). The pair count is scene-dependent and was not measured
(no game build in this round), so these are order-of-magnitude
estimates only:

- Sparse/cool scene (~10k conducting pairs/frame): ~0.2 ms/frame.
- Hot, dense scene (~100k pairs/frame): ~2.4 ms/frame.
- Extreme lava/metal scene (~400k pairs/frame): ~10 ms/frame.

On top of that, the vorticity precompute removes ~58k
`vorticityBmap` calls/frame (each ~4 array reads + branches +
`bmap` tests) from `update_air`, and the kernel hoist removes ~4
comparisons × 9 taps × ~13,700 interior cells × 2 convolutions
≈ 1M comparisons/frame. None of these were isolated in a
frame-time measurement; the coordinator should re-measure with
the headless Xvfb method (§5) before claiming a frame-rate
improvement.

## 5. What was NOT built / tested (coordinator: please run this)

**The full game was NOT built and NOT run in this round.** Reason:
this VM no longer has the build dependencies installed
(`meson`, `ninja`, `libsdl2-dev`, `libjsoncpp-dev`, `liblua5.2-dev`
etc. are all absent — the v0.1 session installed them via apt, but
this VM appears to have been reset since), only ~330 MB RAM is
free, and another worker is active in parallel (a `-j1` build takes
~8.5 min and ~300+ MB; running it now risks OOMing the other
worker's work). Do not delete any `build/` directory belonging to
another worker.

What *was* verified instead:

- `RealisticThermal.h` (with the new tables) compiles clean:
  `g++ -fsyntax-only -std=c++20 -Isrc -I/tmp/gen
  /tmp/test-thermal.cpp` (test TU includes the header and calls
  both new functions). Note: `-std=c++20` is required — the
  project sets `cpp_std=c++20` in `meson.build`, and upstream
  `Pixel.h` does not compile as C++17.
- `Air.cpp` compiles clean:
  `g++ -fsyntax-only -std=c++20 -Isrc -I/tmp/gen
  src/simulation/Air.cpp`.
- `Simulation.cpp` compiles clean:
  `g++ -fsyntax-only -std=c++20 -include stack -Isrc -I/tmp/gen
  src/simulation/Simulation.cpp`. Two environment notes: (a)
  `ElementNumbers.h` / `ToolNumbers.h` are meson-generated
  headers — for the check they were regenerated into `/tmp/gen`
  from `src/simulation/ElementNumbers.template.h` /
  `ToolNumbers.template.h` with a small Python script (ids follow
  the meson lists; the generated files are **not** in the repo and
  must not be copied there — meson generates them into the build
  dir); (b) `json/json.h` was stubbed minimally in `/tmp/gen`
  (jsoncpp is not installed), and `-include stack` works around a
  **pre-existing** latent issue — `Simulation.cpp` uses
  `std::stack` without including `<stack>` and only compiles in
  the real build because a third-party header includes it
  transitively. That is upstream behaviour, not something this
  round introduced; no repo file was changed for it.
- Bit-identity test (§4.1) and microbenchmarks (§4.2–4.3) as above.
  The test sources live in `/tmp/test-bitidentity.cpp`,
  `/tmp/test-timing.cpp`, `/tmp/test-timing2.cpp`,
  `/tmp/test-thermal.cpp` (ephemeral; regenerate from §4 if needed).

**Exact commands for the coordinator** (from `REALISM.md` §6,
verified in v0.1 on this VM image — re-install deps first if the VM
was reset, per that section's apt list):

```sh
cd ~/workspace/tpt-realistic
meson setup build --buildtype=plain -Dcan_install=no -Dlua=lua5.2
ninja -C build -j1 powder        # ~8.5 min, -j1 only (RAM)
```

Then the headless Xvfb test from `REALISM.md` §6 (scene in
`run/autorun.lua`, screenshots at frames 30/600/1200, per-type
counts in `run/test-results.txt`). Suggested comparison scenes for
this round, to exercise the changed paths:

1. **Hot conduction scene** (exercises §2.1–2.2): a lava pool
   against iron/metal/stone/wood blocks — high conducting-pair
   count. Compare frame time vs the pre-round binary and confirm
   identical particle counts/temperatures at frames 30/600/1200
   (the bit-identity test predicts identical, but a full-run check
   catches any integration mistake, e.g. a stale `el` pointer).
2. **Windy scene** (exercises §2.4–2.5): fans + pressure sources,
   `vorticityCoeff` at its default 0.1 — compare `vx`/`vy`/`pv`
   fields (or screenshots of the air display) against the
   pre-round binary; they should match.
3. **Cold/quiet scene** (control): mostly stone at ambient
   temperature — exercises the `|dt| < 0.01 K` early-out path and
   confirms no first-frame hitch beyond the ~2.3 ms one-time table
   build.

Expected timings: build ~8.5 min (`-j1`); headless run to frame
1200 is seconds. If the full build is still too heavy, the
syntax checks above plus the bit-identity test are the fallback
evidence — but a real build + run is strongly recommended before
any push, because the syntax check stubs jsoncpp.

## 6. Limits / next steps

- **Measure properly.** The frame-time estimates in §4.4 need the
  Xvfb headless run (§5) on a machine with the game built, same
  scene, same frame count, before/after. The biggest unknown is
  the conducting-pair count per frame in realistic scenes.
- **`IsHeatInsulator` inlining.** Would need `SimulationData.h`
  (outside this round's scope). Small gain; do it together with
  any future `SimulationData` touch.
- **`GetGravityField` per cell in `update_airh`.** Cannot be
  hoisted as long as the Newtonian term reads per-cell
  `gravOut.force` arrays. If Newtonian gravity is off (no NGRAV /
  no custom gravity), the field is constant per mode — a
  "Newtonian gravity active?" flag, computed once per frame in
  `DispatchNewtonianGravity`, could let `update_airh` (and
  `GetNeighbourhood`) skip the per-cell array reads. Needs care:
  the flag must be exactly right or convection breaks in radial /
  Newtonian scenes.
- **Settled-chunk skipping.** TPT has no activity tracking; adding
  per-cell "has moving/hot particles" flags to `pmap` or the air
  grid would let `update_air`/`update_airh` skip quiet regions,
  but it is a large change to shared bookkeeping. Only worth it if
  profiling shows air dominating frame time in typical scenes.
- **Latent heat / temperature-dependent k, cp / gas law.** Costed
  in `REALISM-core-physics.md`; each invalidates or complicates
  the caches in §2.1 — read that file before starting any of them.
- **Single source of truth for material data.** `RealisticLiquids.h`
  duplicates liquid densities also present in `RealisticThermal.h`
  (see `REALISM.md` §9). Merging them would also let the pair
  table be built from the same data the liquid code uses.

## Round 2 — measured on the built fork (Xvfb, same scenes)
- Full build after the round: meson setup OK, ninja -j1 438/438, ~9.8 min, binary 12 MB.
- v1 scene (run-v1, same autorun as v0.1): frame 600 total 15225 (v0.1 fork: 15166), WATR 4377 (4358), LAVA 3771 (3722), STNE 4111 (4156), FIRE 1 (19), WOOD 84 (145), ICEI 257 (296), WTRV 1290 (1316), SMKE 90 (7), CO2 488 (445), O2 116 (63). Counts are close to v0.1; SMKE/O2 differences are scene noise from the changed heat/air code, not a claimed effect.
- Both v1 and v2 runs reached frame 1200 / 600 within the 90 s Xvfb timeout, same as v0.1 (~14 fps under software rendering, 1.5 shared CPUs). No isolated simulation benchmark was run, so no speedup is claimed. The efficiency worker's microbenchmarks (cached pair table ~7.5 ns vs ~31 ns per conducting pair, bit-identical for all 262,144 pairs) are the only isolated numbers; frame-time effect remains an estimate.
- Target check: improved fork is no slower than the v0.1 fork on the same scene within measurement noise — met, in that both complete the same frames in the same timeout. It is NOT measurably faster at the game level under Xvfb software rendering.

## Round 3 — v0.3 efficiency (integrator-measured, Xvfb)

- Same v1 scene, same 90 s Xvfb timeout, same 1280x1024 software
  rendering as v0.1/v0.2: v0.3 reached frame 1200, frame-600 total
  15254 (v0.2: 15225, v0.1: 15166) — within 1%, no slower than v0.2
  within measurement noise. No game-level speedup is claimed;
  the render-bound ~14 fps figure is unchanged.
- Worker micro-benchmarks only (not game frame time): hot-glow
  sin() -> table lookup 58.78 ns -> 6.23 ns per hot particle
  (9.44x, /tmp/v03-bench.cpp, g++ -O2, 20M iters x 3 reps), max
  +/-1 LSB on a tint channel; zero-alpha halo skip is bit-identical.
  Physics-helper unit test (worker A): 63/63 checks pass.
- New per-frame costs added in v0.3 and their guards: gas-law
  relaxation is one subtraction per air cell, gated to cells >5 K
  from ambient; radiation early-outs below 600 K and uses a 100 K
  T^4 table (no pow() per particle); k(T)/cp(T) uses 300 K buckets
  with a quantised table lookup (no sqrt/divide in the hot path);
  explosion falloff uses exp() only inside the blast disc on the
  detonation frame, not per frame.
- Radiation retune (integrator, found by measurement): the
  worker's first kRadGame = 1.5e-6 solidified the whole v1 lava
  pool by frame 1200 (LAVA 0 vs v0.1 3556). Retuned 10x to 1.5e-7;
  re-run frame 1200 LAVA 3824, STNE 4027 — lava pools persist as
  in v0.1, while very hot material still cools visibly.
- Build: meson 1.3.2, ninja -j1, 310/310 first build then 265/265
  incremental (meson reconfigure in between), binary 13 MB.
  The VM had been rebuilt mid-round; apt deps were restored from
  the system replay before the build.

## Round 4 — v0.4 efficiency (integrator-measured, Xvfb)

- Same v1 scene, same Xvfb software rendering as v0.1-v0.3:
  v0.4 reached frame 1200 within the 120 s timeout. Frame-600
  total 15001 (v0.3: 15254, v0.2: 15225, v0.1: 15166); frame-1200
  total 14704 (v0.3: 15194). The frame-1200 total is ~3% lower
  than v0.3 — that is a particle-count difference (fewer WATR/
  LAVA/STNE particles survive in v0.4, e.g. WATR 4376 vs 4233
  and LAVA 2882 vs 3824 at frame 1200, from the latent-heat
  clamp fix and the blast-resistance sign fix changing what
  survives), NOT a measured frame-time slowdown. No isolated
  frame-time benchmark was run, so no speedup or slowdown is
  claimed; the fork is no slower than v0.3 within measurement
  noise in the only sense measured here (same frames completed
  in the same timeout).
- New per-frame costs added in v0.4 and their guards: pH
  neutralisation is one chance check per ACID-BASE neighbour
  pair, not per particle; O2 consumption is one neighbour
  scan only next to FIRE/rusting particles; DEST falloff is
  one sqrt + table lookup per DEST particle per frame (pressure
  9 sqrt + 9 table lookups, no expf()); LAVA glow wobble is
  one table lookup per hot LAVA particle, only when enabled;
  IRON/WTRV threshold changes are zero-cost (different
  constants, same comparisons). The blast-resistance fix
  changes one multiplication in the shared helper, no cost.
- Build: meson 1.3.2, ninja -j1, 452/452, ~10 min, binary 13 MB.
  (Target count rose from 310 in v0.3 because this was a clean
  full build including all targets, not an incremental re-run.)

## Round 5 — v0.5 efficiency (integrator-measured, Xvfb)

- Same v1 scene, same Xvfb software rendering as v0.1-v0.4: v0.5
  reached frame 1200 within the 120 s timeout. Frame-600 total
  15023 (v0.4: 15001, v0.3: 15254, v0.2: 15225, v0.1: 15166);
  frame-1200 total 14693 (v0.4: 14704, v0.3: 15194). Totals are
  within 0.2% (frame 600) and 0.1% (frame 1200) of v0.4 — no
  slowdown beyond measurement noise, and no speedup claimed.
  As before, particle-count totals are NOT frame times: the
  v0.5 totals differ from v0.1 mainly because the physics changed
  (STNE melt raised to 1273 K, so stone accumulates; O2 field
  starvation changes fire survival), not because the code got
  faster or slower. Xvfb is render-bound (~14 fps), so this is a
  coarse regression check only.
- New per-frame costs added in v0.5 and their guards: the O2
  field is one extra pass over 14,688 air cells per frame
  (diffusion + replenishment, ~5% neighbour average) plus one
  AddO2 call per burning FIRE particle / spent O2 particle /
  PLNT release — all O(1) per event, no per-particle scan;
  the heat-shimmer pass (one full-frame copy + one pixel pass
  + particle/cell passes) runs ONLY when heatShimmer is true
  (default OFF; it was OFF for the v1 run above, ON for the
  v0.5 scene run, which still completed frame 1200 in the same
  timeout); the phase-temperature changes are zero-cost
  (different constants, same comparisons); pH dissolve scaling
  replaces one integer chance with one float multiply per
  ACID neighbour check; the third residue roll is one extra
  chance check per dying FIRE particle only.
- SPH prototype (standalone, NOT integrated): 1200 particles,
  mean 18.7 ms/frame, 14 adaptive substeps/frame, 15.6
  us/particle/frame; extrapolated ~125 ms/frame at 8000 liquid
  particles (~7.5x a 60 fps budget). SPH must NOT be folded
  into any game frame-time claim. Shippable paths, in order:
  softer EOS (fewer substeps), SPH only for splash droplets
  with the cellular model keeping the bulk, or GPU compute.
  Full numbers, kernels, and constants are in
  src/simulation/RealisticSPH.h and the worker report.
- Build: meson 1.3.2, ninja -j1, 459/459, ~10 min clean build,
  binary 13 MB. (Target count 452 -> 459: +7 new elements.)

## Round 6 — v0.6 efficiency (integrator-measured)

- Merged build: meson 1.3.2, ninja -j1, **468/468, exit 0, 10m24s**,
  binary 13 MB. Target count 459 -> 468: +9 new elements.
  (The elements worker's own copy built 468/468 with meson 1.12.1
  via pip after a VM rebuild wiped the system meson; the physics
  worker built 253/253 with meson 1.3.2; the GUI/SPH worker built
  459/459 with meson 1.12.1 in ~31 min on a throttled VM with a
  competing sibling build. The merged build above is the one
  that counts for v0.6.)
- New per-frame costs: gas-count pass (one pass over live
  particles, TYPE_GAS flag test, no allocation) + one division
  per gas-law cell (O2 mole factor) inside existing passes;
  O2 direction-B adds one multiply per cell in update_o2 when
  pv > 0; SPH guard is O(1) when inactive (one elementCount sum
  per frame) and the SPH step runs only below 1000 liquids.
  Heat conduction now uses temperature-dependent rho/cp/k, but
  only at (type, temperature-bucket) table build time, not per
  particle per frame. Blast velocity is applied only to blast
  survivors. No per-particle allocation and no new O(n^2) scan
  was added by any worker.
- Bounded SPH (worker-measured, standalone bench median of
  3x60 frames): soft EOS (gamma 1, cs 120) 300 particles
  0.7 ms/frame, 1200 particles 3.0 ms/frame, 2000 particles
  4.8 ms/frame; prototype EOS 1200 particles 6.0 ms/frame.
  In-game (349 droplets): stepMs 2.4-2.6 ms/frame typical, one
  12.1 ms spike at frame 300; WATR exactly conserved (349 at
  frames 1/60/120/300/600/1200), identical to the SPH-off
  control. Above the 1000-particle guard SPH never runs, so it
  cannot slow normal scenes.
- Merged Xvfb regression (v1 scene + v0.5 scene, shimmer OFF):
  v1 scene reached frame 1200 in ~2 min of wall time inside the
  600 s window (frames 30/600/1200 at 00:49:00/00:49:45/00:50:36
  — about 96 s for 1200 frames, ~12 fps, same order as v0.5's
  ~120 s). Frame totals: 16490 at frame 600 and 16454 at
  frame 1200, vs v0.5's 15023/14693. Particle totals are NOT
  frame times, and Xvfb is render-bound, so this is a coarse
  regression check only — but the merged fork runs at the same
  order of speed as v0.5 on the same scene, and the total is
  higher only because the O2 fix keeps 1769 O2 particles alive
  (v0.5: 29). No slowdown is measurable or claimed; no speedup
  is claimed either. v0.5 scene: reached frame 1200 in ~2 min
  of wall time inside the 600 s window (frames 30/600/1200 at
  00:59:05/00:59:56/01:00:50); totals 20134 at frame 600 and
  19897 at frame 1200 vs v0.5's 18584/18110 — again the O2 fix
  (O2 1769/1766). Same order of speed as v0.5 on the same
  scene; no crash in either scene.

## v0.7 (final round) — no new per-frame cost of note

- Build: 475/475 targets, ~10.6 min, binary 13 MB (Meson
  1.12.1, ninja -j1).
- Merged Xvfb regression (v1 scene, shimmer OFF): reached
  frame 1200 in ~96 s of wall time inside the 300 s window
  (frames 30/600/1200 at 01:47:42/01:48:28/01:49:21 — about
  99 s for 1200 frames, ~12 fps, same order as v0.6's ~96 s).
  Frame totals: 16442 at frame 600 and 16379 at frame 1200,
  vs v0.6's 16490/16454 — within 0.3%. Particle totals are
  NOT frame times, and Xvfb is render-bound, so this is a
  coarse regression check only: no slowdown is measurable or
  claimed; no speedup is claimed either.
- New per-frame costs in v0.7, all guarded or O(1):
  surface-only radiation adds one integer comparison
  (`surround_space > 0`) per hot particle per frame — no new
  lookup, loop or allocation; ETOV's update is one neighbour
  scan per vapour particle, same shape as CH4/ETHN; the six
  new elements' updates are per-particle neighbour scans with
  the usual `rng.chance` gates, no new O(n^2) scan; the O2
  field, gas law and SPH costs are unchanged from v0.5/v0.6.
- The v0.7 test scenes are render-bound like all previous
  rounds; the ETOH/ETOV scene (41535 particles) and the
  new-elements scene (9857 particles) each reached their
  final frames inside their 300 s windows with no crash.
  No isolated sim-only benchmark exists, so no frame-time
  claim beyond "same order as v0.6" is made.

## v0.8 — thermal table rows are free per frame; no measurement claimed

- Build: exit 0, binary 14 MB (Meson 1.12.1, ninja -j1;
  resumed build 383/383 targets in 9m23s after a VM restart
  interrupted the first build at 91 objects).
- New per-frame costs: the 8 new elements' updates are
  per-particle neighbour scans with `rng.chance` gates, the
  same shape as every v0.2–v0.7 element; no new O(n^2) scan,
  allocation or lookup. The 24 new `PropsForType` rows
  (v0.6/v0.7/v0.8 elements) are read only when the cached
  per-pair exchange table is built once at first use, so
  they add zero per-frame cost; they change conduction
  *values* for those elements from iron-fallback to real
  diffusivities, which is a realism change, not a speed one.
- Xvfb new-elements scene reached frame 1200 (totals 18525 →
  16480) with no crash. As in every round the run is
  render-bound under Xvfb, particle totals are not frame
  times, and **no speedup or slowdown is measured or
  claimed** for v0.8.

## v0.9 — pH arithmetic at reaction sites only; no measurement claimed

- Build: 491/491 targets, exit 0, 11m01s, binary 14 MB
  (Meson, ninja -j1).
- New per-frame costs: the 8 new elements' updates are
  per-particle neighbour scans with `rng.chance` gates,
  same shape as v0.2–v0.8; the pH extension
  (`DefaultPH(HNO3)`, HNO3+BASE `MixPH`, CITR pH 2
  dissolve) runs only at reaction sites, not per frame;
  8 new `PropsForType` rows are read once when the pair
  cache is built. No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200 (totals
  19024 → 14309) and the micro scene frame 300, no crash.
  Render-bound as always; particle totals are not frame
  times. **No speedup or slowdown is measured or claimed**
  for v0.9.

## v0.10 — pH/thermal arithmetic at reaction sites only; no measurement claimed

- Build: 499/499 targets, exit 0, 11m10s, binary 14 MB
  (Meson 1.3.2, ninja -j1). Target count 491 -> 499:
  +8 new elements.
- New per-frame costs: the 8 new elements' updates are
  per-particle neighbour scans with `rng.chance` gates,
  same shape as v0.2–v0.9; the pH extension
  (`DefaultPH(HSO4/ACOH)`, MixPH neutralisation) and
  the dilution/dissolution temperature adjustments run
  only at reaction sites, not per frame; 8 new
  `PropsForType` rows are read once when the pair cache
  is built. No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200 (totals
  20841 → 14822) and the micro scene frame 300, no
  crash. Render-bound as always; particle totals are
  not frame times. **No speedup or slowdown is
  measured or claimed** for v0.10.

## v0.11 — pH arithmetic at reaction sites only; no measurement claimed

- Build: 507/507 targets, exit 0, 11m15s, binary 14 MB
  (Meson, ninja -j1). Target count 499 -> 507:
  +8 new elements.
- New per-frame costs: the 8 new elements' updates are
  per-particle neighbour scans with `rng.chance` gates,
  same shape as v0.2–v0.10; the pH extension
  (`DefaultPH(PHAC/CALH)`, MixPH neutralisation, CALH
  limewater pH stamp) runs only at reaction sites, not
  per frame; 8 new `PropsForType` rows are read once
  when the pair cache is built. No new O(n^2) scan or
  allocation. The `.github/prepare.py` change is CI
  scripting only and has no runtime cost.
- Xvfb new-elements scene reached frame 1200 (totals
  20490 → 18051) and the micro scene frame 300, no
  crash. Render-bound as always; particle totals are
  not frame times. **No speedup or slowdown is
  measured or claimed** for v0.11.

## v0.12 — pH arithmetic at reaction sites only; no measurement claimed

- Build: 515/515 targets, exit 0, 11m39s, binary 14 MB
  (Meson 1.3.2, ninja -j1). Target count 507 -> 515:
  +8 new elements.
- New per-frame costs: the 8 new elements' updates are
  per-particle neighbour scans with `rng.chance` gates,
  same shape as v0.2–v0.11 (MNDX catalysis and CACA/
  PENT exotherm caps are reaction-site arithmetic);
  the pH extension (`DefaultPH(HFAC/BORC)`, MixPH
  neutralisation, BORC pH 5.1 stamp) runs only at
  reaction sites, not per frame; 8 new `PropsForType`
  rows are read once when the pair cache is built.
  No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200 (totals
  22805 → 14024) and the micro scenes frame 300, no
  crash. Render-bound as always; particle totals are
  not frame times. **No speedup or slowdown is
  measured or claimed** for v0.12.

## v0.13 — pH arithmetic at reaction sites only; no measurement claimed

- Build: 523/523 targets, exit 0, 11m39s, binary 15 MB
  (Meson, ninja -j1). Target count 515 -> 523:
  +8 new elements.
- New per-frame costs: the 8 new elements' updates are
  per-particle neighbour scans with `rng.chance` gates,
  same shape as v0.2–v0.12 (KCLO decomposition spawn
  tries at most 4 neighbour cells, only on a
  decomposition event; catalyst/exotherm arithmetic is
  reaction-site only); the pH extension
  (`DefaultPH(SODC/BLEA/FORA)`, SODC pH 11.6 stamp,
  FORA MixPH neutralisation) runs only at reaction
  sites, not per frame; 8 new `PropsForType` rows are
  read once when the pair cache is built. The SODA.cpp
  product change (SALT -> SODC) is one type constant.
  No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200 (totals
  23350 -> 17791) and the micro scene frame 300, no
  crash. Render-bound as always; particle totals are
  not frame times. **No speedup or slowdown is
  measured or claimed** for v0.13.

## v0.14 — precipitation/sulfur arithmetic at reaction sites only; no measurement claimed

- Build: exit 0, binary 15 MB (Meson, ninja -j1;
  resumed build 165/165 remaining steps in 4m39s
  after a comment-format fix in the new files).
  Target count 523 -> 531: +8 new elements.
- New per-frame costs: the 8 new elements' updates are
  per-particle neighbour scans with `rng.chance` gates,
  same shape as v0.2–v0.13 (SO3 decomposition spawn
  tries at most 4 neighbour cells, only on a
  decomposition event; SO2 Contact-process branch is
  one extra neighbour comparison in SO2's existing
  scan); 8 new `PropsForType` rows are read once when
  the pair cache is built. No new O(n^2) scan or
  allocation.
- Xvfb new-elements scene reached frame 1200 (totals
  24121 -> 18741) and the micro scenes frame 300, no
  crash. Render-bound as always; particle totals are
  not frame times. **No speedup or slowdown is
  measured or claimed** for v0.14.

## v0.15 — ore neighbour scans only; no measurement claimed

- Build: 539/539 targets, exit 0, 11m55s, binary
  15 MB (Meson, ninja -j1). Target count 531 -> 539:
  +8 new elements.
- New per-frame costs: the 8 new ore elements'
  updates are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.14
  (BAUX/MALA calcination spawn tries at most 4
  neighbour cells, only on a decomposition event);
  SAND gains a neighbour-scan update of the same
  shape (it previously had none — sand-heavy scenes
  now pay one 8-neighbour scan per SAND particle,
  the same cost class as every other fork powder);
  8 new `PropsForType` rows are read once when the
  pair cache is built. No new O(n^2) scan or
  allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 23619 -> 20352) and the micro scenes frame
  300, no crash. Render-bound as always; particle
  totals are not frame times. **No speedup or
  slowdown is measured or claimed** for v0.15.

## v0.16 — alloy neighbour scans only; no measurement claimed

- Build: 547/547 targets, exit 0, 12m20s, binary
  15 MB (Meson, ninja -j1). Target count 539 -> 547:
  +8 new elements.
- New per-frame costs: the 8 new alloy elements'
  updates are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.15;
  alloying adds branches inside the existing
  COPR/TIN/NICK/ALUM/ANTM scans and one extra
  neighbour-scan loop in IRON (after its brine loop,
  so rust/break behaviour is untouched — iron-heavy
  scenes pay one more 8-neighbour scan per IRON
  particle, the same cost class as every other fork
  solid); 8 new `PropsForType` rows are read once
  when the pair cache is built. No new O(n^2) scan
  or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28502 -> 26221) and the micro scenes
  frames 200–400, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.16.

## v0.17 — ceramic neighbour scans only; no measurement claimed

- Build: 556/556 targets, exit 0, 12m25s, binary
  54 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  because the VM lacked system lua5.2/libcurl dev
  packages — static bundle explains binary size, not
  code growth). Target count 547 -> 556: +8 new
  elements, +1 prebuilt-bundle target.
- New per-frame costs: the 8 new elements' updates are
  per-particle neighbour scans with `rng.chance`
  gates, same shape as v0.2–v0.16 (KAOL/ZEOL spawn
  tries at most 4 neighbour cells, only on a
  firing/collapse event); SAND and BORX gain one
  branch each inside their existing scans, COAL gains
  one temperature comparison before its pyrolysis
  check, ZIRC's branches only change product type;
  8 new `PropsForType` rows are read once when the
  pair cache is built. No new O(n^2) scan or
  allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28496 -> 21927) and the micro scene frame
  300, no crash. Render-bound as always; particle
  totals are not frame times. **No speedup or
  slowdown is measured or claimed** for v0.17.

## v0.18 — polymer neighbour scans only; no measurement claimed

- Build: 564/564 targets, exit 0, 12m55s, binary
  54 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround for the missing
  system lua5.2/libcurl dev packages). Target count
  556 -> 564: +8 new elements.
- New per-frame costs: the 8 new polymer elements'
  updates are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.17
  (PVCL/NYLN/TEFL/PETE spawn tries at most 4
  neighbour cells, only on a decomposition event);
  formation adds branches inside the existing
  ETHN/PRPE/BENZ/AMMO/TOLU scans; 8 new
  `PropsForType` rows are read once when the pair
  cache is built. No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28500 -> 6999, mostly generic-Flammable
  burn-out) and the micro scene frame 300, no
  crash. Render-bound as always; particle totals
  are not frame times. **No speedup or slowdown is
  measured or claimed** for v0.18.

## v0.19 — natural-material neighbour scans only; no measurement claimed

- Build: 572/572 targets, exit 0, 13m41s, binary
  54 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround for the missing
  system lua5.2/libcurl dev packages; /tmp/luapc
  recreated). Target count 564 -> 572: +8 new
  elements.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.18
  (self-pyrolysis spawn tries at most 4 neighbour
  cells, only on a decomposition event); OIL gains
  one neighbour-scan loop (esterification check —
  oil-heavy scenes pay one more 8-neighbour scan
  per OIL particle, same cost class as every other
  fork liquid), SAWD gains a neighbour-scan update
  where it previously had none (sawdust-heavy
  scenes pay that scan), GLUC gains one branch
  inside its existing scan; 8 new `PropsForType`
  rows are read once when the pair cache is built.
  No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28489 -> 12650, mostly fire spread and
  soaking/hydrolysis) and the micro scene frame
  300, no crash. Render-bound as always; particle
  totals are not frame times. **No speedup or
  slowdown is measured or claimed** for v0.19.

## v0.20 — pigment/dye neighbour scans only; no measurement claimed

- Build: 580/580 targets, exit 0, 13m09s, binary
  54 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround for the missing
  system lua5.2/libcurl dev packages). Target count
  572 -> 580: +8 new elements.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.19
  (self-decomposition spawn tries at most 4
  neighbour cells, only on a decomposition event);
  formation adds one branch each inside the
  existing HEMA/KAOL/COPR/SULF/ETOH/SODC scans and
  changes only the product type in TITN; 8 new
  `PropsForType` rows are read once when the pair
  cache is built. No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28489 -> 22668) and the micro scene frame
  300, no crash. Render-bound as always; particle
  totals are not frame times. **No speedup or
  slowdown is measured or claimed** for v0.20.

## v0.21 — photographic neighbour scans + bounded daylight checks; no measurement claimed

- Build: 588/588 targets, exit 0, 13m27s, binary
  55 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc
  recreated). Target count 580 -> 588: +8 elements.
  Two incremental rebuilds (photolysis-spawn removal,
  formation-gate lowering) also exit 0.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.20;
  AGCL/AGBR/AGIO/FILM additionally roll a daylight
  chance per frame and only on success run the
  bounded HasDaylight column scan (<=40 cells,
  CHLO/PLNT pattern) — at 1/100–1/500 per frame
  that is at most ~1% of those particles scanning
  per frame. Formation adds one branch each inside
  the SILV/BROM/IODN/CHRM/BENZ scans, two in LETH,
  and changes only product types in AGNO; 8 new
  `PropsForType` rows are read once when the pair
  cache is built. No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28497 -> 20453) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.21.

## v0.22 — battery neighbour scans only; no measurement claimed

- Build: 596/596 targets, exit 0, 13m33s, binary
  55 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc present).
  Target count 588 -> 596: +8 elements. One
  incremental rebuild (formation-rate tuning) exit 0.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with `rng.chance`
  gates, same shape as v0.2–v0.21 (self-decomposition
  spawn tries at most 4 neighbour cells, only on a
  decomposition event); formation adds one branch
  each inside the existing COBT/FERO/PHAC/LEAD/ZINC/
  NICK/PPRO scans and changes only product types in
  PBOX/ZNOX/ZINC; 8 new `PropsForType` rows are read
  once when the pair cache is built. No new O(n^2)
  scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28494 -> 18778) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.22.

## v0.23 — fertiliser/soil neighbour scans only; no measurement claimed

- Build: 604/604 targets, exit 0, 13m56s, binary
  55 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround). Target count
  596 -> 604: +8 elements.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with `rng.chance`
  gates, same shape as v0.2–v0.22 (self-decomposition
  spawn tries at most 4 neighbour cells, only on a
  decomposition event); formation adds one branch
  each inside the existing AMMO/PHAC/UREA/GYPS
  scans, two in SAWD, and changes only product
  types in PHAC/KOH/KCLO; 8 new `PropsForType` rows
  are read once when the pair cache is built. No
  new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28505 -> 25746) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.23.

## v0.24 — sugar/food-biopolymer neighbour scans only; no measurement claimed

- Build: 612/612 targets, exit 0, 13m52s, binary
  55 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround). Target count
  604 -> 612: +8 elements.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with `rng.chance`
  gates, same shape as v0.2–v0.23 (self-decomposition
  spawn tries at most 4 neighbour cells, only on a
  decomposition event); formation adds one branch
  each inside the existing STAR/CITR/SAWD/ETOH/GLUC/
  GELT scans; 8 new `PropsForType` rows are read
  once when the pair cache is built. No new O(n^2)
  scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28502 -> 18321) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.24.

## v0.25 — lipid neighbour scans only; no measurement claimed

- Build: 619/619 targets, exit 0, 14m29s, binary
  58 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc present).
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with `rng.chance`
  gates, same shape as v0.2–v0.24 (self-decomposition
  spawn tries at most 4 neighbour cells, only on a
  decomposition event); formation adds one branch
  each inside the existing FATT/ETOH/LACT/WOOL scans
  and changes only product types in two FATT
  branches; 8 new `PropsForType` rows are read once
  when the pair cache is built. No new O(n^2) scan
  or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28498 -> 20201) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.25.

## v0.26 — terpene neighbour scans only; no measurement claimed

- Build: 628/628 targets, exit 0, 14m34s, binary
  56 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc
  recreated). Target count 619 -> 628: +8 elements
  and one extra generated target. A second full
  build after the final ETOH branch also exit 0.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.25
  (self-decomposition spawn tries at most 4
  neighbour cells, only on a decomposition event);
  formation adds branches inside the existing
  ETOH/PLNT/SAWD scans and one neighbour-scan loop
  in WOOD gated below 400 K (wood-heavy hot scenes
  skip it; cool wood pays one 8-neighbour scan,
  same cost class as every other fork solid);
  8 new `PropsForType` rows are read once when the
  pair cache is built. No new O(n^2) scan or
  allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28499 -> 7917, mostly dissolution/burning
  of flammable volatiles) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.26.

## v0.27 — vitamin neighbour scans only; no measurement claimed

- Build: 636/636 targets, exit 0, 14m05s, binary
  56 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc
  recreated). Target count 628 -> 636: +8 elements.
  Incremental rebuilds after the PHOT photons-map
  fix also exit 0.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.26
  (self-decomposition spawn tries at most 4
  neighbour cells, only on a decomposition event);
  five of them fall back to one `sim->photons`
  lookup when `pmap` is empty, and PLNT does the
  same inside its existing scan; formation adds
  branches inside the existing ETOH/HUMS scans;
  8 new `PropsForType` rows are read once when the
  pair cache is built. No new O(n^2) scan or
  allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28497 -> 8940) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.27.

## v0.28 — amino-acid neighbour scans only; no measurement claimed

- Build: 644/644 targets, exit 0, 14m21s, binary
  56 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc present).
  Target count 636 -> 644: +8 elements. Incremental
  rebuilds after formation-rate tuning also exit 0.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with `rng.chance`
  gates, same shape as v0.2–v0.27 (self-decarboxylation
  spawn tries at most 4 neighbour cells, only on a
  decomposition event); three of them fall back to
  one `sim->photons` lookup when `pmap` is empty;
  formation adds branches inside the existing
  GELT/CASE/WOOL/HUMS/ETOH scans; 8 new `PropsForType`
  rows are read once when the pair cache is built.
  No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28497 -> 18970) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.28.

## v0.29 — amino-acid neighbour scans only; no measurement claimed

- Build: 651/651 targets, exit 0, 14m38s, binary
  59 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc present).
  Incremental rebuild after formation-rate tuning
  also exit 0.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with `rng.chance`
  gates, same shape as v0.2–v0.28 (self-decarboxylation
  spawn tries at most 4 neighbour cells, only on a
  decomposition event); no PHOT fallback this round;
  formation adds branches inside the existing
  ETOH/GELT/HUMS/CASE/WOOL scans; 8 new `PropsForType`
  rows are read once when the pair cache is built.
  No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28493 -> 25999) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.29.

## v0.30 — nucleobase/pentose/ATP neighbour scans only; no measurement claimed

- Build: 660/660 targets, exit 0, 14m56s, binary
  57 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc
  recreated). Incremental rebuild after
  formation-rate tuning also exit 0.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.29
  (self-decomposition spawn tries at most 4
  neighbour cells, only on a decomposition event);
  three of them fall back to one `sim->photons`
  lookup when `pmap` is empty; formation adds
  branches inside the existing ETOH/HUMS/GLUC
  scans; 8 new `PropsForType` rows are read once
  when the pair cache is built. No new O(n^2) scan
  or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28493 -> 22560) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.30.

## v0.31 — hormone neighbour scans only; no measurement claimed

- Build: 668/668 targets, exit 0, 14m50s, binary
  57 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc present).
  Target count 660 -> 668: +8 elements.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.30
  (self-decomposition spawn tries at most 4
  neighbour cells, only on a decomposition event);
  two of them fall back to one `sim->photons`
  lookup when `pmap` is empty; formation adds
  branches inside the existing TYRO/TRYP/CHOL
  scans; 8 new `PropsForType` rows are read once
  when the pair cache is built. No new O(n^2) scan
  or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28505 -> 19754) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.31.

## v0.32 — Krebs-cycle neighbour scans only; no measurement claimed

- Build: 674/674 targets, exit 0, 17m56s, binary
  145 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc recreated
  after a VM restart, meson/ninja from ~/.local/bin).
  Target count 668 -> 674 as reported by ninja this
  run (+8 elements; count basis differs slightly from
  the v0.31 run).
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with `rng.chance`
  gates, same shape as v0.2–v0.31 (self-decomposition
  spawn tries at most 4 neighbour cells, only on a
  decomposition event); one of them (OXAL) falls back
  to one `sim->photons` lookup when `pmap` is empty;
  formation adds branches inside the existing
  GLUC/CITR/GLUT/ASCO scans; 8 new `PropsForType`
  rows are read once when the pair cache is built.
  No new O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28501 -> 24132) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.32.

## v0.33 — urea-cycle neighbour scans only; no measurement claimed

- Build: 682/682 targets, exit 0, 17m27s, binary
  147 MB (Meson, ninja -j1, `-Dstatic=prebuilt`
  reusing the v0.17 workaround; /tmp/luapc present,
  meson/ninja from ~/.local/bin). Target count
  674 -> 682: +8 elements.
- New per-frame costs: the 8 new elements' updates
  are per-particle neighbour scans with
  `rng.chance` gates, same shape as v0.2–v0.32
  (self-decomposition spawn tries at most 4
  neighbour cells, only on a decomposition event);
  no PHOT branches this round; formation adds
  branches inside the existing ARGN/GLYN/LYSN/
  CYST/GLUT scans; 8 new `PropsForType` rows are
  read once when the pair cache is built. No new
  O(n^2) scan or allocation.
- Xvfb new-elements scene reached frame 1200
  (totals 28505 -> 26991) and both micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.33.

## v0.34 — colours + cross-reaction neighbour scans; no measurement claimed

- Build: 674/674 targets, exit 0, 17m40s, binary
  154 MB (Meson, ninja -j1, `-Dstatic=prebuilt`,
  existing configured build dir). Target count
  unchanged from v0.32/v0.33-era 674-682 range:
  no new elements this round (IDs frozen at 451).
- New per-frame costs: colour changes are static
  data (zero runtime cost). The 37 cross reactions
  add one bounded 8-neighbour scan each in 29 host
  elements, same shape and cost class as existing
  fork scans; they run only for particles of those
  host types. No new O(n^2) scan or allocation.
- Xvfb cross-reaction scene reached frame 1200
  (totals 40594 -> 27700) and the micro scene
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.34.

## v0.35 — colours pass 2 + cross-reaction neighbour scans; no measurement claimed

- Build: 682/682 targets, exit 0, 17m19s, binary
  147 MB (Meson, ninja -j1, `-Dstatic=prebuilt`,
  `/tmp/luapc` recreated, meson/ninja from
  ~/.local/bin; pristine tree for palette-before).
  Incremental rebuild after edits: 100/100, exit 0,
  3m19s. Target count unchanged: no new elements
  (IDs frozen at 451).
- New per-frame costs: colour changes are static
  data (zero runtime cost; flame/leaf/sparkle table
  values only). The 46 cross reactions add one
  bounded 8-neighbour scan each in 30 host elements,
  same shape and cost class as existing fork scans;
  they run only for particles of those host types.
  No new O(n^2) scan or allocation.
- Xvfb cross-reaction scene reached frame 1200
  (totals 40182 -> 28545) and three micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.35.

## v0.36 — colours pass 3 + cross-reaction neighbour scans; no measurement claimed

- Build: 682/682 targets, exit 0 (pristine tree,
  interrupted by service restart and resumed 316/316
  in 9m27s), binary 147 MB (Meson, ninja -j1,
  `-Dstatic=prebuilt`). Incremental rebuild after
  edits: 120/120, exit 0, 3m33s. Target count
  unchanged: no new elements (IDs frozen at 451).
- New per-frame costs: colour changes are static
  data (zero runtime cost; graphics-function colour
  arithmetic only). The 46 cross reactions add one
  bounded 8-neighbour scan each in 31 host elements,
  same shape and cost class as existing fork scans;
  they run only for particles of those host types.
  No new O(n^2) scan or allocation.
- Xvfb cross-reaction scene reached frame 1200
  (totals 40176 -> 20035) and three micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.36.

## v0.37 — colours pass 4 + cross-reaction neighbour scans; no measurement claimed

- Build: 684/684 targets, exit 0, 14m54s, binary
  58 MB (Meson, ninja -j1, `-Dstatic=prebuilt`,
  `/tmp/luapc` recreated, meson/ninja from
  ~/.local/bin; pristine tree for palette-before).
  Incremental rebuild after edits: 56/56, exit 0,
  1m23s. Target count unchanged: no new elements
  (IDs frozen at 451).
- New per-frame costs: colour changes are static
  data (zero runtime cost; CBNW/SPNG graphics
  arithmetic only). The 42 cross reactions add one
  bounded 8-neighbour scan each in 24 host elements,
  same shape and cost class as existing fork scans;
  they run only for particles of those host types.
  No new O(n^2) scan or allocation.
- Xvfb cross-reaction scene reached frame 1200
  (totals 40628 -> 25900) and two micro scenes
  frame 300, no crash. Render-bound as always;
  particle totals are not frame times. **No speedup
  or slowdown is measured or claimed** for v0.37.
