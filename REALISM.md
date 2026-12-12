# REALISM.md — The Realistic Fork of The Powder Toy v100.1

**Fork:** `~/workspace/tpt-realistic/` — a modification of
[The Powder Toy](https://powdertoy.co.uk/) **v100.1** (tag `v100.1.400`,
commit `d768aeb`), built from the upstream source in
`~/workspace/powder-toy/The-Powder-Toy` (read-only reference copy).

**Licence:** GNU General Public License v3.0 — `LICENSE` is unchanged.
All original credits are preserved (`resources/credits.json`,
`README.md`); this fork only adds realism-oriented simulation and
rendering changes on top. Original authors: Stanislaw K. Skowronek,
Simon Robertshaw, jacob1 and the contributors listed in the upstream
credits.

**What this fork is:** four focused realism passes over the vanilla
game — liquids & fire, heat & air, visuals & lighting, chemistry —
merged into one tree. No element IDs or names were changed anywhere, so
old v100.1 saves still load. Nothing here claims to be a full physics
or chemistry engine: real values are used where they fit the game's
per-particle, per-frame model, and every place where the game compresses
or simplifies reality is documented below rather than hidden.

The four area notes this document merges are kept in the tree for
reference: `REALISM-liquids-fire.md`, `REALISM-heat-air.md`,
`REALISM-visuals.md`, `REALISM-chemistry.md`. Where this document and an
area note disagree, this document is the merged record.

## Temperature mapping (game units)

The Powder Toy stores particle temperature in **Kelvin**:

| Real temperature | Game value |
|---|---|
| Water freezes, 0 °C | 273.15 K |
| Water boils, 100 °C | 373.15 K |
| Room temperature, 22 °C | 295.15 K (`R_TEMP = 22`) |
| Wood chars, ~300 °C | ~573 K |
| Basalt lava solidus, ~700 °C (game value) | 973 K |
| Thermite ignites, ~1200 °C | 1473 K |
| Iron melts, 1538 °C | 1811.15 K |

Ambient air temperature (`hv`) is also Kelvin
(`Air::Air` initialises `ambientAirTemp = R_TEMP + 273.15`).
Melt/boil points in `RealisticThermal.h` are stored in Celsius; add
273.15 before comparing with a particle's `temp`.

## 1. Liquids & fire (Area 1)

New header `src/simulation/RealisticLiquids.h` (namespace
`RealisticLiquids`): a central table of real liquid properties plus the
game-scale helpers that turn them into per-frame behaviour.

### Real values used (with sources)

| Element | Real density | Real viscosity | Real spec. heat | Game mapping |
|---|---|---|---|---|
| WATR / DSTW | 998 kg/m³ [W1] | 1.002 mPa·s @ 20 °C [W1] | 4186 J/kg/K [W1] | Loss 0.95 (ref), Weight 30, HeatCapacity 2.0 |
| SLTW | ~1025 kg/m³ [W2] | ~1.08 mPa·s [W2] | ~3990 J/kg/K [W2] | Loss 0.95 → 0.94, Weight 35, HeatCapacity 2.0 |
| OIL (crude) | ~870 kg/m³ [O1] | ~50 mPa·s mid-range, 10–1000+ [O1] | ~1900 J/kg/K [O1] | Loss 0.95 → 0.88 + temperature drag 0.90–0.99, Weight 20 → 26, HeatCapacity 0.8 |
| LAVA (basalt) | ~2700 kg/m³ [L1] | 10² Pa·s @ 1200 °C → 10⁵ Pa·s near solidus [L1] | ~1000 J/kg/K [L1] | Loss 0.80 → 0.70 + temperature drag 0.55–0.98, Gravity 0.15 → 0.10, Weight 45 → 60, HeatCapacity 1.3 |
| ACID (H₂SO₄, table only) | ~1840 kg/m³ [A1] | ~24 mPa·s @ 25 °C [A1] | — | No code change (chemistry, §4) |

Sources: [W1] CRC Handbook / NIST WebBook (water); [W2] UNESCO
equation of state, Millero & Poisson (seawater); [O1] Speight,
*Handbook of Petroleum Product Analysis*; API data (crude oil); [L1]
Kilburn, *Lava Flows*; Cashman & Sparks, J. Volcanol. (basalt lava);
[A1] CRC Handbook (sulfuric acid); [F1] Babrauskas, *Ignition
Handbook* (wood autoignition ~300 °C); [F2] Urbanski, *Chemistry and
Technology of Explosives* (black powder carries its own oxidiser,
KNO₃).

### Files changed

| File | Change |
|---|---|
| `src/simulation/RealisticLiquids.h` | **Created.** Property table + `LavaViscosityDrag()`, `OilViscosityDrag()`, `ApplyLiquidCohesion()`. |
| `src/simulation/elements/WATR.cpp` | HeatCapacity 2.0; cohesion call in `update()`. |
| `src/simulation/elements/DSTW.cpp` | HeatCapacity 2.0; cohesion call in `update()`. |
| `src/simulation/elements/SLTW.cpp` | Loss 0.95 → 0.94; HeatCapacity 2.0; cohesion call in `update()`. |
| `src/simulation/elements/OIL.cpp` | Loss 0.95 → 0.88; Weight 20 → 26; HeatCapacity 0.8; **new** `update()` with temperature-dependent viscosity drag + cohesion (strength 0.5). |
| `src/simulation/elements/LAVA.cpp` | Loss 0.80 → 0.70; Gravity 0.15 → 0.10; Weight 45 → 60; HeatCapacity 1.3. |
| `src/simulation/elements/FIRE.cpp` | Lava viscosity drag in `Element_FIRE_update` (`PT_LAVA` case); flame fuel/oxygen/pressure logic after the neighbour scan; hot-flame → ember (SMKE at 600 K) on death; **merge change:** lava + water now produces steam — `1 LAVA + 1 WATR -> 1 STNE + 1 WTRV` (see §5). |
| `src/simulation/elements/SMKE.cpp` | **New** `update()`: hot-smoke ember ignition of fuel; cold smoke clears twice as fast. |
| `src/simulation/elements/WOOD.cpp` | Autoignition in `update()`: temp > 600 K + pressure > −5 → FIRE (chance 1/200 per frame). |

### How viscosity is expressed (no new solver)

Liquid sideways spread in `Simulation::update_particles` is driven by
particle velocity and a hardcoded search range that is **not**
per-element. Rewriting the solver was out of scope and risky, so
viscosity is expressed through the existing per-frame velocity
retention (`parts[i].vx *= elements[t].Loss`, applied every frame
before `update()`) plus an extra temperature-dependent multiplier in
`update()`. Effective per-frame retention: water 0.95, cold oil
≈ 0.88 × 0.90 ≈ 0.79, hot oil ≈ 0.87, hot lava ≈ 0.70 × 0.98 ≈ 0.69,
cold lava ≈ 0.70 × 0.55 ≈ 0.39. The ordering water > oil > lava, and
hot > cold, is therefore visible in-game. Real viscosity ratios are
compressed by orders of magnitude — lava is not 10⁵× slower than
water, only ~2–3× slower per frame in effect.

### Surface tension — what it is and is not

`ApplyLiquidCohesion` is a **heuristic, not real surface tension**: a
liquid particle with 1–4 same-type neighbours in its 3×3 neighbourhood
(edge of a droplet / free surface) gets a small velocity nudge
(0.03 px/frame² × strength) toward the centroid of those neighbours.
Bulk particles (5+ neighbours) and lone particles are untouched. Cost
is 8 pmap lookups per particle per frame. Strength 1.0 for
water/seawater (0.0728 N/m [W1]), 0.5 for oil (~0.025–0.030 N/m).
Effect: small droplets hold together and free surfaces smooth instead
of spraying apart. It does not model curvature pressure, contact
angles, or a meniscus at walls.

### Fire

- **Fuel + oxygen.** `Element_FIRE_update` tracks, during its existing
  radius-2 neighbour scan, whether any flammable neighbour (`nearFuel`)
  or O₂ particle (`nearO2`) is adjacent. After the scan, for a particle
  that is still FIRE: no fuel nearby → flame cools 4 K/frame towards a
  400 K floor and loses 1 extra life/frame; O₂ nearby → 1/30 chance per
  frame to gain 1 life (oxygen feed); ambient pressure < −20 with no O₂
  nearby → loses 2 extra life/frame (suffocation in near-vacuum).
  Ambient air is still implicit: a fire in plain air burns normally.
  Only a near-vacuum starves it, and only O₂ *particles* feed it. The
  ignition chance itself (`Flammable/1000` per neighbour) is unchanged.
- **Embers.** A flame dying while still ≥625 K now becomes SMKE at
  600 K with life 200–269 instead of vanishing. 600 K is deliberately
  just below SMKE's re-ignition point (625 K → FIRE), so the ember does
  not immediately re-ignite itself, but the new SMKE `update()` lets hot
  smoke (>550 K, in open air) ignite adjacent fuel (chance
  `Flammable/4000` per neighbour per frame), like a spark landing on
  kindling.
- **Smoke.** Cold smoke (<320 K) loses 1 extra life/frame, so cold smoke
  clears about twice as fast instead of lingering.
- **Wood (fuel side only).** Autoignition above 600 K (~327 °C, cf. real
  ~300 °C [F1]) when pressure > −5 (oxygen available), chance 1/200 per
  frame. Wood's existing charcoal conversion (>773 K, pressure ≤ −10)
  and all other wood chemistry are untouched.
- **Gunpowder (fuel side only).** No change by Area 1 — Area 4's
  `Flammable` 600 → 400 change (§4) already covers the fuel-side
  realism. Black powder's own oxidiser [F2] is already expressed by
  `Explosive = 1`.
- **Explosions.** Not touched. BOMB/BANG and the pressure kick on
  explosive ignition are Area 4's — and explosion falloff was not done
  (see §5).

### Lava cooling to stone — unchanged engine behaviour, now visible

Solidification was already in the engine
(`Simulation::TransitionPhase`: LAVA → STNE below 973 K, and
`life = (temp − 700)/7`). Area 1 makes the *approach* to that point
visible: as lava cools its flow drag falls to 0.55, so a cooling flow
visibly stiffens and crusts before it turns to stone. Lava Weight
45 → 60 also makes it sink through water/oil while molten, as the
densest liquid here. Lava Weight 60 is a deliberate compromise, not
the full density ratio (~81 vs water 30), to avoid excessively
aggressive displacement.

## 2. Heat & air (Area 2)

New header `src/simulation/RealisticThermal.h` (namespace
`RealisticThermal`): a data-driven thermal-properties table plus the
game exchange-rate math.

### Real values used (approximate textbook/reference values, ~room temperature, 1 atm)

| Material | rho kg/m³ | cp J/kg/K | k W/m/K | a = k/(rho·cp) m²/s | Melt / boil °C |
|---|---|---|---|---|---|
| Water (WATR/DSTW) | 1000 | 4186 | 0.6 | 1.4e-7 | 0 / 100 |
| Salt water (SLTW) | 1025 | 3990 | 0.6 | 1.5e-7 | −2 / 100 |
| Ice (ICEI) | 917 | 2100 | 2.2 | 1.1e-6 | 0 / 100 |
| Snow (SNOW) | 300 | 2100 | 0.2 | 3.2e-7 | 0 / 100 |
| Steam (WTRV) | 0.6 | 2000 | 0.025 | 2.1e-5 | — / 100 (condenses) |
| Stone/granite (STNE) | 2700 | 790 | 2.5 | 1.2e-6 | ~1200 / — |
| Sand, quartz (SAND) | 1600 | 800 | 0.3 | 2.3e-7 | 1713 / — |
| Glass, soda-lime (GLAS) | 2500 | 840 | 1.0 | 4.8e-7 | ~1400 / — |
| Iron (IRON) | 7870 | 449 | 80 | 2.3e-5 | 1538 / — |
| Steel (METL) | 7850 | 490 | 50 | 1.3e-5 | ~1400 / — |
| Brass (BMTL) | 8500 | 380 | 110 | 3.4e-5 | ~900 / — |
| Wood (WOOD) | 700 | 1700 | 0.15 | 1.3e-7 | chars ~300 / — |
| Mineral oil (OIL) | 900 | 1900 | 0.15 | 8.8e-8 | — / ~300 |
| Basalt lava (LAVA) | 2800 | 1200 | 1.5 | 4.5e-7 | ~800 game / — |
| Air (reference only) | 1.2 | 1005 | 0.026 | 2.2e-5 | — / — |

Sources: water cp 4186 / k 0.598 (NIST, standard tables); ice k 2.2,
cp 2100 (CRC Handbook); steam tables at 100 °C, 1 atm; granite k
1.7–3.5, cp 790; quartz melts 1713 °C; soda-lime glass k ~1.0, cp 840;
iron k 80, cp 449, melts 1538 °C; steel k ~50, cp ~490; brass k ~110,
cp ~380; wood k ~0.15 across grain, cp ~1700; mineral oil k ~0.15,
cp ~1900; basalt melt rho ~2800, cp ~1200, k ~1.5, solidus 700–1200 °C.

### Files changed

| File | Change |
|---|---|
| `src/simulation/RealisticThermal.h` | **Created.** `ThermalProps` table (15 materials), `VolumetricHeatCapacity()`, `ThermalDiffusivity()`, `InterfaceConductivity()` (harmonic mean), `ExchangeFraction()`, `FallbackProps()`. |
| `src/simulation/Simulation.cpp` | `#include "RealisticThermal.h"`; `SimulationImpl::TransitionPhase()` — **heat-transfer code only** (was ~lines 2452–2526 of the 3,994-line file). Neighbour conduction replaced (see below). The pressure-adjusted boiling/condensing point and all phase-transition temperatures are unchanged. |
| `src/simulation/Air.cpp` | `Air::update_air()` — new pressure-diffusion pass between the "pressure adjustments from velocity" loop and the "velocity adjustments from pressure" loop. Each interior cell is blended 5% towards the mean of its four neighbours (`AIR_PRESSURE_SMOOTH = 0.05f`). A pure checkerboard (+a/−a) mode loses ~10% of its amplitude per frame; smooth, long-wavelength pressure waves are almost untouched. Blocked-air cells are skipped. `opv` is used as scratch — the final loop below overwrites `opv` fully for every cell before copying it back into `pv`, so this is safe. |
| `src/simulation/Air.h` | Comment block only, documenting the air grid resolution and the pressure damping. No members, no signatures changed. |

### Heat conduction: what changed and why

Vanilla snapped the whole 8-neighbour group to one
heat-capacity-weighted equilibrium temperature whenever a
`HeatConduct/250` chance fired — that made wood conduct almost as fast
as metal (WOOD `HeatConduct` 164 vs METL 251). Now each conducting
neighbour pair exchanges heat Fourier-law style: flux proportional to
interface conductivity (harmonic mean of the two k values) times the
temperature difference, each particle's temperature change is that flux
divided by its volumetric heat capacity (rho·cp), and both particles
move the same fraction of the way towards their pair equilibrium
temperature (energy-weighted by rho·cp). The exchange conserves energy
exactly per pair (up to float rounding and the `MIN_TEMP`/`MAX_TEMP`
clamps) and can never overshoot, so the explicit update is stable.

- The neighbour eligibility rules are unchanged (heat insulators,
  FILT/BRAY/BIZR, ELEC/DEUT, HSWC/FILT special cases).
- The vanilla `HeatConduct/250` chance gate no longer gates neighbour
  conduction (it is now the physics, not a dice roll). It still gates
  the **air** heat exchange (`hv`), so ambient heating/cooling rates
  are unchanged. GEL's variable insulation (`gel_scale = tmp*2.55`) is
  preserved by scaling the exchange fraction for GEL.
- `pt` (used by the phase-transition checks below the block) is now the
  particle's **own** post-exchange temperature. Vanilla used the whole
  neighbourhood's equilibrium temperature; per-particle temperature is
  the correct quantity now that conduction is gradual.

### Game-time compression (deliberate, not a physics claim)

Real diffusivities span ~180:1 (iron 2.3e-5 vs wood 1.3e-7 m²/s). Used
linearly, wood next to lava would take minutes of game time to respond
and the difference would be unmeasurable in play. The exchange fraction
therefore scales with `sqrt(a_pair / a_iron)`: ordering is preserved,
the iron:wood ratio is ~13:1 in game instead of ~180:1 in SI units.

Per-pair exchange fraction against **one hot iron neighbour** (each
frame closes this fraction of the remaining gap; ~63% equilibrated
after 1/fraction frames at 60 fps):

| Material next to hot iron | Fraction / frame | ~Time to 63% |
|---|---|---|
| Iron | 0.25 | ~4 frames (~0.07 s) |
| Stone / ice | ~0.078 | ~13 frames (~0.2 s) |
| Glass / lava | ~0.05 | ~20 frames (~0.3 s) |
| Sand | ~0.036 | ~28 frames (~0.5 s) |
| Water | ~0.028 | ~36 frames (~0.6 s) |
| Wood | ~0.026 | ~38 frames (~0.6 s) |
| Oil | ~0.022 | ~45 frames (~0.75 s) |

With several hot neighbours the times shrink roughly proportionally.
Vanilla, for comparison, equilibrated wood almost as fast as metal.

### Phase-transition verification (read-only; element files not Area 2's)

- **WATR**: freezes 273.15 K (0 °C) → ICEI; boils 373.0 K (99.85 °C)
  → WTRV. Correct as-is.
- **ICEI / SNOW**: `HighTemperature = 252.05 K` is only the entry gate
  for the `ST` transition branch; the branch itself melts only when
  `pt >= 273.15 K`, i.e. effective melt point 0 °C.
- **Steam**: v100.1 has **no `STMH` element** — steam is **WTRV**.
  It condenses at `LowTemperature = 371.0 K` (97.85 °C) via the `ST`
  branch → DSTW (or RIME below 273 K). That is ~2 K below the true
  373.15 K; the fix is a one-number change in `WTRV.cpp`, not made here.
- **LAVA**: solidifies when `pt < 973 K` (700 °C) → STNE. 700 °C is
  the **low end** of the basalt solidus range (700–1200 °C).
  Deliberately **not** raised to ~800 °C (1073 K): stone melts at
  983 K (`STNE.cpp` `HighTemperature = 983.0`), so a lava solidus above
  983 K would make a particle in the 983–1073 K band flip LAVA↔STNE
  every frame. Moving the lava solidus to 800 °C requires raising
  STNE's melt point to ≥1073 K first.
- **IRON** melts 1687 K (1414 °C) vs real 1811 K (1538 °C); **METL/BMTL**
  melt 1273 K (1000 °C) vs real steel ~1640–1780 K; **STNE** melts
  983 K (710 °C) vs real basalt ~1270–1470 K. All are element-file
  values, not changed here.

### Air grid resolution (measured from source)

From `src/SimulationConfig.h`: `CELL = 4`, `CELLS = (153, 96)` →
simulation area 612×384 px. The pressure (`pv`), velocity (`vx`,
`vy`) and ambient-heat (`hv`) fields therefore live on a **153×96 grid
of 4×4 px cells** — one air cell covers 16 particle pixels. Pressure
and wind cannot resolve features smaller than ~4 px, and
particle-scale temperature detail is averaged into the cell's `hv`.
The air constants are unchanged (`AIR_TSTEPP 0.3`, `AIR_TSTEPV 0.4`,
`AIR_VADV 0.3`, `AIR_VLOSS 0.999`, `AIR_PLOSS 0.9999`); velocity and
pressure are still capped at ±`MAX_PRESSURE` (±256). The
Navier-Stokes-ish solver itself is untouched.

## 3. Visuals & lighting (Area 3)

Rendering-only pass. No simulation, element-update or particle-data
code was changed; nothing here writes back to `graphicscache` or to
any `Particle`.

### Toggle

`RendererSettings::realisticVisuals`, default `true`
(`src/graphics/RendererSettings.h`). `Renderer::ApplySettings()`
copies the whole struct, so the flag propagates everywhere settings
are applied (GameView, RenderView, thumbnails, `PowderToyRenderer`).
To restore the original v100.1 look, set
`rendererSettings.realisticVisuals = false` before `ApplySettings()`
(or set the field to `false` in the header). There is no GUI checkbox:
adding one would mean editing `gui/render/RenderView.*`, which was
outside this pass's scope. Render presets do not touch the flag.

### Files changed

| File | Change |
|---|---|
| `src/graphics/RealisticVisuals.h` | **Created.** All tuning constants + `GlowHaloAlpha()`. |
| `src/graphics/Renderer.cpp` | Include; `prepare_alpha()` fire-splat constant; `PMODE_GLOW` halo falloff; new lava/smoke/liquid block in `render_parts()`. |
| `src/graphics/RendererSettings.h` | `realisticVisuals` flag (default `true`). |

### What changed

1. **Fire / hot-particle glow falloff** — `Renderer::prepare_alpha()`.
   The fire splat kernel was already a Gaussian, `exp(-0.10 * r^2)`
   (sigma ≈ 2.24 px), but the constant was an unnamed magic number. It
   is now `realistic::kFireAlphaFalloff = 0.12f` (sigma ≈ 2.04 px): the
   core stays hot, the skirt falls off faster. `render_fire()` itself is
   unchanged.
2. **Glow halo falloff** — `Renderer::render_parts()`, `PMODE_GLOW`
   block. Vanilla drew the halo at one constant alpha (`5 * cola / 255`)
   out to Manhattan distance 7 — a flat disc. The halo now uses
   `realistic::GlowHaloAlpha(cola, dist)`: base alpha 12 (slightly
   brighter near the core, so the falloff is visible) multiplied by a
   Gaussian permille table, sigma ≈ 2.5 px — 1000, 923, 726, 487, 278,
   135, 56, 20 for distances 0–7 (Chebyshev distance, `max(|x|, |y|)`).
   Centre (192) and immediate neighbours (96) keep their vanilla
   weights. `PMODE_BLUR` was left alone: it already has stepped alphas
   (30/20/10).
3. **Lava glow scaled by temperature** — new block in
   `Renderer::render_parts()`, after the colour-clamping block, before
   the finding-element highlight. `LAVA::graphics()` returns a constant
   `firea = 40` and a life-driven body colour that saturates, so
   temperature is the honest signal. Glow factor
   `= clamp((temp − 700 K) / (2000 K − 700 K), 0.10, 1.0)`: 700 K is
   where LAVA's own life formula, `(temp − 700) / 7`, reaches 0 —
   dull-red floor, and the glow never fully vanishes (floor 0.10) so
   cooling lava does not pop to black. 2000 K is the full-glow ceiling;
   freshly placed lava (~1795 K) keeps ≈ 84% of its vanilla glow.
   `firea` and `firer/fireg/fireb` are multiplied by the factor; the
   body colour is multiplied by `0.35 + 0.65 * factor`, so a cooling
   crust dims less than its glow and stays readable as dark rock.
4. **Liquid surface highlight / depth darkening** — same new block;
   applies to any element with `TYPE_LIQUID` in its `Properties`,
   except `PT_LAVA` (handled above). Surface: the `pmap` cell directly
   above is empty → each channel `+20`, capped at 255. Water
   `(32, 48, 208)` becomes `(52, 68, 228)` at the surface. Otherwise:
   count the run of same-type cells below (max 6) and darken 3% per
   cell (max 18% darker at 6 deep). Cost is at most 6 `pmap` reads per
   liquid particle, only for liquids. This is a depth *proxy*, not
   Beer–Lambert absorption: there is no true per-cell depth, no light
   transport, and a surface under another liquid (e.g. water under oil)
   is not highlighted — only air above counts.
5. **Smoke dissipation** — same new block; `PT_SMKE` only.
   `SMKE::graphics()` returns 1 (static, cached in `graphicscache`
   with `firea = 75`, `FIRE_BLEND` only), so per-particle fading can
   only happen here, on the local `firea`, after the cache lookup.
   Smoke with remaining life fades over its last 90 frames
   (`kSmokeFadeLife`, ≈ 1.5 s): `firea *= min(1, life / 90)`.
   Fire-created smoke starts at life 250–269, so it holds full opacity
   for ~160 frames, then fades instead of popping out when life hits 0.

   **Caveat — `life == 0` smoke is left at full opacity.**
   Brush-drawn smoke has `life == 0` (no `Create` function, default
   `life` is 0) and survives indefinitely, because SMKE has
   `PROP_LIFE_KILL_DEC` but not `PROP_LIFE_KILL` (the kill-on-zero
   branch requires the latter). Treating `life == 0` as "about to die"
   would have made all brush-drawn smoke invisible, so `life == 0` is
   treated as indefinite.
6. **Heat shimmer — explicitly skipped.** It would need a time-varying,
   per-pixel displacement of the finished frame driven by the air-heat
   field (`sim->hv`), i.e. a full-screen resample every frame. The
   renderer has a warp path (`render_gravlensing`, `DISPLAY_WARP`), but
   it is driven by gravity, not heat, and repurposing it was not trivial
   within this pass. No shimmer code exists anywhere in this change.

### Scope / gating

The new per-particle block runs only when `realisticVisuals` is on
**and** `colorMode == COLOUR_DEFAULT`. `COLOUR_HEAT`, `COLOUR_LIFE`,
`COLOUR_GRAD` and `COLOUR_BASC` already remap colour by temperature/life
and are not double-scaled. The finding-element highlight still
dominates (the block runs before it). `PowderToyRenderer.cpp` was **not**
changed: it default-constructs `RendererSettings`, so it gets
`realisticVisuals = true` automatically. `Renderer.h` was **not**
changed — no new members were needed.

### Constants (all in `src/graphics/RealisticVisuals.h`)

| Constant | Value | Why |
|---|---|---|
| `kFireAlphaFalloff` | `0.12f` (was unnamed `0.10f`) | Gaussian fire-splat exponent; sigma ≈ 2.04 px |
| `kGlowHaloBaseAlpha` / `kGlowHaloPermille[8]` | `12`, `{1000,923,726,487,278,135,56,20}` | Halo falloff ≈ Gaussian, sigma ≈ 2.5 px |
| `kLavaGlowTempMin` / `kLavaGlowTempMax` | `700 K` / `2000 K` | Glow floor = LAVA life-zero temp; ceiling near spawn temp |
| `kLavaGlowMinFactor` / `kLavaBodyMinFactor` | `0.10` / `0.35` | Cooling lava stays faintly visible / readable |
| `kSmokeFadeLife` | `90` frames | Fade-out tail, ≈ 1.5 s |
| `kLiquidSurfaceHighlight` | `+20` / channel | Subtle surface lift |
| `kLiquidDepthMax` / `kLiquidDepthDarkenPerCell` | `6` cells / `3%` | Max 18% darker at depth |

## 4. Chemistry (Area 4)

New header `src/simulation/RealisticChemistry.h` — a documented
reaction table (comments only, plus `#pragma once`): real equation,
in-game simplification, ratio used, and what is still simplified, for
each reaction group. It is included by every edited element file so
the table travels with the code. One particle is **not** one molecule:
a particle is a fixed, arbitrary amount of material (a "parcel"), so
ratios are stated per particle, not per mole.

### Files changed

| File | Function / site | Change |
|---|---|---|
| `src/simulation/RealisticChemistry.h` | (new file, comments only) | Documented reaction table for all 6 reaction groups below. |
| `src/simulation/elements/ACID.cpp` | `update()` | Dissolving now costs `ACID_DISSOLVE_COST = 2` life instead of 1. One ACID particle (life 75, dissolves only while life > 50) dissolves at most 13 target particles, then dies. Was: at most 25. Pool life-sharing by diffusion is unchanged and conserves the total budget. |
| `src/simulation/elements/O2.cpp` | `update()`, `TYP(r)==PT_FIRE` branch | O2 next to FIRE is still consumed, but only 2/3 of the time does the flame advance into it (`O2 -> FIRE`); 1/3 of the time it is fully reacted to CO2 (`O2 -> CO2`) and the flame does not advance there. The fire's temperature boost is unchanged. |
| `src/simulation/elements/CO2.cpp` | (header comment only) | No behaviour change: CO2 smothering of FIRE and 1:1 carbonation (`CO2 + WATR -> CBNW`) were already mass-conserving. Documented as such. |
| `src/simulation/elements/THRM.cpp` | new `update()`, `Element_THRM()` gains `Update = &update` | THRM now self-ignites when its own temperature reaches 1473 K (~1200 °C, the real thermite ignition temperature), converting to `LAVA(THRM)` at 3500 K with `life = 400`, `tmp = 20` — the exact burn state `FIRE.cpp` already uses for flame-contact ignition. `Simulation.cpp` then holds it at 3500 K while `tmp > 0` and solidifies it to BMTL (iron) on cooling. |
| `src/simulation/elements/GUNP.cpp` | `Element_GUNP()` properties | `Flammable` 600 → 400. Ignition chance per tick per adjacent flame is `Flammable/1000`, so a pile now burns as a visible front over several ticks instead of flashing in 1-2 ticks, while staying 20x more ignitable than OIL/WOOD (20). `Explosive = 1` and auto-ignition at 673 K kept. |

### Reaction equations + ratios used

1. **Acid dissolution** — real: `2 HCl + CaCO3 -> CaCl2 + CO2 + H2O`.
   In game: `1 ACID : <= 13 dissolved targets`, then the acid is spent.
   Special cases kept: `ACID + LITH -> H2`; acid on PLEX/NITR/GUNP/RBDM/
   LRBD ignites both particles; `ACID + WTRV -> CAUS`.
2. **Combustion / oxygen depletion** — real: `2 C8H18 + 25 O2 ->
   16 CO2 + 18 H2O + heat`. In game: `1 O2 consumed : 2/3 flame advance
   (O2 -> FIRE), 1/3 fully reacted (O2 -> CO2)`. FIRE already tracks O2/H2
   contact in its tmp bits (both set -> FIRE becomes WTRV, i.e. H2 + O2
   -> water). CO2 smothers FIRE (unchanged).
3. **Lava + water** — real mass ratio ~`1 lava : 0.2–0.35 water`
   (cooling + solidification release ~900 kJ/kg; boiling water needs
   ~2600 kJ/kg). In game (`FIRE.cpp` `updateLegacy`): `1 LAVA + 1 WATR
   -> 1 STNE + 1 WTRV` — the steam was added at merge time (see §5).
   The 1:1 per-particle ratio is kept as a gameplay simplification.
4. **Thermite** — real: `Fe2O3 + 2 Al -> 2 Fe + Al2O3`, ignites
   ~1200 °C, burns ~2500 °C, leaves molten iron, needs no air. In game:
   `1 THRM -> 1 LAVA(THRM, 3500 K, tmp 20) -> 1 BMTL`. Ignition routes:
   flame/lava/plasma contact (`FIRE.cpp`, 1/500 per tick per neighbour)
   plus the new 1473 K self-ignition in `THRM.cpp`.
5. **Gunpowder** — real (idealised): `2 KNO3 + S + 3 C -> K2S + N2 +
   3 CO2 + heat`. Deflagration, not detonation; internal oxidiser, so no
   air needed. In game: ignition 40% per adjacent flame per tick,
   `1 GUNP -> 1 FIRE` (+ pressure via `Explosive = 1`), auto-ignition
   673 K.
6. **Explosions** — documented only, not changed. Real blast
   overpressure falls off roughly as 1/r³; the game uses flat radii
   (see §5).

### New elements & reactions (Area 4, part 2)

Eleven new elements were appended at the end of
`simulation_elem_names` in `src/simulation/elements/meson.build`
(IDs 196–206; no existing ID moved, old saves still load):
**RUST** (rust, Fe2O3·nH2O), **BRIN** (saturated brine, ~1200 kg/m³,
freezes 252 K, boils 382 K), **MGLS** (molten glass, sets 1473 K),
**MIRON** (molten iron, freezes 1687 K to match IRON.cpp; real
1811 K), **ASH** (wood ash), **SOOT** (carbon), **CHLO** (chlorine
gas), **AMMO** (ammonia gas), **LIME** (limestone, CaCO3),
**CAO** (quicklime), **CNCR** (wet concrete). Full property tables,
equations, sources and simplifications are in
`REALISM-reactions-elements.md` and in `RealisticChemistry.h`
reactions 7–20.

New reactions (equations; sites in parentheses):

- Rusting: `4 Fe + 3 O2 + 6 H2O -> 4 Fe(OH)3` — IRON + BRIN → RUST,
  solid BMTL + BRIN/WATR → RUST, MIRON + O2 → RUST (hot), CHLO +
  IRON/METL → RUST. Oxygen is ambient, not a consumed particle.
- Rust reduction: `Fe2O3 + 3 H2 -> 2 Fe + 3 H2O` above 773 K
  (RUST + H2 → IRON + WTRV).
- Electrolysis: `2 H2O -> 2 H2 + O2` (WATR + SPRK → H2 + O2).
- Brine: BRIN + WATR → 2×SLTW (dilution); hot BRIN → SALT.
- Limestone: `CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O` (ACID + LIME →
  CO2, acid pays its dissolve cost); calcination `CaCO3 -> CaO +
  CO2` above 1098 K (LIME → CAO + CO2).
- Slaking: `CaO + H2O -> Ca(OH)2`, ΔH ≈ −63.7 kJ/mol (CAO + WATR
  → BASE, +150 K). Ash leaching: ASH + WATR → BASE (lye).
- Ammonia: `NH3 + HCl -> NH4Cl` (AMMO + ACID → SALT); AMMO
  fertilises PLNT (new sprout).
- Chlorine: `Cl2 + H2O ⇌ HCl + HOCl` (CHLO + WATR → ACID);
  `H2 + Cl2 -> 2 HCl` (CHLO + H2 → 2×ACID).
- Photosynthesis growth: `6 CO2 + 6 H2O + light -> C6H12O6 +
  6 O2` — PLNT absorbing CO2 now also grows a sprout (light not
  checked; see the area note).
- Soot oxidation: `C + O2 -> CO2` above 800 K.
- Quenching: MIRON + WATR → IRON + WTRV; MGLS + WATR → GLAS
  (¾) or BGLA (¼, thermal shock).
- Concrete curing: `2 C3S + 6 H2O -> C3S2H3 + 3 Ca(OH)2`
  (CNCR + WATR → STNE, +20 K; slow self-cure).

Not added: SOAP already exists (with soap+oil foam and BASE + OIL
→ SOAP saponification); H2O2 was dropped (needs a catalyst family
for one reaction); hydrogen already exists as H2. Property entries
for brine / molten glass / liquid iron were added to
`RealisticLiquids.h` (`Real::Brine*`, `Real::MoltenGlass*`,
`Real::LiquidIron*`, sources [B1]/[G1]/[I1]).

## 5. Merge review (what the merge itself did and found)

The four areas were developed concurrently in this tree; the merge
agent reviewed them for conflicts before building.

- **No symbol clashes.** The three new headers live in separate
  namespaces (`RealisticLiquids`, `RealisticThermal`,
  `realistic`) and `RealisticChemistry.h` contains no code at all.
  No renames were needed.
- **Duplicated liquid densities (documented, not "fixed").**
  `RealisticLiquids.h` (`Real::` namespace) and `RealisticThermal.h`
  (material table) both record water / seawater / oil / lava densities,
  with small differences that are all inside the cited real ranges:
  water 998 vs 1000 kg/m³, oil 870 vs 900 kg/m³, lava 2700 vs 2800
  kg/m³, seawater 1025 kg/m³ in both. The two tables serve different
  purposes (Area 1: viscosity/heat-capacity game mapping; Area 2:
  conduction via rho·cp) and are consumed by different code, so they
  were left as-is rather than risking a refactor; a future cleanup
  could make `RealisticThermal.h` the single source of truth. The
  values are not used together anywhere, so the duplication cannot
  produce inconsistent behaviour.
- **Steam from lava + water — DONE at merge.** Area 4's open item:
  `FIRE.cpp` `updateLegacy()` killed the water particle when lava
  touched it, producing stone but no steam. The merge adds, in the
  `rt == PT_WATR || PT_DSTW || PT_SLTW` branch and only for
  `t == PT_LAVA`: `part_change_type(ID(r), x+rx, y+ry, PT_WTRV)` followed
  by `parts[ID(r)].temp = 450.0f` (freshly boiled steam, well above
  WTRV's 371 K condensation point), so the reaction now reads
  `1 LAVA + 1 WATR -> 1 STNE + 1 WTRV`. `part_change_type` preserves
  the particle's temperature, which is why the explicit 450 K is
  needed; it also correctly updates `pmap` for the gas type, and the
  same in-place type-change pattern is already used elsewhere in
  `updateLegacy` (ICEI → WATR). Fire + water is unchanged (fire is
  still doused, water still deleted) — only the lava quench path makes
  steam.
- **Fire without oxygen — partially handled (Area 1, as designed).**
  FIRE life countdown + low-pressure decay (pressure < −20 with no O₂
  nearby → −2 extra life/frame) and the no-fuel cooling are in place.
  A fire in a sealed box at normal pressure with no O₂ particles still
  burns out only by its life countdown — ambient air is implicit, and
  there is no explicit oxygen field. See §7.
- **Explosion falloff — NOT done.** BOMB still destroys everything in
  a fixed radius of 8 with no falloff and flat +0.1 pressure per cell;
  BANG still adds +0.5 pressure at its own cell. DEST already consumes
  its own life as it destroys (life −= 4 per kill, −= 12 for solids),
  which is a built-in falloff. Left as an open item (§7).
- **Steam is WTRV in v100.1; there is NO STMH element.** Nothing to
  rename or add.
- **Lava solidus kept at 973 K.** Raising it to ~1073 K (800 °C) would
  make particles in the 983–1073 K band flip LAVA↔STNE every frame,
  because STNE melts at 983 K. See §2.
- **Simulation.cpp brace balance — verified, no problem.** A naive
  brace count reported a −1 imbalance; a proper count that strips
  comments and string/char literals gives exactly 0 for both the fork
  and the pristine v100.1 copy. The −1 was a counting artefact
  (braces inside comments/strings), pre-existing upstream, and no
  upstream code was "fixed".
- **Merge edits in total:** one change, the lava+water steam patch in
  `src/simulation/elements/FIRE.cpp` (13 lines added, 1 line replaced).
  Everything else in the fork is the four areas' work as delivered.

## 6. Build, test & performance

Merged and verified by the build agent on 2026-12-11 (UTC 2026-12-10
evening) on this Ubuntu 24.04 VM (4 cores, ~300 MB free RAM, gcc
13.3.0). All four areas' code plus the one merge change (lava+water
steam) compile and run.

### Build

- **Dependencies installed via apt:** `meson` 1.3.2, `ninja-build`
  1.11.1, `libsdl2-dev` 2.30.0, `libfftw3-dev` 3.3.10,
  `liblua5.2-dev` 5.2.4, `libcurl4-openssl-dev`, `libpng-dev`,
  `zlib1g-dev`, `libbz2-dev`, `libjsoncpp-dev`, plus `imagemagick`
  and `x11-apps` (screenshot tooling). One environment quirk:
  `apt-get update` stalled for ~10 minutes on the
  `mirror.cogentco.com` Ubuntu mirror; removing that mirror from
  `/etc/apt/sources.list.d/ubuntu.sources` (leaving only
  `azure.archive.ubuntu.com`) made the update finish in ~10 s. The
  original sources file is backed up at `/tmp/ubuntu.sources.bak`.
- **Meson configure:** `meson setup build --buildtype=plain
  -Dcan_install=no -Dlua=lua5.2`. The default `-Dlua=auto` picks
  `luajit`, which is not installed, so `-Dlua=lua5.2` was used
  (recorded here; the default was not changed in the tree). All
  dependencies were found (libcurl 8.5.0, fftw3f 3.3.10, libpng16
  1.6.43, sdl2 2.30.0, bzip2 1.0.8, jsoncpp 1.9.5).
- **Build:** `ninja -C build -j1 powder` — 355/355 targets, exit 0,
  ~8.5 minutes. `-j1` was used because the VM has only ~300 MB free
  RAM (a swapfile could not be enabled: `swapon` is not permitted in
  this VM). Binary: `build/powder` (12,263,168 bytes). The build
  directory was removed after testing (see below).
- **One fork-introduced build error was fixed at merge time.**
  `RealisticThermal.h` included `"ElementNumbers.h"` on the
  assumption that it defines the `PT_*` element constants; it does
  not — the generated header only defines the `ELEMENT_NUMBERS(X)`
  macro. The `PT_*` constants are enumerated in
  `src/simulation/ElementClasses.h`, so the include was changed to
  that header (with a comment explaining why). No values or logic
  were changed. No other build errors occurred: the
  `RealisticLiquids.h`, `RealisticChemistry.h` and
  `RealisticVisuals.h` headers, all element edits, the
  `Simulation.cpp` heat rewrite, the `Air.cpp` diffusion pass, the
  `Renderer.cpp` changes and the lava+water steam patch in `FIRE.cpp`
  all compiled cleanly under the project's own `cpp_std=c++20`.
  (The earlier `-std=c++17` failure on upstream `Pixel.h` reported by
  Area 1 is an upstream C++20 requirement, not a fork problem.)
- **Control build:** the pristine upstream v100.1 (copied to
  `/tmp/tpt-original`, never modifying `~/workspace/powder-toy/`)
  was built the same way for the before/after comparison: 427/427
  targets, exit 0, binary `/tmp/tpt-original/build/powder`
  (12,250,256 bytes). The `/tmp` copy was removed after testing.

### Efficiency round — core physics (2026-12-11, no behaviour change)

See `EFFICIENCY.md` and `REALISM-core-physics.md` for the full
account. In short: the conduction loop in `TransitionPhase` now
reads precomputed tables instead of searching the material table
and evaluating divisions + `sqrt` per neighbour pair per frame, the
`UpdateParticles` loop caches `elements[t]`, `Air::update_air`
precomputes vorticity once per frame instead of five
`vorticityBmap()` calls per cell, and both air 3×3 kernels hoist
their bounds checks for interior cells. The cached tables were
verified **bit-identical** to the old evaluation for all 512 types
and all 262,144 type pairs, so temperatures, phase transitions,
pressure and wind are unchanged; only per-frame cost changes
(~24 ns saved per conducting neighbour pair, ~2.3 ms one-time
table build on the first conducting frame, 1 MiB static pair table).
No latent heat, temperature-dependent k/cp, or gas-law coupling was
added in this round — each is costed as a deferred item in
`REALISM-core-physics.md` §4.

**Not re-verified by a full build in this round:** the VM no longer
has the build dependencies installed (`meson`, `ninja`, SDL,
jsoncpp, Lua dev packages are absent) and only ~330 MB RAM is free
with another worker active, so the game was **not** rebuilt or run
headless this round. What was verified: `RealisticThermal.h`,
`Air.cpp` and `Simulation.cpp` all compile clean with
`g++ -fsyntax-only -std=c++20` (meson-generated
`ElementNumbers.h`/`ToolNumbers.h` regenerated into `/tmp/gen`,
`json/json.h` stubbed minimally, `-include stack` working around a
pre-existing transitive-include gap — see `EFFICIENCY.md` §5), plus
the bit-identity test and microbenchmarks above. **Coordinator: run
the full build + Xvfb headless test before any push** (commands in
`EFFICIENCY.md` §5), including a hot lava/metal conduction scene
and a windy scene, and compare frame-30/600/1200 counts against the
pre-round binary.

### Headless test method

Both binaries were run under Xvfb (`xvfb-run -a`, 1280×1024) with
`ddir` pointing at a run directory, driving the scene from
`run/autorun.lua` (TPT's built-in `autorun.lua` startup script). The
script builds the scene with the Lua API (`sim.createParts`,
`sim.createLine`, `sim.edgeMode(1)` for solid border walls),
registers a `TICK` handler, logs per-type particle counts to
`run/test-results.txt`, and takes in-game screenshots with
`tpt.screenshot(0, 0)` at frames 30, 600 and 1200. Counts are taken
by scanning all particle slots (0–30000), not just `0..partCount()`,
because the particle array is a free list: after deaths, live
particles can sit above the live count.

**Two harness pitfalls found (both affect vanilla identically, and
neither is a fork bug):** (1) STNE is a *powder* (`TYPE_PART`,
Gravity 0.3), not a solid — a floating stone block falls, and a
stone floor with nothing under it falls out of the sim. The first
scene put the floor at y=378 (its bottom rows sit inside the
y≥380 out-of-bounds kill line) and floated a stone block 35 px
above it, so the whole scene drained out of the bottom in ~240
frames — in vanilla too. The fixed scene uses `sim.edgeMode(1)`
(solid border walls) and a floor whose bottom row sits at y=379,
resting on the wall. (2) The default edge mode in a fresh profile
is `EDGE_VOID` (no border walls), so an unsupported floor cannot
rest on the bottom edge at all.

**Test scene** (612×384, `run/autorun.lua`): stone floor with three
dividers making four trays — (1) water pool; (2) water with an oil
layer on top; (3) lava pool with a water blob dropped on it;
(4) wood pile lit with fire, plus ice, thermite, gunpowder and acid;
an oxygen pocket with a spark of fire (top right); and a metal rod
and a wood rod with lava on one end of each (heat conduction).

### Results (same scene, same frame counts)

Particle counts per type (full-scan counts; totals are
`sim.partCount()`):

| Type | Fork f1 | Fork f30 | Fork f600 | Fork f1200 | Vanilla f1 | Vanilla f30 | Vanilla f600 |
|---|---|---|---|---|---|---|---|
| total | 21393 | 21381 | 15166 | 15135 | 21393 | 21383 | 15547 |
| WATR | 5672 | 5585 | 4358 | 2294 | 5672 | 5562 | 2649 |
| OIL | 1291 | 1286 | 6 | 1 | 1291 | 1287 | 1 |
| LAVA | 2330 | 2403 | 3722 | 3556 | 2330 | 2866 | 1689 |
| STNE | 5407 | 5338 | 4156 | 4316 | 5407 | 4909 | 6188 |
| FIRE | 366 | 1175 | 19 | 3 | 368 | 930 | 184 |
| WOOD | 3004 | 2611 | 145 | 140 | 3002 | 2711 | 12 |
| ICEI | 435 | 435 | 296 | 262 | 435 | 435 | 0 |
| WTRV | 0 | 71 | 1316 | 3382 | 0 | 95 | 3360 |
| SMKE | 0 | 0 | 7 | 1 | 0 | 0 | 803 |
| THRM | 146 | 146 | 0 | 0 | 146 | 146 | 0 |
| BMTL | 0 | 0 | 21 | 21 | 0 | 0 | 6 |
| GUNP | 167 | 0 | 0 | 0 | 167 | 142 | 0 |
| ACID | 257 | 0 | 0 | 0 | 257 | 1 | 0 |
| METL | 549 | 545 | 533 | 539 | 549 | 511 | 549 |
| CO2 | 0 | 0 | 445 | 445 | 0 | 0 | 0 |
| O2 | 1769 | 1769 | 63 | 63 | 1769 | 1769 | 0 |

(Vanilla only reached frame 600 in the 90 s timeout, so there is no
vanilla frame-1200 row. Full logs: `run/test-results-fork.txt`,
`run/test-results-vanilla.txt`.)

What the comparison shows, per change:

- **Heat conduction is gradual now (Area 2).** Vanilla ice is
  entirely gone by frame 600 (ICEI 0) and vanilla water has boiled
  away much faster (WATR 2649 vs fork 4358; WTRV 3360 vs 1316);
  vanilla lava has mostly solidified (LAVA 1689, STNE 6188) while
  fork lava stays molten far longer (LAVA 3722, STNE 4156). The
  fork's metal rod also melts less at frame 30 (METL 545 vs 511).
  The fork's numbers are consistent with Fourier-law pairwise
  exchange instead of vanilla's instant whole-neighbourhood
  equilibration.
- **Fire dies when its fuel runs out (Area 1).** Fork fire is nearly
  out by frame 600 (FIRE 19, then 3) and 140–145 wood particles
  survive unburnt; vanilla fire is still burning at frame 600
  (FIRE 184) and has consumed nearly all the wood (12 left).
- **Oxygen chemistry (Area 4).** The fork's oxygen pocket leaves
  63 O2 and produces 445 CO2 (the 1/3 `O2 -> CO2` branch); vanilla
  converts the whole pocket to fire and leaves 0 O2 and 0 CO2.
- **Thermite (Area 4).** Fork produces 21 BMTL (molten iron) from
  the thermite pile vs vanilla's 6.
- **Smoke clears (Area 1).** Fork smoke is essentially gone by
  frame 600 (SMKE 7); vanilla still has 803 smoke particles
  lingering.
- **Steam from lava + water (merge change).** Steam (WTRV) is
  present at the lava/water contact from frame 30 onward in the
  fork (71 at frame 30, rising as water boils). Note: vanilla also
  makes steam by ordinary boiling where water touches hot lava
  (95 at frame 30), so the aggregate counts do not isolate the
  new 1:1 quench path (`1 LAVA + 1 WATR -> 1 STNE + 1 WTRV`) from
  boil-off; the quench conversion itself is in the code and the
  contact produces steam rather than deleting the water. Overall
  the fork makes *less* steam than vanilla by frame 600 because
  its gradual conduction boils water more slowly.
- **Oil floats; oil burns away.** In both builds the oil layer sits
  on the water in tray 2 at frame 30 and is essentially gone by
  frame 600 (OIL 6 fork / 1 vanilla) — it boils off at 333 K
  (`OIL -> GAS`) as heat reaches it through the stone divider
  from the lava tray. The oil-vs-water *speed* race was not
  timed in this run (see §8).
- **Acid is consumed.** ACID is gone by frame 30 in both builds
  (257 → 0 fork, 1 vanilla); the fork's ≤13-target budget was not
  counted particle-by-particle, but the acid does not eat through
  the whole scene — the floor and dividers survive.

Screenshots (612×384, in-game captures, sim area only):

- `screenshot-fork.png` — fork, frame 600: water pool still
  present, oil gone, lava pool a dull orange-red cooling crust
  (its glow has dimmed with temperature — Area 3), wood pile
  burnt out, ice blob intact, thin steam haze, rods intact.
- `screenshot-original.png` — vanilla, frame 600: the screen is
  filled with a blue-grey steam/smoke cloud (3360 WTRV + 803
  SMKE), the lava pool is a small bright spot (mostly solidified),
  the water pool is smaller, the ice is gone, fire is still
  burning at bottom right.
- `screenshot-fork-30.png` / `screenshot-original-30.png` — both
  builds at frame 30: nearly identical (scene intact, oil floating
  on water, lava pool bright, wood pile burning, O2 cloud).
- `screenshot-fork-1200.png` — fork, frame 1200: steam has filled
  much of the screen (WTRV 3382), the lava pool is a dark
  orange-brown crust with only a faint glow, the water pool is
  smaller, the rods and the ice blob are still there; the sim is
  stable (total 15135).

The binary starts, loads the scene, runs for 1200+ frames and
takes screenshots without crashing in all runs (fork: three
full-scene runs plus four diagnostic runs; vanilla: two runs).
No crashes, no hangs, no assertion failures were observed. The
game was killed by timeout at the end of each run (`timeout 90`),
not by exiting on its own.

### Performance

No isolated simulation benchmark was run. Under Xvfb (software
rendering, 1.5 shared CPUs) the fork advanced ~1200 frames in
~86 s (~14 fps) and vanilla ~600 frames in ~56 s (~11 fps) for
the same scene — but those wall-clock numbers are dominated by
software rendering under Xvfb and by the differing particle
counts (vanilla had far more airborne steam/smoke to render), so
they are **not** a measurement of the simulation cost of the
fork's changes and no speedup or slowdown is claimed. The expected
per-frame costs are unchanged from the area notes: ~8 neighbour
checks + up to 2 table lookups per particle for heat conduction,
8 pmap lookups per liquid particle for cohesion, ≤6 pmap reads
per liquid particle in the renderer. No new allocations, no new
passes.

### Clean-up

The `build/` directory was removed after testing (the fork's
`.gitignore` already contains `build*/*`, so a future build
directory would be ignored anyway). The `/tmp/tpt-original` copy
of upstream used for the control build was also removed. The
`run/` directory is kept: it holds `autorun.lua` (the test scene),
`test-results.txt` / `test-results-fork.txt` /
`test-results-vanilla.txt` (count logs) and the per-run
screenshots. `~/workspace/powder-toy/` and `~/workspace/tpt-rust/`
were not modified. No GitHub repository was created and nothing
was pushed.

## 7. What is still simplified / not done

- **Viscosity ratios are compressed by orders of magnitude.** Lava is
  not 10⁵× slower than water, only ~2–3× slower per frame in effect.
  True rheology (yield stress, shear-thinning) is not modelled. The
  sideways-spread search range (`rt`) in `Simulation.cpp` is still
  global, not per-element.
- **No real surface tension, contact angle, or capillary action.**
  `ApplyLiquidCohesion` is a droplet-shape heuristic only.
- **Fire still has no explicit oxygen field.** Ambient air is implicit;
  only O₂ particles / pressure stand in for oxygen availability. A fire
  in a sealed, oxygen-free box at normal pressure still burns out only
  by its life countdown.
- **No real gas law.** Pressure is not computed from temperature and
  density; hot air rises only via the Boussinesq convection term in
  `update_airh` (weight capped at 0.01, gravity-capped). Heating air
  does not raise its pressure by pV = nRT.
- **No radiation.** Heat moves only by conduction to neighbours and by
  the ambient-heat (`hv`) exchange. A hot object does not warm distant
  objects across empty space.
- **No latent heat.** Melting/boiling/freezing happen instantly at the
  threshold with no energy absorbed or released; there is no
  solid/liquid mixture state.
- **No temperature dependence of k, rho, cp.** Real values drift with
  temperature (e.g. water cp, metal k); the tables use constants.
- **Compressed time.** The sqrt() diffusivity scaling (§2) is a
  gameplay compromise, not SI time. HeatCapacity values (2.0 / 0.8 /
  1.3) are compressed ratios, not the real volumetric values (4.19 /
  1.65 / 2.7 MJ/m³/K).
- **Air is still explicit and coarse.** 4 px cells, no sub-grid
  turbulence model; the new damping only removes the grid-scale
  checkerboard mode. Ambient-heat exchange is still vanilla: it ignores
  that there are `CELL²` air pixels per cell and uses vanilla
  `HeatCapacityOf` (default 1.0 for most elements), not the table's
  rho·cp.
- **Explosion falloff not done.** BOMB/BANG use flat radii / flat
  pressure; real blast overpressure falls off roughly as 1/r³.
- **Chemistry is one-step particle swaps.** No pH, no acid/base
  strength scale, no molar masses per particle, no multi-step
  mechanisms, no reaction kinetics beyond per-tick chances; temperature
  is the only rate variable. Thermite produces no separate Al₂O₃ slag;
  gunpowder produces no K₂S/N₂ split; acid targets just vanish (except
  LITH → H₂). O₂ → CO₂ 1/3 branching is a tuning choice, not a
  measured rate. Lava+water uses 1:1 per particle, not the real
  ~1:0.2–0.35 mass ratio.
- **Rendering is still fakes, not light transport.** No ray tracing,
  no real shadows, no global illumination, no refraction, no specular
  model, no heat shimmer. Fire falloff is a 2-D Gaussian splat, not
  volumetric emission; lava "temperature glow" is a linear ramp between
  two chosen temperatures, not black-body radiation; liquid shading is
  a top-surface test plus a same-type run count, not a depth buffer.
  Smoke fading keys off `life`, which for brush-drawn smoke is 0
  (indefinite) rather than a real age.
- **Element transition temperatures not aligned to real values.**
  WTRV condenses at 371.0 K instead of 373.15 K; IRON melts at 1687 K
  instead of 1811 K; METL/BMTL melt at 1273 K instead of ~1640–1780 K;
  STNE melts at 983 K instead of ~1270–1470 K. These are one-number
  changes in element files, deliberately left for a follow-up pass so
  this fork does not change phase behaviour beyond what the four areas
  scoped.
- **Performance:** the heat block now runs every frame for every
  non-insulator particle (previously gated by a `HeatConduct/250`
  chance). Cost is ~8 neighbour checks per particle per frame; the
  per-pair work is now a cached table lookup instead of a material
  table search + divisions + `sqrt` (see `EFFICIENCY.md` — the
  tables are bit-identical to the old evaluation, and the
  2026-12-11 efficiency round also cached `elements[t]` in
  `UpdateParticles`, precomputed vorticity in `update_air`, and
  hoisted the air kernels' bounds checks). The cohesion pass adds 8
  pmap lookups per liquid particle; the renderer adds ≤ 6 pmap
  reads per liquid particle plus one table lookup per halo pixel.
  No new allocations, no new passes. Measured frame-time impact:
  see §6 and `EFFICIENCY.md` §4 (microbenchmarks only — no
  full-game frame rate was measured in the efficiency round).

## 8. Manual test scenes (expected outcomes)

Observed results from the headless run (§6) are marked **[observed]**,
**[partial]** or **[not measured]** per scene. The full scene is
`run/autorun.lua`; counts are in `run/test-results-fork.txt` and
screenshots are `screenshot-fork*.png` / `screenshot-original*.png`.

1. **Oil vs water race.** Two identical ramps / flat trays, one WATR,
   one OIL, released at the same time. Water visibly outruns oil; oil
   pools thicker and spreads slower. Heated oil (e.g. placed on HEAC or
   pre-heated with the heat tool) spreads noticeably faster than cold
   oil. **[not measured]** — no race was timed in the headless run;
   oil floating on water was observed (scene 2).
2. **Oil floats.** Pour OIL onto WATR: oil stays on top (Weight 26 < 30).
   **[observed]** — frame-30 screenshots show the oil layer sitting
   on the water in tray 2, in both builds.
3. **Lava flow.** Pour LAVA on a slope: hot lava creeps slowly; as it
   cools (place a small amount and wait, or cool with WATR nearby) it
   stiffens, stops, and turns to STNE below 973 K. Lava sinks through
   water/oil. **[partial]** — the lava pool is still largely molten
   at frame 1200 (LAVA 3556) and its rendered glow has dimmed to a
   dull crust (screenshots), and LAVA↔STNE conversions are visible
   in the counts; a full cool-to-stone of the pool was not reached
   in 1200 frames, and sinking through water/oil was not isolated.
4. **Lava + water = stone + steam.** Pour LAVA into WATR: stone forms
   where they meet **and** steam (WTRV) rises from the contact point.
   (Merge change — verify this in-game.)
   **[observed]** — WTRV appears at the contact from frame 30
   (71) and grows as water boils; see the §6 caveat that aggregate
   counts do not isolate the 1:1 quench path from ordinary boil-off.
5. **Water droplets.** Flick a few isolated WATR particles into the air
   (spray tool, small brush): droplets hold together better and surfaces
   look smoother than before; no change to bulk pooling.
   **[not measured]** in the headless run.
6. **Fire needs fuel.** Light a single FIRE particle in open air: it
   cools and dies quickly (a few dozen frames). Light FIRE on WOOD/OIL:
   sustained burning. FIRE surrounded by O₂ lasts longer than the same
   fire in plain air. **[observed]** — fork fire is nearly out by
   frame 600 (FIRE 19, then 3) with 140 wood particles surviving
   unburnt, while vanilla fire is still burning (184) with only 12
   wood left.
7. **Fire suffocates.** Light FIRE on WOOD inside a sealed box, then
   pump the box to low pressure (or use the vacuum tool / BHOL): the
   flame dies much faster than the same setup at normal pressure.
   **[not measured]** — no low-pressure box was built in the
   headless run.
8. **Embers.** Burn a WOOD pile and watch the end of the fire: hot smoke
   drifts, and where it touches unburnt WOOD it can start a new flame.
   Cold smoke from an old fire clears faster than before.
   **[partial]** — cold smoke clearing is observed (SMKE 7 fork vs
   803 vanilla at frame 600); ember re-ignition of unburnt wood
   was not isolated.
9. **Wood autoignition.** Heat a WOOD block with HEAC (no flame) past
   ~600 K: it catches fire on its own. The same block in a vacuum
   (pressure < −5) does not autoignite. **[not measured]** in the
   headless run.
10. **Metal vs wood rod.** Two horizontal rods (IRON/METL and WOOD), one
    end touching lava. The metal rod heats along its length within
    ~1 s; the wood rod takes several seconds to heat through and chars /
    ignites much later. In vanilla both heated in ~1 frame.
    **[partial]** — both rods survive to frame 1200 (screenshots);
    the metal rod loses slightly less to melting at frame 30
    (METL 545 fork vs 511 vanilla) and the wood rod is intact,
    consistent with gradual conduction, but no temperature readout
    along the rods was taken, so the heating *rate* difference was
    not measured.
11. **Water pot.** WATR over a heater / lava (through metal). Water warms
    gradually, starts boiling (→ WTRV) at ~373 K. Verify with the HUD
    temperature display that boiling starts at 100 °C, not earlier.
    **[not measured]** — no HUD temperature readout was taken; steam
    production was observed but the exact 373 K threshold was not
    verified.
12. **Ice in warm water.** ICEI in 20 °C water melts at 0 °C (particle
    temp 273 K) into WATR; steam above boiling water (WTRV) condenses
    back to DSTW when it cools below ~98 °C (371 K — note the 2 K
    deviation). **[partial]** — fork ice survives far longer than
    vanilla (ICEI 296 at frame 600 vs 0 vanilla), consistent with
    gradual conduction; the exact 273 K melt point and the 371 K
    condensation point were not verified with a temperature readout.
13. **Lava pool cooling.** LAVA left to cool solidifies to STNE below
    700 °C (973 K); no flicker between LAVA and STNE at the boundary.
    **[partial]** — see scene 3; no flicker was observed in the
    counts (STNE rises monotonically as lava cools/quenches).
14. **Pressure wave.** Stamp an explosion / use the air tools to make a
    sharp pressure pulse; with the pressure display on, the wave should
    look smooth and decay without a persistent fine-grained checkerboard
    shimmer. Wind from a fan should look steadier than vanilla.
    **[not measured]** — no pressure-display readout was taken.
15. **Acid is consumed.** Draw a small pool of ACID on a large block of
    STNE (or WOOD). The acid dissolves a limited patch (~13 target
    particles per acid particle) and then disappears; it does not eat
    through an arbitrarily large block. A larger acid pool dissolves
    proportionally more. **[partial]** — ACID is gone by frame 30
    (257 → 0) and the floor/dividers survive, so the acid is
    consumed rather than eating the scene; the exact ≤13 budget was
    not counted particle-by-particle.
16. **Fire in pure oxygen decays.** Fill a sealed box with O2, ignite one
    corner. The fire spreads a short distance, throws off CO2, and dies
    out instead of converting the whole O2 cloud into a self-sustaining
    fireball. (Full "fire dies without oxygen" still needs an oxygen
    field — see §7.) **[observed]** — fork: 63 O2 left and 445 CO2
    produced at frame 600; vanilla: 0 O2 and 0 CO2.
17. **CO2 smothers fire.** A FIRE in/near CO2 is extinguished, as before.
    **[not measured]** as an isolated scene.
18. **Thermite burns hotter/longer than gunpowder.** Ignite a THRM pile
    and a GUNP pile side by side. THRM converts to white-hot
    `LAVA(THRM)` held at 3500 K, sustains, and cools into solid BMTL
    (iron); it also ignites when heated to 1473 K with no flame in
    contact (e.g. placed on very hot metal). GUNP burns as a fast visible
    front over several ticks, produces FIRE + pressure, and is gone —
    no lingering molten metal, lower peak temperature.
    **[partial]** — THRM is gone by frame 600 in both builds and
    the fork leaves 21 BMTL vs vanilla's 6; GUNP is gone by frame
    600 in both. The 1473 K *self*-ignition route (no flame in
    contact) was not isolated from flame-contact ignition.
19. **Gunpowder needs no air.** A GUNP pile ignites and burns in a vacuum
    / sealed box with no O2, as real black powder does (internal
    oxidiser). **[not measured]** as an isolated scene.
20. **Visuals.** Fire: hot core with a halo that visibly fades with
    distance instead of a uniform bright disc. Lava: freshly placed lava
    looks near-vanilla; as it cools its glow shrinks faster than its body
    colour, ending as a faintly glowing dark crust. Water/oil pools: a
    slightly lighter top line and gentle darkening with depth (up to
    ~18%). Smoke: fire-generated smoke thins and fades over its last
    ~1.5 s instead of vanishing in one frame; brush-drawn smoke is
    unchanged. Toggle `realisticVisuals = false` to compare with the
    vanilla look. **[partial]** — the lava cooling/dimming is
    clearly visible comparing the frame-30 and frame-600 fork
    screenshots, and the fork frame-600 air is far clearer than
    vanilla's (smoke fade); the fire-halo falloff and the liquid
    surface/depth shading are subtle at this scale and were not
    measured pixel-by-pixel.
21. **No regression / save compatibility.** A save with mixed materials
    at room temperature stays at room temperature; PHOT heat conduction
    still works; GEL tmp still controls insulation. Load an old v100.1
    save containing WATR/OIL/LAVA/FIRE: it loads (IDs and names
    unchanged); behaviour follows the new values above.
    **[partial]** — the scene builds and runs stably for 1200+
    frames with no crashes; an old-save load was not exercised in
    the headless run (IDs/names are unchanged in the diff, so the
    format risk is nil beyond that).

## 9. Next steps

- **SPH / real liquid solver.** Replace the Loss-based viscosity and
  the global sideways-spread range with a per-element, particle-based
  (SPH-style) or grid-based liquid solver with true viscosity,
  pressure and surface tension (curvature pressure, contact angles).
- **Full Navier–Stokes air.** Replace the current pressure/velocity
  grid update with a proper incompressible (or weakly compressible)
  solver, and implement the real gas law (pV = nRT) so heating air
  raises its pressure.
- **Radiation + latent heat.** Add radiative heat transfer across empty
  space and latent heat at phase transitions (energy absorbed/released
  on melting/boiling/freezing, with a solid/liquid mixture state).
- **Temperature-dependent material properties.** k, rho and cp as
  functions of temperature instead of constants.
- **Single source of truth for material data.** Merge the duplicated
  liquid densities in `RealisticLiquids.h` and `RealisticThermal.h`
  (§5) into one table.
- **Explosion falloff.** Distance-based (roughly 1/r³) blast
  overpressure and damage for BOMB/BANG, with shielding.
- **Explicit oxygen field.** An air-composition field so fire in a
  sealed, oxygen-free box suffocates at normal pressure, and so
  combustion can deplete oxygen over time.
- **Align element transition temperatures.** WTRV condensation
  371.0 → 373.15 K; IRON melt 1687 → 1811 K; METL/BMTL 1273 K towards
  real steel values; STNE 983 K towards real basalt values — together
  with the lava solidus, which can then move to ~1073 K (800 °C) once
  STNE's melt point is raised above it.
- **Heat shimmer.** A time-varying, per-pixel displacement of the
  finished frame driven by the air-heat field (`sim->hv`).
- **GUI toggle for `realisticVisuals`.** A checkbox in
  `gui/render/RenderView.*` so the vanilla look can be restored
  without editing code.

## Full file list (fork vs upstream v100.1)

Created (4 headers, 4 area notes, this document):

- `src/simulation/RealisticLiquids.h`
- `src/simulation/RealisticThermal.h`
- `src/simulation/RealisticChemistry.h`
- `src/graphics/RealisticVisuals.h`
- `REALISM-liquids-fire.md`, `REALISM-heat-air.md`,
  `REALISM-visuals.md`, `REALISM-chemistry.md`
- `REALISM.md` (this file)

Created by the Area 4 part-2 pass (new elements & reactions;
see §4 and `REALISM-reactions-elements.md`):

- `src/simulation/elements/RUST.cpp`, `BRIN.cpp`, `MGLS.cpp`,
  `MIRON.cpp`, `ASH.cpp`, `SOOT.cpp`, `CHLO.cpp`, `AMMO.cpp`,
  `LIME.cpp`, `CAO.cpp`, `CNCR.cpp`
- `REALISM-reactions-elements.md`

Edited (18 files; `git diff` vs upstream tag `v100.1.400`):

- `src/graphics/Renderer.cpp`, `src/graphics/RendererSettings.h`
- `src/simulation/Air.cpp`, `src/simulation/Air.h`
- `src/simulation/Simulation.cpp`
- `src/simulation/elements/ACID.cpp`, `CO2.cpp`, `DSTW.cpp`,
  `FIRE.cpp`, `GUNP.cpp`, `LAVA.cpp`, `O2.cpp`, `OIL.cpp`,
  `SLTW.cpp`, `SMKE.cpp`, `THRM.cpp`, `WATR.cpp`, `WOOD.cpp`
- `src/simulation/elements/BMTL.cpp`, `IRON.cpp`, `PLNT.cpp`
  (Area 4 part-2 reaction hooks), `src/simulation/elements/
  meson.build` (11 new element names appended)

Unchanged: `LICENSE`, element IDs/names, `~/workspace/powder-toy/`
(original, read-only), `~/workspace/tpt-rust/` (unrelated project).
No GitHub repository was created and nothing was pushed.

## Round 2 — more reactions, new elements, efficiency (v0.2)

Worked on overnight, no user questions. See also REALISM-reactions-elements.md,
REALISM-core-physics.md and EFFICIENCY.md.

### New elements (11, IDs 196-206, appended after SEED)
RUST, BRIN, MGLS, MIRON, ASH, SOOT, CHLO, AMMO, LIME, CAO, CNCR.
Each has density / heat capacity / thermal conductivity / melting-boiling
points, colour, update() and at least one reaction. SOAP and H2O2 were
deliberately NOT added (SOAP already exists; H2O2 needs a catalyst family).

### New reactions (21)
Rusting (4 routes), rust reduction by hot H2, electrolysis
2H2O -> 2H2 + O2, brine dilution/evaporation, limestone+acid,
calcination CaCO3 -> CaO + CO2, slaking, ash lye, NH3+HCl -> NH4Cl,
ammonia fertiliser, chlorine hydrolysis, H2+Cl2 -> 2HCl, photosynthesis
growth, soot oxidation, iron/glass quenching, concrete curing.
Equations and sources are in the element files and
REALISM-reactions-elements.md.

### Build fix found during the round
The new-elements worker wrote `//` comments inside the Meson list in
src/simulation/elements/meson.build; Meson only accepts `#` comments,
so `meson setup` failed at line 198. Fixed to `#` comments — one line,
no behaviour change. Full build then succeeded 438/438 in ~9.8 min
(-j1, meson 1.3.2, lua5.2).

### v2 headless test (run-v2/autorun-v2.lua, frame 600, 90 s timeout)
New elements appear and react: MGLS 2929 -> 664 with GLAS 0 -> 1672
(quench/set), MIRON 643 -> 0 with IRON 324 -> 668, ACID 417 -> 0,
ASH 297 -> 0, CAO 363 -> 10, SALT 0 -> 276, RUST 4 -> 9, CO2 fell
1316 -> 95 as it was consumed / dispersed, PLNT 1329 -> 1398.
WATR 6312 -> 38 and BASE 1 -> 2771 is NOT a new-element bug: upstream
BASE.cpp has `BASE + WATR -> 2xBASE` autocatalysis, so once ash/CAO
made a little BASE in a water pool, it converted the pool. That is
an upstream mass-non-conserving simplification, flagged here, not
fixed in this round.
No crash or hang in either v2 run; both reached frame 600 and the
v1 scene reached frame 1200 within the 90 s timeout.

### Still unrealistic (round 2)
Fire produces no ASH/SOOT; rusting consumes no O2 particle (no oxygen
field); no pH; H2+Cl2 and photosynthesis have no light check; cured
concrete is STNE; iron melt point 1687 K vs real 1811 K; H2O2 and
sulfur have no in-game route; BASE autocatalysis above.

## Round 3 — core physics, more elements, visuals + efficiency (v0.3)

Worked on overnight, no user questions. Three parallel workers with
disjoint files (physics core, new elements, visuals/efficiency),
integrated and built by the coordinator. See also
`REALISM-core-v03.md`, `REALISM-elements-v03.md`,
`REALISM-visuals-v03.md` and `EFFICIENCY-v03.md`.

### Core physics (worker A) — all six deferred items addressed
- **Explosion falloff** (`RealisticPhysics.h`, `BOMB.cpp`,
  `BANG.cpp`): kill probability 1.0 at r<=1, then exp(-r/lambda)
  with lambda_eff = 3 + 6*resistance (soft ~0.07 at r=8, iron ~0.33);
  pressure 0.5*exp(-r/3) per pixel for BOMB, total impulse ~21, the
  same as vanilla's flat 0.1 x ~201 px, concentrated near the centre.
  BANG now spreads 0.3*exp(-r/2) over r<=4 and destroys within r<=4
  (vanilla destroyed nothing). DMND/CLNE family still immune;
  trigger behaviour unchanged. Basis: real 1/r^3 blast law and
  ~21 GPa TNT detonation pressure, compressed to exp(-r/lambda)
  because it is finite at r=0 and table-cheap.
- **Real gas law** (`Air.cpp`/`Air.h`, `RealisticPhysics.h`):
  `pv += 0.05*(P0*(T/295.15 - 1) - pv)` per frame, gated to cells
  >5 K from ambient, after the final memcpy in `update_air`, skipped
  for AIR_PRESSUREOFF/OFF and blocked cells. Hot air pressurises
  (lava-heated air targets pv ~4.1); molar density is still assumed
  uniform — no density field yet.
- **Latent heat** (`RealisticThermal.h`, `Simulation.cpp` hooks):
  apparent heat capacity in the conduction block, multiplier
  1 + L/(cp*50 K) within +/-25 K of melt/boil (water boiling ~11.8x,
  freezing ~2.6x, iron melting ~12x), plus an isothermal clamp
  `AbsorbLatentHeat` after the temperature-block `part_change_type`.
  Values: water fusion 334, vaporisation 2260 kJ/kg; iron fusion 247;
  basalt 400 kJ/kg. No per-particle melt-progress field.
- **Radiation** (`RealisticPhysics.h`, `Simulation.cpp` hook):
  sigma*T^4 loss above 600 K (sigma = 5.670374419e-8, CODATA 2018),
  T^4 from a 100 K-step table with lerp (error <4% vs pow, measured
  3.5%), kRadGame = 1.5e-7 after integration retuning (see below);
  neighbours gain 3% each. Early-out below 600 K.
- **Temperature-dependent k/rho/cp** (`RealisticThermal.h`):
  linear-in-T fits (iron cp 449 -> ~700 over 300-1000 K; air k
  0.026 -> 0.068), 300 K buckets (12 buckets, 0-3600 K),
  `PairTempCorrection` as a 12x12x13 quantised table lookup (no
  sqrt/divide in the hot path). Worst error vs exact on-the-fly
  evaluation 10.5%, same-bucket 9.2%. Corrected product capped at
  kExchangeBase = 0.25 in `TransitionPhase`.
- **pH** (`RealisticChemistry.h` §21, helpers only in this round):
  pH stored in tmp2 as (pH*10+1), 0 = unset, verified free for
  ACID/BASE; defaults ACID 1.0, BASE 13.0; `MixPH(1,13) = 7.0`;
  neutralisation chance 1/20*(|dpH|/12) per tick. The ACID+BASE
  call sites in ACID.cpp/BASE.cpp are documented, not yet wired —
  see "Still unrealistic" below.
- Standalone unit test for the physics helpers: 63/63 checks pass
  (`/tmp/v03-test.cpp`, rerunnable per `REALISM-core-v03.md`); it
  caught and fixed three real bugs during development (radiation
  calibration, rho-quantisation range, w-quantisation log spacing).

### New elements (8, IDs 207-214) and reactions (20)
SULF (sulfur), HPOX (hydrogen peroxide), SODA (sodium bicarbonate),
SO2 (sulfur dioxide gas), ZINC (zinc), ETOH (ethanol), GLYC
(glycerol), plus GYPS (plaster of Paris, ID 214, added by the
integrator after the workers finished — the plaster-setting
reaction deferred in the workers' round: CaSO4.1/2H2O + 3/2 H2O ->
CaSO4.2H2O, in game 1 GYPS + 1 WATR -> 1 STNE).
Reactions (19, equations + sources in the element files and
`REALISM-elements-v03.md`): S + O2 -> SO2; 2 H2O2 -> 2 H2O + O2
catalysed by MIRON/RUST/CAO (uncatalysed 1/5000); HPOX bleaching of
WOOD/PLNT; NaHCO3 + HCl -> NaCl + CO2 + H2O; SO2 + H2O <=> H2SO3;
Zn + 2 HCl -> ZnCl2 + H2; galvanic protection ZINC + RUST -> ASH +
IRON and sacrificial ZINC + BRIN; C2H5OH + 3 O2 -> 2 CO2 + 3 H2O;
soap emulsification of OIL by ETOH + SOAP; 2 C3H8O3 + 7 O2 ->
6 CO2 + 8 H2O; GLYC hygroscopic absorption of WTRV. Glycerol
nitration deliberately not added.

### Visuals + efficiency (worker C)
- Lava crust darkening with age (temperature proxy, since `life`
  is recomputed by `TransitionPhase` and `tmp` is a fuel counter);
  fire glow flicker from a 64-entry table (880-1120 permille);
  liquid bottom shadow (extra 10% darker, reusing the existing
  depth scan, zero extra pmap lookups); smoke thinning with age.
- **Heat shimmer is helper-only, not wired in**: the offset table
  and predicate exist in `RealisticVisuals.h` (800 K threshold),
  but the gravity distortion path cannot express heat warp and
  only runs under DISPLAY_WARP; a real shimmer needs a resample
  pass over a retained pre-shimmer frame, which does not exist in
  the default view. Integration point documented in
  `REALISM-visuals-v03.md`.
- Efficiency wins: hot-glow `sin()` -> table lookup, micro-benchmark
  58.78 ns -> 6.23 ns per hot particle (9.44x, /tmp/v03-bench.cpp,
  g++ -O2, 20M iters x 3 reps), max +/-1 LSB on a tint channel;
  zero-alpha halo skip, bit-identical (of 96 halo AddPixels per
  glow particle, cola <= 42 skips 100%, 100-150 skips 12%).
  No frame-time number is claimed from the worker (no build/run).

### Build + test (v0.3, integrator-verified)
- Meson setup: OK (meson 1.3.2, lua5.2; the VM had been rebuilt
  mid-round, so apt deps were restored from the system replay before
  the build — meson/ninja/SDL2/lua5.2/fftw3/jsoncpp all present).
  Ninja `-j1 powder`: first full build 310/310, exit 0, binary 13 MB;
  incremental rebuild after the radiation retune + GYPS: 265/265,
  exit 0. (Target counts differ between the two invocations because
  the second was an incremental re-run after a meson reconfigure;
  both exited 0.)
- v3 scene (`run-v3/autorun-v3.lua`, frame 600, 90 s Xvfb timeout):
  no crash, reached frame 600. SULF 2177 -> 5 (burned to SO2),
  HPOX 4202 -> 3654 (slow catalytic decomposition), ETOH 1837 -> 0,
  GLYC 1332 -> 83, OIL 1332 -> 0, WOOD 1208 -> 0, FIRE 459 -> 0
  (fuel exhausted), BOMB 29 -> 0, STNE 6847 -> 6882 (bomb wall
  mostly survived — distance falloff, not a flat radius-8 disc),
  SALT 10 -> 506, CO2 3 -> 484, WTRV 0 -> 677.
- v1 scene, same scene as v0.1/v0.2 (`run-v1b`, frame 600/1200):
  reached frame 1200 within the 90 s timeout, same as v0.2 — no
  slower than v0.2 within measurement noise. Frame 600 total 15254
  (v0.2: 15225, v0.1: 15166); frame 1200 total 15194.
- Radiation retune found by this test: with the worker's first
  kRadGame = 1.5e-6, the v1 scene's lava pool had fully solidified
  by frame 1200 (LAVA 0, STNE 7737, vs v0.1 LAVA 3556) — a real lava
  pool does not freeze in ~20 game-seconds. Retuned 10x to 1.5e-7;
  re-run frame 1200: LAVA 3824, STNE 4027, WATR 4233, ICEI 106
  (v0.1: LAVA 3556, STNE 4316, WATR 2294, ICEI 262 — water now
  lingers longer at boiling point because of latent heat, and ice
  melts somewhat faster by frame 1200).
- GYPS smoke test (`run-gyps`): verified. Frame 1 GYPS 10341,
  WATR 2313, STNE 4233 (floor); frame 600 GYPS 9363, WATR 1335,
  STNE 5211 — exactly 978 GYPS + 978 WATR -> 978 STNE, the
  plaster-setting reaction working 1:1 as designed.
- Efficiency before/after on the same scene: v0.3 completes the
  same frames in the same 90 s Xvfb timeout as v0.2, with frame-600
  totals within 1% (15254 vs 15225). No game-level speedup is
  claimed; the render-bound ~14 fps Xvfb figure is unchanged.
  Worker micro-benchmarks only: hot-glow sin() -> table 58.78 ns
  -> 6.23 ns per hot particle (9.44x, +/-1 LSB tint); cached pair
  table from v0.2 unchanged.

### Still unrealistic (round 3)
pH call sites not wired (helpers + docs only); heat shimmer
helper-only; no oxygen field — rusting
and combustion still do not consume O2 particles (gas-law step
uses temperature, not a density field); fire still produces no
ASH/SOOT; H2+Cl2 and photosynthesis have no light check; BASE
autocatalysis (BASE + WATR -> 2xBASE) still present upstream;
iron melt point 1687 K vs real 1811 K; STNE 983 K vs real
~1270-1470 K; no pV=nRT density field, no per-particle
melt-progress field.

## Round 4 — pH wired, oxygen, BASE bound, fire ash, light, phase temps, DEST, 6 new elements (v0.4)

Worked on overnight, no user questions. Three parallel workers with
disjoint files (chemistry, new elements, thermal/visuals/explosion),
integrated and built by the coordinator. See also
`REALISM-elements-v04.md`, and the v0.4 sections in
`REALISM-chemistry.md`, `REALISM-heat-air.md`, `REALISM-visuals.md`.

### ID correction (important)
The v0.2/v0.3 docs are off by one: the base game has 195 entries
(0-194, NONE..SEED), so RUST=195 (not 196), SULF=206 (not 207),
GYPS=213 (not 214). The v0.4 elements are therefore TITN=214,
LEAD=215, BRAS=216, MAGN=217, PHOS=218, ETHN=219. No existing ID
moves — all new elements were appended at the end either way.

### Chemistry — all five §9 items addressed
- **pH wired in** (ACID.cpp owns it, BASE.cpp old branch removed):
  pH in tmp2 as (pH*10+1), defaults ACID 1.0 / BASE 13.0, chance
  max 1/20 per tick at |dpH|=12. Matched strengths (MixPH 6.5-7.5)
  give 1 ACID + 1 BASE -> 1 SALT + 1 WATR; acid- or base-dominant
  mixtures spend the minority to SALT and shift the survivor's pH
  toward the mixture. Always 2 -> 2 particles. Old BASE+ACID ->
  2xSLTW branch removed (double-counted rate, wrong products).
- **Explicit oxygen consumption** (particle-based, not a field):
  O2 next to FIRE is consumed (1/3 per tick -> CO2) only with a
  flammable fuel neighbour; with no fuel O2 is only heated, and the
  old 2/3 O2->FIRE / 1/3 O2->CO2 split is gone, so flame no longer
  advances through pure oxygen. Rusting now requires and consumes
  a neighbouring oxidant (O2 or WATR/DSTW via FindOxidantNeighbour):
  1 Fe + 1 oxidant -> 2 RUST (real 4Fe+3O2+6H2O->4Fe(OH)3, 4:3
  compressed to 1:1). Rates: IRON+BRIN 1/100, BMTL+BRIN 1/300,
  BMTL+WATR 1/3000, MIRON+O2 1/200 above 1273 K, CHLO+IRON/METL
  1/500 (chloride is a catalyst, not consumed).
- **BASE autocatalysis bounded**: only concentrated BASE (life>=40)
  dilutes into neighbouring water, and the split halves the source
  life, so children are too dilute to dilute again. One seed
  (life<=100) yields at most 4 BASE particles; total alkalinity
  (sum of life) is conserved. Ash-lye and slaking still work.
  One slow loophole is documented: boiling re-concentrates dilute
  base (+1 life per boil tick, capped at 100) — a real cycle.
- **Fire produces ASH/SOOT** (FIRE.cpp): the ignition branch records
  fuel type in the new FIRE particle's ctype. On burnout (life<=1,
  not the H2+O2->WTRV case): WOOD/PLNT -> ASH at 1/20, OIL/GUNP ->
  SOOT at 1/30; otherwise SMKE as before. The dying FIRE particle
  itself becomes the residue (1:1, temperature kept).
- **Light check** (HasDaylight proxy, RealisticChemistry.h §22):
  no light field exists in the engine, so lit = a PHOT particle
  adjacent OR no solid particle and no wall in the 40-cell column
  above. Applied to H2+Cl2 -> 2HCl (1/50, CHLO.cpp) and to the PLNT
  CO2 sprout (1/20). Documented as a proxy, never as a real field.

### New elements (6, IDs 214-219) and reactions (12)
TITN (titanium, mp 1941 K), LEAD (lead, mp 600.6 K, toxic),
BRAS (brass, mp ~1200 K), MAGN (magnesium, mp 923 K, burns white),
PHOS (white phosphorus, auto-ignition ~307 K), ETHN (ethene gas,
bp 169.5 K, auto-ignition ~723 K). Reactions: Ti+O2->TiO2 (>1473 K);
Pb+2HCl->PbCl2+H2 (1/50); 2Pb+O2->2PbO (>800 K); Mg+2H2O->Mg(OH)2+H2
(1/100 cold, 1/10 above 373 K); 2Mg+O2->2MgO (>883 K); Mg+2HCl->
MgCl2+H2 (1/10); P4+5O2->P4O10 (>307 K, needs O2 neighbour, safe
under water); C2H4+3O2->2CO2+2H2O (>723 K); ETHN+FIRE->SOOT;
BRAS+ACID dezincification -> METL+SALT (1/100); BRAS+BRIN tarnish
-> ASH (1/1000); BRAS+ZINC->2xBRAS seeded alloying (>700 K).
Acid rates cross-check the reactivity series: MAGN 1/10 > ZINC
1/20 (v0.3) > LEAD 1/50. TITN has no acid/brine reaction (oxide
film). Rejected: NITR (already nitroglycerin), copper (no Cu
element), glycerol nitration, PHOS+steam->phosphine, ETHN
polymerisation. Full table in REALISM-elements-v04.md.

### Thermal / visuals / explosion
- **Heat shimmer: alternative, not a real resample pass.** A real
  pass needs a retained pre-shimmer frame + Renderer.cpp/h changes
  (outside this round's files). Instead LAVA.cpp graphics() now
  does a heat glow wobble: temp >800 K, firea 40 breathing ±10%
  via the shared sine table, gated by realisticVisuals &&
  heatShimmer (previously that switch did nothing; now it controls
  this). Documented honestly as glow wobble, not spatial shimmer.
- **Phase temperatures**: IRON melt 1687 -> 1811 K (real 1811.15 K);
  lava at ~1795 K no longer melts iron. MIRON solidify stays
  1687 K (124 K hysteresis, undercooling, not oscillation).
  WTRV condensation 371.0 -> 373.0 K (not 373.15 K: shared 373.0 K
  boundary with WATR/DSTW boiling avoids a 0.15 K overlap band
  that would flicker WTRV<->DSTW and pump +0.5 pressure per
  re-boil; moving all three to 373.15 K is a later round).
  STNE stays 983 K: its melt threshold is hard-coded in
  Simulation.cpp:2750,2770, so raising STNE alone was deferred.
- **Latent-heat clamp fix (v0.3 bug found in this round)**:
  TransitionTempK used textbook values, but the clamp pinned the
  new phase to that temperature — MIRON solidifying at ~1686 K was
  clamped up to 1811 K, above IRON's melt point, so it melted
  straight back to LAVA; MIRON->IRON direct solidification could
  never hold in v0.3. Now clamped to each direction's game
  trigger temperature (water/steam 373.0 K, IRON->MIRON 1811 K,
  MIRON->IRON 1687 K, LAVA->STNE 973 K, STNE->LAVA 983 K). Also
  fixed STNE/LAVA apparent-cp band centres (v0.3 bands at 1473/
  1073 K were dead code, multiplier 1.00; now STNE@983 K 11.13x,
  LAVA@973 K 7.67x).
- **DEST explosion falloff**: DEST had no radial blast — it killed
  one random neighbour in a ±2 px box at fixed 1/3 per frame and
  pumped +80 pressure/frame into one air cell. Now kill = (1/3) x
  BlastKillProbability(r), pressure budget distributed over the
  3x3 air cells by exp(-d/3) weights, normalised so total impulse
  is exactly vanilla (80/frame, centre cell 17.9-25.7, peak ~3-4x
  lower). PLUT/DEUT and insulation reactions unchanged.
- **Blast-resistance sign fix (integrator, v0.3 bug)**: v0.3 used
  lambda_eff = lambda0 + 6*resistance, which made hard materials
  MORE likely to die at distance (iron 0.76 vs soft 0.51 at r=2).
  Now lambda_eff = lambda0*(1-0.6*resistance), clamped >=1.0 px:
  r=2 iron 0.32 vs soft 0.51, r=8 iron 0.01 vs soft 0.07. This
  fixes BOMB/BANG/DEST together (shared helper).

### Build + test (v0.4, integrator-verified)
- Meson setup OK (meson 1.3.2, lua5.2, deps already present).
  Ninja -j1 powder: 452/452, exit 0, ~10 min, binary 13 MB.
- v4 scene (run-v4/autorun.lua, frame 600/1200, 120 s Xvfb
  timeout): no crash, reached frame 1200. Frame 1 -> 600:
  TITN 2373->1626, LEAD 544->460, MAGN 543->276, PHOS 1357->0
  (burned in air), ETHN 1197->1 (burned), ASH 0->17, SOOT 0->113
  at frame 30 (then burned away, SOOT is flammable), DEST 469->192,
  ACID 1914->2, BASE 1162->669 (bounded — did NOT explode to
  thousands, cf. v0.2 WATR 6312->38 / BASE 1->2771), SALT 19->780,
  WATR 1313->0 (see caveat), STNE 5662->2898, IRON 279->162,
  CHLO 333->333 (no H2 present, no reaction expected), PLNT 257->0.
  BRAS was never placed in the scene (0 throughout) — a scene
  omission, not an element bug; BRAS syntax-checked and registered.
- v1 scene, same scene as v0.1-v0.3 (run-v1b): reached frame 1200
  within the 120 s timeout. Frame 600 total 15001 (v0.3: 15254,
  v0.2: 15225), frame 1200 total 14704 (v0.3: 15194). See
  EFFICIENCY.md for the honest interpretation — no slowdown is
  claimed beyond measurement noise, and no speedup is claimed.
- Caveats: WATR falling to 0 and STNE falling 5662->2313 in the
  v4 scene are scene artefacts (water consumed by the large
  ACID/BASE pools and STNE powder settling/leaking at the floor,
  as in earlier rounds), not new-element bugs — the v1 scene's
  WATR 4906 at frame 600 shows water survives normally. Fire
  residue from SMKE-ember / auto-ignition paths still leaves no
  ASH/SOOT (only the FIRE.cpp flame-ignition path records fuel).

### Still unrealistic (round 4)
Heat shimmer is glow wobble only (real resample pass needs
Renderer.cpp/h); no continuous O2 concentration field (particle
consumption only); STNE 983 K vs real ~1270-1473 K and MIRON
solidify 1687 K vs 1811 K (both need Simulation.cpp + element
files together); WATR/DSTW boiling still 373.0 K (not 373.15 K);
no pV=nRT density field, no per-particle melt-progress field;
no pH-driven dissolve scaling (optional in §21); fire residue
gap for ember/auto-ignition paths; BRAS not yet exercised in a
scene.

## Round 5 — 7 new elements, 18 reactions (v0.5)

Worked on as a focused new-elements task; no Renderer/Air/
Simulation.cpp changes, no full build, no commit (coordinator
integrates). See also `REALISM-elements-v05.md` and section 25 in
`RealisticChemistry.h`.

### New elements (7, IDs 220-226)
COPR (copper, mp 1357.77 K, HeatConduct clamped to 255 from real
401 — the field is unsigned char), NICK (nickel, mp 1728 K),
CHRM (chromium, mp 2180 K, passivated like TITN), SILV (silver,
mp 1234.93 K, HeatConduct clamped to 255 from real 429 — still
joint-highest in the game, above IRON/GOLD at 251), CALC
(calcite/limestone, decomposes at 1098 K instead of melting, no
engine melt transition), ALUM (aluminium, mp 933.47 K), SODM
(sodium, mp 370.95 K, density 0.97 — floats on water, most
reactive metal in the game). Registration only in
`src/simulation/elements/meson.build` (ElementNumbers.template.h
and ElementClasses.cpp are Meson-generated from that list).
Weight follows the fork's ~14x density rule.

### Reactions (18)
Cu + 2H2SO4 -> CuSO4 + SO2 (1/200); Cu + Cl2 -> CuCl2 (1/100);
2Cu + O2 -> 2CuO >1200 K (1/20); Ni + 2HCl -> NiCl2 + H2 (1/50);
2Ni + O2 -> 2NiO >1073 K (1/20); 4Cr + 3O2 -> 2Cr2O3 >1500 K
(1/20); Cr + 2HCl -> CrCl2 + H2 (1/200, passive film); 2Ag + S ->
Ag2S tarnish (1/200); 2Ag + 2H2SO4 -> Ag2SO4 + SO2 >373 K (1/300,
slowest acid rate in the game); CaCO3 -> CaO + CO2 >1098 K (1/20,
needs an empty neighbour cell for the CO2); CaCO3 + 2HCl ->
CaCl2 + CO2 (1/20, vigorous fizz); CaCO3 + SO2 -> CaSO3 + CO2
(1/100, flue-gas scrubbing); 2Al + 6HCl -> 2AlCl3 + 3H2 (1/20);
thermite 2Al + Fe2O3 -> 2Fe + Al2O3 >1473 K (1/10, both left at
2000 K); 4Al + 3O2 -> 2Al2O3 >1500 K (1/10); 2Na + 2H2O -> 2NaOH
+ H2 (1/5, both left at 1200 K); 2Na + Cl2 -> 2NaCl (1/10);
4Na + O2 -> 2Na2O (1/50). Acid rates cross-check the reactivity
series: MAGN 1/10 > ALUM 1/20 = ZINC 1/20 > NICK 1/50 = LEAD 1/50
> CHRM 1/200 > COPR (no dilute-acid reaction) > SILV 1/300 hot
conc. acid only. Proxies as before: SALT for soluble chlorides/
sulfates, ASH for oxide powders, SOOT for black Ag2S. No loop
risk: no v0.5 product regenerates a v0.5 reactant. Deliberate
non-reactions: COPR in dilute acid, SILV in water/dilute acid,
CHRM in brine, ALUM in water, NICK in brine, CALC in pure water.
Rejected: re-adding ZINC/BRAS/GYPS/SALT/AMMO/SODA/ETHN/GLYC/
ETOH/HPOX/SO2/CHLO/LIME/CAO/CNCR (all already exist); glycerol
nitration (rejected in v0.4, still out); BRNZ (duplicate of BRAS).

### Verification (worker-level)
g++ -std=c++20 -fsyntax-only -Wall on all 7 new files plus
TITN/LEAD/MAGN/ZINC: clean, no warnings. The check used a /tmp
stub of the Meson-generated ElementNumbers.h (227 entries,
generated from the meson.build list; scratch only, not in the
tree). The check caught a real bug: HeatConduct overflow for
COPR/SILV (see above), now clamped and documented. Meson list
verified: 227 entries, all unique, new names last in order
(IDs 220-226). Still untested: full Meson build and in-game
scene run (coordinator).

## Round 5 — integration: heat shimmer, O2 field, phase temps, pH, residue, 7 elements, SPH prototype (v0.5, integrator-verified)

### Items completed in v0.5 (all eight task items)
1. **Real heat-shimmer resample pass — DONE.** `Renderer::render_heatshimmer()` (`Renderer.cpp`, after `render_gravlensing()`, following its retained-frame pattern with `shimmerVideo`): hottest-below map (particles > 800 K + hot air `hv`), stamps heat upward 7 cells (~28 px, source cell never stamped), resamples the retained frame with a horizontal sine offset (64 px wavelength, 32 px vertical, ~1 s period, max 2 px, heat-scaled). Particle pixels are never displaced. Gated on `realisticVisuals && heatShimmer && COLOUR_DEFAULT && !DISPLAY_WARP`; `heatShimmer` stays default OFF (no GUI checkbox yet), `RendererSettings.h` comment updated from "not wired" to "wired in v0.5". Cost: one retained frame (~966 KB, once) + one full-frame copy + one pass over particles/cells/sim pixels per frame while on. Xvfb-tested with the flag forced ON for the v0.5 scene run (temporary patch, reverted before commit — shipped default is OFF).
2. **Continuous O2 field — DONE.** `Air::o2[YCELLS][XCELLS]` (153x96, mole fraction 0..1, ambient 0.21), diffused 0.05/frame, replenished 0.0005/frame toward ambient, depleted 0.001/frame per burning FIRE particle and per O2 particle spent to CO2 (O2.cpp hook, coordinator-added), +0.002 per PLNT O2 release (PLNT.cpp hook, coordinator-added). FIRE starves (life -= 2) when no O2 particle is adjacent and the field is < 0.05. Particle O2 remains the primary reagent; the field is the background. Sealed-room test in the v0.5 scene: fire extinguished by frame 1200 while wood survived (see test below) — consistent with suffocation, though the sealed-box fire is not isolated from the tray-4 fire in the totals, so this is evidence, not a controlled proof.
3. **Phase-temperature coordinated set — DONE.** STNE melt 983 K -> 1273 K (STNE.cpp + RealisticThermal.h latent-heat/clamp targets); MIRON solidify 1687 K -> 1811 K (MIRON.cpp + RealisticThermal.h TransitionTempK, coordinator-added — the 124 K undercooling hysteresis is gone, both sides now pin at the shared 1811 K boundary, melt >= 1811 K / solidify < 1811 K); WATR/DSTW boiling 373.0 K -> 373.15 K and WTRV condense 373.0 K -> 373.15 K (all three + clamp target moved together, coordinator-added — no overlap band, no WTRV<->DSTW flicker). LAVA solidify stays 973 K, so the 300 K LAVA/STNE hysteresis gap is preserved and no oscillation is possible.
4. **pH-driven dissolve scaling — DONE.** ACID.cpp: dissolve chance = Hardness/1000 x 10^(1-pH), cost = 2 + int(pH-1) clamped 2..10 life. pH 1: full rate, cost 2 (max 13 targets, unchanged); pH 3: cost 4 and ~1/100 chance; near-neutral acid barely dissolves.
5. **Fire-residue gap — DONE.** Third residue roll in FIRE.cpp: dying FIRE with ctype 0 and temp >= 625 K leaves ASH or SOOT with chance 1/40 (1/80 each), covering SMKE-ember and auto-ignition flames. Cold ctype-0 flames still leave none. THRM self-ignition deliberately excluded (it makes LAVA(THRM) -> BMTL; molten iron is its residue).
6. **BRAS exercised — DONE.** The v0.5 scene (`run-v5/autorun.lua`, `run/autorun-v05.lua`) places a BRAS bar with hot ZINC + FIRE on it: BRAS 321 -> 317 at frame 600 (stable; tiny loss, consistent with slow dezincification/tarnish, not a bug).
7. **New elements + reactions — DONE.** 7 elements (IDs 220-226: COPR, NICK, CHRM, SILV, CALC, ALUM, SODM) and 18 reactions, see the Round 5 section above. In the v0.5 scene all seven were present at frame 1 and behaved as designed by frame 600: COPR 321 -> 185 (acid dissolution, SALT 165), SODM 122 -> 0 (reacted with water, BASE 73), CALC 341 -> 208 (acid + heat), ALUM 275 (stable), NICK/CHRM/SILV 153 unchanged (no acid contact in their spots — correct, they are passive there), ASH 47 (fire residue working).
8. **SPH prototype — DONE as a documented experiment, NOT integrated.** `src/simulation/RealisticSPH.h` (687 lines, header-only WCSPH, Müller et al. 2003 kernels, Tait EOS gamma=7, Monaghan artificial viscosity, uniform-grid neighbour search, two-pass force/integration fix for a real energy-injection bug found during testing). Standalone test (`/tmp/sph_test.cpp`, not in repo): 1200 particles (1000 water + 200 oil), 100 frames, mean 18.7 ms/frame, 14 adaptive substeps/frame, 15.6 us/particle/frame; buoyancy verified (oil on top, mean y 73.2 vs water 76.5); particle count conserved exactly. Extrapolated: ~8000 liquid particles ~= 125 ms/frame, ~7.5x a 60 fps budget — SPH is NOT shippable as a replacement for the cellular model at this scale. No coupling to the cellular grid, elements, heat, or air exists yet. See EFFICIENCY.md for the full comparison and the shippable paths (softer EOS, GPU, or SPH only for splash droplets).

### Build + test (v0.5, integrator-verified)
- Meson setup OK (meson 1.3.2, lua5.2, deps present). Ninja -j1 powder: **459/459, exit 0**, ~10 min for the clean build + ~6.6 min incremental rebuild for the shimmer-ON test build. Binary 13 MB. Target count rose 452 -> 459 (+7 new elements).
- v1 scene (`run-v5-v1`, shimmer OFF, 120 s Xvfb timeout): no crash, reached frame 1200. Frame 600 total **15023** (v0.4: 15001, v0.3: 15254); frame 1200 total **14693** (v0.4: 14704). Per-type frame 600: WATR 4879, LAVA 2218, STNE 5607, FIRE 14, WOOD 234, ICEI 310, WTRV 795, SMKE 278, CO2 0, O2 29. The STNE/LAVA shift vs v0.1 (STNE 4156, LAVA 3722) follows from the raised STNE melt point: stone, once formed, no longer remelts at 983 K, so it accumulates and lava depletes — expected, not a bug.
- v0.5 scene (`run-v5`, shimmer forced ON, 120 s Xvfb timeout): no crash, reached frame 1200. Frame 1 total 25724, frame 600 total 18584, frame 1200 total 18110. See § above for new-element counts. Screenshots: `screenshot-v5-600.png`, `screenshot-v5-1200.png`, `screenshot-v5-scene-600.png`, `screenshot-v5-scene-1200.png`.
- Observed, flagged for follow-up (not claimed as bugs): in the v1 scene CO2 = 0 and O2 = 29 at frame 600, while v0.1 had CO2 445 — the O2 pocket's oxygen vanished without a matching CO2 count (in the v0.5 scene CO2 = 61, from CALC/COPR acid reactions, so the CO2 path itself works). SMKE = 278 at frame 600 in v1 (vs 7 in v0.1) — smoke lingers longer; ICEI = 0 at frame 600 in the v0.5 scene (vs 310 in v1), plausibly melted by the nearby ALUM+RUST thermite at 2000 K, but not isolated. These need a controlled follow-up scene, not a guess.
- Efficiency: v0.5 is no slower than v0.4 within measurement noise on the only check available (same frames in the same 120 s Xvfb timeout; frame totals within 0.2% at frame 600 and 0.1% at frame 1200). No frame-time speedup/slowdown is claimed — Xvfb is render-bound (~14 fps), and no isolated sim-only benchmark exists yet. The shimmer pass adds one full-frame copy + one pixel pass per frame while ON; it was OFF for the v1 efficiency run and ON for the v0.5 scene run, so the v0.5 scene's frame-1200 completion is the only shimmer-cost evidence (it completed in the same timeout).

### Still unrealistic (round 5)
Heat-shimmer default OFF with no GUI checkbox (needs RenderView); O2 field is a mole-fraction proxy with no pressure/density coupling and no mole counts; SPH not integrated and too slow at full scale (see above); explosion falloff still flat (BOMB/BANG untouched); no real gas law for gas particles; no radiation beyond the v0.3 approximation; k/rho/cp still temperature-independent; the CO2=0 / O2-depletion observation in the v1 scene is unexplained; ICEI loss in the v0.5 scene is not isolated.

## Round 6 — 9 new elements, 22 reactions (v0.6)

Worked on as a focused new-elements task; no Renderer/Air/
Simulation.cpp changes, no commit (coordinator integrates).
Registration only in `src/simulation/elements/meson.build`
(ElementNumbers.template.h and ElementClasses.cpp are
Meson-generated from that list). Weight follows the fork's
~14x density rule (Weight ~= density / 0.0714, as for ZINC
7.14 -> 100, COPR 8.96 -> 125, LEAD 11.34 -> 160).

### New elements (9, IDs 228-236)
- TIN (228, tin, Sn): density 7.31 g/cm3, mp 505.08 K, bp
  2875 K, cp 0.227 J/g/K, k 67 W/m/K (CRC Handbook). Weight
  102, HeatConduct 67. Pale silvery-blue solid.
- POTA (229, potash, K2CO3): density 2.43 g/cm3, mp 1164 K,
  cp ~0.82 J/g/K (CRC Handbook; NIST Chemistry WebBook).
  Weight 34. White powder; the concentrated form of the ash
  leachate that already makes BASE from ASH.
- BORX (230, borax, Na2B4O7·10H2O): density 1.73 g/cm3,
  dehydrates from ~348 K, anhydrous mp 1016 K (CRC Handbook;
  NIST). Weight 24. White powder, flame retardant.
- CH4 (231, methane): density 0.00055 g/cm3 at STP (lighter
  than air), bp 111.7 K, cp ~2.25 J/g/K, k 0.034 W/m/K,
  auto-ignition 810 K, flammable 5-15 % in air (CRC Handbook;
  NIST). Weight 1, Flammable 100. Pale blue gas.
- ACET (232, acetone, C3H6O): density 0.784 g/cm3, mp
  178.5 K, bp 329.2 K, cp ~2.15 J/g/K, k 0.16 W/m/K,
  auto-ignition 738 K, flash point -20 C (CRC Handbook; NIST).
  Weight 11, Flammable 100. Liquid; boils to PT_GAS vapour
  at 329.2 K, as for ETOH.
- CACL (233, calcium chloride, CaCl2): density 2.15 g/cm3,
  mp 1045 K, bp 2208 K, cp ~0.68 J/g/K (CRC Handbook; NIST).
  Weight 30. White powder, hygroscopic/deliquescent.
- MGOX (234, magnesium oxide, MgO): density 3.58 g/cm3, mp
  3125 K, bp 3873 K, cp ~0.92 J/g/K, k ~45 W/m/K (CRC
  Handbook; NIST). Weight 50. Refractory white solid.
- CUSO (235, copper(II) sulfate, CuSO4): density 3.60 g/cm3,
  decomposes ~923 K (no melt), cp ~0.64 J/g/K (CRC Handbook;
  NIST). Weight 50. Blue crystals (pentahydrate colour).
  No engine melt transition, as for CALC.
- KNO3 (236, potassium nitrate, saltpetre): density 2.11
  g/cm3, mp 607 K, decomposes >673 K, cp ~0.95 J/g/K, k
  ~0.5 W/m/K (CRC Handbook; NIST). Weight 29. White solid,
  oxidiser. Kept deliberately as a salt with decomposition
  behaviour only: no fuel-mixing or explosive-recipe steps
  are implemented.

### Reactions (21 new, + 3 dead-gate fixes)
LEAD + LAVA(TIN) -> TIN (solder alloy, LEAD >500 K, 1/30 —
the real 63/37 Sn-Pb eutectic melts at 456 K, not tracked
per particle; the step lives in LEAD.cpp — see the dead-gate
note below); Sn + 2HCl -> SnCl2 + H2 (1/20); Sn + O2 ->
SnO2 >480 K (1/50, ASH proxy). K2CO3 + 2HCl -> 2KCl + CO2
(1/20); POTA + WATR -> BASE lye (1/100, water is the
solvent, as in the ASH leach). BORX + FIRE -> ASH + SMKE
(flame retardant, fire quenched 1/5, borax spent 1/25);
BORX -> GLAS >950 K (1/200, borate-glass vitrification).
CH4 + 2O2 -> CO2 + 2H2O >810 K (1/20); coal pyrolysis
COAL -> SOOT + CH4 >800 K (1/200, needs an empty neighbour
cell for the CH4, as in the CALC calcination — the in-game
source of CH4). ACET + WATR -> 2xWATR (dilution, 1/200, as
for ETOH); ACET burns through the generic Flammable path
only — there is deliberately no auto-ignition branch, because
ACET boils at 329.2 K and its 738 K auto-ignition point is
unreachable for the liquid (same trap as the solder gate).
CACL + WTRV -> 2xSLTW (deliquescence, 1/10); CACL + WATR ->
2xSLTW (brine, 1/10). MGOX + H2O -> Mg(OH)2 (1/100, BASE
proxy, water is the solvent). Fe + CuSO4 -> FeSO4 + Cu
(1/20, displacement, reactivity series Fe > Cu); CUSO +
WATR -> 2xSLTW (blue solution, 1/50). 2KNO3 -> 2KNO2 + O2
>600 K (1/200, KNO2 not tracked); KNO3 + WATR -> 2xSLTW
(1/50). 2Zn + O2 -> 2ZnO >650 K (1/20, ASH proxy — the
zinc burn ZINC.cpp v0.3 left out as needing FIRE.cpp
handling is now modelled the same way as the other metal
oxidations). All equations are compressed 1:1 per particle
where the real stoichiometry is many:1, as in earlier
rounds. No loop risk: no v0.6 product regenerates a v0.6
reactant (checked per reaction in the element files).

### Dead-gate fixes (found by the v6b/v6c headless tests)
A temperature gate above an element's own melting (or
boiling) point can never fire for that phase: the particle
changes phase first. The v0.6 solder gate was the first
example — solid TIN above 600.6 K, when TIN melts at
505.08 K; the v6b scene caught it (LEAD 265 -> 7, TIN
567 -> 139, no solder, both metals just melting into LAVA).
Auditing every gate in the fork against each element's
HighTemperature found the same trap in five more places,
all fixed in v0.6 by compressing the gate to just below the
phase-change temperature (documented in each file — the real
ignition/decomposition temperature is higher, in the melt or
vapour, which the game does not model per-particle):
- Solder: TIN.cpp branch removed; LEAD.cpp now alloys when
  molten tin (LAVA with ctype TIN) wets hot solid LEAD
  (>500 K, 1/30). Verified in v6g (LEAD 457 -> 0 under tin
  lava vs 457 -> 437 under generic lava, same temperatures,
  no O2) and v6c (TIN net +82 by frame 600 while LEAD fell
  704 -> 265).
- TIN + O2: 800 K -> 480 K (melt 505 K).
- ZINC + O2: 1173 K -> 650 K (melt 692.7 K).
- BORX -> GLAS: 1016 K -> 950 K (melt 1016 K).
- KNO3 -> O2: 673 K -> 600 K (melt 607 K).
- LEAD + O2 (v0.4): 800 K -> 550 K (melt 600.6 K).
- ALUM thermite (v0.5): 1473 K -> 900 K, and ALUM + O2
  (v0.5): 1500 K -> 900 K (melt 933.47 K). The v0.5 thermite
  never fired at all — v0.5 scene: ALUM sat next to RUST
  unchanged at frame 600 — and the v0.5 report's "ICEI
  melted by thermite" explanation for the v0.5 scene is
  therefore wrong; something else melted that ice. Thermite
  now fires (v6c: RUST 256 -> 238, ALUM 792 -> 726 by frame
  30, ASH +20).
- ACET + O2 (v0.6 as first written): 738 K branch removed
  outright — ACET boils at 329.2 K, so no liquid-phase gate
  can reach it; burning is via the Flammable path, as for
  ETOH. (ETOH's own >636 K combustion branch, v0.3, has the
  same defect — ETOH boils at 351.5 K — but it was left
  untouched as out of scope; ETOH still burns via Flammable.)
- Gates that were checked and are genuinely reachable:
  MAGN + O2 883 K (melt 923 K), COPR + O2 1200 K (melt
  1357 K), NICK + O2 1073 K (melt 1728 K), CHRM + O2 1500 K
  (melt 2180 K), TITN 1473 K (melt 1941 K), CH4 + O2 810 K
  (gas, no melt), COAL pyrolysis 800 K (COAL does not melt).
  Residual caveat: the compressed gates sit only 25-50 K
  below the melt, and high-k metals (MAGN k=156, ZINC k=120)
  shed heat fast, so in the v6c scene — where the test piles
  were held at gate+30 K for only 30 frames with no adjacent
  heat source — MAGN converted only 11 particles in 600
  frames and ZINC none at all; the v6d scene (held every
  frame at ~3 K below the melt, O2 overlapping) is the
  decisive check for those two. See the test sections below.

### Upgrades to earlier proxy reactions (v0.6)
Three v0.5 reactions that used a proxy now produce the real
element: MAGN + O2 -> 2xMGOX (was 2xASH); CALC + ACID ->
CACL + CO2 (was SALT + CO2); COPR + ACID -> CUSO + SO2
(was SALT + SO2). The v0.5 scene expectations change
accordingly: COPR acid dissolution now makes CUSO, not
SALT; CALC fizz now makes CACL, not SALT.

### Rejected
SOAP (already exists), H2O2 (needs a catalyst family, as
before), glycerol nitration (explosives synthesis, out of
scope, as before), FORMALDEHYDE as a synthesis target (kept
out — toxic-synthesis detail is out of scope; no formaldehyde
element was added), STARCH/CELLULOSE as new elements (no
distinct behaviour vs PLNT/SAWD justified the slot), KNO3
fuel-mixing steps (oxidiser behaviour only, see above),
ANTIMONY/BISMUTH (no reaction distinct from TIN/LEAD
justified the slots this round; TIN covers the low-melting
solder metal), SODIUM SULFATE (no reaction distinct from
SALT/CACL justified the slot).

### Verification (worker-level)
g++ -std=c++20 -fsyntax-only on all 9 new files plus
MAGN/CALC/COPR/ZINC/COAL/TIN/LEAD/ALUM: clean, no warnings
(the check caught a real bug: removing the TIN solder branch
left an `else if` without its `if`). The check used a /tmp
stub of the Meson-generated ElementNumbers.h (236 entries,
generated from the meson.build list; scratch only, not in
the tree). Meson list verified: 236 entries, all unique,
new names last in order (IDs 228-236).
- Full build: Meson setup OK (meson 1.12.1 + ninja 1.13.2,
  installed via pip after a VM restart wiped the old
  /usr/bin copies; the system os-intent replay then restored
  the -dev libraries). Ninja -j2 powder: **468/468, exit 0**
  (v0.5: 459, +9 new elements), ~32 min for the clean build
  after the meson-1.12 reconfigure restarted it from scratch;
  the incremental rebuild for the gate fixes was 9/9 in ~30 s.
  No errors, no warnings. Binary 13 MB.
- Note: the first build attempt (meson 1.3.2, -j2) was killed
  at ~18 min by a runtime restart; the restart also wiped
  /tmp, so the ElementNumbers.h stub and the build log were
  regenerated. Nothing from that attempt was reused blindly:
  the resumed build was a clean re-run.

### Headless test 1 (run-v6/autorun.lua, frames 1/30/600)
No crash; reached frame 600 in the 150 s Xvfb timeout
(frame 1200 not reached — Xvfb is render-bound at ~14 fps,
so 1200 frames need ~260 s). All 9 new elements present at
frame 1 (TIN 506, POTA 483, BORX 388, CH4 738, ACET 781,
CACL 192, MGOX 126, KNO3 239; CUSO 0 — it only forms from
COPR + ACID). By frame 600: POTA 483 -> 0, CACL 192 -> 0,
MGOX 126 -> 15, ACET 781 -> 1, CH4 738 -> 40, ACID 3007 -> 0,
BASE 1 -> 347, SLTW 18 -> 964, CO2 7 -> 179, SALT 6 -> 58,
CUSO 0 -> 1, ASH 0 -> 70, SMKE 158 at frame 30 (BORX
quenching + wood fire). Cold reactions all verified:
dissolution (POTA/CACL/KNO3 -> BASE/SLTW), acid
(TIN/POTA/CALC/COPR), CH4/ACET combustion, BORX quenching,
MGOX hydration. COPR + ACID made only 1 CUSO in 600 frames
(1/200 rate, small contact area) — slow but working.
Hot reactions NOT verified by this scene: the lava-heated
targets sat 24-44 px from the lava and never got hot
(LEAD/MAGN/ZINC/COAL unchanged at frame 600; KNO3 -10;
BORX -90 with GLAS 0 — it melted to LAVA(BORX) instead of
vitrifying). That is a scene-design failure, not a code
result — hence test 2.

### Headless test 2 (run-v6b/autorun.lua, frames 1/600/1200)
Hot targets placed next to lava; reached frame 1200, no
crash. Frame 600: LEAD 265 -> 7, TIN 567 -> 139 (both
melted into LAVA, LAVA 4696 -> 4877) with NO solder formed
— this caught the unreachable solder gate (see the
dead-gate section). MAGN 651, ZINC 417, COAL 296 exactly
unchanged at frames 600 AND 1200: still too far from the
lava (12 px of air) to heat. BORX 586 -> 33 at frame 600
then back to 249 at frame 1200 (melted to LAVA(BORX) and
cooled back — never vitrified, gate unreachable). KNO3
586 -> 582 (never hot enough). ACID 3129 -> 0, WATR -> 0.
Caveat: this scene had 33276 particles but the snapshot
loop capped at 30000 slots, so the counts are truncated
(CH4/CUSO/CACL/IRON read 0 at frame 1 because those
particles sit above slot 30000) — relative trends within a
type are still usable, absolutes are not. Fixed in test 3
(scan to 100000, totals kept under 30000).

### Headless test 3 (run-v6c/autorun.lua, frames 1/30/600)
Controlled scene: test temperatures set directly and held
for the first 30 frames; reached frame 600, no crash.
Frame 600: LEAD 704 -> 265, TIN 247 -> 329 (net TIN gain —
solder conversions exceed TIN oxidation/melting losses, so
the LEAD.cpp molten-tin solder path works); COAL 545 -> 500
with SOOT 0 -> 23 (pyrolysis works); BORX 539 -> 419 with
GLAS 1 -> 95 (vitrification works); KNO3 539 -> 504
(decomposition works); CACL 437 -> 0 with SLTW 4 -> 847
(deliquescence works); CUSO 441 -> 389 with COPR 0 -> 15,
SALT 1 -> 34, IRON 33 -> 7 (displacement works); CH4
961 -> 908 with CO2 0 -> 72 (combustion works); ALUM
792 -> 726 by frame 30 with RUST 256 -> 238, ASH +20
(thermite works after the gate fix); MAGN 545 -> 534 with
MGOX 0 -> 12 (burn works, slowly); ACET 657 -> 52 with
FIRE 188 (flammability works — it caught fire from a
neighbouring flame between frames 30 and 600). ZINC
317 -> 317 exactly at frames 30 and 600: NO zinc burn at
all. MAGN's slowness and ZINC's flatline share one cause:
the piles were held at gate+30 K for only 30 frames with
no adjacent heat source, and high-k metals (MAGN k=156,
ZINC k=120) conduct that heat away before update() runs,
dropping below their gates (the low-k gates — BORX k=1,
KNO3 k=1, COAL — hold their temperature and fired fine).
Decisive check is test 4.

### Headless test 4 (run-v6d/autorun.lua, frames 1/30/300/600)
Decisive hot-gate test: each metal held EVERY frame at ~3 K
below its melt, O2 overlapping its top row. Reached frame
600, no crash. Frame 600: ZINC 387 -> 102 (zinc burn works
with a proper heat margin — the v6c flatline was the thin
margin, not the code); MAGN 387 -> 169 with MGOX 0 -> 368
(magnesium burn works); TIN 387 -> 167, LEAD 728 -> 72,
ALUM 929 -> 509 with ASH 15 -> 2012 (all oxidations fire);
RUST 255 -> 200 with IRON 1 -> 48 (thermite fires). Two
artefacts to understand, not bugs in the reactions: (1) bars
held within 3 K of their melt cycled melt/resolidify all
run (LAVA 1003 -> 1756 -> 872, MAGN 40 -> 64 -> 169 and
ALUM 468 -> 394 -> 509 rising again as lava cooled back),
so per-type counts wobble; (2) STNE grew 4228 -> 4948, all
from lava cooling with ctype unset — the v6e round-trip
below shows Lua ctype-setting DOES work, so the STNE here
is lava the engine itself made from metal held a hair under
its melt (conduction spikes push a few particles over, and
the resolidified metal's ctype handling on the way back down
is the engine's, not the reactions'). Solder itself was NOT
isolated by this scene (both LEAD bars also oxidised), hence
test 6.

### Headless test 5 (run-v6e/autorun.lua, frames 1/30/300/600)
End-to-end solder attempt with a natural lava pool (no Lua
tricks for the reaction): TIN bar + LEAD bar half-submerged
in lava. Reached frame 600, no crash. TIN 364 -> 158 and
LEAD 627 -> 207 by frame 300, then flat — both bars
partially melted into the pool (the bars sat 10 px above
the lava surface; the molten tin drained into the pool
instead of sitting on the lead), so no solder contact ever
happened and TIN never rose again. Inconclusive for solder
(scene geometry, not code). But it proved the Lua tooling:
ctype round-trip works (set TIN = 228, read back 228), and
it exposed the ID error — see below.

### ID correction (disabler slot)
The v0.6 elements are IDs **228-236**, not 227-235 as first
written: the meson list contains a `disabler()` entry above
EMBR that occupies ID 146 (the removed WIND slot — see
`OLD_PT_WIND = 147` in ElementDefs.h), so every element
after it has ID = list index + 1. The generated
`build/src/ElementNumbers.h` is authoritative (SODM 227,
TIN 228, KNO3 236; 236 entries, ID 146 skipped). The same
+1 applies to the earlier rounds' claimed IDs: v0.4's
"TITN..ETHN, IDs 214-219" are truly 215-220 and v0.5's
"COPR..SODM, IDs 220-226" are truly 221-227 (list indices,
not IDs). The v0.4/v0.5 history sections above were left
as written; only the v0.6 numbers are corrected here, and
the meson.build comment now states the rule. All Lua test
scenes used `elements.DEFAULT_PT_*` (runtime IDs), so no
test result is affected — only the documented numbers.

### Headless test 6 (run-v6f/autorun.lua, frames 1/30/300/600)
Decisive solder test with a control: two identical LEAD bars
held at 598 K, one under molten-tin lava (ctype TIN), one
under generic lava, no O2 anywhere. Reached frame 600, no
crash — but INCONCLUSIVE: BOTH bars vanished by frame 30
(LEAD 457 -> 0 in both zones). The 700 K lava melted the
bars outright (LEAD melts at 600.6 K), so the solder window
— solid LEAD above 500 K next to molten tin — lasted only
a few frames. The only hint of solder is TIN 2 vs 0 at
frame 30 (zone A vs control). Lesson: real soldering uses
solder just above ITS melt (~510-550 K for tin), not 700 K
lava — hence test 7.

### Headless test 7 (run-v6g/autorun.lua, frames 1/30/300/600)
Same design, correct temperatures: tin lava held at 520 K
(just above TIN's 505 K melt), LEAD held at 550 K (solid,
above the 500 K solder gate, below its 600.6 K melt).
Reached frame 600, no crash. Frame 600: zone A (solder)
LEAD 457 -> 0; zone B (control, generic lava) LEAD
457 -> 437 — essentially unchanged. The ONLY difference
between the zones is the lava's ctype, and there is no O2
and nothing hot enough to melt LEAD, so zone A's bar was
consumed purely by the LEAD.cpp solder branch. SOLDER
VERIFIED. TIN reads 0 at frame 600 in both zones, which is
expected, not a failure: the solder product is born at
550 K, above TIN's 505 K melt, so it stays molten
(LAVA(TIN)) while the bar is held hot; it can only
solidify to TIN after the heat is removed. The v6c net TIN
gain (247 -> 329) is the same reaction seen from the other
side.

### Headless test 8 (run-v6h/autorun.lua, frames 1/30/120)
Minimal engine check: LAVA with ctype TIN set via Lua,
cooled to 400 K, becomes TIN (293 set -> 292 TIN at frame
1); generic lava at 400 K becomes STNE. The fork's ctype
solidification path works — so the STNE growth seen in
v6d/v6g is the EXTRA lava `sim.createParts` creates
outside the requested rectangle (counts run ~2-3x the
requested w*h in every scene, including v5's), which never
got a ctype set and cools generic. That inflation is a
harness quirk (all scenes, all rounds), not a reaction
bug: relative trends within a type are what the tests
above rely on, and the v6g control design is immune to it.

## Round 6 — integrator merge: O2/plasma bug fix, 9 elements, physics, GUI/SPH (v0.6)

Four parallel workers each worked in a separate copy of v0.5 and
returned diffs; the coordinator merged them into the main fork.
Merge order: O2 investigation, new elements, deferred physics,
GUI/SPH. All four diffs applied cleanly against pristine v0.5
individually; on sequential application only REALISM.md conflicted
(all three workers appended a Round 6 section at the same place),
so the physics and GUI/SPH diffs were applied with docs excluded
and this consolidated section written by the integrator instead.
One real code conflict needed a hand merge: the physics worker's
gas law (particle-count density factor) and the GUI/SPH worker's
gas law (O2 mole factor) both rewrote `GasLawTargetPv` /
`GasLawDeltaPv` in `RealisticPhysics.h` and the call in
`Air::update_air`. The merged form multiplies the two factors:
`p_target = P0 * (densityFactor * moleFactor * T/T_ref - 1)`,
clamped to [-1, +100], with a gate that opens on temperature, on
gas-particle count, or on O2 mole factor. Both workers' controlled
results therefore still hold in the merged code only in the sense
that each factor was verified separately; the combined target was
verified by the merged build + v1/v0.5 regression runs below, not
by re-running the two workers' pocket scenes. The GUI worker's
`Air::O2Moles` / `TotalMolesFactor` and direction-B pressure
dilution in `update_o2` were merged as written.

### 6.1 CO2/O2 investigation — BUG, found and fixed

The v1 scene's CO2=0 / O2=29 at frame 600 (v0.1: CO2 445, O2 63)
is a real bug, not expected behaviour. The v0.4 fuel gate ("O2 is
only consumed when actually oxidising fuel") was applied to
`O2 + FIRE -> CO2` but NOT to `O2 + PLSM -> FIRE`, and the plasma
branch re-opens exactly the hole the gate was meant to close:
O2 heats adjacent FIRE by up to 99 K/tick (`O2.cpp`), FIRE
exceeds 2773 K and becomes PLSM, and PLSM converts every O2 it
touches to FIRE (`O2.cpp:116-121`), which then dies — total
particle count collapses because PLSM is killed at life 0 with
no SMKE conversion. Controlled scene (225-particle spark in
1544 O2): O2 1544 -> 305 by frame 300, CO2 = 0 throughout.
A second finding is a scene artefact, not an engine bug: the
v1 scene's "8x8 FIRE spark" in the O2 pocket never existed —
`sim.createParts` with interface traits takes the brush path,
and brush creation cannot replace an existing particle, so the
spark painted over the O2 pocket created zero FIRE particles;
the pocket is ignited later by fire rising ~200 px from the
tray-4 wood fire. O2 alone is exactly stable (1769 for 600
frames): no diffusion loss, no edge kill, no spontaneous
conversion. Fix (only `O2.cpp`, 51+/22-): gate
`O2 + PLSM -> FIRE` on the same fuel/hydrogen context the FIRE
branch already computes (hoisted so both share it); plasma turns
O2 into flame only with flammable fuel or H2 nearby. After the
fix: pure-O2 spark scene O2 1544 -> 1544 at frame 300 (spark
still becomes PLSM, converts nothing, dies); O2+FIRE+WOOD
O2 1237 -> 1152, CO2 53, WOOD 978 -> 4; H2+O2 regression
H2 813 -> 3, WTRV 177, O2 untouched at 813; full v1 scene
O2 1759, CO2 7, SMKE 15, ICEI 266 at frame 600 (before: O2 29,
CO2 0, SMKE 278, ICEI 310). SMKE=278 in v1 is expected, not a
bug: fresh smoke from late burning, ember smoke dies on its
~250-frame life, cold smoke dies faster (user-created SMKE has
life = 0, which the engine never decrements — a harness trap,
not a bug). ICEI=0 in the v0.5 scene is mostly explained: dense
rerun shows ICEI melting in a sharp window, frames ~300-450,
after slow conductive warming driven by the prolonged hot bath
once the pocket ignites plus the tray-4 fire; thermite is NOT
the main cause (ALUM stays 276 -> 271, RUST ~185 — the pile
barely reacts; isolated tray-4 replica melts only 57 vs 11
ICEI with/without ALUM+RUST). The v0.5 report's "ICEI melted
by thermite" explanation is therefore wrong; the exact
v1-vs-v0.5 split (310 vs 0 survivors) tracks fire size/timing
but was not isolated to a single variable.

### 6.2 New elements and reactions — 9 elements, 21 reactions

IDs are **228-236** (TIN, POTA, BORX, CH4, ACET, CACL, MGOX,
CUSO, KNO3), not 227-235: the meson list contains a
`disabler()` entry occupying ID 146 (removed WIND slot), so
every element after it has ID = list index + 1. The same +1
applies to earlier rounds' claims: v0.4 "214-219" is truly
215-220, v0.5 "220-226" is truly 221-227; the v0.4/v0.5
history sections above were left as written, only the v0.6
numbers are corrected. Properties are real values (CRC
Handbook / NIST) in the file comments. Reactions (21) include
tin oxidation and molten-tin soldering (LEAD + LAVA(TIN),
verified with a control: LEAD 457 -> 0 under tin lava vs
457 -> 437 under generic lava), potash + acid -> SALT + CO2,
borax vitrification to GLAS, methane combustion, coal
pyrolysis to SOOT + CH4, CaCl2 deliquescence to SLTW, MgO
hydration, CuSO4 displacement (COPR + acid -> CUSO + SO2,
CALC + acid -> CACL + CO2), KNO3 decomposition to O2, and
MAGN + O2 -> MGOX (replacing the ASH proxy). Dead-gate audit:
a temperature gate above an element's own melt/boil point can
never fire; fixed in this round for TIN+O2, ZINC+O2, BORX->GLAS,
KNO3->O2, and the solder path, and flagged as pre-existing for
ALUM thermite (1473 K) and ALUM+O2 (1500 K) — dead since v0.5
because ALUM melts at 933 K — and LEAD+O2 (800 K, dead since
v0.4); all three are now gated at 900 K / 550 K and verified
firing. ETOH's >636 K combustion branch (v0.3) has the same
defect (ETOH boils at 351.5 K) and is flagged, not fixed.
Full element/reaction tables and the eight headless test scenes
(v6-v6h) are in the "Round 6 — 9 new elements, 22 reactions
(v0.6)" section above (the elements worker's section, merged
verbatim); the "22" count there includes the solder path.

### 6.3 Deferred physics — explosion velocity, gas density, temperature-dependent properties

The v0.5 handoff's "still deferred" list was partly stale:
explosion pressure/destruction falloff, the ideal-gas pressure
relaxation, and temperature-dependent cp/k were already done
in v0.3; the v0.5 "Still unrealistic" line saying so was a
wrong record, corrected here. What v0.6 actually added:
(1) Blast velocity: survivors of BOMB/BANG get a radial kick
`V(r) = V0 * exp(-r/lambda)` (BOMB V0 = 20, BANG V0 = 12 px/frame,
hard cap 30), using the same exponential as the pressure, plus
a clamp on every pressure write to [MIN_PRESSURE, MAX_PRESSURE];
controlled scene: dense SAND disc, r<=8 ring -37% by frame 5,
r9-16 -10%, r17-28 -4%; sparse grains displaced 1.8-2.0 px at
|dx|=6, 1.0 px at 8, 0 at >=15, all outward. (2) Gas law with
a density field: `gasCount[153][96]` counted per frame (one
pass over live particles, no allocation), target
`P0 * ((1 + count/8) * T/T_ref - 1)`, capped at factor 4;
`HotAir` for non-gas elements now scales with
`clamp(T/295.15, 0, 2)` instead of a fixed value. Controlled
scene (three CHLO pockets, aheat on): hot pocket pv = 5.57,
ambient 0.79, cold 0.00 at frame 10. (3) Temperature-dependent
k/rho/cp: `TempCoeffs` gained `betaVolPerK` and `isGas`;
`RhoAtTemp` (gas rho ~ 300/T, condensed rho ~ 1/(1+beta*dT),
clamped); dual-anchor linear interpolation for water, steam,
iron, stone, glass, copper, silver, aluminium, nickel,
titanium, lead; `PropsForType` gained 41 entries covering all
32 v0.2-v0.5 elements plus O2, H2, CO2, NBLE, GAS (previously
all fell into the iron fallback — silver/copper conducted
like iron, CO2's k was ~28 vs the real 0.017). Diffusivity
ordering verified: Ag 1.65e-4 > Cu 1.10e-4 > Fe 1.9e-5 >
stone 1.03e-6 m^2/s. Independent unit tests: 253/253 passed.
Limits: gas law does not weight molar mass by species
(H2 counts as CO2); FIRE/PLSM/SMOKE/EXOT deliberately left
on the iron fallback; `PairTempCorrection` saturates at 2.5x
for very hot gas; blast impulse has no line-of-sight/wall
check.

### 6.4 Shimmer GUI, O2 pressure/density coupling, bounded SPH

(1) Shimmer checkbox: a real `ui::Checkbox` in
`RenderView.cpp` at (269, YRES+22), below DISPLAY_PERS,
icon + tooltip (the 40 px render strip has no room for a
text label, like all 20+ other checkboxes in the panel);
wired RenderView -> RenderController::SetHeatShimmer ->
RenderModel::SetHeatShimmer -> RendererSettings::heatShimmer,
with NotifyHeatShimmerChanged syncing back; `ApplySettings`
copies the whole struct every frame, so it takes effect at
runtime. Also exposed as `ren.heatShimmer([bool])` in Lua
(plus `ren.realisticVisuals`); the Xvfb run set it true at
frame 30 and false at frame 60 with no crash — the widget
itself cannot be clicked headlessly, so it is verified by
code inspection + syntax check only. (2) O2 coupling, both
directions, under the fixed-N2 assumption (background N2+Ar
moles stay at 0.79*n0): `n/n0 = 0.79/(1-x)`, `n_O2/n0 =
x*0.79/(1-x)`; direction A merged into the gas-law target
above (see the merge note at the top of this section); direction
B relaxes the field toward ambient at 0.02/frame per unit of
positive gauge pressure (capped at pv = 4). Mole bookkeeping
is the proxy `Air::O2Moles` / `TotalMolesFactor` (ambient
0.21 / 1.0) plus a new Lua accessor `sim.oxygen(x, y)`.
Controlled test: O2-rich pocket (x = 0.5) centre pv = +0.356
at frame 30 vs ambient 0.000, predicted +0.35 from the
measured x = 0.454; a pv = +3 impulse diluted the pocket to
0.321 vs 0.454 control; a directly depleted room reached
pv = -0.282 at frame 30 (predicted -0.203; overshoot is
explicit-solver ringing). Caveat: air pressure waves are
±0.2-0.4 over 30-300 frames, so the room comparison is
noisy — the pocket match is the clean quantitative proof.
(3) Bounded SPH: new `RealisticSPHIntegration.h`, hooked into
`Simulation::AfterSim`, guard `kSphMaxParticles = 1000`
(liquids WATR+DSTW+SLTW+OIL from `elementCount`; above it the
step returns at once and the cellular update is the whole
physics). Soft EOS: Tait gamma = 1 (linear) instead of 7,
sound speed 120 px/s instead of 250, maxSubsteps 8, cohesion
10, gravity 0 (the cellular update already applied gravity).
Write-back is pmap-safe via `Simulation::do_move`.
Standalone bench (median of 3x60 frames): soft EOS 300
particles 0.7 ms/frame, 1200 particles 3.0 ms/frame, 2000
particles 4.8 ms/frame; prototype EOS 1200 particles
6.0 ms/frame — soft EOS ~2x faster. In-game (349 droplets):
stepMs 2.4-2.6 ms/frame typical, one 12.1 ms spike at frame
300; WATR exactly conserved (349 at frames 1/60/120/300/600/
1200), identical to the SPH-off control. Above the guard the
v1 (~7,000 liquids) and v0.5 scenes run with SPH inactive
throughout. No speedup is claimed that was not measured.

### 6.5 Integrator verification (merged fork, this round)

- Meson setup OK (meson 1.3.2, ninja 1.11.1, system SDL2/lua5.2
  present this round — no VM rebuild mid-task).
- Build: `ninja -C build -j1 powder` — **468/468, exit 0, 10m24s**,
  binary 13 MB. Target count 459 -> 468: +9 new elements.
  Meson setup OK with system meson 1.3.2 / ninja 1.11.1.
- Xvfb regression, merged binary, v1 scene (`run-v6`, shimmer
  OFF, reached frame 1200, "done"): frame 600 total **16490**
  (v0.5: 15023; v0.4: 15001) and frame 1200 total **16454**
  (v0.5: 14693; v0.4: 14704). The higher total is the O2 fix
  working as intended: O2 = **1769 at frames 600 and 1200**
  (v0.5: 29), CO2 = 0 (v0.5: 0; investigator's fixed run gave
  CO2 7, O2 1759 — same picture, RNG-level difference).
  Other frame-600 counts: WATR 5050, LAVA 2325, STNE 5518,
  FIRE 2, WOOD 223, ICEI 365, WTRV 579, SMKE 10 (v0.5: WATR
  4879, LAVA 2218, STNE 5607, FIRE 14, WOOD 234, ICEI 310,
  WTRV 795, SMKE 278). SMKE 10 vs 278 is the other half of
  the same fix: no plasma chain, so no late smoke cloud.
  Frame 1200: WATR 4773, LAVA 1830, STNE 5988, ICEI 257,
  WTRV 945, SMKE 2, O2 1769, CO2 0. Screenshots:
  `run-v6/screenshot 2026-12-11 00.49.45.png` (frame 600),
  `run-v6/screenshot 2026-12-11 00.50.36.png` (frame 1200).
- Xvfb regression, v0.5 scene (`run-v6-v05`, reached frame 1200,
  "done"): frame 600 total **20134** (v0.5: 18584) and frame
  1200 total **19897** (v0.5: 18110) — again higher only because
  O2 survives (1769 / 1766). Frame 600: WATR 4661, LAVA 2201,
  STNE 6702, FIRE 11, WOOD 554, ICEI **220** (v0.5: 0), WTRV 947,
  SMKE 36, CO2 **188** (v0.5: 61), O2 1769, BRAS 318, COPR 181,
  SODM 0, CALC 108, ALUM 276, RUST 181, SALT 41, BASE 56,
  SOOT 2, ASH 15. Frame 1200: WATR 4174, LAVA 1682, STNE 7134,
  ICEI 21, WTRV 1564, SMKE 6, CO2 175, O2 1766. So the O2 fix
  also changes the v0.5 scene: more CO2 (oxygen is now
  available to burn fuel instead of vanishing into plasma)
  and ICEI survives longer (220 at frame 600, still melting
  to 21 by frame 1200). No crash in either scene.
- New-elements smoke test (`run-v6-new`, merged binary):
  all 9 new elements register and persist — frame 1:
  TIN/POTA/BORX/CH4/ACET/CACL/MGOX/CUSO/KNO3 = 861 each
  (createParts inflates ~2-3x as in every scene); frame 30:
  all still present, CH4 795 and BORX 855 (small losses,
  consistent with CH4 gas behaviour, not a registration
  failure).
- Git: local commit v0.6 on top of c540407 (v0.5); `git status`
  clean after the commit; `build/` deleted after testing.
  No GitHub repo was created and nothing was pushed in this
  round (the main agent already tried `create_repository`
  twice and got 403 "Resource not accessible by integration").

### Still unrealistic (round 6)

Heat-shimmer checkbox is icon+tooltip, not text-labelled;
the O2 model saturates above x ~= 0.74 and cannot represent
pure O2 at 1 atm, and it has no per-species particle counts;
SPH has no temperature / evaporation / chemistry, no wall
pressure beyond `do_move` blocking, re-initialises velocity
from the game every frame, and only covers WATR/DSTW/SLTW/OIL;
explosion impulse has no line-of-sight/wall check; gas law
does not weight molar mass by species; FIRE/PLSM/SMOKE/EXOT
still use the iron thermal fallback; `PairTempCorrection`
saturates at 2.5x for very hot gas; ETOH's dead >636 K
combustion branch is still unfixed; no radiation beyond the
v0.3 approximation; k/rho/cp anchors are dual-point linear
interpolations, not full temperature curves; the exact
v1-vs-v0.5 ICEI split (310 vs 0 survivors) is not isolated to
a single variable.

## Round 7 — final round: dead-gate audit, ETOV, 6 new elements, surface-only radiation (v0.7)

This was the final overnight round, deliberately small: fix the
dead temperature gates found in earlier rounds, add a last set of
elements, make one safe radiation refinement, and stop. No new
large system was started. Work by three parallel workers,
integrated, built and headless-tested by the coordinator; no
GitHub repository was created and nothing was pushed (see §1).

### 7.1 Dead-temperature-gate audit — 2 dead gates, both fixed

Root cause, confirmed in `Simulation.cpp`: `TransitionPhase()`
runs before the element's `Update()` each tick, so a liquid
particle above its own boil/melt point is converted before
`update()` ever sees it. Any `update()` branch gated above the
element's own transition temperature is provably dead.

- **ETOH (fixed):** the pre-v0.7 auto-ignition branch at
  `temp > 636.15 K` could never fire — ETOH boils at 351.5 K.
  Fixed properly, in the vapour phase: new element **ETOV**
  (ethanol vapour, ID 237), ETOH now boils to ETOV instead of
  generic PT_GAS, and ETOV auto-ignites above 636 K with O2
  (`ETOV + O2 -> CO2 + WTRV`, 1/20, same 1:1 compression as
  the old branch). ETOV has no high-temperature engine
  transition (`HighTemperature = ITH`, like CH4/ETHN), so
  `update()` can actually see a particle above 636 K, and it
  condenses back to ETOH below 351.5 K — a closed phase pair
  with a 0 K gap at the shared boundary, like WATR/WTRV at
  373.15 K. Below 636 K the generic FIRE.cpp Flammable path
  still ignites it from an adjacent flame.
- **GLYC (fixed by removal):** the pre-v0.7 auto-ignition
  branch at `temp > 643.15 K` (1/200) could never fire — GLYC
  boils at 563 K. Branch deleted and documented; no dedicated
  vapour element, following the ACET.cpp precedent (identical
  decision for its 738 K auto-ignition vs 329.2 K boil).
  Glycerol decomposes on boiling, so the generic GAS model is
  the proportionate one: hot glycerol vapour boils to GAS,
  which has Flammable 600 and a 573 K engine transition to
  FIRE. Verified in the smoke test (§7.4): GLYC 1743 -> 93,
  GAS 551, FIRE 806 at frame 150.
- **Audit of all other v0.2–v0.6 elements:** every new
  element's code was read; all other temperature gates are
  reachable (gate below the element's own melt/boil
  transition, with a reachable neighbour). v0.6's gate fixes
  were verified present in the code (ALUM thermite and O2
  gates both 900.15 K, LEAD+O2 550.15 K, ZINC+O2 650.15 K,
  TIN+O2 480.15 K, BORX->GLAS 950.15 K, KNO3->O2 600.15 K).
  **Report correction:** the v0.6 report claimed ALUM+O2 was
  fixed to 550 K; the code has 900.15 K for both ALUM gates.
  Both are reachable (melt 933.47 K), so no code change was
  needed, but the report was wrong.

### 7.2 New elements (6, IDs 238–243) and reactions (21)

Full table, equations, sources and proxies in
[REALISM-elements-v07.md](sandbox://workspace/tpt-realistic/REALISM-elements-v07.md).

| ID | Element | Type | Key real properties |
|---|---|---|---|
| 238 | GALL — gallium | solid metal | mp 302.91 K (melts in the hand), bp 2477 K |
| 239 | BROM — bromine | liquid | only liquid halogen, bp 332.0 K |
| 240 | UREA — urea | powder | fertiliser, decomposes ~406 K |
| 241 | STRN — strontium | solid metal | mp 1050 K, crimson flame (not modellable) |
| 242 | BISM — bismuth | solid metal | mp 544.59 K, expands on freezing (not modellable) |
| 243 | KOH — potassium hydroxide | powder | deliquescent strong base, mp 633.15 K |

21 reactions, all with balanced equations + sources:
gallium + acid / O2, liquid-metal embrittlement of aluminium
(ALUM + LAVA(GALL) -> DUST, gallium unconsumed — lives in
ALUM.cpp, following the LEAD solder pattern); bromine + H2 ->
2 HBr, + SODM -> NaBr, + IRON -> FeBr3, flame quenching;
urea hydrolysis to AMMO + CO2 and thermal decomposition;
strontium + water / acid / O2 / Cl2; bismuth + Cl2 / S / O2;
KOH dissolving to BASE, neutralisation, carbonation and SO2
scrubbing. Proxies documented honestly in every header: SALT
for soluble chlorides/carbonate/sulfite, ASH for metal oxides,
SOOT for Bi2S3, ACID for HBr, BASE for aqueous hydroxides,
WATR for dissolved urea, DUST for embrittled aluminium.
Substitutions: MERC and LITH already exist upstream; SILI is
upstream SLCN; KCL was replaced by KOH (KCL would only
dissolve and melt — a KNO3/SALT repeat). Glycerol nitration
rejected again.

### 7.3 Radiation — surface-only loss (v0.7)

The per-material emissivity table suggested for this round was
already implemented (`EmissivityFor`: diamond 0.15,
iron/metals 0.30, titanium/tungsten 0.40, default 0.85), so
the remaining safe improvement was surface-only loss, in one
condition in `Simulation.cpp` (`TransitionPhase`, radiation
block): a particle radiates to the environment only if it has
at least one empty neighbour (`neighbourhood.surround_space >
0`, already counted by `GetNeighbourhood` — no new lookup).
A fully enclosed particle exchanges radiation with neighbours
at nearly the same temperature, so its net radiative flux is
~0 by detailed balance; conduction already handles that
exchange, and an enclosure reabsorbs what is radiated into
it. `kRadGame` (1.5e-7), the emissivity table, the 600 K
early-out, the 50 K/frame clamp and the 3%-per-neighbour
share are all unchanged. The change strictly *reduces* total
radiative cooling, so it cannot reintroduce the v0.3 lava-pool
freeze. One documented caveat: a hot particle fully enclosed
in cold material now cools by conduction only — the correct
enclosure limit.

### 7.4 Build + headless tests (v0.7, integrator-verified)

- **Build:** Meson 1.12.1 (via `~/.local/bin`, `PYTHONPATH`
  to the user site-packages), `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **475/475, exit 0, ~10.6
  min**, binary 13 MB. Runtime IDs verified from
  `build/src/ElementNumbers.h`: ETOV 237, GALL 238, BROM 239,
  UREA 240, STRN 241, BISM 242, KOH 243. The VM had been
  rebuilt since v0.6 and the apt lists were empty; the system
  os-intent replay was mid-run (a stuck `apt-get update` was
  killed, the replay's own install was left alone), then
  `liblua5.2-dev libsdl2-dev libfftw3-dev
  libcurl4-openssl-dev libjsoncpp-dev` were installed and the
  build proceeded.
- **v1 scene** (`run-v7-v1/`, copy of the v0.6 scene):
  reached frame 1200, no crash. Frame 600 total **16442**
  (v0.6: 16490), frame 1200 total **16379** (v0.6: 16454).
  Frame 600: WATR 4902, LAVA 2231 (v0.6: 2325), STNE 5556
  (v0.6: 5518), O2 1730 (v0.6: 1769), CO2 5, SMKE 14, ICEI
  318. LAVA is marginally lower than v0.6 at both frames,
  against the simple expectation that surface-only radiation
  cools the pool more slowly — the difference (~4%) is within
  run-to-run variation (v0.6's own worker runs differed by
  similar amounts), and the pool did not freeze; no stronger
  claim is made. Screenshot: `screenshot-v7-600.png`.
- **ETOH/ETOV scene** (`run-v7-etoh/`, frames 1/300/600):
  no crash, reached frame 600. ETOV is registered and present
  in large numbers; total CO2 rose 8 -> 481 (frame 300) ->
  446 (frame 600) and WTRV rose with it — the auto-ignition
  works. Column A (ETOV 700 K + O2): CO2 8 -> 357 at frame
  300. Column C (ETOH 700 K + O2): ETOH 1210 -> 168 -> 31,
  WTRV 0 -> 88 -> 281 — the full boil -> ignite chain works.
  Column B (ETOH 500 K): ETOH vaporises to ETOV as expected;
  the CO2 counted in B (96/159) is gas crossover over the top
  of the dividers (the scene notes warn of this), not B-local
  combustion — there is no flame source in B. **Scene
  caveat:** the scene's snapshot loop caps at slot 30000
  while the scene has 41535 particles, so the last-created
  columns (C/D regression piles) are under-counted or
  invisible in the per-zone numbers — the aggregate totals
  are the reliable check, not the per-zone numbers. The
  regression piles were therefore re-verified in a dedicated
  smoke scene (below), not trusted from this scene.
- **New-elements scene** (`run-v7-new/`, frames 1/300/600):
  no crash, reached frame 600. All six new elements present
  at frame 1 (GALL 661, BROM 852, UREA 614, STRN 853, BISM
  613, KOH 857). By frame 300: ASH 8 -> 302 (oxidation
  firing), DUST 9 (gallium embrittlement fired), KOH 857 -> 0
  (dissolved/reacted), BROM 852 -> 12 (reacted with H2/metals
  and vaporised), UREA 614 -> 368, STRN 853 -> 604, BISM 613
  -> 596. Total fell 9857 -> 3223, mostly unwatched gases
  (CO2, H2) escaping through the scene's open top — a scene
  artefact, not an engine bug.
- **Smoke scene** (`run-v7-smoke/`, small scene, <10000
  parts, so the snapshot cap cannot bite): BORX 980 K ->
  GLAS 1 -> 37 (vitrification fires); KNO3 605 K -> O2 rose
  1602 -> 1721 while KNO3 fell (decomposition fires);
  GLYC 700 K -> GAS 551, FIRE 806 at frame 150 (generic burn
  path fires); **TIN + O2 -> ASH verified 1:1** — after four
  failed scene attempts (a 10 px O2/TIN gap, O2 stamped into
  occupied cells, `sim.partID` returning nil not -1 for empty
  cells, and a thermostat that maintained but never set the
  temperature), the corrected scene (overlapping TIN/O2
  ellipses, TIN set to 495 K at load and thermostatted at
  495 K) gave TIN 1073 -> 1028 -> 1006, O2 1073 -> 1028 ->
  1006, ASH 0 -> 90 -> 134. The gate (480.15 K, 1/50) works;
  the earlier zeros were scene bugs, documented here so the
  next person does not re-litigate them. `createParts(x, y,
  rx, ry, type)` draws an ellipse of radii rx/ry, not a
  width/height rectangle.

### 7.5 Still unrealistic (round 7 — final)

Heat-shimmer checkbox is icon+tooltip, not text-labelled;
the O2 model saturates above x ~= 0.74 and cannot represent
pure O2 at 1 atm, and it has no per-species particle counts;
SPH has no temperature / evaporation / chemistry, no wall
pressure beyond `do_move` blocking, re-initialises velocity
from the game every frame, and only covers WATR/DSTW/SLTW/OIL;
explosion impulse has no line-of-sight/wall check; gas law
does not weight molar mass by species; FIRE/PLSM/SMOKE/EXOT
still use the iron thermal fallback; `PairTempCorrection`
saturates at 2.5x for very hot gas; k/rho/cp anchors are
dual-point linear interpolations, not full temperature curves;
no radiation beyond the v0.3 approximation as refined in v0.7
(surface-only); no single source of truth for material data
(liquid densities still duplicated between
`RealisticLiquids.h` and `RealisticThermal.h`); the exact
v1-vs-v0.5 ICEI split was largely explained by the v0.6 O2
fix (v0.6 v0.5-scene ICEI 220 at frame 600 vs 0 in v0.5) but
was never isolated to a single variable.

## Final summary — the whole fork, v0.1–v0.7

The Powder Toy v100.1 with real material data and real physics
laws where the engine allows it, and documented game-scale
approximations where it does not. GPL-3.0 unchanged. All work
is local; no GitHub repository was created and nothing was
pushed in any round (the GitHub App could not create a
repository — 403 `Resource not accessible by integration` —
so pushing awaits the user creating an empty private
repository and granting access).

### New elements and reactions, v0.2–v0.7

| Round | New elements | New reactions |
|---|---|---|
| v0.2 | 11 (RUST, BRIN, MGLS, MIRON, ASH, SOOT, CHLO, AMMO, LIME, CAO, CNCR) | 21 |
| v0.3 | 8 (SULF, HPOX, SODA, SO2, ZINC, ETOH, GLYC, GYPS) | 20 |
| v0.4 | 6 (TITN, LEAD, BRAS, MAGN, PHOS, ETHN) | 12 |
| v0.5 | 7 (COPR, NICK, CHRM, SILV, CALC, ALUM, SODM) | 18 |
| v0.6 | 9 (TIN, POTA, BORX, CH4, ACET, CACL, MGOX, CUSO, KNO3) | 21 |
| v0.7 | 7 (ETOV, GALL, BROM, UREA, STRN, BISM, KOH) | 22 |
| **Total v0.2–v0.7** | **48** | **114** |

v0.1 added no new elements: it was the core fork (liquids,
heat, visuals, chemistry hooks). The 11 elements listed under
§4 are the same ones counted under v0.2 above, counted once.
Reaction counts follow the integrator-verified section in each
round where the worker's header and the integrator's count
differ (v0.6: worker header says 22, §6.2 says 21; v0.3:
header says 20, the reactions paragraph lists 19 before the
integrator-added GYPS reaction). v0.7 counts 22 reactions:
21 from worker B plus the ETOV auto-ignition; the GLYC branch
removal is a fix, not a reaction.

### Realism systems added

- **Liquids & fire (v0.1):** real densities, viscosities,
  surface tension and boiling points; lava cooling to stone;
  fire with ash/soot residue (v0.4).
- **Heat & air (v0.1–v0.3):** gradual pairwise conduction
  weighted by volumetric heat capacity (replacing the instant
  equilibrium), temperature-dependent k/rho/cp (v0.3, 300 K
  buckets, quantised `PairTempCorrection`), latent-heat
  multipliers at phase change.
- **Gas law (v0.3):** pV = nRT relaxation on the air grid
  with a density factor from the local gas-particle count.
- **Radiation (v0.3, refined v0.7):** Stefan–Boltzmann loss
  above 600 K, sigma = 5.670374419e-8 (CODATA 2018), T^4 from
  a 100 K table with lerp, per-material emissivity (metals
  0.3, oxidised metal 0.8, non-metals 0.85), game-scale factor
  kRadGame = 1.5e-7 after the v0.3 retune (the first 1.5e-6
  froze a lava pool in ~20 game-seconds). v0.7: surface-only
  loss — only particles with an empty neighbour radiate, since
  interior particles exchange radiation with neighbours at
  similar temperature (net ~0); this strictly reduces cooling
  and cannot reintroduce the v0.3 freeze.
- **pH (v0.3 helpers, v0.4 wired):** pH in tmp2, acid/base
  neutralisation and pH-scaled dissolving.
- **Oxygen field (v0.4–v0.6):** combustion consumes O2; v0.6
  fixed the O2→PLSM→FIRE chain that was silently deleting
  oxygen (v0.6 v1 scene: O2 1769 at frames 600 and 1200, vs
  29 in v0.5), and coupled the O2 field to air pressure and
  density.
- **Explosion falloff (v0.3–v0.4):** distance-based pressure
  decay and DEST blast decay (BOMB/BANG themselves untouched).
- **Heat shimmer (v0.5, GUI checkbox v0.6):** true resampling
  shimmer, default OFF.
- **SPH (v0.5 prototype, v0.6 bounded integration):** particle
  liquid solver capped at 1,000 particles, WATR/DSTW/SLTW/OIL
  only (~18.7 ms/frame at 1,200 particles unintegrated).
- **Temperature-dependent properties (v0.3, extended v0.6):**
  k/rho/cp vary with temperature; phase-transition temperatures
  aligned to real values where the engine allows (STNE 1273 K,
  MIRON 1811 K, water 373.15 K).
- **Dead-gate audit (v0.7):** the engine converts a particle
  past its transition temperature before `update()` runs, so
  any reaction gated above it is dead code; ETOH's and GLYC's
  dead auto-ignition branches were found and fixed/removed,
  and every other v0.2–v0.6 gate was verified reachable.

### Efficiency — honest status

Micro-optimisations only, all measured in isolation: cached
pair tables replace per-pair linear searches, sqrt and divides
in heat conduction (bit-identical for all 262,144 type pairs);
hot-glow `sin()` replaced by a table lookup (58.78 ns ->
6.23 ns per hot particle). **No game-level speedup is claimed
and none was measured.** Every headless run under Xvfb is
render-bound (~14 fps, software rendering, 1.5 shared CPUs);
the fork is no slower than v0.1 within measurement noise on
the same scenes (v0.7: 475/475 targets, ~10.6 min build; v1
scene reaches frame 1200). See EFFICIENCY.md for the measured
numbers and the estimates that are explicitly not measured.

### Known limits (from §9, as they stand after v0.7)

- No full SPH / Navier–Stokes liquid or air solver; SPH has
  no temperature, evaporation or chemistry, covers four
  liquids only, and re-initialises velocity from the game
  every frame.
- O2 model saturates above a mole fraction of ~0.74, cannot
  represent pure O2 at 1 atm, and has no per-species particle
  counts.
- Explosion impulse has no line-of-sight / wall check; gas law
  does not weight molar mass by species.
- FIRE/PLSM/SMOKE/EXOT still use the iron thermal fallback;
  `PairTempCorrection` saturates at 2.5x for very hot gas;
  k/rho/cp anchors are dual-point linear interpolations, not
  full temperature curves.
- Heat-shimmer checkbox is icon + tooltip, not text-labelled.
- No single source of truth for material data: liquid
  densities are still duplicated between
  `RealisticLiquids.h` and `RealisticThermal.h` (§5).

Completed §9 items, for the record: radiation and latent heat
(approximations, see above), temperature-dependent properties,
explicit oxygen field, heat shimmer and its GUI toggle,
transition-temperature alignment, and the dead-gate audit
(ETOH fixed via ETOV, GLYC branch removed).
## Round 8 — 8 new elements, 35 reactions, thermal table completed (v0.8)

Added after the v0.7 "final" round at the user's request to
continue. Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v08.md](sandbox://workspace/tpt-realistic/REALISM-elements-v08.md).

### 8.1 New elements (8, IDs 244–251) and reactions (35)

| ID | Element | Type | Key real properties |
|---|---|---|---|
| 244 | IODN — iodine | solid | solid halogen, mp 386.85 K, weakest halogen oxidiser |
| 245 | H2S — hydrogen sulfide | gas | toxic, heavier than air, auto-ignition 533 K |
| 246 | ANTM — antimony | solid metal | metalloid, mp 903.78 K, inert to dilute acid |
| 247 | BARI — barium | solid metal | group-2, faster than STRN, burns in hot CO2 |
| 248 | NH4C — ammonium chloride | powder | dissociates 611 K, laboratory ammonia source |
| 249 | FERO — iron(III) oxide | powder | hematite ore, thermite + reduction chemistry |
| 250 | CMON — carbon monoxide | gas | toxic, auto-ignition 882 K, blast-furnace reductant |
| 251 | GLUC — glucose | powder | fermented by YEST to ETOH + CO2, chars when heated |

35 reactions, each element with 4–5 interactions, all
temperature gates verified reachable against the element's
own melt/decomposition transition (the v0.7 dead-gate rule;
thermite gate sits on the ITH FERO side and accepts solid or
molten LAVA(ALUM) aluminium). Deliberate non-reactions:
ANTM in water/dilute acid, iodine vapour not tracked,
CMON + CHLO (phosgene) not implemented.

### 8.2 Thermal table completed (system deepened)

`PropsForType` in `RealisticThermal.h` gained 24 rows: the
16 v0.6/v0.7 elements (TIN…KOH) that those rounds never
added — they had been using the iron-like `FallbackProps`
(TIN k ≈ 0.3 instead of 67, CH4/ETOV gases with iron-like
ρ·cp) — plus the 8 v0.8 elements. The per-pair exchange
table is cached once at first use, so the extra rows cost
nothing per frame; conduction for those 24 elements now
follows real diffusivities. FIRE/PLSM/SMKE/EXOT remain on
the fallback by design (fire-behaviour change, documented
in the table comment since v0.6).

### 8.3 Build + headless tests (v0.8)

- **Build:** Meson 1.12.1, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **exit 0, binary 14 MB**.
  First build interrupted by a VM restart after 91 objects
  (dev libraries lost, restored by os-intent replay);
  resumed build **383/383 targets, 9m23s**. Runtime IDs
  verified from `build/src/ElementNumbers.h` (IODN 244 …
  GLUC 251).
- **New-elements scene** (`run-v8-new/`, Xvfb): reached
  frame 1200, "done", no crash. Totals 18525 (frame 1) →
  16584 (600) → 16480 (1200); all 8 new elements present at
  frame 1; by frame 1200 SALT 1002, ASH 214, SOOT 727,
  AMMO 524, SO2 167, SULF 199, H2 188, CO2 252. Screenshot
  `screenshot-v08-600.png`. Powder rows pile at the floor
  and mix in later frames (scene artefact); MIRON/ETOH/CACL
  read 0 here and were verified in the micro scene.
- **Micro scene** (`run-v8-micro/`): thermite FERO −26,
  ALUM −27, ASH +26, IRON +26 by frame 60 (MIRON solidifies
  to IRON before snapshots); fermentation ETOH 0→27, CO2
  0→37 by frame 300 with YEST unchanged (catalyst);
  NH4C + CAO → CACL and AMMO both 3→32; hot IODN and H2
  both fell by 77.
- **Efficiency:** no new per-frame cost of note — 8 element
  updates are the usual per-particle neighbour scans with
  `rng.chance` gates; thermal-table rows are read only when
  the pair cache is built once. No frame-time measurement
  was made (Xvfb is render-bound); no speedup or slowdown
  is claimed. See EFFICIENCY.md v0.8 note.

### 8.4 Totals after v0.8

56 new elements (48 in v0.2–v0.7 + 8) and 149 new reactions
(114 + 35). Known limits from §7.5 otherwise stand, except
the thermal-table gap for v0.6/v0.7 elements is closed.

## Round 9 — 8 new elements, 36 reactions, pH model extended (v0.9)

Full table, equations, sources, proxies, dead-gate check
and test numbers in
[REALISM-elements-v09.md](sandbox://workspace/tpt-realistic/REALISM-elements-v09.md).

### 9.1 New elements (8, IDs 252–259) and reactions (36)

| ID | Element | Type | Key real properties |
|---|---|---|---|
| 252 | COBT — cobalt | solid metal | mp 1768 K, k ~100 W/m/K, pink Co(II) salts |
| 253 | MANG — manganese | solid metal | mp 1519 K, k ~7.8 W/m/K, brisk acid reaction |
| 254 | NO2 — nitrogen dioxide | gas | brown oxidiser, acid-rain precursor, makes HNO3 with water |
| 255 | HNO3 — nitric acid | liquid | oxidising acid, dissolves Cu/Ag/Co releasing NO2, boils/decomposes to NO2 at 356 K |
| 256 | CITR — citric acid | powder | weak acid, dissolves to pH 2, fizzes with SODA/CALC |
| 257 | CUOX — copper(II) oxide | powder | reduced by H2/CO/coke/Al to COPR |
| 258 | ZNOX — zinc oxide | powder | amphoteric, desulfurises H2S, coke-smelted to ZINC |
| 259 | MTOH — methanol | liquid | toxic flammable alcohol, bp 337.85 K, reacts with SODM releasing H2 |

36 reactions, each element with 4–6 interactions, all
temperature gates verified reachable (v0.7 dead-gate
rule; MTOH auto-ignition deliberately not a branch —
liquid boils first, ACET precedent; CUOX thermite gate
on the ITH side accepting solid or molten LAVA(ALUM)).
Deliberate non-reactions: concentrated HNO3 passivates
IRON/ALUM; MANG in cold water; NO2 dimer not modelled.
Loop note: NO2 + WATR → HNO3 →(heat) NO2 is a real
cycle consuming water and heat, not a free loop.

### 9.2 pH model extended (system deepened)

`DefaultPH(HNO3) = 0.0`; HNO3 + BASE neutralisation uses
the ACID + BASE `MixPH` outcome rules (mismatched pairs
spend only the weaker reagent, survivor pH in tmp2);
CITR dissolving produces ACID at pH 2.0, so pH-scaled
dissolve rate/cost in ACID.cpp makes citric solution
genuinely weaker. Reaction-site arithmetic only, no
per-frame cost. Thermal table gained the 8 v0.9 rows.

### 9.3 Build + headless tests (v0.9)

- **Build:** Meson, `meson setup build --buildtype=plain
  -Dcan_install=no -Dlua=lua5.2`, `ninja -C build -j1
  powder`: **491/491, exit 0, 11m01s, binary 14 MB**.
  Runtime IDs from `build/src/ElementNumbers.h`:
  COBT 252 … MTOH 259.
- **New-elements scene** (`run-v9-new/`, Xvfb): frame
  1200, "done", no crash; totals 19024 → 15207 (600) →
  14309 (1200); all 8 present at frame 1; by 1200
  SALT 902, NO2 3317, SOOT 191, CO2 197, H2 136.
  Screenshot `screenshot-v09-600.png`. Caveats: ZINC 0
  in this scene (smelt patch produced no surviving
  ZINC), CUOX fell only ~90 (contact exhaustion).
- **Micro scene** (`run-v9-micro/`): HNO3 −82, COPR −68,
  NO2 +82; CITR+SODA CO2 +71; CUOX thermite −14/−14/+14
  ASH by frame 60; KOH 354→2 with ZNOX; MTOH+SODM
  H2 +102; CITR+WATR ACID transient 5 at frame 60.
- **Efficiency:** 8 neighbour-scan updates, pH arithmetic
  only at reaction sites, thermal rows read once at cache
  build. No frame-time measurement (Xvfb render-bound);
  no speedup or slowdown claimed. See EFFICIENCY.md.

### 9.4 Totals after v0.9

64 new elements (56 through v0.8 + 8) and 185 new
reactions (149 + 36). Known limits from §7.5 otherwise
stand.

## Round 10 — 8 new elements, 45 reactions, pH model: strong + weak acid liquids (v0.10)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v10.md](sandbox://workspace/tpt-realistic/REALISM-elements-v10.md).

### 10.1 New elements (8, IDs 260–267) and reactions (45)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 260 | VAND — vanadium | solid metal | mp 2183 K, corrosion-resistant, V2O5 catalyst metal |
| 261 | CADM — cadmium | solid metal | mp 594.22 K (low), toxic, CdS yellow pigment |
| 262 | HSO4 — sulfuric acid | liquid | strong/dehydrating, hot conc. dissolves Cu to CUSO + SO2, exothermic dilution |
| 263 | ACOH — acetic acid | liquid | weak acid pH 2.4 parcel, bp 391.25 K, esterifies with ETOH |
| 264 | PROP — propane | gas | heavier than air, auto-ignition 743 K, absorbed by oil |
| 265 | ANIT — ammonium nitrate | powder | endothermic dissolution, NH3 with bases, decomposes hot |
| 266 | ALOX — alumina | powder | refractory amphoteric Al2O3, carbothermal reduction >1900 K |
| 267 | PBOX — lead(II) oxide | powder | litharge, smelted by coke/CO/H2/Al to LEAD |

45 reactions, each element with 5–8 interactions, all
temperature gates verified reachable (v0.7 dead-gate
rule; CADM's 500/450 K gates sit under its low 594 K
melt; HSO4's 400 K copper gate under its 610 K
decomposition transition; PBOX thermite gate on the
ITH side accepting solid or molten LAVA(ALUM)).
Deliberate non-reactions: VAND in cold water (passive
film), CADM vapour untracked, ANIT fuel-mixture
proportions not modelled, Hall–Héroult electrolysis
not modelled.

### 10.2 pH model: strong + weak acid liquids (system deepened)

`DefaultPH(HSO4) = 0.0` and `DefaultPH(ACOH) = 2.4`
(vinegar-strength, pKa 4.76) — ACOH is the first weak
acid carried as its own liquid, so its MixPH outcome
against pH 13 BASE is asymmetric (acid spent to
acetate, base survives weakened), unlike matched
strong pairs. Exothermic H2SO4 dilution (+25 K/event,
capped 360 K) and endothermic NH4NO3 dissolution
(−15 K, floored) add opposite signs of solution
enthalpy. Reaction-site arithmetic only, no per-frame
cost. Thermal table gained the 8 v0.10 rows.

### 10.3 Build + headless tests (v0.10)

- **Build:** Meson 1.3.2, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **499/499, exit 0,
  11m10s, binary 14 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: VAND 260 … PBOX 267.
- **New-elements scene** (`run-v10-new/`, Xvfb): frame
  1200, "done", no crash; totals 20841 → 16166 (600)
  → 14822 (1200); all 8 present at frame 1; by 1200
  SALT 1372, SO2 396, CO2 389, ASH 230, AMMO 167.
  Screenshot `screenshot-v10-600.png`. Caveats: CMON
  and CNCR 0 at every snapshot (ALOX hot patches
  produced no surviving product in this scene).
- **Micro scene** (`run-v10-micro/`): HSO4+COPR
  SO2/CUSO +18/+18 by frame 60; ACOH+SODA CO2 +213;
  ANIT+BASE AMMO +52; PBOX thermite ASH +17, LAVA +18;
  PROP+O2 PROP −161, WTRV +152; ALOX+BASE ALOX −84.
- **Efficiency:** 8 neighbour-scan updates, pH/thermal
  arithmetic only at reaction sites, thermal rows read
  once at cache build. No frame-time measurement
  (Xvfb render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

### 10.4 Totals after v0.10

72 new elements (64 through v0.9 + 8) and 230 new
reactions (185 + 45). Known limits from §7.5 otherwise
stand.

## Round 11 — 8 new elements, 50 reactions, pH base side + prepare.py (v0.11)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v11.md](sandbox://workspace/tpt-realistic/REALISM-elements-v11.md).

### 11.1 New elements (8, IDs 268–275) and reactions (50)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 268 | MOLY — molybdenum | solid metal | mp 2896 K, k ~138 W/m/K, MoS2 lubricant chemistry |
| 269 | FLUO — fluorine | gas | most reactive element, burns water to HF + O2, etches glass |
| 270 | OZON — ozone | gas | strong oxidiser, decomposes to O2 above 400 K |
| 271 | BUTN — butane | gas | much heavier than air, auto-ignition 678 K |
| 272 | CALH — slaked lime | powder | sparingly soluble, limewater pH 12.4, limewater CO2 test |
| 273 | PHAC — phosphoric acid | liquid | triprotic, pH 1.5 parcel, rust converter |
| 274 | PERM — potassium permanganate | powder | purple oxidiser, ignites glycerol, decolourised by H2O2/SO2 |
| 275 | SELN — selenium | solid | photoconductor, low mp 494 K, gates below melt |

50 reactions, each element with 6–7 interactions, all
temperature gates verified reachable (v0.7 dead-gate
rule; SELN's 450/400 K gates sit under its low 494 K
melt; CALH/PHAC branches under their 785/431 K
decomposition transitions). Deliberate non-reactions:
FLUO passivation of nickel/steel, OZON formation from
O2 by UV (no light field), CAO slaking back to CALH
(avoiding a CALH↔CAO loop).

### 11.2 pH model: base side + triprotic acid (system deepened)

`DefaultPH(PHAC) = 1.5` (pKa1 2.15; between the strong
acids at 0–1 and vinegar ACOH at 2.4) and
`DefaultPH(CALH) = 12.4` — the first base-side parcel
weaker than BASE (13.0). CALH dissolving becomes a BASE
parcel with stored pH 12.4 (`tmp2 = StorePH(12.4)`), so
MixPH neutralisation is asymmetric in the base's
disfavour, mirroring ACOH on the acid side in v0.10.
Thermal table gained the 8 v0.11 rows. Reaction-site
arithmetic only, no per-frame cost.

### 11.3 prepare.py version assertions removed

The upstream assertions in `.github/prepare.py` (tag
version must equal the meson display_version 100.1.400)
are removed so fork releases can use fork version tags
such as v0.11.0. The tag still drives `release_name` /
`release_type` exactly as upstream; only the equality
check is gone. Behaviour otherwise identical; syntax
verified with `python3 -m py_compile`. No workflow file
was modified.

### 11.4 Build + headless tests (v0.11)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **507/507, exit 0,
  11m15s, binary 14 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: MOLY 268 … SELN 275.
- **New-elements scene** (`run-v11-new/`, Xvfb): frame
  1200, "done", no crash; totals 20490 → 18251 (600)
  → 18051 (1200); all 8 present at frame 1; by 1200
  SALT 1138, ASH 524, CALC 232, AMMO 86, GAS 287,
  O2 2702. Screenshot `screenshot-v11-600.png`.
  Caveats: SOOT 0 at every snapshot (MOLY + SULF /
  SELN patches produced no surviving SOOT here);
  ACOH only transient (4 at frame 300).
- **Micro scene** (`run-v11-micro/`): FLUO 591→233,
  O2 418→703; PERM + GLYC ASH 0→83, GLYC 354→3;
  CALH + CO2 CALC 1→63; PHAC + RUST SALT 2→151;
  BUTN + O2 WTRV 0→262; OZON + H2S SO2 3→94.
- **Efficiency:** 8 neighbour-scan updates, pH
  arithmetic only at reaction sites, thermal rows read
  once at cache build. No frame-time measurement
  (Xvfb render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

### 11.5 Totals after v0.11

80 new elements (72 through v0.10 + 8) and 280 new
reactions (230 + 50). Known limits from §7.5 otherwise
stand.

## Round 12 — 8 new elements, 53 reactions, pH weak-acid end (v0.12)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v12.md](sandbox://workspace/tpt-realistic/REALISM-elements-v12.md).

### 12.1 New elements (8, IDs 276–283) and reactions (53)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 276 | BORC — boric acid | powder | pKa 9.24, saturated pH 5.1, decomposes 444 K |
| 277 | HFAC — hydrofluoric acid | liquid | pKa 3.17, etches glass/sand, azeotrope bp 385 K |
| 278 | THIO — sodium thiosulfate | powder | fixer/dechlorinator, iodine titration, decomposes 573 K |
| 279 | MNDX — manganese dioxide | powder | peroxide catalyst (unconsumed), Cl2 prep, thermite to MANG |
| 280 | CACA — calcium carbide | powder | water -> acetylene GAS + CALH, exothermic |
| 281 | N2OX — nitrous oxide | gas | inert cold, decomposes >873 K to O2, burns Mg/fuels hot |
| 282 | INDI — indium | solid metal | mp 430 K, gates below melt, ITO metal |
| 283 | PENT — pentane | liquid | bp 309 K, flammable solvent, dissolves wax |

53 reactions, each element with 6–7 interactions, all
temperature gates verified reachable (v0.7 dead-gate
rule; INDI's 350–380 K gates sit under its low 430 K
melt; PENT has no auto-ignition branch — it boils at
309 K first, ACET precedent; MNDX thermite gate on
the ITH side accepting solid or molten LAVA(ALUM)).
Deliberate non-reactions: BORC + SODA (boric acid is
weaker than carbonic acid), cold N2OX with anything
(kinetically inert), PENT + WATR (immiscible).

### 12.2 pH model: weak-acid end (system deepened)

`DefaultPH(HFAC) = 3.2` and `DefaultPH(BORC) = 5.1`
extend the acid side past vinegar ACOH (2.4); BORC
dissolving becomes an ACID parcel with stored pH 5.1,
so pH-scaled dissolving runs at ~1e-4 of strong-acid
rate, while HFAC's etching ignores its weak pH —
both real lessons. Thermal table gained the 8 v0.12
rows. Reaction-site arithmetic only, no per-frame cost.

### 12.3 Build + headless tests (v0.12)

- **Build:** Meson 1.3.2, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **515/515, exit 0,
  11m39s, binary 14 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: BORC 276 … PENT 283.
- **New-elements scene** (`run-v12-new/`, Xvfb): frame
  1200, "done", no crash; totals 22805 → 14271 (600)
  → 14024 (1200); all 8 present at frame 1; by 1200
  SALT 2210, ASH 1250, CO2 412, CALH 185, GYPS 175.
  Screenshot `screenshot-v12-600.png`. Caveats: PENT
  0 by frame 300 (boiled/reacted), MANG 0 at every
  snapshot (thermite aluminium melts and flows away).
- **Micro scene** (`run-v12-micro/`): MNDX catalyst
  constant at 597 while HPOX 351→24, O2 3→239;
  CACA hydrolysis CALH 5→212 by frame 60; THIO+IODN
  SALT 8→126; HFAC+GLAS both fell (etching); BORC
  dissolved with only transient ACID. N2OX at a 900 K
  thermostat barely decomposed (gas cools below the
  873 K gate between callback and update); at 2000 K
  (`run-v12-micro2/`) N2OX 597→1, O2 4→806.
- **Efficiency:** 8 neighbour-scan updates, pH
  arithmetic only at reaction sites, thermal rows read
  once at cache build. No frame-time measurement
  (Xvfb render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

### 12.4 Totals after v0.12

88 new elements (80 through v0.11 + 8) and 333 new
reactions (280 + 53). Known limits from §7.5 otherwise
stand.

## Round 13 — 8 new elements, 57 reactions, carbonate cycle + pH weak-base end (v0.13)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v13.md](sandbox://workspace/tpt-realistic/REALISM-elements-v13.md).

### 13.1 New elements (8, IDs 284–291) and reactions (57)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 284 | SODC — sodium carbonate | powder | washing soda, 1% solution pH 11.6, causticising |
| 285 | BLEA — bleach | liquid | NaOCl, Cl2 with acid, chloramine with ammonia |
| 286 | FORA — formic acid | liquid | pKa 3.75, reducing acid, H2SO4 dehydrates to CO |
| 287 | KCLO — potassium chlorate | powder | decomposes 629 K to O2, MnO2 catalysis at 500 K |
| 288 | PALL — palladium | solid metal | catalyst (HPOX, CMON), dissolves in HNO3, S-poisoned |
| 289 | BENZ — benzene | liquid | bp 353 K, nitration/bromination, resists PERM |
| 290 | ZIRC — zirconium | solid metal | cladding, HF exception, steam -> H2 hot |
| 291 | PRPE — propene | gas | alkene, decolourises bromine, auto-ignition 728 K |

57 reactions, each element with 7–8 interactions, all
temperature gates verified reachable (v0.7 dead-gate
rule; BENZ sulfonation gate 330 K under its 353 K
boil, no auto-ignition branch — ACET/PENT precedent;
KCLO flash-powder gate 700 K on the ITH side
accepting solid or molten LAVA(ALUM)). Deliberate
non-reactions: BLEA + BASE (alkali stabilises
bleach), BENZ + PERM (classic distinguishing test),
PALL/ZIRC in dilute acid (noble / protective film).

### 13.2 Carbonate cycle + pH weak-base end (system deepened)

`DefaultPH(SODC) = 11.6` is the weakest base parcel
in the model (below CALH 12.4 and BASE 13.0),
mirroring BORC (5.1) at the weak-acid end in v0.12;
SODC dissolving stamps pH 11.6 into the BASE parcel
it becomes. `DefaultPH(BLEA) = 12.0` and
`DefaultPH(FORA) = 2.2` recorded alongside. The
carbonate cycle closes: SODA heated now decomposes
to real SODC + CO2 (SODA.cpp, was a SALT proxy),
SODC + CO2 carbonates back to 2 SODA (1/200), and
SODC + CALH causticises to CALC + BASE pH 13.0,
linking to the lime cycle. The cycle is not free:
heat one way, CO2 the other. Thermal table gained
the 8 v0.13 rows. Reaction-site arithmetic only, no
per-frame cost.

### 13.3 Build + headless tests (v0.13)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **523/523, exit 0,
  11m39s, binary 15 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: SODC 284 … PRPE 291.
- **New-elements scene** (`run-v13-new/`, Xvfb):
  frame 1200, "done", no crash; totals 23350 →
  18203 (600) → 17791 (1200); all 8 present at
  frame 1; by 1200 SALT 3642, CO2 2465, BASE 443,
  SODA 233, GAS 785. Screenshot
  `screenshot-v13-600.png`. Caveats: FORA 0 by
  frame 600 (reacted/boiled), OIL only 9 (BENZ
  substitution loses to boiling/mixing here; PRPE +
  BROM → OIL verified in micro), PALL nearly
  unchanged (catalyst + slow branches), CMON patch
  lost contact.
- **Micro scene** (`run-v13-micro/`): SODA 597 → 142
  heated, SODC in SODA region 132 → 400; BASE
  0 → 660 (pH 11.6 stamp); BLEA + ACID CHLO 2 → 244;
  KCLO 597 → 146 at 550 K, MNDX constant 354,
  O2 0 → 152; PALL constant 597, HPOX 354 → 244;
  FORA + HSO4 CMON 1 → 352; PRPE + BROM OIL
  transient 110 at frame 60. Frame 300, "done".
- **Efficiency:** 8 neighbour-scan updates, pH
  arithmetic only at reaction sites, thermal rows
  read once at cache build. No frame-time
  measurement (Xvfb render-bound); no speedup or
  slowdown claimed. See EFFICIENCY.md.

### 13.4 Totals after v0.13

96 new elements (88 through v0.12 + 8) and 390 new
reactions (333 + 57). Known limits from §7.5
otherwise stand.

## Round 14 — 8 new elements, 58 reactions, precipitation tests + sulfur cycle closes (v0.14)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v14.md](sandbox://workspace/tpt-realistic/REALISM-elements-v14.md).

### 14.1 New elements (8, IDs 292–299) and reactions (58)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 292 | SO3 — sulfur trioxide | gas | Contact-process intermediate, hydrates violently to HSO4, decomposes >1100 K |
| 293 | PYRT — pyrite | powder | FeS2 fool's gold, roasts to FERO + SO2, acid mine drainage |
| 294 | GALN — galena | powder | PbS lead ore, roasts to PBOX, iron precipitates LEAD hot |
| 295 | FESU — iron(II) sulfide | powder | FeS, laboratory H2S preparation with dilute acid |
| 296 | AGNO — silver nitrate | powder | chloride test precipitate, displacement, Tollens' mirror |
| 297 | BACL — barium chloride | powder | sulfate test precipitate, strips sulfate from gypsum |
| 298 | TOLU — toluene | liquid | bp 384 K, PERM oxidises side chain (unlike BENZ) |
| 299 | CERI — cerium | solid metal | mp 1068 K, pyrophoric flint metal, H2 from water/acid |

58 reactions (56 in the new elements, 7 each, + 2
SO2 integration), all temperature gates verified
reachable (v0.7 dead-gate rule; TOLU gates 330/340 K
under its 384 K boil, no auto-ignition branch;
CERI gates 400–600 K under its 1068 K melt; GALN +
IRON and AGNO displacement accept molten LAVA forms).
Deliberate non-reactions: PYRT in cold dilute acid
(unlike FESU), BACL + CALC, TOLU + WATR.

### 14.2 Precipitation tests + sulfur cycle (system deepened)

Insoluble products become ASH (precipitate proxy)
while soluble salts stay SALT: AGNO + chloride and
BACL + sulfate are the classic qualitative-analysis
tests, and BACL strips sulfate even from sparingly
soluble GYPS (Ksp ordering). The sulfur cycle
closes: sulfide ores roast to SO2, SO2 oxidises to
SO3 over PTNM above 723 K on either side (Contact
process, catalyst unconsumed) or with OZON, SO3 hydrates to HSO4, and
SO3 decomposes back above 1100 K — the equilibrium
that sets the real process temperature.
`DefaultPH(SO3) = 0.0` recorded; AGNO/BACL are
neutral salts. Thermal table gained the 8 v0.14
rows. Reaction-site arithmetic only, no per-frame
cost.

### 14.3 Build + headless tests (v0.14)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **exit 0, binary
  15 MB** (first attempt stopped on a comment-format
  error in the new files; after the fix the resumed
  build completed 165/165 remaining steps in 4m39s).
  Runtime IDs from `build/src/ElementNumbers.h`:
  SO3 292 … CERI 299.
- **New-elements scene** (`run-v14-new/`, Xvfb):
  frame 1200, "done", no crash; totals 24121 →
  19080 (600) → 18741 (1200); all 8 present at
  frame 1; by 1200 SALT 3511, ASH 1622, SO2 891,
  FERO 669, H2S 311. Screenshot
  `screenshot-v14-600.png`. Caveats: AGNO nearly
  exhausted (2430 → 12, precipitation/displacement
  consume it), OIL 89 at frame 300 but 0 by 1200.
- **Micro scene** (`run-v14-micro/`): ASH 5 → 571
  (precipitation), FESU + ACID H2S 2 → 110, PYRT
  roast FERO 0 → 69, PTNM exactly constant at 354,
  GALN + IRON BMTL 0 → 16 (LEAD product is molten
  LAVA(LEAD) at 1000 K, not counted), SO3 hydration
  HSO4 already 357 at frame 1. Frame 300, "done".
  Micro2: SO3 decomposition at 1300 K
  SO3 597 → 31, O2 0 → 490; enclosed Contact-process
  scene (`run-v14-micro3/`) SO3 0 → 219 by frame 300,
  PTNM unconsumed (gate reads either side above
  723 K — a cold catalyst block quenches adjacent
  gas below the gate).
- **Efficiency:** 8 neighbour-scan updates, spawn
  tries at most 4 cells on SO3 decomposition events,
  thermal rows read once at cache build. No
  frame-time measurement (Xvfb render-bound); no
  speedup or slowdown claimed. See EFFICIENCY.md.

### 14.4 Totals after v0.14

104 new elements (96 through v0.13 + 8) and 448 new
reactions (390 + 58). Known limits from §7.5
otherwise stand.

## Round 15 — 8 new elements, 58 reactions, extractive metallurgy (v0.15)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v15.md](sandbox://workspace/tpt-realistic/REALISM-elements-v15.md).

### 15.1 New elements (8, IDs 300–307) and reactions (58)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 300 | BAUX — bauxite | powder | aluminium ore, Bayer alkali refining to ALOX, calcines >800 K |
| 301 | HEMA — hematite | powder | Fe2O3 iron ore, blast furnace / thermite / H2 reduction |
| 302 | MAGT — magnetite | powder | Fe3O4, oxidises to HEMA hot, same reductions |
| 303 | SPHA — sphalerite | powder | ZnS zinc ore, roasts to ZNOX + SO2, slow in acid |
| 304 | CASS — cassiterite | powder | SnO2 tin ore, smelts to TIN, resists cold acid |
| 305 | MALA — malachite | powder | green copper carbonate, effervesces in acid, calcines 523 K |
| 306 | CHAL — chalcopyrite | powder | CuFeS2 main copper ore, oxidative leaching only |
| 307 | RUTI — rutile | powder | TiO2 titanium ore, inert except Mg/Al/C/HF hot |

58 reactions (56 in the new elements, 7 each, + 2
SAND integration), all temperature gates verified
reachable (v0.7 dead-gate rule; all 8 ores are ITH
powders, ALUM/MAGN neighbours accepted solid or
molten LAVA(ctype) at 900–1000 K gates, SAND
carbothermal gate 1700 K below its 1973 K glass
melt). Deliberate non-reactions: BAUX + COAL
(refine first), SPHA + IRON (reactivity series),
CASS/RUTI + cold acid, CHAL + cold dilute acid.

### 15.2 Extractive metallurgy (system deepened)

The ore front-end now feeds the oxide -> metal
chains of earlier rounds, with a reactivity ladder
across ore classes: carbonate MALA reacts cold,
sulfides SPHA/CHAL need roasting or oxidative
leaching (roast SO2 feeds the v0.14 Contact
process), oxide ores HEMA/MAGT/CASS reduce
directly (CMON blast furnace, H2 green-steel
reduction, ALUM thermite), BAUX must be
alkali-refined to ALOX first, and RUTI is the inert
end member. MAGT oxidises to HEMA above 800 K
(one-way inter-ore step). SAND joins as the silicon
ore: carbothermal above 1700 K and magnesiothermic
above 900 K, both to SLCN. Ores are neutral, so no
pH change; thermal table gained the 8 v0.15 rows.
Reaction-site arithmetic only, no per-frame cost
beyond neighbour scans.

### 15.3 Build + headless tests (v0.15)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **539/539, exit 0,
  11m55s, binary 15 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: BAUX 300 … RUTI 307.
- **New-elements scene** (`run-v15-new/`, Xvfb):
  frame 1200, "done", no crash; totals 23619 →
  20488 (600) → 20352 (1200); all 8 present at
  frame 1; by 1200 ALOX 859, CUOX 1108, SALT 1155,
  SO2 638, ZNOX 446. Screenshot
  `screenshot-v15-600.png`. Caveats: MIRON 0
  (freezes to IRON below 1811 K, verified in
  micro2), ASH/CNCR 0 here (contact/calcination
  competition, verified in micro/micro2).
- **Micro scenes** (`run-v15-micro/`,
  `run-v15-micro2/`): thermite ASH 0 → 18; MAGT
  oxidation HEMA net 379 → 456; SPHA roast
  ZNOX 0 → 107; MALA + HSO4 CUSO 2 → 31; CASS
  smelting LAVA(molten TIN) 0 → 15; RUTI + MAGN
  TITN 0 → 17; BAUX + BASE 543 → 79; SAND → SLCN
  0 → 20; BAUX + CAO CNCR 0 → 10; HEMA + CMON
  IRON 0 → 38; CHAL roast CUOX 0 → 787; MALA
  calcination 683 → 4. Frame 300, "done".
- **Efficiency:** 8 neighbour-scan updates plus one
  in SAND, calcination spawn tries at most 4 cells
  on an event, thermal rows read once at cache
  build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

### 15.4 Totals after v0.15

112 new elements (104 through v0.14 + 8) and 506 new
reactions (448 + 58). Known limits from §7.5
otherwise stand.

## Round 16 — 8 new elements, 64 reactions, alloying + selective corrosion (v0.16)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v16.md](sandbox://workspace/tpt-realistic/REALISM-elements-v16.md).

### 16.1 New elements (8, IDs 308–315) and reactions (64)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 308 | BRON — bronze | solid alloy | Cu-Sn, melts ~950 °C, green MALA patina in brine |
| 309 | SOLD — solder | solid alloy | Sn-Pb eutectic, melts 183 °C, oxide dross |
| 310 | STEL — steel | solid alloy | Fe-C, carburised from IRON, decarburises in hot CO2 |
| 311 | NICH — nichrome | solid alloy | Ni-Cr heating alloy, passivated, sulfur weakness |
| 312 | INVR — invar | solid alloy | Fe-Ni low expansion, rusts 5x slower than STEL |
| 313 | DURL — duralumin | solid alloy | Al-Cu aircraft alloy, pits in brine |
| 314 | MONL — monel | solid alloy | Ni-Cu seawater alloy, ignores brine |
| 315 | PEWT — pewter | solid alloy | Sn-Sb, melts ~230 °C, Sb suppresses tin pest |

64 reactions (56 in the new elements, 7 each, + 8
alloying branches in COPR/TIN/IRON/NICK/ALUM/ANTM),
all temperature gates verified reachable (v0.7
dead-gate rule; alloy hot gates below each melt,
formation gates below the scanning parent's melt,
molten partners accepted as LAVA(ctype)).
Deliberate non-reactions: BRON in dilute acid,
STEL/DURL in concentrated HNO3 (passivation), NICH
in HNO3/BRIN/hot air below 1200 K, MONL in brine.

### 16.2 Alloying + selective corrosion (system deepened)

The chain now runs ore -> oxide -> metal -> alloy:
each alloy forms only where its parent metals meet
hot (steel by carburising, IRON + CMON/COAL, and it
can decarburise back in hot CO2). Alloy identity
then shows in one shared environment: in BRIN, STEL
rusts at 1/100, INVR at 1/500, DURL pits at 1/100,
PEWT crusts at 1/500, BRON grows MALA patina at
1/500 (closing a downhill bronze -> malachite ->
copper loop), and MONL does nothing. Passivation
and sulfidation separate the nickel alloys. Alloys
are neutral, so no pH change; thermal table gained
the 8 v0.16 rows. Reaction-site arithmetic only, no
per-frame cost beyond neighbour scans.

### 16.3 Build + headless tests (v0.16)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **547/547, exit 0,
  12m20s, binary 15 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: BRON 308 … PEWT 315.
- **New-elements scene** (`run-v16-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28502 →
  26423 (600) → 26221 (1200); all 8 present at
  frame 1; by 1200 SALT 927, ASH 307, CUOX 86,
  FERO 79, PBOX 57, MALA 2. Screenshot
  `screenshot-v16-600.png`. Caveats: RUST only 1
  (contact-limited here; BRIN contrast in micro2),
  CUSO 0 (no HSO4 partner in scene).
- **Micro scenes** (`run-v16-micro/` … `micro3/`):
  formation BRON net +37, NICH 0 → 50, INVR 0 → 58,
  MONL net +50, SOLD 0 → 40 solid at 453 K, PEWT
  0 → 60 after quench, STEL carburising net +6 with
  decarburisation CMON 0 → 23; BRIN contrast DURL
  846 → 793 pitting vs MONL exactly 847 unchanged,
  BRON patina MALA 0 → 1. "done", no crash.
- **Efficiency:** 8 neighbour-scan updates plus
  alloying branches in 6 existing scans (IRON gains
  one extra scan loop), thermal rows read once at
  cache build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

### 16.4 Totals after v0.16

120 new elements (112 through v0.15 + 8) and 570 new
reactions (506 + 64). Known limits from §7.5
otherwise stand.

## Round 17 — 8 new elements, 59 reactions, ceramics + refractories (v0.17)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v17.md](sandbox://workspace/tpt-realistic/REALISM-elements-v17.md).

### 17.1 New elements (8, IDs 316–323) and reactions (59)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 316 | KAOL — kaolin clay | powder | porcelain clay, fires >1400 K, fluxed 1200 K |
| 317 | FELS — feldspar | powder | ceramic flux, melts ~1150 °C, weathers to KAOL |
| 318 | PORC — porcelain | solid ceramic | inert to acid/brine, thermal-shock cracks |
| 319 | ZROC — zirconia | solid refractory | melts 2715 °C, k ~2 thermal barrier |
| 320 | SICB — silicon carbide | solid refractory | k ~120, oxidises to SAND scale, Acheson-made |
| 321 | BNIT — boron nitride | solid ceramic | white graphite, steam-hydrolyses to BORC+AMMO |
| 322 | GRPH — graphite | solid conductor | electrode/reductant, burns hot, inert cold |
| 323 | ZEOL — zeolite | powder | molecular sieve, softens brine, strips AMMO/H2S |

59 reactions (56 in the new elements, 7 each, + 3
integration in SAND/BORX/COAL; ZIRC oxidation product
upgraded ASH -> ZROC, not counted), all temperature
gates verified reachable (v0.7 dead-gate rule; ITH
powders/refractories, PORC/ZROC gates below their
melts, molten ALUM accepted as LAVA(ctype), BORX
formation gate below its melt and vitrification
check). Deliberate non-reactions: ceramics in cold
ACID/BRIN, ZEOL in BASE/WATR, GRPH in cold acid/alkali.

### 17.2 Ceramics, refractories, weathering (system deepened)

The chain now runs ore -> oxide -> metal -> alloy ->
ceramic/refractory. FELS flux drops KAOL firing from
1400 K to 1200 K and fluxes glass batches; FELS
weathers back to KAOL at 1/500 (where clay comes
from); KAOL/FELS + BASE becomes ZEOL, whose ion
exchange softens BRIN to WATR and strips AMMO/H2S as
a consumable. Refractories separate by specific
attackers only (HF, steam hydrolysis, oxidation
scale, hot alkali/slag), PORC adds thermal-shock
failure, and GRPH is the conducting exception.
Ceramics are neutral, so no pH change; thermal table
gained the 8 v0.17 rows. Reaction-site arithmetic
only, no per-frame cost beyond neighbour scans.

### 17.3 Build + headless tests (v0.17)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt`, `ninja -C build -j1 powder`:
  **556/556, exit 0, 12m25s, binary 54 MB** (static
  prebuilt bundle because the VM lacked system
  lua5.2/libcurl dev packages; see
  REALISM-elements-v17.md). Runtime IDs from
  `build/src/ElementNumbers.h`: KAOL 316 … ZEOL 323.
- **New-elements scene** (`run-v17-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28496 ->
  22097 (600) -> 21927 (1200); all 8 present at
  frame 1; by 1200 SALT 1280, BGLA 201, PORC net
  2722 -> 2923, ZEOL 2726 -> 833. Screenshot
  `screenshot-v17-600.png`. Caveats: BORC 0
  (hydrolysis product reacts onward), MGLS 1,
  CNCR 8 (contact-limited here).
- **Micro scene** (`run-v17-micro/`): PORC
  683 -> 1199 (firing), ZROC 0 -> 24, BNIT 0 -> 30,
  GRPH 208 -> 544, BGLA 0 -> 49, ZEOL 1366 -> 489
  with SALT 0 -> 156, CMON 0 -> 22. Frame 300,
  "done", no crash.
- **Efficiency:** 8 neighbour-scan updates plus
  branches in SAND/BORX scans and one temperature
  check in COAL, thermal rows read once at cache
  build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

### 17.4 Totals after v0.17

128 new elements (120 through v0.16 + 8) and 629 new
reactions (570 + 59). Known limits from §7.5
otherwise stand.

## Round 18 — 8 new elements, 63 reactions, polymers + elastomers (v0.18)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v18.md](sandbox://workspace/tpt-realistic/REALISM-elements-v18.md).

### 18.1 New elements (8, IDs 324–331) and reactions (63)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 324 | POLY — polyethylene | solid polymer | inert to acid/alkali, pyrolyses >650 K, ozone 1/500 |
| 325 | PPRO — polypropylene | solid polymer | tertiary C-H: ozone 1/200, hot-solvent soluble |
| 326 | PVCL — PVC | solid polymer | dehydrochlorinates >500 K venting ACID, self-extinguishing |
| 327 | PLST — polystyrene | solid polymer | acetone collapses it 1/20, depolymerises >650 K |
| 328 | NYLN — nylon | solid polyamide | amide hydrolysis acid-fast, alkali-slow |
| 329 | RUBR — natural rubber | solid elastomer | vulcanises with hot SULF, ozonolysis 1/20 |
| 330 | TEFL — PTFE | solid fluoropolymer | inert except alkali metals / molten alkali / >800 K |
| 331 | PETE — PET polyester | solid polyester | ester hydrolysis alkali-fast, methanolysis recycling |

63 reactions (56 in the new elements, 7 each, + 7
integration in ETHN/PRPE/BENZ/AMMO/TOLU), all
temperature gates verified reachable (v0.7 dead-gate
rule; all 8 are ITH solids with softening not
modelled, steam hydrolysis uses WTRV, PETE+MTOH
ungated because MTOH boils at 338 K, molten ALUM
accepted as LAVA(ctype)). PLST not PSTE (original
paste). Deliberate non-reactions: polyolefins in
cold acid/alkali, TEFL in almost everything.

### 18.2 Polymers, ageing ladder, hydrolysis (system deepened)

Ozone ageing is a structural rate ladder: RUBR 1/20,
PPRO 1/200, POLY 1/500, TEFL never. Condensation
polymers hydrolyse with opposite pH preference
(NYLN acid-fast, PETE alkali-fast) while polyolefins
ignore acid/alkali; PETE returns GLYC and
methanolyses (recycling). Fire identity: PVCL vents
ACID and is CAO-scrubbed, PLST/RUBR sooty, NYLN
vents NO2, TEFL does not burn. Formation from
earlier monomers: ETHN/PRPE over TITN catalyst
(Ziegler–Natta, unconsumed), RUBR vulcanisation.
Neutral parcels, no pH change; thermal table gained
the 8 v0.18 rows. Reaction-site arithmetic only.

### 18.3 Build + headless tests (v0.18)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt` (v0.17 workaround reused:
  PYTHONPATH user site-packages, PKG_CONFIG_PATH
  local Lua 5.2 entry), `ninja -C build -j1 powder`:
  **564/564, exit 0, 12m55s, binary 54 MB**.
  Runtime IDs from `build/src/ElementNumbers.h`:
  POLY 324 … PETE 331.
- **New-elements scene** (`run-v18-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28500 ->
  9119 (600) -> 6999 (1200); all 8 present at frame
  1. Caveat: hot O2 rows ignite via generic
  Flammable path and fire spreads, burning out
  POLY/PPRO/PLST/RUBR by frame 300; survival
  ordering TEFL 2722 -> 2355, PETE -> 125, PVCL
  839 at frame 300. Screenshot
  `screenshot-v18-600.png`.
- **Micro scene** (`run-v18-micro/`): POLY net
  682 -> 713, PPRO 2 -> 27, TEFL 683 -> 739, BENZ
  683 -> 30 (PLST chain), TOLU 683 -> 1 (PETE
  chain, GLYC 0 -> 8), RUBR 1363 -> 626 vs POLY
  growth in same ozone layout. Frame 300, "done".
- **Efficiency:** 8 neighbour-scan updates plus
  branches in 5 existing scans, thermal rows read
  once at cache build. No frame-time measurement
  (Xvfb render-bound); no speedup or slowdown
  claimed. See EFFICIENCY.md.

### 18.4 Totals after v0.18

136 new elements (128 through v0.17 + 8) and 692 new
reactions (629 + 63). Known limits from §7.5
otherwise stand; polymer softening/melting is not
modelled (ITH solids, decomposition gates instead).

## Round 19 — 8 new elements, 60 reactions, natural polymers + fibre identity (v0.19)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v19.md](sandbox://workspace/tpt-realistic/REALISM-elements-v19.md).

### 19.1 New elements (8, IDs 332–339) and reactions (60)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 332 | CELL — cellulose pulp | powder | kraft-pulped from SAWD, hydrolyses to GLUC, bleaches to PAPR |
| 333 | PAPR — paper | solid sheet | ignites ~233 °C, soaks back to CELL, yellows in OZON |
| 334 | COTT — cotton | solid fibre | alkali-proof (mercerisation), acid-tendered, bleach-damaged |
| 335 | WOOL — wool | solid fibre | keratin: dissolves in BASE/BLEA, resists ACID, burns to SO2 |
| 336 | SILK — silk | solid fibre | fibroin: hot-alkali and acid both dissolve it, yellows |
| 337 | LETH — leather | solid | tanned collagen: wet rot, acid red rot, ozone cracking |
| 338 | STAR — starch | powder | gelatinises to PSTE, hydrolyses to GLUC, refuses YEST raw |
| 339 | FATT — fat/oil | liquid | triglycerides: saponifies to SOAP+GLYC, rancid in OZON |

60 reactions (57 in the new elements, CELL 8 and
7 each for the rest, + 3 integration in SAWD/GLUC/
OIL), all temperature gates verified reachable
(v0.7 dead-gate rule; natural polymers are ITH,
FATT gates below its 620 K decomposition, STAR+
WATR 340 K under the 373 K boil, FATT+ETOH and
OIL+GLYC ungated because ETOH/OIL boil low).
Deliberate non-reactions: COTT in BASE, WOOL in
cold ACID, STAR with YEST, FATT in WATR; cotton
nitration not modelled (GLYC precedent).

### 19.2 Natural polymers, fibre identity, saponification (system deepened)

The chain extends past synthetic polymers to the
natural polymers they imitate. Fibre identity is
the classic textile test as a rate table: BASE
dissolves WOOL 1/50, SILK 1/200 hot, COTT never;
ACID inverts the order (COTT 1/50, SILK 1/200,
WOOL resists); BLEA destroys WOOL at 1/20.
Proteins pyrolyse venting AMMO and WOOL burns to
SO2 (keratin sulfur) where SILK/LETH give NO2.
The cellulose loop closes: SAWD -> CELL -> PAPR
-> CELL (re-sheeting spends BLEA), and CELL/
PAPR/COTT/STAR hydrolyse to GLUC, while STAR
gelatinises to PSTE and refuses raw fermentation.
FATT mirrors PETE's ester chemistry at kitchen
temperature: saponification to SOAP+GLYC, steam
fat-splitting, biodiesel transesterification,
ozone rancidity. Neutral parcels, no pH change;
thermal table gained the 8 v0.19 rows.
Reaction-site arithmetic only.

### 19.3 Build + headless tests (v0.19)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt` (v0.17 workaround reused:
  `PATH`/`PYTHONPATH` to the user site-packages for
  meson/ninja, `PKG_CONFIG_PATH=/tmp/luapc` — the
  Lua 5.2 pkg-config entry had been cleared from
  /tmp and was recreated pointing at the tpt-libs
  prebuilt bundle; the VM still lacks system
  lua5.2/libcurl dev packages), `ninja -C build -j1
  powder`: **572/572, exit 0, 13m41s, binary
  54 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: CELL 332, PAPR 333,
  COTT 334, WOOL 335, SILK 336, LETH 337, STAR 338,
  FATT 339.
- **New-elements scene** (`run-v19-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28489 ->
  22427 (300) -> 16200 (600) -> 12650 (1200); all 8
  present at frame 1 (2723-2735 each). Caveat: hot
  O2 rows ignite through the generic Flammable
  path and fire spreads (FIRE 1368 at frame 300),
  so CELL/STAR/FATT fall fastest; the survival
  ordering is itself the result: LETH 2729 -> 1178
  and SILK 2725 -> 1138 persist (slow rot/alkali),
  PAPR 2727 -> 27 (soaking + acid + fire), SOAP
  0 -> 558 with GLYC 0 -> 346 (saponification),
  PSTE 0 -> 90 (gelatinisation), SALT 975, SOOT
  279. Screenshot `screenshot-v19-600.png`.
- **Micro scene** (`run-v19-micro/`, Xvfb, frame
  300, "done"): PAPR net 684 -> 704 (CELL+BLEA
  formation outpaces soaking), SAWD 682 -> 457
  (kraft pulping; CELL net falls 682 -> 166 as
  bleaching consumes it), STAR 1366 -> 218 with
  PSTE 0 -> 93 (gelatinisation; GLUC+PLNT
  formation partly offsets), SOAP 0 -> 14
  (saponification, contact-limited), FATT
  677 -> 519, COTT 1364 -> 1201 vs WOOL
  1364 -> 1172 across the BASE/ACID contrast rows,
  SALT 0 -> 392. Caveat: total grows 10682 ->
  15292 because PLNT grows in the GLUC block.
- **Efficiency:** 8 neighbour-scan updates, one
  new scan in OIL, a new update in SAWD, one
  branch in GLUC, thermal rows read once at cache
  build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

### 19.4 Totals after v0.19

144 new elements (136 through v0.18 + 8) and 752
new reactions (692 + 60). Known limits from §7.5
otherwise stand; natural-polymer softening is
not modelled (ITH, decomposition gates instead).

## Round 20 — 8 new elements, 68 reactions, pigments + dyes + litmus (v0.20)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v20.md](sandbox://workspace/tpt-realistic/REALISM-elements-v20.md).

### 20.1 New elements (8, IDs 340–347) and reactions (68)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 340 | OCHR — yellow ochre | powder | goethite earth, calcines to red HEMA, permanent |
| 341 | ULTR — ultramarine | powder | alkali-fast fresco blue, acid vents H2S |
| 342 | AZUR — azurite | powder | copper carbonate, acid fizz, damp -> MALA |
| 343 | VERM — vermilion | powder | HgS, roasts back to MERC, cold-acid insoluble |
| 344 | TIOX — titanium white | powder | near-inert TiO2, anneals to RUTI, photocatalytic |
| 345 | MADR — madder dye | powder | alizarin, dyes WOOL >> COTT, bleach-fugitive |
| 346 | LITM — blue litmus | powder | acid flips it red, alkali leaves it blue |
| 347 | LITR — red litmus | powder | alkali flips it blue, acid leaves it red |

68 reactions (62 in the new elements, OCHR/ULTR 7
each and 8 each for the rest, + 6 integration in
HEMA/KAOL/COPR/SULF/ETOH/SODC; TITN oxidation
product upgraded ASH -> TIOX, not counted), all
temperature gates verified reachable (v0.7 dead-gate
rule; ITH powders, molten ALUM/MAGN accepted as
LAVA(ctype), low-boiling partners HFAC/BLEA/FATT/
ETOH/PLNT ungated). Deliberate non-reactions:
mineral pigments in alkali/bleach/ozone, ULTR in
alkali, VERM in cold acid, LITM in alkali and LITR
in acid; vermilion light-darkening not modelled.

### 20.2 Colour chemistry: permanence ladder, pH indication (system deepened)

The chain reaches colour. Pigment permanence is a
structural ladder: OCHR/TIOX ignore alkali, bleach,
ozone and water; ULTR is alkali-fast but acid
collapses its sulfide cage venting H2S (even
vinegar); AZUR fizzes CO2 in every acid and damp
alters it to green MALA; VERM ignores cold acid
but roasts back to MERC — pigment and ore in one;
MADR fades in bleach/ozone where mineral reds
persist, dyes WOOL five times faster than COTT,
and lakes with ALUM. Yellow OCHR calcines to red
HEMA (HEMA weathers back at 1/500); TIOX anneals
to RUTI and photocatalytically decomposes OZON
unconsumed. The pH parcel system becomes visible:
LITM/LITR are a reversible indicator pair whose
rate table is the transition (strong acid/alkali
1/10, weak ACOH/CITR/CALH/SODC/AMMO slower), the
wrong side does nothing, and bleach destroys the
chromophore instead of flipping it. Neutral
parcels, no pH change; thermal table gained the 8
v0.20 rows. Reaction-site arithmetic only.

### 20.3 Build + headless tests (v0.20)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt` (v0.17 workaround reused:
  `PATH`/`PYTHONPATH` user site-packages,
  `PKG_CONFIG_PATH=/tmp/luapc`), `ninja -C build
  -j1 powder`: **580/580, exit 0, 13m09s, binary
  54 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: OCHR 340 … LITR 347.
- **New-elements scene** (`run-v20-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28489 ->
  23372 (600) -> 22668 (1200); all 8 present at
  frame 1. Permanence ordering: VERM 2730 -> 2566,
  TIOX -> 2433 (RUTI 75), AZUR -> 2141 (CO2 519),
  ULTR -> 1520 (H2S 210 by frame 1), OCHR -> 1695
  (HEMA 275 calcination; MIRON 0, CMON escapes),
  MADR -> 1042, LITM -> 1667 / LITR -> 1790
  flipping both ways. Screenshot
  `screenshot-v20-600.png`. Caveat: powders fall
  and rows mix.
- **Micro scene** (`run-v20-micro/`): OCHR 0 -> 29
  (weathering), AZUR 0 -> 3 (patina), VERM 0 -> 37
  (dry process), TIOX 0 -> 36 (TITN oxidation),
  LITM 5 -> 120 (flip + fermentation), ULTR net
  1359 -> 857 (acid destruction outpaces furnace
  formation). Frame 300, "done", no crash.
- **Efficiency:** 8 neighbour-scan updates plus
  one branch each in six existing scans, thermal
  rows read once at cache build. No frame-time
  measurement (Xvfb render-bound); no speedup or
  slowdown claimed. See EFFICIENCY.md.

### 20.4 Totals after v0.20

152 new elements (144 through v0.19 + 8) and 820
new reactions (752 + 68). Known limits from §7.5
otherwise stand; pigment/dye melting is not
modelled (ITH powders, decomposition gates
instead), and indicator parcels are spent 1:1
where a real drop would consume negligible acid.

## Round 21 — 8 new elements, 69 reactions, photography + photochemistry (v0.21)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v21.md](sandbox://workspace/tpt-realistic/REALISM-elements-v21.md).

### 21.1 New elements (8, IDs 348–355) and reactions (69)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 348 | AGCL — silver chloride | powder | photolyses in daylight, fixer/ammonia-soluble, water/acid-insoluble |
| 349 | AGBR — silver bromide | powder | film emulsion salt, most light-sensitive, ammonia barely touches it |
| 350 | AGIO — silver iodide | powder | least soluble/sensitive, fixer crawls, ammonia does nothing |
| 351 | PRUS — Prussian blue | powder | cyanotype pigment, acid/light-fast, alkali destroys it |
| 352 | PDIC — potassium dichromate | powder | Cr(VI) oxidiser, breathalyser, gum-print hardener |
| 353 | HQON — hydroquinone | powder | photographic developer, reduces silver halides to metal |
| 354 | GELT — gelatin | powder | collagen binder, swells to GEL, coats emulsion into FILM |
| 355 | FILM — photographic film | solid | daylight fogs it, HQON develops, THIO fixes to PETE base |

69 reactions (62 in the new elements, AGIO/HQON 7
each and 8 each for the rest, + 7 integration in
SILV/BROM/IODN/CHRM/BENZ/LETH×2; AGNO chloride
precipitate upgraded ASH -> AGCL, not counted), all
temperature gates verified reachable (v0.7 dead-gate
rule; ITH powders/solid, molten ZINC/COPR/SILV
accepted as LAVA(ctype), ETOH/BENZ/WATR partners
ungated or gated below boiling).

### 21.2 Photochemistry: daylight as a reagent (system deepened)

The colour chain reaches light. The existing
HasDaylight proxy (open sky or adjacent PHOT,
previously CHLO+H2 and PLNT growth) becomes the
photographic reagent: silver halides photolyse and
FILM fogs only in daylight, so dark storage preserves
them — sensitivity ladder AGBR 1/100 > AGCL 1/200 >
AGIO 1/500. The Ksp solubility ladder runs through
fixer/ammonia rates (THIO: AGCL 1/20 > AGBR 1/50 >
AGIO 1/500; AMMO dissolves AGCL, barely AGBR, never
AGIO), while water/brine/acid do nothing. The workflow
closes: GELT extracted from LETH in hot water coats
halide into FILM, HQON develops, THIO fixes FILM to
its PETE base, BLEA strips the image, PDIC hardens
GELT and oxidises ETOH (breathalyser). PRUS inverts
ULTR — acid/light-fast, alkali-destroyed, the
cyanotype washing rule. Neutral parcels, no pH
change; thermal table gained the 8 v0.21 rows.
Daylight scans run only after a chance roll passes.

### 21.3 Build + headless tests (v0.21)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated), `ninja -j1
  powder`: **588/588, exit 0, 13m27s, binary 55 MB**.
  Runtime IDs AGCL 348 … FILM 355.
- **New-elements scene** (`run-v21-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28497 ->
  20587 (600) -> 20453 (1200); all 8 present at
  frame 1. SILV 38 -> 3453 (photolysis/developer),
  AGCL -> 767, AGBR -> 733, AGIO -> 1455 (ladders
  in order), PRUS -> 1511 with OCHR 219, HQON
  3338 -> 1, GEL 152, FILM -> 2614, SOOT 773.
  Screenshot `screenshot-v21-600.png`. First run
  caught a daylight mass-doubling loop (spawned
  BROM + SILV -> 2xAGBR); photolysis halogen now
  escapes untracked, rerun AGBR 773 -> 733.
- **Micro scenes:** `run-v21-micro/` frame 300
  "done" (AGCL 12 -> 130, AGIO 0 -> 37, GELT
  889 -> 37 coating, SOOT 177); `run-v21-micro2/`
  checkerboard formation (PRUS 0 -> 83, PDIC
  0 -> 12, GELT 0 -> 47) after lowering formation
  gates below product decomposition gates, which
  the first micro2 run exposed (PRUS 0).
- **Efficiency:** 8 neighbour-scan updates plus
  branches in six existing scans; daylight column
  scans only after a chance roll passes; thermal
  rows read once at cache build. No frame-time
  measurement (Xvfb render-bound); no speedup or
  slowdown claimed. See EFFICIENCY.md.

### 21.4 Totals after v0.21

160 new elements (152 through v0.20 + 8) and 889
new reactions (820 + 69). Known limits from §7.5
otherwise stand; photographic-salt melting is not
modelled (ITH, reaction gates instead), daylight is
the HasDaylight proxy (no light field, no dose
accumulation — latent image is compressed into
fogging/development), and developed silver on FILM
is a SOOT image proxy.

## Round 22 — 8 new elements, 70 reactions, batteries + thermal runaway (v0.22)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v22.md](sandbox://workspace/tpt-realistic/REALISM-elements-v22.md).

### 22.1 New elements (8, IDs 356–363) and reactions (70)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 356 | LICO — lithium cobalt oxide | powder | LiCoO2 cathode, releases O2 above ~200 °C |
| 357 | LIFP — lithium iron phosphate | powder | LiFePO4 cathode, phosphate-bound O, stable |
| 358 | LIPF — lithium hexafluorophosphate | powder | electrolyte salt, hydrolyses to HF |
| 359 | ELYT — Li-ion electrolyte | liquid | LiPF6/carbonate, flammable, vents hot |
| 360 | PBSU — lead sulfate | powder | discharged lead-acid plate, acid-insoluble |
| 361 | ZNCL — zinc chloride | powder | Leclanché electrolyte, deliquescent |
| 362 | NIOH — nickel hydroxide | powder | NiMH/NiCd cathode, dehydrates to NiO |
| 363 | SEPR — separator membrane | solid | PE/PP, melts shut ~135 °C (shutdown) |

70 reactions (63 in the new elements, ELYT 7 and 8
each for the rest, + 7 integration in COBT/FERO/PHAC/
LEAD/ZINC/NICK/PPRO; PBOX/ZNOX/ZINC precipitate
products upgraded SALT -> PBSU/ZNCL, not counted),
all temperature gates verified reachable (v0.7
dead-gate rule; ITH powders/solid, ELYT 450 K
transition above its gates, formation gates below
product decomposition gates, molten LITH/ZINC/ALUM
accepted as LAVA(ctype)).

### 22.2 Thermal-runaway ladder (system deepened)

The chain reaches stored electrochemical energy.
Charged LICO releases O2 at 480 K (1/50) and oxidises
ELYT at 420 K (1/20); LIFP's phosphate-bound oxygen
holds to 700 K (1/200) and barely attacks ELYT —
the LCO-vs-LFP safety contrast as a rate table. SEPR
melts shut at 430 K before either cathode runs away,
LIPF decomposes at 450 K, ELYT vents at 420 K: the
runaway sequence in temperature order. Moisture
hydrolyses LIPF/ELYT to HFAC; PBSU ignores acid and
ZNCL deliquesces to BRIN. Lead-acid discharge makes
PBSU at both plates, smelting returns LEAD; NIOH
oxidises to the NiOOH proxy (charging); acid leaching
and carbothermal reduction recycle LICO/LIFP to
COBT/IRON. Neutral parcels, no pH change; thermal
table gained the 8 v0.22 rows. Reaction-site
arithmetic only.

### 22.3 Build + headless tests (v0.22)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **596/596, exit 0, 13m33s, binary 55 MB**
  (two incremental rebuilds for formation-rate tuning,
  exit 0). Runtime IDs LICO 356 … SEPR 363.
- **New-elements scene** (`run-v22-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28494 ->
  19241 (600) -> 18778 (1200); all 8 present at
  frame 1. Hot-block contrast: LICO 2728 -> 1574
  with O2 529 (runaway release) vs LIFP 2729 -> 2130
  (phosphate stability), ELYT 3144 -> 251 (venting/
  hydrolysis/SEI), LIPF -> 852 with HFAC formed,
  PBSU -> 2439 (acid-insoluble persistence), ZNCL
  -> 1322 with BRIN 419 (deliquescence), NIOH ->
  2127, SEPR -> 586 with POLY 40 (shutdown/ageing),
  SALT 2984, ZNOX 335, LEAD 31. Screenshot
  `screenshot-v22-600.png`. Caveat: powders fall and
  rows mix.
- **Micro scene** (`run-v22-micro/`, frame 300,
  "done"): hot LICO 683 -> 51 vs LIFP 683 -> 335 at
  500 K (runaway ladder), SEPR 683 -> 63 (shutdown),
  LIPF 685 -> 72 with FLUO 393 (decomposition),
  NIOH 683 -> 409 (dehydration), PBSU 685 -> 578,
  ZNCL 690 -> 502 with BRIN 321, ELYT -> 0.
- **Formation micro scene** (`run-v22-micro2/`,
  frame 300, "done"): all formations nonzero from
  zero/near-zero — LICO 0 -> 9, LIFP 0 -> 30, PBSU
  5 -> 120, ZNCL 7 -> 81, NIOH 1 -> 2, SEPR 2 -> 66,
  ELYT 4 -> 24 (LIPF net 681 -> 332 as dissolution
  and hydrolysis consume it). Caveat: LICO/NIOH
  formation is contact-limited in this layout
  (solid blocks, partners fall away) even after
  rate tuning 1/100 -> 1/20 and 1/500 -> 1/50.

### 22.4 Totals after v0.22

168 new elements (160 through v0.21 + 8) and 959
new reactions (889 + 70). Known limits from §7.5
otherwise stand; battery charge state is compressed
(LICO modelled as the charged, unstable oxide; no
voltage/current model — BTRY remains the electrical
element), and cathode/separator melting is modelled
by decomposition/shutdown gates (ITH).

## Round 23 — 8 new elements, 70 reactions, fertilisers + soil (v0.23)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v23.md](sandbox://workspace/tpt-realistic/REALISM-elements-v23.md).

### 23.1 New elements (8, IDs 364–371) and reactions (70)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 364 | AMSU — ammonium sulfate | powder | (NH4)2SO4 fertiliser, loses NH3 to alkali/heat |
| 365 | MAPH — monoammonium phosphate | powder | NH4H2PO4 (MAP), acidic, soluble P |
| 366 | DAPH — diammonium phosphate | powder | (NH4)2HPO4 (DAP), loses NH3 from ~155 °C |
| 367 | POTC — potassium chloride | powder | KCl muriate of potash, neutral salt |
| 368 | SSPH — single superphosphate | powder | monocalcium phosphate + gypsum |
| 369 | APAT — apatite | powder | Ca5(PO4)3F phosphate rock, near-insoluble |
| 370 | HUMS — humus/compost | powder | soil organic matter, urease, biochar |
| 371 | PEAT — peat | solid | waterlogged plant matter, fuel, coalifies |

70 reactions (64 in the new elements, POTC 7, HUMS 9
and 8 each for the rest, + 6 integration in AMMO/
PHAC/SAWD x2/UREA/GYPS; PHAC+CALC, KOH+ACID and
KCLO precipitate/decomposition products upgraded
SALT -> SSPH/POTC, not counted), all temperature
gates verified reachable (v0.7 dead-gate rule; seven
ITH powders + ITH PEAT solid, PEAT coalification
gate checked before pyrolysis, MAPH ammoniation
gated below 400 K under DAPH's 430 K ammonia-loss
gate so no hot mass loop).

### 23.2 Nutrient availability ladder (system deepened)

The chain reaches plant nutrition. Phosphorus
availability is structural: APAT ignores water and
feeds PLNT at 1/500 (root acids only), SSPH leaches
at 1/200 uptake, MAPH/DAPH dissolve and feed at
1/100–1/50 — and every rung falls back down: CALC
reverts MAPH/DAPH to SSPH and SSPH to APAT,
LIME/CAO fix MAPH/DAPH straight to APAT while
driving off AMMO, RUST fixes phosphate as the FePO4
proxy. Nitrogen is volatile: AMSU/DAPH lose AMMO to
BASE, KOH, CAO, ASH and heat (surface-application
loss). Soil biology closes the loop: HUMS urease
hydrolyses UREA at 1/50 (vs 1/500 in plain water),
SAWD+AMMO composts to HUMS, waterlogged SAWD
accumulates PEAT, PEAT decays to HUMS or coalifies
to COAL+CH4 at 700 K. POTC is the neutral salt;
hot HSO4 runs the Mannheim process. Neutral
parcels, no pH change; thermal table gained the 8
v0.23 rows. Reaction-site arithmetic only.

### 23.3 Build + headless tests (v0.23)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround), `ninja -j1 powder`: **604/604, exit
  0, 13m56s, binary 55 MB**. Runtime IDs AMSU 364
  … PEAT 371.
- **New-elements scene** (`run-v23-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28505 ->
  26643 (600) -> 25746 (1200); all 8 present at
  frame 1. By frame 1200: AMSU -> 1901, MAPH ->
  2110, DAPH -> 1592, POTC -> 2276 (neutral-salt
  persistence), SSPH -> 2000, APAT -> 2331
  (near-insoluble; PHOS 21 from the 950 K
  APAT+COAL block), HUMS -> 1413, PEAT -> 1944,
  BRIN 2327, SALT 1479, GYPS 866, PLNT 1458 ->
  1917 (fertiliser-fed growth). Screenshot
  `screenshot-v23-600.png`. Caveat: powders fall
  and rows mix.
- **Micro scene** (`run-v23-micro/`, frame 300,
  "done"): hot blocks ~1003 each — DAPH 445 K ->
  48, MAPH 445 K -> 296 (net of DAPH inflow),
  AMSU 520 K -> 67, SSPH 470 K -> 462 with GYPS
  545, PEAT 720 K -> 21 with CH4 78 + SOOT 422,
  HUMS 620 K -> 289, APAT+COAL 950 K -> 958 with
  PHOS 5, POTC+HSO4 420 K -> 758 with SALT 868
  (Mannheim; ACID does not accumulate), AMMO 1915.
- **Formation micro scene** (`run-v23-micro2/`,
  frame 300, "done"): AMSU 5 -> 105, DAPH 8 ->
  235, POTC 4 -> 381, PEAT 0 -> 19; seeded MAPH
  1000 -> 697, SSPH 1004 -> 914, APAT 1000 ->
  852, HUMS 315 -> 88 (urease consumption outruns
  composting in this layout), CO2 2 -> 236.

### 23.4 Totals after v0.23

176 new elements (168 through v0.22 + 8) and 1029
new reactions (959 + 70). Known limits from §7.5
otherwise stand; nutrient uptake is compressed to
PLNT growth rates (no N/P/K bookkeeping in the
plant), soil microbes/moisture are folded into
composting and urease rates, and coalification
compresses geological time/pressure into a 700 K
gate.

## Round 24 — 8 new elements, 70 reactions, sugars + food biopolymers (v0.24)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v24.md](sandbox://workspace/tpt-realistic/REALISM-elements-v24.md).

### 24.1 New elements (8, IDs 372–379) and reactions (70)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 372 | SUCR — sucrose | powder | table/transport sugar, caramelises 433 K, non-reducing |
| 373 | FRUC — fructose | powder | fruit sugar, caramelises 383 K, most soluble |
| 374 | LACT — lactose | powder | milk sugar, caramelises 476 K, yeast cannot ferment |
| 375 | MALT — maltose | powder | malt sugar, brewing, caramelises 453 K |
| 376 | PECT — pectin | powder | jam gel with sugar/acid/calcium |
| 377 | AGAR — agar | powder | algae gel, dissolves only near boiling |
| 378 | CAFF — caffeine | powder | sublimes 451 K instead of caramelising |
| 379 | CASE — casein | powder | milk protein, water-insoluble, alkali-soluble |

70 reactions (64 in the new elements, 8 each, + 6
integration in STAR/CITR/SAWD/ETOH/GLUC/GELT), all
temperature gates verified reachable (v0.7 dead-gate
rule; eight ITH powders, FRUC+GLUC condensation
below 350 K under FRUC's 383 K caramelisation gate,
PECT/AGAR hot-water gel gates 330/355 K under WATR's
373 K boil, SAWD agar extraction checked before the
peat branch).

### 24.2 Browning/fermentation/gel ladders (system deepened)

The chain reaches the kitchen. Caramelisation is a
temperature ladder FRUC 383 K < SUCR 433 K < MALT
453 K < LACT 476 K, dissolution rate runs in
solubility order (FRUC 1/10, LACT 1/500), and
Maillard browning needs a reducing sugar plus CASE
protein — SUCR does not brown until ACID/CITR
inversion splits it to GLUC+FRUC, so inversion is
the gate. Fermentation selectivity: FRUC/MALT/GLUC
1/200, SUCR 1/500 (invertase first), LACT/AGAR
never, STAR only after malting to MALT. Gelation
contrasts PECT (hot/acid/sugar/calcium) with AGAR
(near-boiling only, acid destroys the gel); CASE is
the protein pole (curdling, caseinate, lime-casein
paint) and CAFF sublimes. Neutral parcels, no pH
change; thermal table gained the 8 v0.24 rows.
Reaction-site arithmetic only.

### 24.3 Build + headless tests (v0.24)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround), `ninja -j1 powder`: **612/612, exit
  0, 13m52s, binary 55 MB**. Runtime IDs SUCR 372
  … CASE 379.
- **New-elements scene** (`run-v24-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28502 ->
  19975 (600) -> 18321 (1200); all 8 present at
  frame 1. By frame 1200: SUCR -> 1238, FRUC ->
  1575, LACT -> 1344, MALT -> 1201, PECT -> 876,
  AGAR -> 1013, CAFF -> 1129, CASE -> 1242, GEL
  766, BRIN 1258, SALT 1286, ETOH 65 + CO2 183.
  Screenshot `screenshot-v24-600.png`. Caveat:
  powders fall and rows mix.
- **Micro scene** (`run-v24-micro/`, frame 300,
  "done"): caramelisation ladder blocks ~1003 each
  — FRUC 400 K -> 52, SUCR 450 K -> 29, MALT 470 K
  -> 43, LACT 490 K -> 100, CAFF 470 K -> 47 with
  GAS 956 (sublimation), CASE+GLUC 440 K Maillard
  CASE -> 328, SOOT 5783.
- **Formation micro scene** (`run-v24-micro2/`,
  frame 300, "done"): MALT 2 -> 185 (malting),
  CAFF 1 -> 6 (extraction), FRUC 1003 -> 1113,
  GEL 2 -> 319; seeded SUCR/LACT/PECT/AGAR/CASE
  net-consume in this layout, formation masked.

### 24.4 Totals after v0.24

184 new elements (176 through v0.23 + 8) and 1099
new reactions (1029 + 70). Known limits from §7.5
otherwise stand; syrup/gel/caramel are BRIN/GEL/SOOT
proxies, LACT doubles as milk solids for curdling,
agar hysteresis and enzymatic sucrose synthesis are
compressed, and no taste/sweetness model exists.

## Round 25 — 8 new elements, 70 reactions, lipids + saturation ladder (v0.25)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v25.md](sandbox://workspace/tpt-realistic/REALISM-elements-v25.md).

### 25.1 New elements (8, IDs 380–387) and reactions (70)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 380 | OLEA — oleic acid | liquid | monounsaturated, non-drying, hydrogenates to STEA |
| 381 | STEA — stearic acid | powder | saturated C18, candle/soap stock, no rancidity |
| 382 | LINO — linoleic acid | liquid | polyunsaturated, drying oil, rancidifies fastest |
| 383 | PALA — palmitic acid | powder | saturated C16, wax-ester precursor |
| 384 | LECI — lecithin | powder | phospholipid emulsifier |
| 385 | CHOL — cholesterol | powder | sterol, unsaponifiable |
| 386 | BWAX — beeswax | powder | wax esters, balm/polish/candle |
| 387 | LANO — lanolin | liquid | wool wax, water-absorbing ointment base |

70 reactions (64 in the new elements, 8 each, + 6
integration in FATT x3/ETOH/LACT/WOOL), all
temperature gates verified reachable (v0.7 dead-gate
rule; liquids GAS at 620 K above their 500–550 K
gates, powders ITH, LINO drying ≤500 K disjoint
from burning >500 K, FATT steam splitting at
>450 K forms OLEA below its 550 K self gate).

### 25.2 Saturation/saponification/emulsification ladders (system deepened)

The chain reaches the fat phase. Double-bond count
is structural: LINO (2) dries in air to a GEL
linoxyn film and rancidifies fastest (OZON 1/50),
OLEA (1) is non-drying (OZON 1/200), STEA/PALA (0)
do neither. Hydrogenation walks LINO -> OLEA ->
STEA one rung at a time (margarine manufacture),
liquids becoming solid candle/soap stock. Free
fatty acids saponify fast (BASE 1/50) and form
calcium-soap GEL greases (CALC); wax esters
BWAX/LANO saponify only slowly/hot; CHOL is
unsaponifiable — BASE does nothing to it.
Esterification with GLYC rebuilds FATT, ETOH gives
biodiesel OIL proxy except PALA+ETOH -> BWAX wax
ester. LECI/LANO emulsify FATT/OIL/WATR to GEL
instead of separating. Neutral parcels, no pH
change; thermal table gained the 8 v0.25 rows.
Reaction-site arithmetic only.

### 25.3 Build + headless tests (v0.25)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround), `ninja -j1 powder`: **619/619, exit
  0, 14m29s, binary 58 MB**. Runtime IDs OLEA 380
  … LANO 387.
- **New-elements scene** (`run-v25-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28498 ->
  20991 (600) -> 20201 (1200); all 8 present at
  frame 1. By frame 1200: OLEA -> 1453, STEA ->
  1965, LINO -> 689, PALA -> 1975, LECI -> 70,
  CHOL -> 2040, BWAX -> 2133, LANO -> 2064, SOAP
  1508, GEL 2008, BRIN 883. Screenshot
  `screenshot-v25-600.png`. Caveat: rows mix.
- **Micro scene** (`run-v25-micro/`, frame 300,
  "done"): decomposition blocks ~1003 each —
  OLEA 580 K -> 5, STEA 600 K -> 26, LINO -> 23,
  PALA -> 29, LECI 550 K -> 62, CHOL -> 25, BWAX
  -> 0, LANO -> 2, GAS 142, SOOT 1002, CO2 1043.
- **Formation micro scene** (`run-v25-micro2/`,
  frame 300, "done"): STEA 0 -> 64, LECI 0 -> 5,
  CHOL 1 -> 94, BWAX 3 -> 23, LANO 0 -> 1, GLYC
  0 -> 120, SAWD 27; seeded OLEA/LINO/PALA
  formation masked by consumption.

### 25.4 Totals after v0.25

192 new elements (184 through v0.24 + 8) and 1169
new reactions (1099 + 70). Known limits from §7.5
otherwise stand; SOAP/GEL/OIL/ACOH/BRIN are
fatty-salt/calcium-soap-film-emulsion/biodiesel/
rancidity-aldehyde/solution proxies, hydrogenation
catalyst and cetyl alcohol are compressed, and
STEA/PALA/BWAX stay powder above their melting
points.

## Round 26 — 8 new elements, 70 reactions, terpenes + essential oils (v0.26)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v26.md](sandbox://workspace/tpt-realistic/REALISM-elements-v26.md).

### 26.1 New elements (8, IDs 388–395) and reactions (70)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 388 | LIMN — limonene | liquid | citrus terpene, bp 449 K, solvent, fast ozonolysis |
| 389 | PINN — α-pinene | liquid | turpentine, bp 429 K, acid isomerisation/resinification |
| 390 | CAMP — camphor | powder | sublimes 470 K, plasticiser, BASE-inert |
| 391 | MENT — menthol | powder | dehydrogenates to THYM, dehydrates to LIMN |
| 392 | THYM — thymol | powder | phenolic antiseptic, alkali-soluble, hydrogenates to MENT |
| 393 | EUGN — eugenol | liquid | clove phenol, sinks, ZNOX dental cement, oxidises to VANL |
| 394 | VANL — vanillin | powder | vanilla phenol, lignin/eugenol routes |
| 395 | RESN — rosin | powder | resin acid, rosin soap, solder flux, varnish/tackifier |

70 reactions (64 in the new elements, 8 each, + 6
integration in ETOH x3/WOOD/PLNT/SAWD), all
temperature gates verified reachable (v0.7 dead-gate
rule; liquids GAS at real boiling points above their
370–500 K gates, powders ITH, steam-distillation
formation capped below PINN/EUGN decomposition,
lignin VANL formation capped at 490 K, RESN flux
accepts solid and molten SOLD).

### 26.2 Volatility/phenolic/resinification ladders (system deepened)

The chain reaches volatile plant secondary
metabolites. Hydrocarbon terpenes (LIMN/PINN) are
the volatile solvent pole: lowest flash points,
GAS at their real boiling points, fast ozonolysis,
RUBR/PLST dissolution, BASE/WATR non-reactions.
Oxygenated CAMP/MENT dissolve/sublime but ignore
BASE. Phenolics (THYM/EUGN/VANL) dissolve in BASE
as phenolates — the structural contrast. Weak acid
isomerises PINN toward CAMP, strong acid
polymerises it to RESN, the non-volatile endpoint
(rosin soap, solder flux, varnish). Formation
mirrors extraction technology: steam distillation
(WOOD/PLNT+WTRV), solvent extraction (ETOH+PLNT/
WOOD), lignin oxidation (SAWD+BASE), and
THYM<->MENT interconversion by H2 vs hot O2.
Neutral parcels, no pH change; thermal table gained
the 8 v0.26 rows. Reaction-site arithmetic only.

### 26.3 Build + headless tests (v0.26)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated), `ninja -j1
  powder`: **628/628, exit 0, 14m34s, binary
  56 MB**; a second full build after the final
  ETOH thyme-extraction branch also exit 0.
  Runtime IDs LIMN 388 … RESN 395.
- **New-elements scene** (`run-v26-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28499 ->
  9450 (600) -> 7917 (1200); all 8 present at
  frame 1. By frame 1200: LIMN/PINN -> 0 (volatile
  solvents react away), CAMP -> 86, MENT -> 5,
  THYM -> 452, EUGN -> 858, VANL -> 648, RESN ->
  1075, BRIN 2010, GEL 189, SOAP 191. Screenshot
  `screenshot-v26-600.png`. Caveat: rows mix.
- **Micro scene** (`run-v26-micro/`, frame 300,
  "done"): hot blocks ~1003 each — LIMN 435 K ->
  537, PINN 420 K -> 249, CAMP 490 K -> 40, MENT
  -> 267, THYM -> 175, EUGN -> 429, VANL -> 122,
  RESN 570 K -> 200, GAS 289, SOOT 1701.
- **Formation micro scene** (`run-v26-micro2/`,
  frame 300, "done"): LIMN 2 -> 5, CAMP 0 -> 8,
  VANL 0 -> 43, RESN 3 -> 3 (extraction/
  isomerisation contact- and rate-limited); seeded
  PINN/MENT/THYM/EUGN formation masked by
  consumption.

### 26.4 Totals after v0.26

200 new elements (192 through v0.25 + 8) and 1239
new reactions (1169 + 70). Known limits from §7.5
otherwise stand; OIL/BRIN/GEL/ACOH/SAWD are
dissolved-polymer/solution-phenolate/cement-
varnish/oxidation-aldehyde/spent-plant proxies,
the camphor industrial route and citrus/clove/pine
feedstocks are compressed, and CAMP/MENT/THYM/
VANL/RESN stay powder above their melting points.

## Round 27 — 8 new elements, 70 reactions, vitamins + antioxidants (v0.27)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v27.md](sandbox://workspace/tpt-realistic/REALISM-elements-v27.md).

### 27.1 New elements (8, IDs 396–403) and reactions (70)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 396 | ASCO — ascorbic acid | powder | vitamin C, water-soluble antioxidant, reduces rust/iodine |
| 397 | CARO — beta-carotene | powder | provitamin A, eleven double bonds, cleaves to RETI |
| 398 | RETI — retinol | liquid | vitamin A, fat-soluble, air/light-sensitive |
| 399 | TOCP — alpha-tocopherol | liquid | vitamin E, fat-phase antioxidant, protects LINO |
| 400 | ERGO — ergosterol | powder | yeast sterol, UV converts to VITD |
| 401 | VITD — cholecalciferol | powder | vitamin D, over-irradiation destroys it |
| 402 | FOLA — folic acid | powder | vitamin B9, sparingly soluble, photolyses |
| 403 | THIA — thiamine | powder | vitamin B1, hot water/alkali/sulfite destroy it |

70 reactions (64 in the new elements, 8 each, + 6
integration in ETOH x4/PLNT/HUMS), all temperature
gates verified reachable (v0.7 dead-gate rule;
liquids GAS at 620 K above their 470–550 K gates,
powders ITH, CARO burning window 420–440 K below
its self gate, THIA hot-water branch below WATR's
boil; PHOT branches read the photons map, not
pmap — caught by formation run VITD 0 -> 0 and
fixed).

### 27.2 Solubility/antioxidant/light ladders (system deepened)

The chain reaches micronutrients. Solubility is
structural: ASCO/THIA dissolve in WATR fast and
ignore FATT, FOLA is the sparing rung (alkali
folate instead), CARO/RETI/TOCP/ERGO/VITD ignore
WATR and dissolve in FATT — the A/D/E vs B/C
split. The antioxidant network is a relay: TOCP
spends itself protecting LINO, ASCO regenerates
TOCP and is spent, and ASCO sacrificially reduces
BLEA/HPOX/IODN/RUST in the water phase. Light is
double-edged: PHOT builds CARO in PLNT and
converts ERGO to VITD (1/20), but photodegrades
CARO/RETI/FOLA and over-irradiation destroys VITD
(1/200). THIA is the fragile pole (hot water,
alkali, sulfite). Neutral parcels, no pH change;
thermal table gained the 8 v0.27 rows. Reaction-
site arithmetic only.

### 27.3 Build + headless tests (v0.27)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated), `ninja -j1
  powder`: **636/636, exit 0, 14m05s, binary
  56 MB**; incremental rebuilds after the photons-
  map fix also exit 0. Runtime IDs ASCO 396 …
  THIA 403.
- **New-elements scene** (`run-v27-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28497 ->
  9823 (600) -> 8940 (1200); all 8 present at
  frame 1. By frame 1200: ASCO -> 490, CARO ->
  163, RETI -> 5, TOCP -> 8, ERGO -> 245, VITD ->
  317, FOLA -> 1204 (persists longest), THIA ->
  501, BRIN 2467, SALT 1013. Screenshot
  `screenshot-v27-600.png`. Caveat: rows mix, and
  PHOT branches were dead in this run (photons
  map, fixed after).
- **Micro scene** (`run-v27-micro/`, frame 300,
  "done"): hot blocks ~1003 each — ASCO 470 K ->
  65, CARO 460 K -> 51, RETI 540 K -> 449, TOCP
  570 K -> 249, ERGO 520 K -> 308, VITD 540 K ->
  203, FOLA 520 K -> 70, THIA 520 K -> 54, GAS
  3187, SOOT 4941.
- **Formation micro scene** (`run-v27-micro2/`,
  frame 300, "done", after photons-map fix):
  ASCO 0 -> 3, RETI 0 -> 17, TOCP 0 -> 16, VITD
  2 -> 6, FOLA 0 -> 34, THIA 0 -> 1; seeded
  CARO/ERGO net-consume, formation masked.

### 27.4 Totals after v0.27

208 new elements (200 through v0.26 + 8) and 1309
new reactions (1239 + 70). Known limits from §7.5
otherwise stand; BRIN/ACOH/OIL/SAWD/DYST are
solution/oxidation-product/spent-tocopherol/
extraction-residue proxies, VITD covers D2 and
D3, dioxygenase/microbial enzymes and the photon
light field are compressed, and CARO/ERGO/VITD
stay powder above their melting points.

## Round 28 — 8 new elements, 72 reactions, amino acids (v0.28)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v28.md](sandbox://workspace/tpt-realistic/REALISM-elements-v28.md).

### 28.1 New elements (8, IDs 404–411) and reactions (72)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 404 | GLYN — glycine | powder | simplest amino acid, copper chelate, peptide condensation |
| 405 | ALAN — alanine | powder | microbial deamination to pyruvate proxy |
| 406 | LYSN — lysine | powder | basic, fastest Maillard (epsilon-amino), very soluble |
| 407 | CYST — cysteine | powder | thiol, iodine to disulfide, metal binding, H2S on heating |
| 408 | TRYP — tryptophan | powder | indole, acid/light-labile |
| 409 | GLUT — glutamic acid | powder | acidic, alkali salt is MSG, slowest Maillard |
| 410 | HIST — histidine | powder | imidazole, strong Cu/Ni chelation |
| 411 | TYRO — tyrosine | powder | phenolic, least soluble, melanin/iodotyrosine |

72 reactions (64 in the new elements, 8 each, + 8
integration in GELT/CASE x2/WOOL/HUMS x2/ETOH x2), all
temperature gates verified reachable (v0.7 dead-gate
rule; eight ITH powders, Maillard gates 400–440 K
below every self gate, ALAN/LYSN burning windows
below their self gates; PHOT branches read the
photons map, not pmap).

### 28.2 Solubility/Maillard/decarboxylation ladders (system deepened)

The chain reaches protein monomers. WATR solubility
is a ladder in real order LYSN 1/20 > GLYN 1/50 >
ALAN/HIST 1/100 > TRYP/GLUT 1/200 > CYST 1/500 >
TYRO 1/1000, and acid/base flips it structurally:
basic LYSN fastest in ACID (lysine HCl), acidic
GLUT fastest in BASE (MSG), phenolic TYRO only in
BASE. Maillard browning with GLUC runs by
amino-group availability: LYSN 1/50, GLYN/CYST 1/100
(CYST vents H2S), ALAN/TRYP/TYRO 1/200, GLUT 1/500.
Thermal decarboxylation names the biogenic amines
(methylamine, ethylamine, cadaverine, tryptamine,
GABA, histamine, tyramine as GAS proxy + CO2); CYST
vents H2S instead. Hydrolysis closes the protein
loop: GELT/CASE/WOOL + ACID/BASE yield the amino
acids their proteins are rich in, GLYN condenses
back toward GELT when hot. Neutral parcels, no pH
change; thermal table gained the 8 v0.28 rows.
Reaction-site arithmetic only.

### 28.3 Build + headless tests (v0.28)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **644/644, exit 0, 14m21s, binary
  56 MB**; incremental rebuilds after formation-rate
  tuning also exit 0. Runtime IDs GLYN 404 …
  TYRO 411.
- **New-elements scene** (`run-v28-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28497 ->
  19557 (600) -> 18970 (1200); all 8 present at
  frame 1. By frame 1200: GLYN -> 1292, ALAN -> 290,
  LYSN -> 79 (most soluble), CYST -> 442, TRYP ->
  751, GLUT -> 1423, HIST -> 819, TYRO -> 1718
  (least soluble), BRIN 3956, SALT 915. Screenshot
  `screenshot-v28-600.png`. Caveat: rows mix.
- **Micro scene** (`run-v28-micro/`, frame 300,
  "done"): hot blocks ~1003 each — GLYN 540 K -> 6,
  ALAN 550 K -> 234, LYSN 500 K -> 44, CYST 500 K
  -> 38, TRYP 540 K -> 50, GLUT 490 K -> 41, HIST
  540 K -> 59, TYRO 560 K -> 191, GAS 1272, H2S 965.
- **Formation micro scene** (`run-v28-micro2/`,
  frame 300, "done"): GLYN 0 -> 41, ALAN 0 -> 119,
  LYSN 1 -> 76, CYST 2 -> 5 (contact-limited),
  TRYP 0 -> 25, GLUT 0 -> 27, HIST 2 -> 4, TYRO
  1 -> 38.

### 28.4 Totals after v0.28

216 new elements (208 through v0.27 + 8) and 1381
new reactions (1309 + 72). Known limits from §7.5
otherwise stand; BRIN/GAS/SOOT/ACOH/GELT are
solution-salt-chelate/biogenic-amine/Maillard-
melanoidin-melanine/pyruvate-photooxidation/peptide
proxies, enzymes and protein composition are
compressed, and the amino acids decompose rather
than melt.

## Round 29 — 8 new elements, 72 reactions, amino acids part 2 (v0.29)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v29.md](sandbox://workspace/tpt-realistic/REALISM-elements-v29.md).

### 29.1 New elements (8, IDs 412–419) and reactions (72)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 412 | PHEN — phenylalanine | powder | aromatic hydrophobic, ring ozonolysis, aspartame partner |
| 413 | PROL — proline | powder | secondary amine, most soluble, slowest Maillard, collagen-rich |
| 414 | ARGN — arginine | powder | most basic, guanidinium, deiminase vents AMMO |
| 415 | ASPA — aspartic acid | powder | acidic, alkali salt fast, decarboxylates to ALAN proxy |
| 416 | SERI — serine | powder | hydroxyl, dehydratase to pyruvate proxy + AMMO |
| 417 | THRN — threonine | powder | hydroxyl, aldolase to GLYN + acetaldehyde proxy |
| 418 | VALN — valine | powder | branched-chain hydrophobic, burns below self gate |
| 419 | LEUC — leucine | powder | branched-chain, Ehrlich pathway fusel alcohol proxy |

72 reactions (64 in the new elements, 8 each, + 8
integration in ETOH x2/GELT/HUMS x2/CASE x2/WOOL),
all temperature gates verified reachable (v0.7
dead-gate rule; eight ITH powders, Maillard gates
420–450 K below every self gate, VALN/LEUC burning
windows below their self gates, ASPA+PHEN aspartame
gate 350 K below both self gates; no PHOT branches).

### 29.2 Side-chain class ladders (system deepened)

The chain completes the common protein amino acids.
Side-chain class is structural: basic ARGN fastest
in ACID (1/20) and slowest in BASE (1/1000), acidic
ASPA the mirror (BASE 1/20, no ACID branch),
hydroxyl SERI/THRN split by enzymes (dehydratase,
aldolase), hydrophobic PHEN/VALN/LEUC sparingly
soluble but ETOH-soluble, secondary-amine PROL the
solubility pole (WATR 1/10) yet slowest Maillard
(1/1000). Thermal decarboxylation names the
biogenic amines (phenethylamine, pyrrolidine,
agmatine, ethanolamine, aminopropanol,
isobutylamine, isoamylamine as GAS proxy + CO2);
ASPA instead gives beta-alanine (ALAN proxy), and
ASPA + PHEN condenses to the aspartame proxy when
warm. Neutral parcels, no pH change; thermal table
gained the 8 v0.29 rows. Reaction-site arithmetic
only.

### 29.3 Build + headless tests (v0.29)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **651/651, exit 0, 14m38s, binary
  59 MB**; incremental rebuild after formation-rate
  tuning also exit 0. Runtime IDs PHEN 412 …
  LEUC 419.
- **New-elements scene** (`run-v29-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28493 ->
  26124 (600) -> 25999 (1200); all 8 present at
  frame 1. By frame 1200: PHEN 2440, PROL 195
  (most soluble), ARGN 2373, ASPA 2040, SERI 573,
  THRN 520, VALN 2142, LEUC 2476, BRIN 4930,
  SALT 1115. Screenshot `screenshot-v29-600.png`.
  Caveat: rows settle apart, late counts plateau.
- **Micro scene** (`run-v29-micro/`, frame 300,
  "done"): hot blocks ~1003 each — PHEN 550 K ->
  459, PROL 490 K -> 50, ARGN 500 K -> 45, ASPA
  540 K -> 46, SERI 500 K -> 43, THRN 530 K -> 81,
  VALN 580 K -> 460, LEUC 550 K -> 55, GAS 2377,
  CO2 4042, ALAN 156.
- **Formation micro scene** (`run-v29-micro2/`,
  frame 300, "done"): PHEN 0 -> 80, PROL 2 -> 5,
  ARGN 2 -> 3, ASPA 1 -> 23, SERI 0 -> 70, THRN
  1 -> 1, VALN 0 -> 1, LEUC 0 -> 62
  (PROL/ARGN/THRN/VALN contact-limited, masked by
  product dissolution).

### 29.4 Totals after v0.29

224 new elements (216 through v0.28 + 8) and 1453
new reactions (1381 + 72). Known limits from §7.5
otherwise stand; BRIN/GAS/SOOT/ACOH/ALAN/ETOH are
solution-salt-chelate-aspartame/biogenic-amine/
Maillard-melanoidin/pyruvate-acetaldehyde/
beta-alanine/isoamyl-alcohol proxies, enzymes and
protein composition are compressed, and the amino
acids decompose rather than melt.

## Round 30 — 8 new elements, 71 reactions, nucleobases + pentose sugars + ATP (v0.30)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v30.md](sandbox://workspace/tpt-realistic/REALISM-elements-v30.md).

### 30.1 New elements (8, IDs 420–427) and reactions (71)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 420 | ADEN — adenine | powder | purine, very sparingly soluble, A-T/A-U pairing |
| 421 | GUAN — guanine | powder | purine, almost insoluble, alkali-soluble, G-C strongest pair |
| 422 | CYTS — cytosine | powder | pyrimidine, deaminates to URAC, photohydrate |
| 423 | THYN — thymine | powder | DNA base (THYM is thymol), acidic NH, UV photodimer |
| 424 | URAC — uracil | powder | RNA base, acidic NH, catabolism/methylation |
| 425 | RIBO — ribose | powder | RNA pentose, very soluble, fastest Maillard sugar |
| 426 | DEOX — deoxyribose | powder | DNA pentose, no 2'-OH, slower Maillard/fermentation |
| 427 | ATPS — ATP | powder | energy currency, acid-labile, alkali-stable hydrolysis |

71 reactions (64 in the new elements, 8 each, + 7
integration in ETOH x2/HUMS x3/GLUC x2; DEOX
formation is the reductase branch in RIBO), all
temperature gates verified reachable (v0.7 dead-gate
rule; eight ITH powders, Maillard gates 400 K below
the 420 K pentose self gates, THYN burning window
below its self gate, nucleoside gates 320 K below
every partner self gate; PHOT branches read
`sim->photons`).

### 30.2 Nucleic-acid chemistry (system deepened)

Pairing strength is structural: G-C (three hydrogen
bonds) 1/50, A-T/A-U (two) 1/200, mismatches have
no branch. Acid/base solubility inverts by ring
chemistry: purines/CYTS dissolve in ACID, THYN/URAC
carry an acidic NH and dissolve in BASE instead;
GUAN is the water-solubility floor yet
alkali-soluble. Deamination is the mutation pathway
(CYTS -> URAC by enzyme or hot water, ADEN/GUAN
vent AMMO), URAC is catabolised to the beta-alanine
proxy or methylated to THYN, and UV lesions split
THYN photodimerisation (1/200) from CYTS/URAC
photohydration (1/500). Pentoses split on the
2'-OH: RIBO fastest Maillard/fermentation, DEOX
slower at both. ATPS hydrolysis is acid-labile and
alkali-stable, with Ca-ATP chelation and yeast
salvage to ADEN. Neutral parcels, no pH change;
thermal table gained the 8 v0.30 rows.
Reaction-site arithmetic only.

### 30.3 Build + headless tests (v0.30)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated), `ninja -j1
  powder`: **660/660, exit 0, 14m56s, binary
  57 MB**; incremental rebuild after formation-rate
  tuning also exit 0. Runtime IDs ADEN 420 …
  ATPS 427.
- **New-elements scene** (`run-v30-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28493 ->
  23322 (600) -> 22560 (1200); all 8 present at
  frame 1. By frame 1200: ADEN 952, GUAN 859,
  CYTS 808, THYN 451, URAC 699, RIBO 2, DEOX 4,
  ATPS 2462, BRIN 8937, SALT 932. Screenshot
  `screenshot-v30-600.png`. Caveat: rows mix.
- **Micro scene** (`run-v30-micro/`, frame 300,
  "done"): hot blocks ~1003 each — ADEN 620 K ->
  11, GUAN 620 K -> 553, CYTS 580 K -> 441,
  THYN 580 K -> 368, URAC 600 K -> 14, RIBO 440 K
  -> 50, DEOX 440 K -> 19, ATPS 480 K -> 56,
  AMMO 1172, SOOT 4903.
- **Formation micro scene** (`run-v30-micro2/`,
  frame 300, "done", after rate tuning): ADEN
  6 -> 13, GUAN 5 -> 9, CYTS 1 -> 19, THYN 2 -> 64,
  URAC 2 -> 332, ATPS 0 -> 24; RIBO/DEOX formation
  contact-limited and masked by rapid pentose
  dissolution/reaction.

### 30.4 Totals after v0.30

232 new elements (224 through v0.29 + 8) and 1524
new reactions (1453 + 71). Known limits from §7.5
otherwise stand; BRIN/ACOH/ALAN/DYST/ASH are
solution-salt-base-pair-nucleoside-photolesion-ADP/
furfural/beta-alanine/residue proxies, enzymes and
DNA/RNA polymers are compressed, and the nucleobases
decompose rather than melt.

## Round 31 — 8 new elements, 69 reactions, hormones + neurotransmitters (v0.31)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v31.md](sandbox://workspace/tpt-realistic/REALISM-elements-v31.md).

### 31.1 New elements (8, IDs 428–435) and reactions (69)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 428 | DOPA — dopamine | powder | catecholamine, autoxidises, iron chelate |
| 429 | ADRE — adrenaline | powder | fight-or-flight, fastest autoxidation |
| 430 | SERO — serotonin | powder | indoleamine, from tryptophan |
| 431 | MELA — melatonin | powder | sleep hormone, antioxidant, photodegrades |
| 432 | THYR — thyroxine | powder | 4 iodine atoms, alkali-soluble, deiodinates |
| 433 | TEST — testosterone | powder | androgen steroid, aromatises to ESTR |
| 434 | ESTR — estradiol | powder | phenolic estrogen, phenolate in alkali |
| 435 | CORT — cortisol | powder | glucocorticoid, enzyme-inactivated |

69 reactions (64 in the new elements, 8 each, + 5
integration in TYRO x2/TRYP/CHOL x2; ADRE/MELA/ESTR
formation inside DOPA/SERO/TEST), all temperature
gates verified reachable (v0.7 dead-gate rule; eight
ITH powders, no hot neighbour gates; PHOT branches
read `sim->photons`).

### 31.2 Endocrine biosynthesis (system deepened)

Three precursor trees run end to end: tyrosine ->
DOPA -> ADRE and tyrosine + iodine -> THYR;
tryptophan -> SERO -> MELA; cholesterol -> TEST/CORT
with TEST aromatising to ESTR consuming O2.
Solubility follows structure (amine hydrochlorides in
ACID, phenolates THYR/ESTR in BASE, steroids the
water floor but ETOH-soluble) and oxidation follows
the ring (catecholamines fastest, MELA antioxidant
floor in air yet fastest peroxide scavenger). THYR
vents IODN on decomposition/deiodination. Neutral
parcels, no pH change; thermal table gained the 8
v0.31 rows. Reaction-site arithmetic only.

### 31.3 Build + headless tests (v0.31)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **668/668, exit 0, 14m50s, binary
  57 MB**. Runtime IDs DOPA 428 … CORT 435.
- **New-elements scene** (`run-v31-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28505 ->
  20494 (600) -> 19754 (1200); all 8 present at
  frame 1. By frame 1200: DOPA 570, ADRE 2091,
  SERO 1412, MELA 492, THYR 2486, TEST 1443,
  ESTR 1441, CORT 2384, BRIN 1541, SALT 878.
  Screenshot `screenshot-v31-600.png`.
- **Micro scene** (`run-v31-micro/`, frame 300,
  "done"): hot blocks 1003 each — DOPA 520 K -> 1,
  ADRE 560 K -> 60, SERO 540 K -> 48, MELA 520 K
  -> 52, THYR 580 K -> 7, TEST 540 K -> 55,
  ESTR 560 K -> 52, CORT 580 K -> 146,
  AMMO 1262, SOOT 5610, CO2 1723.
- **Formation micro scene** (`run-v31-micro2/`,
  frame 300, "done"): ADRE 0 -> 61, MELA 0 -> 11,
  THYR 0 -> 11, ESTR 0 -> 16, CORT 0 -> 9;
  DOPA/SERO/TEST seeded as substrates.

### 31.4 Totals after v0.31

240 new elements (232 through v0.30 + 8) and 1593
new reactions (1524 + 69). Known limits from §7.5
otherwise stand; BRIN/SOOT/DYST are
solution-salt-chelate-T3-cortisone/melanin-
adrenochrome/enzyme-residue proxies, enzymes and
biosynthetic intermediates are compressed, and the
hormones decompose rather than melt.

## Round 32 — 8 new elements, 68 reactions, Krebs cycle + organic acids (v0.32)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v32.md](sandbox://workspace/tpt-realistic/REALISM-elements-v32.md).

### 32.1 New elements (8, IDs 436–443) and reactions (68)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 436 | PYRU — sodium pyruvate | powder | glycolysis end product, very soluble salt |
| 437 | LACO — calcium lactate | powder | fermentation product, acid gives lactic acid |
| 438 | ISOC — isocitrate salt | powder | Krebs intermediate, decarboxylates to AKET |
| 439 | AKET — alpha-ketoglutarate | powder | Krebs/nitrogen hub, aminated to GLUT |
| 440 | SUCC — succinic acid | powder | mp 185 °C, moderately soluble, to FUMA |
| 441 | FUMA — fumaric acid | powder | sparingly soluble, ethanol-soluble, hydrates |
| 442 | MALC — malic acid | powder | apple acid, very soluble, dehydrates to FUMA |
| 443 | OXAL — oxalic acid dihydrate | powder | Ca oxalate precipitate, Fe chelate, CO + CO2 |

68 reactions (64 in the new elements, 8 each, + 4
integration in GLUC/CITR/GLUT/ASCO), all temperature
gates verified reachable (v0.7 dead-gate rule; eight
ITH powders, thermal ISOC/AKET/MALC products form
below their own gates; OXAL PHOT branch reads
`sim->photons`).

### 32.2 Krebs cycle closure (system deepened)

The cycle runs end to end with an energy cost at
every enzyme step: GLUC -> PYRU -> CITR (spends ATPS)
-> ISOC -> AKET -> SUCC -> FUMA -> MALC -> CITR,
each YEST step converting yeast to DYST so the loop
cannot run for free. Thermal decarboxylation
shortcuts vent CO2, MALC dehydrates back to FUMA
when hot, and nitrogen ties in at AKET + AMMO ->
GLUT / GLUT -> AKET. Solubility follows the real
acids (MALC fastest, FUMA the floor but
ethanol-soluble, free acids fast in BASE and near-non
in ACID, salts release liquid acids in ACID). OXAL
is the ascorbate-catabolism end product outside the
cycle. Neutral parcels, no pH change; thermal table
gained the 8 v0.32 rows. Reaction-site arithmetic
only.

### 32.3 Build + headless tests (v0.32)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated after VM
  restart), `ninja -j1 powder`: **674/674, exit 0,
  17m56s, binary 145 MB**. Runtime IDs PYRU 436 …
  OXAL 443.
- **New-elements scene** (`run-v32-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28501 ->
  24377 (600) -> 24132 (1200); all 8 present at
  frame 1. By frame 1200: PYRU 444, LACO 1710,
  ISOC 2239, AKET 2001, SUCC 820, FUMA 1013,
  MALC 2547, OXAL 2379, BRIN 4100, SALT 409.
  Screenshot `screenshot-v32-600.png`.
- **Micro scene** (`run-v32-micro/`, frame 300,
  "done"): hot blocks 1003 each — PYRU 560 K -> 43,
  LACO 540 K -> 51, ISOC 520 K -> 454, AKET 540 K
  -> 729, SUCC 580 K -> 880, FUMA 580 K -> 1045,
  MALC 470 K -> 52, OXAL 480 K -> 39, CO2 3525,
  SOOT 2115, CMON 416.
- **Formation micro scene** (`run-v32-micro2/`,
  frame 300, "done"): LACO 0 -> 15, ISOC 1 -> 11,
  AKET 0 -> 11, OXAL 0 -> 24 (PYRU/SUCC/FUMA/MALC
  seeded as substrates).

### 32.4 Totals after v0.32

248 new elements (240 through v0.31 + 8) and 1661
new reactions (1593 + 68). Known limits from §7.5
otherwise stand; BRIN/CALC/DYST/GAS are
solution-salt-chelate/calcium-oxalate/enzyme-residue/
acetaldehyde proxies, enzymes and acetyl-CoA/
oxaloacetate intermediates are compressed, and the
acids decompose rather than melt.

## Round 33 — 8 new elements, 69 reactions, urea cycle + nitrogen metabolism (v0.33)

Full table, equations, sources, proxies, dead-gate
check and test numbers in
[REALISM-elements-v33.md](sandbox://workspace/tpt-realistic/REALISM-elements-v33.md).

### 33.1 New elements (8, IDs 444–451) and reactions (69)

| ID | Element | Type | Key real properties |
|----|---------|------|---------------------|
| 444 | ORNI — ornithine | powder | urea-cycle carrier, basic, to citrulline/putrescine |
| 445 | CITL — citrulline | powder | urea intermediate, with ASPA to ARGS |
| 446 | ARGS — argininosuccinate | powder | cleaved to arginine + fumarate |
| 447 | CREA — creatine | powder | sparingly soluble, phosphocreatine buffer |
| 448 | CARN — L-carnitine | powder | very soluble zwitterion, fat shuttle |
| 449 | TAUR — taurine | powder | sulfonic osmolyte, bleach scavenger |
| 450 | PUTR — putrescine HCl | powder | polyamine, very soluble diamine salt |
| 451 | GLTH — glutathione | powder | thiol antioxidant, fastest peroxide scavenger |

69 reactions (64 in the new elements, 8 each, + 5
integration in ARGN/GLYN/LYSN/CYST/GLUT), all
temperature gates verified reachable (v0.7 dead-gate
rule; eight ITH powders, Maillard gates 420 K below
every self gate, thermal ORNI 450 K -> PUTR below
its 540 K gate; no PHOT branches).

### 33.2 Urea cycle closure (system deepened)

The cycle runs end to end and interlocks with the
v0.32 Krebs cycle: ORNI -> CITL (spends ATPS) ->
ARGS (consumes ASPA) -> ARGN + FUMA (lyase step
vents fumarate into the Krebs pool) -> ORNI + UREA
(arginase), so every turn costs ATPS, ASPA and
YEST and excretes one UREA. Side-paths branch off
the same nitrogen pool: GLYN + ARGN -> CREA + ORNI
(feeds the phosphocreatine buffer), ORNI -> PUTR
polyamine, LYSN -> CARN fat shuttle, CYST splits
between TAUR and GLTH. Antioxidant roles are
structural: GLTH fastest peroxide scavenger (1/20),
TAUR the peroxide floor (1/1000) yet fastest
hypochlorite scavenger (taurine chloramine, 1/20).
Neutral parcels, no pH change; thermal table gained
the 8 v0.33 rows. Reaction-site arithmetic only.

### 33.3 Build + headless tests (v0.33)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **682/682, exit 0, 17m27s, binary
  147 MB**. Runtime IDs ORNI 444 … GLTH 451.
- **New-elements scene** (`run-v33-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28505 ->
  27241 (600) -> 26991 (1200); all 8 present at
  frame 1. By frame 1200: ORNI 389, CITL 2001,
  ARGS 2446, CREA 1604, CARN 1984, TAUR 1972,
  PUTR 337, GLTH 2304, BRIN 5987, SALT 964,
  ARGN 20, FUMA 24, UREA 3. Screenshot
  `screenshot-v33-600.png`.
- **Micro scene** (`run-v33-micro/`, frame 300,
  "done"): hot blocks 1003 each — ORNI 470 K ->
  38, CITL 560 K -> 9, ARGS 520 K -> 26, CREA
  590 K -> 52, CARN 540 K -> 196, TAUR 590 K ->
  24, PUTR 560 K -> 764 (includes ORNI chain
  product), GLTH 520 K -> 44, CO2 2246, H2S 271,
  SO2 899.
- **Formation micro scene** (`run-v33-micro2/`,
  frame 300, "done"): ARGS 0 -> 63, CREA 1 -> 48,
  CARN 1 -> 6, TAUR 0 -> 51, PUTR 0 -> 5, GLTH
  3 -> 237, UREA 0 -> 30 (ORNI/CITL seeded).

### 33.4 Totals after v0.33

256 new elements (248 through v0.32 + 8) and 1730
new reactions (1661 + 69). Known limits from §7.5
otherwise stand; BRIN/GAS/DYST/SO2 are
solution-salt-chelate-phosphocreatine-creatinine-
acylcarnitine/amine-GABA-trimethylamine/enzyme-
residue/sulfite proxies, enzymes and carbamoyl-
phosphate/trimethyllysine intermediates are
compressed, and the compounds decompose rather
than melt.

## Round 34 — real-world colours pass 1 + 37 cross reactions, no new elements (v0.34)

Direction change: element IDs frozen at 451, no new
elements this round. Full colour table in
[COLOURS.md](sandbox://workspace/tpt-realistic/COLOURS.md).

### 34.1 Colours (78 elements recoloured)

Every element `Colour` was audited against real-world
appearance. 78 changed: 34 original elements whose
colours were clearly wrong (ACID magenta -> pale
yellow, BASE sky blue -> near-colourless, CAUS neon
green -> white, NITR neon green -> colourless oily
liquid, GUNP lavender -> black-grey, MERC brown-grey
-> silvery, PLUT green -> silvery-grey, BRCK grey ->
red-brown, WOOD golden -> brown, CLST pink -> clay
tan, WATR/BRIN/SLTW blues desaturated toward real
water/brine/seawater, colourless gases CO2/O2/H2/CH4/
WTRV faded to faint tints) and 44 fork elements
(RIBO near-white -> riboflavin yellow-orange, INSL/
MELA/SERO/ESTR/TEST/CAFF/MALC/AKET/ISOC tinted
powders -> white, LIMN saturated yellow -> pale,
FESU near-black -> pyrrhotite bronze-brown, APAT
brown -> green apatite, QRTZ cyan -> colourless
quartz, HNO3/FLUO/H2S/OZON gas colours corrected,
GALN/PERM/MALA deepened). Already-correct colours
(CHLO, NO2, BROM, IODN, SULF, CUSO, PDIC, PRUS,
AZUR, ULTR, VERM, flame-test salts) unchanged.
Graphics-function colours (FIRE flame table, CFLM
blue, PLSM violet, LAVA temperature glow) audited
and kept. Colourless substances keep a faint tint
for in-game visibility; deviations noted in
COLOURS.md. Palette before/after screenshots:
`palette-v34-before.png` / `palette-v34-after.png`
(same 48-block scene, v0.33 vs v0.34 binary, not
pushed).

### 34.2 Cross reactions (37 new, original x fork)

37 chemically real reactions between original and
fork elements (plus fork-fork gaps), each a bounded
neighbour scan in the host element with a `//@` line:
chlorine bleaching PLNT, permanganate oxidising
WOOD/SAWD, chlorate/saltpetre + fuel (KCLO/KNO3 +
SAWD/COAL), ANIT + SAWD ANFO-type decomposition,
CITR/OXAL dissolving RUST, BLEA bleaching WOOD to
PAPR, hot SULF + COPR/ZINC/LEAD (sulfide crust,
SPHA, GALN), CHLO/BROM + MAGN, FLUO + SAND to SiF4,
glass/cement batch reactions (CAO/CALC/SODC/BORX/
POTA + SAND -> CNCR/MGLS), SOAP + ACID/SLTW, RUBR +
BENZ, HSO4/HNO3 charring WOOD, OZON damaging PLNT,
AMMO + CO2 urea synthesis, CACL/UREA de-icers,
ALUM/KOH/ZINC + alkali hydrogen, ZEOL softening
SLTW, CHLO + CH4 chlorination, H2S corroding COPR.
Temperature gates checked against host phase
transitions (KNO3 560 K below its 607 K melt, BORX
950 K below 1016 K, POTA 1100 K below 1164 K); no
orphans or dead branches, products are existing
elements/proxies only.

### 34.3 Build + headless tests (v0.34)

- **Build:** Meson `-Dstatic=prebuilt` (existing
  configured build dir), `ninja -j1 powder`:
  **674/674, exit 0, 17m40s, binary 154 MB**; one
  incremental rebuild after moving the glass-batch
  reaction from SODA to SODC (SODA decomposes to
  soda ash above 353 K, long before batch
  temperature): 4/4, exit 0. Element file count
  unchanged at 451, meson element list untouched.
- **Palette scene** (`run-v34-palette/`, Xvfb):
  48 blocks of recoloured elements, screenshot at
  frame 3 with the v0.33 binary
  (`palette-v34-before.png`) and the v0.34 binary
  (`palette-v34-after.png`); 198,888 of 235,008
  pixels differ.
- **Cross-reaction scene** (`run-v34-new/`, Xvfb):
  28 host+partner block pairs, frame 1200, "done",
  no crash; totals 40594 -> 29758 (600) -> 27700
  (1200). Products by frame 1200: SALT 1674, DYST
  628, BRIN 787, GAS 323, ASH 184, SOOT 67, GALN
  65, CNCR 50, GOO 24, POTC 15, PAPR 11, SPHA 84,
  GLAS 5 (MGLS solidifies below 1473 K), H2 5.
  Screenshot `screenshot-v34-600.png`.
- **Micro scene** (`run-v34-micro/`, frame 300,
  "done"): SPHA 0 -> 74 (SULF+ZINC), GLAS 0 -> 22
  (SODC+SAND via MGLS), FATT 4 -> 106 (SOAP+ACID),
  UREA 0 -> 17 (AMMO+CO2), SALT 4 -> 668
  (KCLO+SAWD), H2 2 -> 12 (ALUM+BASE), BRIN 7 ->
  42 (CACL+SNOW).

### 34.4 Totals after v0.34

256 new elements (unchanged; IDs frozen at 451) and
1767 new reactions (1730 + 37). Known limits from
§7.5 otherwise stand; colourless gases/liquids keep
faint visibility tints, and DYST/BMTL/GAS/SALT
remain the dead-tissue/sulfide-crust/SiF4-chloromethane/
soluble-salt proxies for the new cross reactions.

## Round 35 — real-world colours pass 2 + 46 cross reactions, no new elements (v0.35)

Direction unchanged: element IDs frozen at 451, no new
elements this round. Full colour table in
[COLOURS.md](sandbox://workspace/tpt-realistic/COLOURS.md).

### 35.1 Colours (68 elements recoloured)

Pass 2 audited the remaining elements (solids/liquids/
gases, solution and oxidation-state colours, flame and
molten/glow colours, temperature/state-varying graphics
functions). 62 changed: TNT red -> pale yellow, C-4
purple -> off-white putty, snow/ice/fog/rime blues ->
white/pale, PLNT/VINE neon green -> leaf green,
SAWD neon yellow -> wood tan, SLCN pale blue -> dark
grey silicon, TUNG near-black -> steel grey, BGLA/PQRT
matched to GLAS/QRTZ, colourless AMMO/ETHN/SO2/RFRG/
PENT faded to faint tints, LO2 kept genuinely pale
blue and deeper than LNTG, MIRON/MGLS molten glow
yellowed. 6 pass-1 refinements: RIBO is ribose (white),
not riboflavin; INSL is the insulator (ceramic
grey-blue), not insulin; DSTW/FRZW/DEUT blues spread
apart; HNO3 deepened against ACID/HSO4. FIRE flame
table stops corrected to orange-yellow/pale-yellow
core; PLNT leaf and SLCN sparkle tables matched.
Deliberate deviations kept: PSCN/NSCN muted doping
coding, NBLE neon discharge orange, RUBR vulcanised
black, faint tints on colourless substances. Palette
before/after: `palette-v35-before.png` /
`palette-v35-after.png` (same 48-block scene, v0.34 vs
v0.35 binary, not pushed).

### 35.2 Cross reactions (46 new, original x fork)

Audit first: fork element files reference only a subset
of original elements (WATR/ACID/BASE/O2/CO2/SALT heavily;
BANG/BCOL/CNCT/CRMC/DMND/DRIC/GOLD/GUNP/INSL/LNTG/LO2/
MWAX/NBLE/PLEX/PLSM/QRTZ/RFRG/SPNG/TTAN/TUNG/VINE etc.
never). 46 chemically real reactions target those
barely-interacting originals, each a bounded neighbour
scan in the fork host with a `//@` line: hot HSO4/KNO3
oxidising BCOL, KCLO+GUNP friction mixture, HFAC
etching CRMC/CNCT/TTAN/INSL, ACOH/CITR attacking
CNCT/STNE, KOH etching GLAS and alkali-activating
CLST, glass/clinker batch SODC/CAO/BORX + QRTZ,
ALUM/MAGN reducing QRTZ to SLCN, CHLO chlorinating
GOLD/TUNG, PERM oxidising DESL/MWAX, LECI emulsifying
DESL, SODM + ICEI/DEUT, BROM+LITH, IODN/AGNO + MERC,
THIO leaching GOLD, BLEA + WAX/SPNG/PLEX, CHLO pulping
SAWD, NO2 damaging PLNT, CALC dissolving in CBNW,
CAO/KOH carbonating with DRIC, PROP burning in LO2,
KCLO burning DMND, OZON damaging VINE, CACL capturing
FOG, CALH scrubbing CAUS to GYPS, FLUO + NBLE XeF2,
CH4 plasma pyrolysis, KOH hydrolysing BANG and
dissolving in SNOW, CALH stabilising CLST, ZEOL
filtering SMKE. Temperature gates checked against host
phase transitions (KOH 420-480 K below 633 K melt,
ALUM 850 K below 933 K, MAGN 820 K below 923 K, KNO3
520 K below 607 K, BORX 900 K below 1016 K, HSO4
500 K below 610 K); no orphans or dead branches,
products are existing elements/proxies only.

### 35.3 Build + headless tests (v0.35)

- **Build:** Meson `-Dstatic=prebuilt`, `ninja -j1
  powder`: **682/682, exit 0, 17m19s, binary 147 MB**
  (pristine v0.34 tree, for the palette-before shot);
  incremental rebuild after the colour/reaction edits:
  **100/100, exit 0, 3m19s**. Element file count unchanged
  at 451, meson element list untouched.
- **Palette scene** (`run-v35-palette/`, Xvfb): 48
  blocks, screenshot at frame 3 with the v0.34 binary
  (`palette-v35-before.png`) and the v0.35 binary
  (`palette-v35-after.png`); 201,364 of 235,008
  pixels differ.
- **Cross-reaction scene** (`run-v35-new/`, Xvfb): 28
  host+partner block pairs, frame 1200, "done", no
  crash; totals 40182 ->
  30319 (600) -> 28545 (1200). Products by frame 1200:
  SALT 1609, CO2 467, SO2 430, SILV 291, GEL 128,
  BRIN 109, SLCN 82, CNCR 66, GAS 46, MGOX 39,
  MNDX 33, WATR 29, BASE 22, H2 5, ALOX 4, VERM 1
  (MGLS solidifies below 1473 K, so GLAS-side product
  is not counted as MGLS at frame 1200). Screenshot `screenshot-v35-600.png`.
- **Micro scenes** (`run-v35-micro/`, `run-v35-micro2/`,
  frame 300, "done"): micro1
  (PROP+LO2, KCLO+DMND, BLEA+SPNG, OZON+VINE,
  CITR+STNE, CACL+FOG, CALH+CAUS, FLUO+NBLE):
  CO2 0 -> 153, WTRV 0 -> 424, SALT 2 -> 395,
  DYST 3 -> 115, BRIN 0 -> 203, GYPS 2 -> 106,
  GAS 0 -> 82. micro2 (CH4+PLSM, SODM+DEUT,
  KOH+BANG, BLEA+PLEX, PERM+MWAX, KOH+CLST,
  CALH+CLST, KOH+SNOW, ZEOL+SMKE, HFAC+INSL):
  BASE 5 -> 730, SALT 0 -> 592, MNDX 0 -> 168,
  CNCR 0 -> 108, WATR 0 -> 287, DYST 1 -> 61,
  BRIN 0 -> 16, GAS 1 -> 52, H2 10 -> 25.
  micro3 (CHLO+SAWD, NO2+PLNT, KOH+DRIC,
  IODN+MERC, high-contact layout): CELL 1 -> 938,
  DYST 0 -> 113, VERM 178 -> 819, BRIN 0 -> 106,
  POTA 8 at frame 1 (none seeded; partly consumed
  again by frame 300).

### 35.4 Totals after v0.35

256 new elements (unchanged; IDs frozen at 451) and
1813 new reactions (1767 + 46). Known limits from
§7.5 otherwise stand; colourless gases/liquids keep
faint visibility tints, and SALT/BRIN/GAS/DYST/GEL/
VERM/CNCR remain the soluble-salt/solution/volatile-
fluoride/dead-residue/emulsion/scarlet-HgI2/clinker
proxies for the new cross reactions.

## Round 36 — real-world colours pass 3 + 46 cross reactions, no new elements (v0.36)

Direction unchanged: element IDs frozen at 451, no new
elements this round. Full colour table in
[COLOURS.md](sandbox://workspace/tpt-realistic/COLOURS.md).

### 36.1 Colours (91 elements recoloured + 9 graphics functions)

Pass 3 found coverage essentially complete for
clearly-wrong colours (remaining saturated elements are
fictional/electronics coding, pigments, or genuinely
saturated substances), so it fixed the last wrong
values (POLO olive -> silvery-grey, LIFP light olive ->
dark grey-green, ADEN/GUAN/CYST/TRYP/MALT cream/tan ->
white) and distinguishability conflicts among
co-occurring elements: identical PYRT/CHAL, RESN/BRAS,
ANTM/INDI/NICK/CADM and MERC/TITN/SOLD/ZIRC silver
clusters, LEAD/SLCN, GRPH/GUNP, KCLO/ANIT, NH4C/POTA,
UREA/SODA, TIOX/ZNOX/BORC, STEA/STAR, PALA/CELL,
ETRD/INST, colourless ACET/ETOH/MTOH liquids and the
faint-tint gas cluster (AMMO/SO2/ETHN/PRPE/PROP/BUTN/
N2OX/CMON/H2/O2/CH4/WTRV spread by hue/lightness),
plus white-powder cluster spread by warmth/lightness
only. Graphics functions: BASE saturated-blue override
(#334CD8 family) -> pale caustic tints, ACID
concentration brightening softened, GEL viscosity
orange->blue softened to cream->grey-blue, SMKE/POLO
graphics greys aligned to Colour, LITH flame orange ->
crimson, PLNT/VINE scorch magenta -> brown and frost
cyan -> white, WOOD frost blue -> white. Deliberate
deviations kept: fictional/electronics coding,
PSCN/NSCN doping coding, NBLE discharge orange, RUBR
vulcanised black, GEL viscosity coding, Renderer
data-visualisation colour modes, faint tints on
colourless substances. Palette before/after:
`palette-v36-before.png` / `palette-v36-after.png`
(same 48-block scene, v0.35 vs v0.36 binary, not
pushed); 184,892 of 235,008 pixels differ.

### 36.2 Cross reactions (46 new, original x fork + fork-fork)

Audit first: fork files reference WATR/ACID/BASE/O2/
CO2/SALT heavily, while RBDM/NITR/PLEX/DUST/GUNP/
METL/BRCK/ROCK/IGNT/POLO/SLCN/PTNM/GOLD/MERC/LITH/
LO2/SNOW/ICEI/FOG/GEL/SOAP/SEED/VINE/WAX/SPNG/DEUT
etc. were barely touched. 46 chemically real reactions
target those, each a bounded neighbour scan in the fork
host with a `//@` line: snow/ice chemistry
(SODM/ETOH/HSO4/CAO + SNOW, GLYC antifreeze + ICEI),
halogens + RBDM/METL/GOLD/MERC, oxidiser + fuel
(PERM+GUNP, KCLO+DUST/IGNT, HPOX+DUST), HNO3 + DUST/
COAL/POLO, KOH + WOOD (440-600 K kraft pulping, below
633 K melt)/NITR/SPNG/SLCN/ROCK (alkali-silica gel),
ACET dissolving PLEX binder, SULF + METL (hot)/SILV
tarnish/LITH, HFAC etching BRCK/ROCK, SODC flux
remelting BGLA (>1000 K), PERM + COAL, PINN dissolving
WAX, HPOX + YEST, MAPH + VINE, KNO3 + SEED priming,
CACL + SOAP scum, BORX + GEL slime (PSTE product;
PSTS reverts to PSTE at ambient pressure, caught in
testing), AGIO cloud-seeding FOG to SNOW, ZEOL
desiccant FOG, CACA + DEUT, platinum catalysis
(HPOX + PTNM, CMON + PTNM >450 K), CH4 + LO2 rocket
pair, and fork-fork ASCO + PERM/PDIC redox, CUSO +
GLUC Fehling test (>340 K), WOOL + PERM. Temperature
gates checked against host phase transitions (KOH
440-600 K below 633 K, SODC 1000 K with no transition,
SULF 500 K, CMON 450 K, CUSO 340 K); no orphans or
dead branches, products are existing elements/proxies
only (SALT halides, SOOT Ag2S, FERO Cu2O, GEL
chromium(III)/silicate, DYST residues).

### 36.3 Build + headless tests (v0.36)

- **Build:** Meson `-Dstatic=prebuilt`, `ninja -j1
  powder`: pristine v0.35 tree **682/682, exit 0**
  (first run interrupted by a service restart at
  ~287/682; resumed run 316/316 in 9m27s; binary
  147 MB, for the palette-before shot); incremental
  rebuild after colour/reaction edits: **120/120,
  exit 0, 3m33s**; one-file product fix rebuild 3/3.
  Element file count unchanged at 451, meson element
  list untouched.
- **Palette scene** (`run-v36-palette/`, Xvfb): 48
  blocks, screenshot at frame 3 with the v0.35 binary
  (`palette-v36-before.png`) and the v0.36 binary
  (`palette-v36-after.png`); 184,892 of 235,008
  pixels differ.
- **Cross-reaction scene** (`run-v36-new/`, Xvfb): 28
  host+partner block pairs, frame 1200, "done", no
  crash; totals 40176 -> 25092 (600) -> 20035 (1200).
  Products by frame 1200: SALT 2440, NO2 668, BASE
  453, CO2 425, BRIN 403, DYST 502, O2 262, GAS 93,
  WATR 68, KNO3 59, WTRV 59, GEL 44 (MGLS solidifies
  to GLAS, CALH/CELL/POTA verified in micro3).
  Screenshot `screenshot-v36-600.png`.
- **Micro scenes** (frame 300, "done"): micro1
  (PERM+GUNP, KCLO+DUST, HPOX+DUST, SULF+SILV,
  HNO3+COAL, MAPH+VINE, KNO3+SEED, CMON+PTNM,
  BROM+GOLD, SULF+LITH, HNO3+POLO, CH4+LO2):
  FIRE 0 -> 371, SOOT 2 -> 100, NO2 1 -> 172,
  CO2 1 -> 112, PLNT 93 -> 400, SALT 2 -> 203.
  micro2 (KCLO+IGNT, KOH+ROCK, ASCO+PERM, CUSO+GLUC,
  ASCO+PDIC, WOOL+PERM): GEL 3 -> 276, DYST 2 -> 531,
  MNDX 1 -> 270, FERO 0 -> 23, SALT 1 -> 9.
  micro3 (KOH+WOOD, BORX+GEL, CAO+SNOW, GLYC+ICEI,
  SODC+BGLA, ETOH+SNOW): CELL 0 -> 6, POTA 0 -> 32,
  PSTE 2 -> 65, GLAS 0 -> 21 (MGLS solidified),
  WTRV 0 -> 11.

### 36.4 Totals after v0.36

256 new elements (unchanged; IDs frozen at 451) and
1859 new reactions (1813 + 46). Known limits from
§7.5 otherwise stand; colourless gases/liquids keep
faint visibility tints, and SALT/SOOT/FERO/GEL/DYST/
PSTE remain the halide/silver-sulfide/copper(I)-oxide/
chromium(III)-silicate/residue/slime proxies for the
new cross reactions.

## Round 37 — real-world colours pass 4 (final sweep) + 42 cross reactions, no new elements (v0.37)

Direction unchanged: element IDs frozen at 451, no new
elements this round. Full colour table in
[COLOURS.md](sandbox://workspace/tpt-realistic/COLOURS.md).

### 37.1 Colours (30 elements recoloured + 2 graphics functions)

Pass 4 was a final sweep and honestly found almost
nothing left: after passes 1-3 (237 elements changed)
no clearly-wrong hues remain - remaining saturated
elements are fictional/electronics coding, pigments,
flame/discharge colours, or genuinely saturated
substances. The 30 changes are distinguishability
debt only: four amino acids still pure white identical
to SALT/PHOT (GLUT/GLYN/PROL/SERI softened), pass-3
spreads that landed on another element's exact value
(DURL=MAGN, HQON=DOPA, TRYP=KAOL), the last exact-
duplicate white/off-white clusters (AMSU/LIPF/POLY,
STAR/THYR, BORX/UREA, VANL/VITD, CAMP/MALC,
BORC/CALH, ALAN/PHEN, CREA/PAPR, CYTS/MGOX/SODA,
DEOX/PLST/RIBO, FUMA/TEFL, AKET/BNIT/CAO/SEPR/URAC,
BANG/LIMN, TYRO/WHOL) spread by lightness/warmth
only, RBDM/KOH neutral greys warmed, BISM pink
deepened. Remaining exact duplicates are deliberate
coding pairs (shields/spawn, stickmen, BOMB/EMBR,
SALT/PHOT pure white, fictional pairs). Graphics:
CBNW blue speckle (z*8, up to +152 blue) softened to
z*3; SPNG wet-darkening blue floor 20 -> 40 so soaked
sponge darkens brown-grey instead of blue-shifting.
All other graphics functions re-audited and kept.
Palette before/after: `palette-v37-before.png` /
`palette-v37-after.png` (same 48-block scene, v0.36
vs v0.37 binary, not pushed); 130,326 of 235,008
pixels differ.

### 37.2 Cross reactions (42 new, original x fork + fork-fork)

Audit first (PT_ references from fork files): original
elements BANG/CAUS/CBNW/CRMC/DMND/IGNT/INSL/NBLE/
NITR/TTAN/TUNG (1 host each) and BCOL/CLST/CNCT/
DESL/DEUT/DRIC/GUNP/LO2/PLEX/RBDM/ROCK/SPNG/VINE
(2 hosts) were barely touched; several candidates
were already implemented and dropped (KOH+BANG,
HFAC+CRMC/INSL/TTAN, FLUO+NBLE/SLCN, BLEA+SPNG/WOOD,
SULF+MERC, OXAL+RUST, KCLO+COAL, CHLO+GOLD, ZEOL+
SMKE, KOH+GLAS, CACL+FOG, ACOH+CNCT, SODM+DEUT,
CALH+CAUS). 42 chemically real reactions target the
gaps, each a bounded neighbour scan in the fork host
with a `//@` line: lime softening (CAO+CBNW -> CALC),
diamond oxidation (O2+DMND >1100 K), permanganate/
chlorate/peroxide ignition (PERM+IGNT, KCLO+BCOL/
DESL, HPOX+GUNP), peroxide tungsten etch and seed
priming (HPOX+TUNG/SEED), acid clay activation and
sawdust hydrolysis (HSO4+CLST/SAWD -> GLUC), ozone
cracking (OZON+DESL/OIL), magnesium burning in dry
ice (MAGN+DRIC >850 K, below 923 K melt), hydrogen/
liquid-oxygen rocket pair and platinum catalysis
(H2+LO2, H2+PTNM), alkali hydrolysis/saponification/
silicate formation (KOH+PLEX/MWAX, KOH+QRTZ/SAND
500-620 K below 633 K melt -> GEL water glass),
halogen-rubidium/metal/lithium/gas chlorination
(CHLO+RBDM/BMTL/LITH/GAS, IODN+RBDM), soda flux
smelting/glazing (SODC+ROCK/CRMC >1100 K -> MGLS,
solidifying to GLAS) and nitroglycerin hydrolysis
(SODC+NITR), copper fungicide/phytotoxicity
(CUSO+VINE/PLNT), HF etching (HFAC+BGLA/STNE),
limonene wax solvent, urea de-icer snowmelt, vinegar
soap curdling and carbonate stone fizz (ACOH+SOAP/
STNE), silver chloride precipitation from saltwater
(AGNO+SLTW -> AGCL+BRIN), bleach oxidation/herbicide
(BLEA+DUST/VINE), acetone TNT desensitisation,
ethanol rosin dissolution, thiosulfate dechlorination
(THIO+BLEA), calcium chloride ice melting. Temperature
gates checked against host phase transitions (MAGN
850<923 K, KOH 500-620<633 K, O2/SODC no high
transition); no orphans or dead branches, products
are existing elements/proxies only (SALT halides,
GEL silicate, DYST residues).

### 37.3 Build + headless tests (v0.37)

- **Build:** Meson `-Dstatic=prebuilt` (`/tmp/luapc`
  recreated pointing at the tpt-libs prebuilt bundle,
  meson/ninja from ~/.local/bin), `ninja -j1 powder`:
  pristine v0.36 tree **684/684, exit 0, 14m54s**
  (binary 58 MB, for the palette-before shot);
  incremental rebuild after colour/reaction edits:
  **56/56, exit 0, 1m23s**; one-file rate fix rebuild
  exit 0. Element file count unchanged at 451, meson
  element list untouched.
- **Palette scene** (`run-v37-palette/`, Xvfb): 48
  blocks, screenshot at frame 3 with the v0.36 binary
  (`palette-v37-before.png`) and the v0.37 binary
  (`palette-v37-after.png`); 130,326 of 235,008 pixels
  differ.
- **Cross-reaction scene** (`run-v37-new/`, Xvfb): 28
  host+partner block pairs, frame 1200, "done", no
  crash; totals 40628 -> 27543 (600) -> 25900 (1200).
  Products by frame 1200: SALT 2931, WTRV 1086, DYST
  477, CO2 456, SOAP 250, MWAX 166, WATR 133, AGCL
  48, BRIN 45, FIRE 44, GLYC 36, MNDX 30, PLNT 30,
  KNO3 26, GAS 20, DSTW 15 (CALC/GLUC/FATT verified
  in micro2). Screenshot `screenshot-v37-600.png`.
- **Micro scenes** (frame 300, "done"): micro1
  (O2+DMND, MAGN+DRIC, KOH+QRTZ/SAND, SODC+ROCK/
  CRMC, H2+PTNM, CHLO+GAS, CUSO+PLNT, HFAC+STNE,
  ACOH+STNE, BLEA+VINE): CO2 0 -> 87, GEL 0 -> 54,
  SALT 5 -> 2139, MGOX 0 -> 2, DYST 8 -> 38.
  micro2 (CAO+CBNW, HSO4+SAWD, ACOH+SOAP, SODC+ROCK/
  CRMC, MAGN+DRIC): CALC 0 -> 11, GLUC 1 -> 22,
  FATT 1 -> 320, GLAS 0 -> 30 (MGLS solidified),
  WATR 0 -> 91.

### 37.4 Totals after v0.37

256 new elements (unchanged; IDs frozen at 451) and
1901 new reactions (1859 + 42). Known limits from
§7.5 otherwise stand; colourless gases/liquids keep
faint visibility tints, real whites stay white
(spread by warmth/lightness only), and SALT/GEL/DYST
remain the halide/silicate/residue proxies for the
new cross reactions. Colour audit is now complete:
passes 1-4 changed 267 elements; remaining exact
colour duplicates are deliberate coding pairs only.

## Round 38 — cross reactions focus, no new elements (v0.38)

Direction unchanged: element IDs frozen at 451, no new
elements this round. Colour audit stands complete
(passes 1-4, 267 elements changed; pass-5 note in
[COLOURS.md](sandbox://workspace/tpt-realistic/COLOURS.md)
records no genuine remaining errors and no colour
changes in v0.38, so no palette screenshots).

### 38.1 Cross reactions (47 new, original x fork + fork-fork)

Audit first (PT_ references from fork files, and
reverse references from partner files): original
elements CNCT/BRCK/GOO/INSL/SPNG/PSTE/BANG/CBNW/
CAUS/RIME/FOG/SMKE/VINE/GOLD/TUNG/TTAN/LO2/IGNT/
NITR/PLEX/GUNP/MWAX (0-4 fork hosts each) and fork
elements ANIT/PALL (1 host each) were barely
touched; several candidates were already implemented
and dropped (SODM+DEUT, THIO+GOLD, ANIT+OIL,
N2OX+H2/CH4, PALL+CMON/HPOX, MOLY+O2/FLUO/CHLO,
PYRT/GALN/SPHA/CHAL roasting, CASS+COAL,
BAUX+KOH/HSO4, SILK/LETH+BLEA, CACA+HSO4,
ANTM/BISM/STRN/SELN halogenation, PROP/BUTN+CHLO,
PENT+OZON). 47 chemically real reactions target the
gaps, each a bounded neighbour scan in the fork host
with a `//@` line: concrete/brick/insulator attack
(HSO4/HNO3/KOH/CACL + CNCT, HSO4 + BRCK, KOH/SODC +
INSL), goo/sponge/paste oxidation and dissolution
(PERM/OZON + GOO, PERM/HPOX/ACET + SPNG, PERM +
PSTE), explosive/fuel desensitisation and ignition
(SODC + BANG, PERM/KCLO/ETOH + NITR, HPOX + IGNT,
KCLO/HNO3 + MWAX, HNO3 + GUNP, HSO4/KCLO + PLEX),
liquid-oxygen pairs (ALUM/MAGN/BUTN/BENZ/H2S + LO2),
carbonated-water and caustic-gas neutralisation
(CALH/KOH/SODC + CBNW, AMMO/KOH/SODC + CAUS),
frost/fog/smoke/vine (CACL/CAO + RIME, HSO4 + FOG
hygroscopic absorption with acid remaining, OZON +
SMKE, CAO + SMKE flue-gas scrubbing, HNO3/KNO3 +
VINE), volatile halide formation and gold leaching
(FLUO + TUNG -> WF6 gas proxy, CHLO + TTAN -> TiCl4
gas proxy, IODN + GOLD), ANFO (ANIT + DESL hot) and
catalysis (AMMO + PTNM Ostwald >800 K, H2 + PALL,
catalyst remains). Temperature gates checked against
host phase transitions (KOH 500-620 K below 633 K
melt, SODC >1100 K with no transition, ANIT >500 K
following the ANIT+OIL precedent, AMMO >800 K with
no transition); no orphans or dead branches, products
are existing elements/proxies only (SALT halides/
nitrates/bicarbonate, GEL silicate, GAS volatile
halides, DYST residues).

### 38.2 Build + headless tests (v0.38)

- **Build:** Meson `-Dstatic=prebuilt` (`/tmp/luapc`
  present, meson/ninja from ~/.local/bin, PYTHONPATH
  user site-packages), `ninja -j1 powder`:
  **682/682, exit 0, 17m39s**, binary 147 MB.
  Element file count unchanged at 451, meson element
  list untouched. `build/` removed after testing.
- **Cross-reaction scene** (`run-v38-new/`, Xvfb): 28
  host+partner block pairs, frame 1200, "done", no
  crash; totals 40599 -> 26719 (600) -> 26442 (1200).
  Products by frame 1200: SALT 2999, NO2 1761, CO2
  776, DYST 309, MNDX 279, GYPS 182, BRIN 72, CALC
  46, GAS 36, WATR 31, FIRE 5, DSTW 4. Screenshot
  `screenshot-v38-600.png` (not pushed).
- **Micro scenes** (frame 300, "done"): micro
  (KOH+CNCT/INSL, SODC+INSL, ANIT+DESL, AMMO+PTNM,
  ALUM/MAGN/BUTN/BENZ/H2S+LO2, HSO4+FOG, OZON+SMKE):
  GEL 0 -> 56, GLAS 0 -> 43 (MGLS solidified), SALT
  0 -> 918, CO2 5 -> 775, WTRV 0 -> 785, SO2 3 ->
  205, DSTW 0 -> 32, O2 89 -> 2131, MGOX 1 -> 7
  (NO2 from AMMO+PTNM not observed in-scene; gas
  dispersion). micro2 (CAO+SMKE, HNO3/KNO3+VINE,
  FLUO+TUNG, CHLO+TTAN, IODN+GOLD, H2+PALL): GYPS
  0 -> 15, DYST 3 -> 74, POTA 1 -> 10, PLNT 135 ->
  1663, SALT 7 -> 170, GAS 4 -> 77, WATR 1 -> 68.

### 38.3 Totals after v0.38

256 new elements (unchanged; IDs frozen at 451) and
1948 new reactions (1901 + 47). Known limits from
§7.5 otherwise stand; SALT/GEL/GAS/DYST remain the
halide-nitrate-bicarbonate/silicate/volatile-halide/
residue proxies for the new cross reactions. Colour
audit is complete: passes 1-4 changed 267 elements,
pass 5 (v0.38) found no genuine remaining errors and
changed nothing.
