# REALISM — Area 1: Liquids & Fire Physics

Fork: `~/workspace/tpt-realistic/` (The Powder Toy v100.1, tag v100.1.400).
No element IDs or names were changed, so old saves still load.

## Files changed / created

| File | Change |
|---|---|
| `src/simulation/RealisticLiquids.h` | **Created.** Central data table + helpers (see below). |
| `src/simulation/elements/WATR.cpp` | HeatCapacity 2.0; cohesion call in `update()`. |
| `src/simulation/elements/DSTW.cpp` | HeatCapacity 2.0; cohesion call in `update()`. |
| `src/simulation/elements/SLTW.cpp` | Loss 0.95 → 0.94; HeatCapacity 2.0; cohesion call in `update()`. |
| `src/simulation/elements/OIL.cpp` | Loss 0.95 → 0.88; Weight 20 → 26; HeatCapacity 0.8; **new** `update()` with temperature-dependent viscosity drag + cohesion (strength 0.5). |
| `src/simulation/elements/LAVA.cpp` | Loss 0.80 → 0.70; Gravity 0.15 → 0.10; Weight 45 → 60; HeatCapacity 1.3. |
| `src/simulation/elements/FIRE.cpp` | Lava viscosity drag in `Element_FIRE_update` (`PT_LAVA` case); flame fuel/oxygen/pressure logic after the neighbour scan; hot-flame → ember (SMKE at 600 K) on death. |
| `src/simulation/elements/SMKE.cpp` | **New** `update()`: hot-smoke ember ignition of fuel; cold smoke clears twice as fast. |
| `src/simulation/elements/WOOD.cpp` | Autoignition in `update()`: temp > 600 K + pressure > −5 → FIRE (chance 1/200 per frame). |
| `src/simulation/elements/GUNP.cpp` | **Not changed by Area 1.** Area 4 edited it concurrently (Flammable 600 → 400, added `RealisticChemistry.h`); that change already covers the fuel-side realism, so no edit was made here to avoid clobbering it. |
| `src/simulation/elements/STMH.cpp` | **Does not exist** in v100.1 (steam is WTRV). Nothing to change. |
| `src/simulation/elements/BOMB.cpp`, `BANG.cpp` | **Not touched.** Explosion pressure falloff is Area 4's job. |

Other files modified in this fork (`ACID.cpp`, `CO2.cpp`, `O2.cpp`, `THRM.cpp`,
`Renderer.cpp`, `RendererSettings.h`, `RealisticChemistry.h`, `RealisticThermal.h`,
`REALISM-chemistry.md`, `REALISM-visuals.md`) belong to other areas and were not
touched by Area 1. `ACID` appears in the table below as a data entry only.

## What `RealisticLiquids.h` contains

Real values are cited in the header comments with sources; the game uses
**game-scale approximations** that preserve ordering and temperature trends,
not lab values.

| Element | Real density | Real viscosity | Real spec. heat | Game mapping |
|---|---|---|---|---|
| WATR | 998 kg/m³ [W1] | 1.002 mPa·s @20 °C [W1] | 4186 J/kg/K [W1] | Loss 0.95 (ref), Weight 30, HeatCapacity 2.0 |
| DSTW | 998 kg/m³ [W1] | 1.002 mPa·s [W1] | 4186 J/kg/K [W1] | Same as WATR |
| SLTW | ~1025 kg/m³ [W2] | ~1.08 mPa·s [W2] | ~3990 J/kg/K [W2] | Loss 0.94, Weight 35, HeatCapacity 2.0 |
| OIL (crude) | ~870 kg/m³ [O1] | ~50 mPa·s mid-range, 10–1000+ [O1] | ~1900 J/kg/K [O1] | Loss 0.88 + temp drag 0.90–0.99, Weight 26, HeatCapacity 0.8 |
| LAVA (basalt) | ~2700 kg/m³ [L1] | 10² Pa·s @1200 °C → 10⁵ Pa·s near solidus [L1] | ~1000 J/kg/K [L1] | Loss 0.70 + temp drag 0.55–0.98, Weight 60, HeatCapacity 1.3 |
| ACID (H₂SO₄, table only) | ~1840 kg/m³ [A1] | ~24 mPa·s @25 °C [A1] | — | No code change |

Sources: [W1] CRC Handbook / NIST WebBook (water); [W2] UNESCO equation of
state, Millero & Poisson (seawater); [O1] Speight, *Handbook of Petroleum
Product Analysis*; API data (crude oil); [L1] Kilburn, *Lava Flows*;
Cashman & Sparks, J. Volcanol. (basalt lava); [A1] CRC Handbook (sulfuric
acid); [F1] Babrauskas, *Ignition Handbook* (wood autoignition ~300 °C);
[F2] Urbanski, *Chemistry and Technology of Explosives* (black powder
carries its own oxidiser, KNO₃).

Helpers in the header:

- `LavaViscosityDrag(tempK)` — 0.98 at ≥1673 K (1400 °C) → 0.55 at
  ≤1023 K (750 °C, just above the 973 K solidus). Applied in
  `Element_FIRE_update` because LAVA shares FIRE's update function.
- `OilViscosityDrag(tempK)` — 0.90 at ≤20 °C → 0.99 at ≥100 °C.
- `ApplyLiquidCohesion(parts, i, x, y, type, pmap, strength)` — the
  surface-tension stand-in (see "Still simplified").

### Why Loss / velocity damping, not a new solver

Liquid sideways spread in `Simulation::update_particles` is driven by
particle velocity and a hardcoded search range (`rt` = 30/10) that is **not**
per-element. Rewriting the solver was out of scope and risky, so viscosity
is expressed through the existing per-frame velocity retention
(`parts[i].vx *= elements[t].Loss`, applied every frame before `update()`)
plus an extra temperature-dependent multiplier in `update()`. Effective
per-frame retention: water 0.95, cold oil ≈ 0.88 × 0.90 ≈ 0.79,
hot oil ≈ 0.87, hot lava ≈ 0.70 × 0.98 ≈ 0.69, cold lava ≈ 0.70 × 0.55
≈ 0.39. The ordering water > oil > lava, and hot > cold, is therefore
visible in-game.

## Fire

- **Fuel + oxygen.** `Element_FIRE_update` now tracks, during its existing
  radius-2 neighbour scan, whether any flammable neighbour (`nearFuel`) or
  O₂ particle (`nearO2`) is adjacent. After the scan, for a particle that
  is still FIRE:
  - no fuel nearby → flame cools 4 K/frame towards a 400 K floor and loses
    1 extra life/frame (temperature falloff with distance from fuel);
  - O₂ nearby → 1/30 chance per frame to gain 1 life (oxygen feed);
  - ambient pressure < −20 with no O₂ nearby → loses 2 extra life/frame
    (suffocation in near-vacuum).
  - Ambient air is still implicit: a fire in plain air burns normally.
    Only a near-vacuum starves it, and only O₂ *particles* feed it.
  - The ignition chance itself (`Flammable/1000` per neighbour) is unchanged.
- **Embers.** A flame dying while still ≥625 K now becomes SMKE at 600 K
  with life 200–269 instead of vanishing. 600 K is deliberately just below
  SMKE's re-ignition point (625 K → FIRE), so the ember does not
  immediately re-ignite itself, but the new SMKE `update()` lets hot smoke
  (>550 K, in open air) ignite adjacent fuel (chance `Flammable/4000` per
  neighbour per frame), like a spark landing on kindling.
- **Smoke.** Cold smoke (<320 K) loses 1 extra life/frame, so cold smoke
  clears about twice as fast instead of lingering.
- **Wood (fuel side only).** Autoignition above 600 K (~327 °C, cf. real
  ~300 °C [F1]) when pressure > −5 (oxygen available), chance 1/200 per
  frame. Wood's existing charcoal conversion (>773 K, pressure ≤ −10) and
  all other wood chemistry are untouched (Area 4).
- **Gunpowder (fuel side only).** No change by Area 1 — see table above.
  (Black powder's own oxidiser [F2] is already expressed by
  `Explosive = 1`, which lets FIRE ignite it with no surrounding space.)
- **Explosions.** Not touched. BOMB/BANG and the pressure kick on
  explosive ignition are Area 4's.

## Surface tension — what it is and is not

`ApplyLiquidCohesion` is a **heuristic, not real surface tension**: a
liquid particle with 1–4 same-type neighbours in its 3×3 neighbourhood
(edge of a droplet / free surface) gets a small velocity nudge
(0.03 px/frame² × strength) toward the centroid of those neighbours.
Bulk particles (5+ neighbours) and lone particles are untouched. Cost is
8 pmap lookups per particle per frame. Strength 1.0 for water/seawater
(0.0728 N/m [W1]), 0.5 for oil (~0.025–0.030 N/m). Effect: small droplets
hold together and free surfaces smooth instead of spraying apart. It does
not model curvature pressure, contact angles, or a meniscus at walls.

## Lava cooling to stone — unchanged engine behaviour, now visible

Solidification was already in the engine (`Simulation::TransitionPhase`:
LAVA → STNE below 973 K, and `life = (temp − 700)/7`). Area 1 makes the
*approach* to that point visible: as lava cools its flow drag falls to
0.55, so a cooling flow visibly stiffens and crusts before it turns to
stone. Lava Weight 45 → 60 also makes it sink through water/oil while
molten, as the densest liquid here.

## What is still simplified

- Viscosity ratios are compressed by orders of magnitude (see table); lava
  is not 10⁵× slower than water, only ~2–3× slower per frame in effect.
  True rheology (yield stress, shear-thinning) is not modelled.
- The sideways-spread search range (`rt`) in `Simulation.cpp` is still
  global, not per-element; a future change could scale it by viscosity.
- No real surface tension, contact angle, or capillary action.
- Fire still has no explicit oxygen field: ambient air is implicit, and
  only O₂ particles / pressure stand in for oxygen availability.
- HeatCapacity values (2.0 / 0.8 / 1.3) are compressed ratios, not the real
  volumetric values (4.19 / 1.65 / 2.7 MJ/m³/K).
- Lava Weight 60 is a deliberate compromise, not the full density ratio
  (~81 vs water 30), to avoid excessively aggressive displacement.

## Verification done (no full build)

- `g++ -std=c++20 -fsyntax-only` passes for all 8 edited files
  (OIL, WATR, DSTW, SLTW, LAVA, FIRE, SMKE, WOOD) and for
  `RealisticLiquids.h` standalone. The project builds with
  `cpp_std=c++20`; an earlier `-std=c++17` attempt failed only on an
  unrelated upstream header (`src/graphics/Pixel.h`, `constexpr` defaulted
  constructor), which the project's own C++20 setting accepts.
- A syntax check needed the build-generated `ElementNumbers.h`, which was
  regenerated into `/tmp/gen/` from `src/simulation/elements/meson.build`
  using the same rule as `src/meson.build` (195 elements); nothing was
  written into the source tree for this.
- No full build was attempted (no meson/SDL2 setup on this VM); a build
  agent must still compile and run the game.

## Expected manual test scenes

1. **Oil vs water race.** Two identical ramps / flat trays, one WATR, one
   OIL, released at the same time. Water visibly outruns oil; oil pools
   thicker and spreads slower. Heated oil (e.g. placed on HEAC or pre-heated
   with the heat tool) spreads noticeably faster than cold oil.
2. **Oil floats.** Pour OIL onto WATR: oil stays on top (Weight 26 < 30).
3. **Lava flow.** Pour LAVA on a slope: hot lava creeps slowly; as it cools
   (place a small amount and wait, or cool with WATR nearby) it stiffens,
   stops, and turns to STNE below 973 K. Lava sinks through water/oil.
4. **Water droplets.** Flick a few isolated WATR particles into the air
   (spray tool, small brush): droplets hold together better and surfaces
   look smoother than before; no change to bulk pooling.
5. **Fire needs fuel.** Light a single FIRE particle in open air: it cools
   and dies quickly (a few dozen frames). Light FIRE on WOOD/OIL: sustained
   burning. FIRE surrounded by O₂ lasts longer than the same fire in plain air.
6. **Fire suffocates.** Light FIRE on WOOD inside a sealed box, then pump
   the box to low pressure (or use the vacuum tool / BHOL): the flame dies
   much faster than the same setup at normal pressure.
7. **Embers.** Burn a WOOD pile and watch the end of the fire: hot smoke
   drifts, and where it touches unburnt WOOD it can start a new flame.
   Cold smoke from an old fire clears faster than before.
8. **Wood autoignition.** Heat a WOOD block with HEAC (no flame) past
   ~600 K: it catches fire on its own. The same block in a vacuum (pressure
   < −5) does not autoignite.
9. **Save compatibility.** Load an old v100.1 save containing WATR/OIL/LAVA/
   FIRE: it loads (IDs and names unchanged); behaviour follows the new
   values above.
