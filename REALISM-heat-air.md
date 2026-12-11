# Realism — Heat & Air (Area 2)

Fork: The Powder Toy v100.1 (`~/workspace/tpt-realistic/`). No build has been
run on these changes yet; a separate build agent compiles and tests.

## 1. What changed (file + function)

### Created: `src/simulation/RealisticThermal.h`
Data-driven thermal properties table plus the game exchange-rate math.
Namespace `RealisticThermal`. Contents:

- `ThermalProps { density, specificHeat, conductivity, meltC, boilC }`
  (SI units; melt/boil in Celsius; `kNoTransitionC` where a material has no
  such transition in the modelled range).
- `VolumetricHeatCapacity()` = rho * cp; `ThermalDiffusivity()` = k / (rho*cp);
  `InterfaceConductivity(k1, k2)` = harmonic mean, so the poorer conductor
  limits a pair (series thermal resistance).
- `PropsForType(int type)` — table lookup for 15 common materials; `nullptr`
  if unlisted. `FallbackProps(heatConduct)` — for unlisted types, iron-like
  rho/cp with k scaled by vanilla `HeatConduct/251`, preserving vanilla
  ordering. Approximate by construction.
- `ExchangeFraction(aPair)` — per-pair, per-frame exchange fraction:
  `0.25 * sqrt(aPair / a_iron)`, clamped to 0.25. See §4 for why sqrt().

Values are in the header with per-material source notes (§3).

### Edited: `src/simulation/Simulation.cpp`
- Added `#include "RealisticThermal.h"`.
- `SimulationImpl::TransitionPhase()` — **heat transfer code only**
  (was ~lines 2452–2526). The rest of the 3,994-line file is untouched.
  - Neighbour conduction replaced: vanilla snapped the whole 8-neighbour
    group to one heat-capacity-weighted equilibrium temperature whenever a
    `HeatConduct/250` chance fired — that made wood conduct almost as fast
    as metal (WOOD `HeatConduct` 164 vs METL 251). Now each conducting
    neighbour pair exchanges heat Fourier-law style: flux proportional to
    interface conductivity (harmonic mean of the two k values) times the
    temperature difference, each particle's temperature change is that flux
    divided by its volumetric heat capacity (rho*cp), and both particles
    move the same fraction of the way towards their pair equilibrium
    temperature (energy-weighted by rho*cp). The exchange conserves energy
    exactly per pair (up to float rounding and the `MIN_TEMP`/`MAX_TEMP`
    clamps) and can never overshoot, so the explicit update is stable.
  - The neighbour eligibility rules are unchanged (heat insulators,
    FILT/BRAY/BIZR, ELEC/DEUT, HSWC/FILT special cases).
  - The vanilla `HeatConduct/250` chance gate no longer gates neighbour
    conduction (it is now the physics, not a dice roll). It still gates the
    **air** heat exchange (`hv`), so ambient heating/cooling rates are
    unchanged. GEL's variable insulation (`gel_scale = tmp*2.55`) is
    preserved by scaling the exchange fraction for GEL.
  - `pt` (used by the phase-transition checks below the block) is now the
    particle's **own** post-exchange temperature. Vanilla used the whole
    neighbourhood's equilibrium temperature; per-particle temperature is
    the correct quantity now that conduction is gradual.
  - The pressure-adjusted boiling/condensing point (`ctemph`/`ctempl -=
    2*pv`) is unchanged.
- Phase transitions: **no transition temperature was changed in this area**
  (see §5 for verification results and the one deliberate non-change).

### Edited: `src/simulation/Air.cpp`
- `Air::update_air()` — new pressure-diffusion pass between the
  "pressure adjustments from velocity" loop and the "velocity adjustments
  from pressure" loop. Each interior cell is blended 5% towards the mean
  of its four neighbours (`AIR_PRESSURE_SMOOTH = 0.05f`, file-local const
  next to `advDistanceMult`). A pure checkerboard (+a/-a) mode loses ~10%
  of its amplitude per frame (its neighbour mean is the negative of its own
  value); smooth, long-wavelength pressure waves are almost untouched
  (their neighbour mean ≈ their own value). Blocked-air cells are skipped.
  `opv` is used as scratch — the final loop below overwrites `opv` fully
  for every cell before copying it back into `pv`, so this is safe.
- The Navier-Stokes-ish solver itself is untouched: same divergence /
  gradient updates, same `AIR_TSTEPP`/`AIR_TSTEPV`/`AIR_VADV` constants,
  same kernel smoothing in the final loop, same ±`MAX_PRESSURE` (±256)
  caps on pressure and velocity.

### Edited: `src/simulation/Air.h`
- Comment block only, documenting the air grid resolution (§6) and the
  pressure damping. No members, no signatures changed.

### NOT changed
- `src/simulation/Simulation.h` — no new parameter was needed; the air
  constant is file-local in `Air.cpp` and the thermal constants live in
  `RealisticThermal.h`.
- No element files, no element IDs/names, no transition temperatures.
- `src/simulation/RealisticLiquids.h` does **not** exist yet (Area 1 has
  not created it). This area's table duplicates liquid density values
  (water, oil, lava) that Area 1 may also define — coordinator to merge
  into one source of truth; this header is written so the table can move.
- No build run, no GitHub repo, nothing outside the fork.

## 2. Temperature mapping (game units)

TPT stores particle temperature in **Kelvin**: `temp_K = temp_C + 273.15`.
Ambient air temperature `hv` is also Kelvin
(`Air::Air` initialises `ambientAirTemp = R_TEMP + 273.15`, `R_TEMP = 22`).

| Real temperature | Game value |
|---|---|
| Water freezes 0 °C | 273.15 K |
| Water boils 100 °C | 373.15 K |
| Room temperature 22 °C | 295.15 K |
| Iron melts 1538 °C | 1811.15 K |
| Basalt lava solidus ~700 °C (game value, §5) | 973 K |
| Wood chars ~300 °C | ~573 K (no melt; WOOD burns at 873 K in element data) |

All melt/boil points in `RealisticThermal.h` are Celsius; add 273.15
before comparing with particle `temp`.

## 3. Real values used (approximate, with sources)

Approximate textbook/reference-table values at ~room temperature, 1 atm —
**not exact lab values**: real k and cp vary with temperature,
composition, moisture and porosity (wood varies ~2–3x by species and
grain direction; rock varies by mineral content; oil varies by grade).
They are good enough to order materials correctly and size game rates.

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

Sources: water cp 4186 / k 0.598 (NIST, standard tables); ice k 2.2, cp
2100 (CRC Handbook); steam tables at 100 °C, 1 atm; granite k 1.7–3.5,
cp 790; quartz melts 1713 °C; soda-lime glass k ~1.0, cp 840; iron k 80,
cp 449, melts 1538 °C; steel k ~50, cp ~490; brass k ~110, cp ~380;
wood k ~0.15 across grain, cp ~1700; mineral oil k ~0.15, cp ~1900;
basalt melt rho ~2800, cp ~1200, k ~1.5, solidus 700–1200 °C.

## 4. How fast is "fast"? (game-time compression)

Real diffusivities span ~180:1 (iron 2.3e-5 vs wood 1.3e-7 m²/s). Used
linearly, wood next to lava would take minutes of game time to respond and
the difference would be unmeasurable in play. The exchange fraction
therefore scales with `sqrt(a_pair / a_iron)`: ordering is preserved, the
iron:wood ratio is ~13:1 in game instead of ~180:1 in SI units. This is a
deliberate game-time compression, not a physics claim.

Per-pair exchange fraction against **one hot iron neighbour** (each frame
closes this fraction of the remaining gap; ~63% equilibrated after
1/fraction frames at 60 fps):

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

## 5. Phase-transition verification (read-only; element files not mine)

Checked against element data in `src/simulation/elements/`:

- **WATR** (`WATR.cpp`): freezes 273.15 K (0 °C) → ICEI ✓; boils
  373.0 K (99.85 °C) → WTRV ✓. Correct as-is.
- **ICEI / SNOW** (`ICEI.cpp`, `SNOW.cpp`): `HighTemperature = 252.05 K`
  is only the entry gate for the `ST` transition branch; the branch itself
  melts only when `pt >= 273.15 K`, i.e. effective melt point 0 °C ✓.
- **Steam**: v100.1 has **no `STMH` element** — steam is **WTRV**
  (`WTRV.cpp`). It condenses at `LowTemperature = 371.0 K` (97.85 °C) via
  the `ST` branch → DSTW (or RIME below 273 K). That is ~2 K below the
  true 373.15 K; the fix is a one-number change in `WTRV.cpp` (not this
  area's file) — flagged for the element owner / coordinator.
- **LAVA** (`LAVA.cpp` + `Simulation.cpp`): solidifies when `pt < 973 K`
  (700 °C) → STNE for generic lava. 700 °C is the **low end** of the
  basalt solidus range (700–1200 °C). Deliberately **not** raised to the
  suggested ~800 °C (1073 K): stone melts at 983 K (`STNE.cpp`
  `HighTemperature = 983.0`), so a lava solidus above 983 K would make a
  particle in the 983–1073 K band flip LAVA↔STNE every frame (lava
  solidifies below 1073 K, stone re-melts above 983 K). Moving the lava
  solidus to 800 °C requires the element owner to raise STNE's melt point
  to ≥1073 K first. Coordinator decision.
- **IRON** melts 1687 K (1414 °C) vs real 1811 K (1538 °C); **METL/BMTL**
  melt 1273 K (1000 °C) vs real steel ~1640–1780 K; **STNE** melts 983 K
  (710 °C) vs real basalt ~1270–1470 K. All are element-file values, not
  changed here — flagged for the element owner.
- No element IDs or names changed anywhere.

## 6. Air grid resolution (measured from source)

From `src/SimulationConfig.h`: `CELL = 4`, `CELLS = (153, 96)` →
`XCELLS = 153`, `YCELLS = 96`, simulation area 612×384 px. The pressure
(`pv`), velocity (`vx`, `vy`) and ambient-heat (`hv`) fields therefore
live on a **153×96 grid of 4×4 px cells** — one air cell covers 16
particle pixels. Pressure and wind cannot resolve features smaller than
~4 px, and particle-scale temperature detail is averaged into the cell's
`hv`. The air constants are unchanged (`AIR_TSTEPP 0.3`, `AIR_TSTEPV 0.4`,
`AIR_VADV 0.3`, `AIR_VLOSS 0.999`, `AIR_PLOSS 0.9999`); velocity and
pressure are still capped at ±`MAX_PRESSURE` (±256).

## 7. Still simplified (not modelled)

- **No real gas law**: pressure is not computed from temperature and
  density; hot air rises only via the Boussinesq convection term in
  `update_airh` (weight capped at 0.01, gravity-capped). Heating air does
  not raise its pressure by pV = nRT.
- **No radiation**: heat moves only by conduction to neighbours and by
  the ambient-heat (`hv`) exchange. A hot object does not warm distant
  objects across empty space.
- **No latent heat**: melting/boiling/freezing happen instantly at the
  threshold with no energy absorbed or released; there is no
  solid/liquid mixture state.
- **No temperature dependence**: k, rho and cp are constants per material;
  real values drift with temperature (e.g. water cp, metal k).
- **Compressed time**: the sqrt() diffusivity scaling (§4) is a gameplay
  compromise, not SI time.
- **Air is still explicit and coarse**: 4 px cells, no sub-grid turbulence
  model; the new damping only removes the grid-scale checkerboard mode.
- **Ambient-heat exchange is still vanilla**: it ignores that there are
  `CELL²` air pixels per cell and uses vanilla `HeatCapacityOf` (default
  1.0 for most elements), not the table's rho*cp.

## 8. Expected test outcomes (manual scenes, after build)

1. **Metal vs wood rod**: two horizontal rods (IRON/METL and WOOD), one
   end touching lava. The metal rod glows / heats along its length within
   ~1 s; the wood rod takes several seconds to heat through and chars /
   ignites much later. In vanilla both heated in ~1 frame.
2. **Water pot**: WATR over a heater / lava (through metal). Water warms
   gradually (moderate rate, §4), starts boiling (→ WTRV) at ~373 K.
   Verify with the HUD temperature display that boiling starts at 100 °C,
   not earlier.
3. **Ice in warm water**: ICEI in 20 °C water melts at 0 °C (particle
   temp 273 K) into WATR; steam above boiling water (WTRV) condenses back
   to DSTW when it cools below ~98 °C (371 K — note the 2 K deviation).
4. **Lava pool cooling**: LAVA left to cool solidifies to STNE below
   700 °C (973 K); no flicker between LAVA and STNE at the boundary.
5. **Pressure wave**: stamp an explosion / use the air tools to make a
   sharp pressure pulse; with the pressure display on, the wave should
   look smooth and decay without a persistent fine-grained checkerboard
   shimmer. Wind from a fan should look steadier than vanilla.
6. **No regression**: a save with mixed materials at room temperature
   stays at room temperature; PHOT heat conduction (separate code path)
   still works; GEL tmp still controls insulation.

## 10. v0.4 — phase-transition temperatures, DEST falloff (thermal / visuals / explosion worker)

Worked only in `IRON.cpp`, `WTRV.cpp`, `DEST.cpp`, `LAVA.cpp` (graphics
only), `RealisticThermal.h`, `RealisticVisuals.h` and this file /
`REALISM-visuals.md`. No build was run here; the coordinator builds.
`STNE.cpp` was read but **not** changed (see below).

### 10.1 Temperatures before / after

| Transition | Before (v0.3) | After (v0.4) | True value | Source |
|---|---|---|---|---|
| IRON melts → LAVA(IRON) | 1687 K (1414 °C) | **1811 K** (1538 °C) | 1811.15 K | Iron melts 1538 °C (standard tables; NIST/CRC) |
| MIRON solidifies → IRON | 1687 K | 1687 K (unchanged — `MIRON.cpp` out of scope) | 1811 K | Same; now a 124 K undercooling hysteresis, see §10.2 |
| WTRV condenses → DSTW | 371.0 K (97.85 °C) | **373.0 K** (99.85 °C) | 373.15 K | Water boils 100 °C; 373.0 K is the game's rounded value, see §10.3 |
| WATR / DSTW boil → WTRV | 373.0 K | 373.0 K (unchanged — files out of scope) | 373.15 K | Same |
| STNE melts → LAVA | 983 K | 983 K (unchanged — see §10.4) | ~1473 K (granite solidus ~1200 °C) | Basalt/granite solidus 700–1200 °C |
| LAVA solidifies → STNE | 973 K | 973 K (unchanged — hardcoded in `Simulation.cpp`, out of scope) | 973–1473 K (basalt solidus range) | Same |

### 10.2 IRON 1687 → 1811 K, and the MIRON hysteresis

`IRON.cpp`: `HighTemperature 1687.0f → 1811.0f`. `LAVA(IRON)`
resolidification in `Simulation::TransitionPhase` reads this same value
(`pt >= elements[PT_IRON].HighTemperature` keeps it lava), so molten
iron now also freezes back to IRON below 1811 K — consistent
automatically, no `Simulation.cpp` change needed.

Consequences, all intended and physically correct:

- Lava at its ~1795 K spawn temperature (`R_TEMP + 1500 + 273.15`) can
  no longer melt iron. Real lava erupts at 973–1473 K and iron melts at
  1811 K, so real lava cannot melt iron either. Only hotter sources
  (FIRE at `MAX_TEMP`, THRM/PLUT-fed lava at 3500 K / `MAX_TEMP`) still
  melt it.
- `MIRON.cpp` still solidifies at 1687 K (new-element file, out of
  scope for this worker), so there is now a 124 K hysteresis band: iron
  melts at 1811 K, molten iron solidifies at 1687 K. That is
  undercooling, not oscillation — solidify < melt, so no particle can
  flip IRON↔MIRON every frame (real pure iron undercools by ~100 K and
  more). A follow-up owning `MIRON.cpp` should raise its
  `LowTemperature` to 1811 K for full consistency; its description
  ("Freezes to iron below 1414 C") and the `RealisticLiquids.h` /
  `RealisticChemistry.h` comments citing 1687 K are now stale — flagged
  for the coordinator, those files are outside this worker's scope.
- `INWR` / `NSCN` / `NTCT` / `PSCN` / `PTCT` still melt to LAVA at
  1687 K (vanilla electronics files, out of scope). Their 1687 K is a
  generic "metal melts" value, wrong for every real metal in the set
  (copper 1358 K, tungsten 3695 K) — noted, not changed.
- `BMTL` is unaffected: it melts at 1273 K (real brass ~1173–1213 K,
  still off but out of scope) and no BMTL reaction uses 1687 K.
  `RealisticThermal.h`'s table already listed iron melting at 1538 °C
  (1811.15 K), so the header and the element now agree.

### 10.3 WTRV 371.0 → 373.0 K — and why not 373.15 K

The task suggested 373.15 K. The check found that value unsafe while
`WATR.cpp` / `DSTW.cpp` still boil at 373.0 K, so 373.0 K was used
instead. The reasoning, verified against `Simulation.cpp`:

- The low-temperature transition fires on `ctempl < LowTemperature`
  (strict `<`, `Simulation.cpp:2712`); boiling fires on
  `ctemph >= HighTemperature` (`Simulation.cpp:2631`). Sharing one value
  (373.0 K) gives a clean phase boundary with no overlap and no gap.
- At 373.15 K there would be a 0.15 K overlap band [373.0, 373.15) K in
  which steam condenses *and* water boils. Worse, the v0.3 latent-heat
  clamp pinned a condensed particle at 373.15 K — above the boil point —
  so it re-boiled, condensed again, and flickered WTRV↔DSTW while
  pumping +0.5 pressure into its cell on every re-boil (`Simulation.cpp`
  adds +0.5 `pv` whenever a particle becomes a gas). In a boiling-pot
  scene, where steam constantly fluctuates ±0.1 K around the boundary,
  that is a visible flicker plus a slow pressure leak.
- At 373.0 K the boundary is a clean fixed point: steam at exactly
  373.0 K is stable (`373.0 < 373.0` is false), water at 373.0 K boils,
  and any cooling at all drops freshly condensed water below the boil
  point. The 0.15 K shortfall from the true 373.15 K is inherited from
  `WATR`/`DSTW`'s existing 373.0 K boil points and is far below the
  ±25 K latent-heat band. Moving all three to 373.15 K together is the
  follow-up (needs `WATR.cpp` / `DSTW.cpp`).
- Steam spawns at `R_TEMP + 100 + 273.15 = 395.15 K`, well above the
  threshold, so fresh steam never condenses instantly. The pressure
  correction (`ctempl -= 2*pv` for condensing gases,
  `ctemph -= 2*pv` for boiling liquids) shifts both sides identically,
  so the shared boundary holds at any pressure.

### 10.4 STNE stays at 983 K — why it cannot move yet

The task's option was to raise STNE melt and LAVA solidify together
(e.g. both ~1273 K, solidify < melt by a margin). That needs the LAVA
solidus, which is hardcoded in `Simulation.cpp:2750,2770`
(`pt >= 973.0f` / `pt < 973.0f`) — outside this worker's file scope.
Changing STNE alone to ~1273 K would *not* oscillate (a 300 K gap is
hysteresis, not overlap — oscillation needs solidify > melt, §5), but
it would leave the pair inconsistent with the documented design and
with the latent-heat clamp, and the lava-pool test's solidification
behaviour would change without the matching half of the change. So
STNE stays at 983 K and LAVA at 973 K (10 K gap, as designed in v0.1).
The follow-up is a worker owning `Simulation.cpp` + `STNE.cpp` that
moves both together; the real basalt/granite solidus (~1200 °C) is the
target, not 1273 K specifically.

### 10.5 Latent-heat clamp targets now use game thresholds (bug fix)

`RealisticThermal::TransitionTempK` previously returned textbook values
(373.15 / 1811.15 / 973.15 / 1473.15 K). The clamp pins the new phase at
that temperature, so a target that does not match the temperature at
which the transition actually fires breaks the transition. All four
pairs were wrong in v0.3 in a way that mattered:

| Pair | v0.3 clamp target | v0.4 clamp target | What was broken in v0.3 |
|---|---|---|---|
| WTRV → DSTW / WATR → WTRV | 373.15 K | **373.0 K** | Condensed water reheated above the 373.0 K boil point → flicker + pressure pumping (§10.3) |
| MIRON → IRON | 1811.15 K | **1687.0 K** (MIRON's game solidify point) | A MIRON particle solidifying at ~1686 K was reheated to 1811 K — above IRON's melt point even before v0.4 (1687 K) — and melted straight back to LAVA(IRON) the next frame. Direct MIRON→IRON solidification could **never** stick in v0.3; it always bounced through lava. Now pins at 1687 K: stable (below the 1811 K melt point) |
| IRON → MIRON | 1811.15 K | **1811.0 K** | Same pair, other direction — pins at the melt point, stable (above the 1687 K solidify point) |
| STNE → LAVA | 1473.15 K | **983.0 K** | Stone can never reach 1473 K in-game (it melts at 983 K), so the clamp never engaged for stone melting at all. Now it does |
| LAVA → STNE | 973.15 K | **973.0 K** | 0.15 K rounding only; was already effectively correct |

Verified with a standalone check (`/tmp/v04-check.cpp`, compiled
against the real headers): `MIRON→IRON` at 1686 K clamps to 1687.0 K,
`IRON→MIRON` at 1850 K clamps to 1811.0 K, `WTRV→DSTW` at 372.9 K
clamps to 373.0 K, `STNE→LAVA` at 1200 K clamps to 983.0 K.

Related fix in the same header: `LatentHeatEntryFor` centred the
apparent-heat-capacity band (±25 K) on the table's real melt points,
so for stone/lava the bands sat at 1473 K / 1073 K — dead code, since
stone is gone by 983 K and lava by 973 K, and stone melting / lava
solidifying got no latent-heat slowdown at all (verified: multiplier
was 1.00 at 983/973 K in v0.3). The bands now centre on the game
thresholds (STNE 983 K, LAVA 973 K; the table keeps the real values).
Measured multipliers now: STNE at 983 K **11.13×**, LAVA at 973 K
**7.67×**, water at 373 K 11.80× (unchanged). Effect on the lava-pool
test: lava cooling through 948–998 K and stone heating through
958–1008 K now exchange heat ~8–11× slower (the designed
linger-at-the-transition effect finally engaging); the pool still
solidifies below 973 K, just with a linger at the solidus — the
coordinator's Xvfb test should confirm the pool still solidifies.
Water/iron keep the table band centres (373.15 / 1811.15 K): their game
thresholds are within 0.15 K, far inside the ±25 K band.

### 10.6 DEST explosion falloff (lambda = 3 px, same as BOMB)

`DEST.cpp` did **not** have a radial blast. What it had: one uniformly
random neighbour in the ±2 px box per frame, killed with a flat 1/3
chance whatever its distance, plus pressure dumped flat into its own
air cell (+80/frame, +60 on life reset, +20/+10 on the PLUT/DEUT
reaction). The falloff was adapted to those actual mechanics:

- **Kill probability** — now `(1/3) * BlastKillProbability(r, rt)`,
  `r` the Euclidean distance to the chosen neighbour, using the shared
  v0.3 helpers (`RealisticPhysics.h`, `exp(-r/lambda)`, lambda = 3 px,
  tabulated `BlastExpFactor`, no `expf()` in the loop). Measured
  (standalone check against the real helper):

  | r (px) | soft (resistance 0) | iron (resistance 0.70) | vanilla |
  |---|---|---|---|
  | 1.00 | 0.333 | 0.333 | 0.333 |
  | 1.41 | 0.208 | 0.274 | 0.333 |
  | 2.00 | 0.171 | 0.253 | 0.333 |
  | 2.24 | 0.158 | 0.245 | 0.333 |
  | 2.83 | 0.130 | 0.225 | 0.333 |

  The 1/3 anchor at r = 1 (the crater, `BlastKillProbability = 1.0`)
  keeps the centre destruction rate identical to vanilla; only the box
  edge is weakened. Life cost per kill is unchanged (4, or 12 for
  solids). The PLUT/DEUT and INSL branches are contact reactions, not
  blast kills, and are untouched; the fall-through heating branch
  (neighbour set to `MAX_TEMP` when the kill roll fails) is untouched.
  The immune list (DEST/DMND/BCLN/CLNE/PCLN/PBCN) is unchanged.
- **Pressure** — the per-frame budget is now spread over the 3×3 block
  of air cells around DEST's cell with weights `exp(-d/3)`, `d` the px
  distance from the DEST particle to the cell centre, normalised so the
  **total still equals the vanilla amount exactly** (up to float
  rounding): +80/frame, +60 on life reset, +20/+10 on PLUT/DEUT.
  Centre-cell share of the 80 is 17.9–25.7 depending on sub-cell
  position (25.7 near the cell centre, 17.9 at a corner); cardinals
  ~5–14, diagonals ~3–11; at the screen edge the block clips but the
  total is still 80 (renormalised over in-bounds cells). Each cell's
  addition is still clamped to `[MIN_PRESSURE, MAX_PRESSURE]`.
- **Impulse comparison** — vanilla: 80 pressure units/frame into 1
  cell (peak 80, total 80). v0.4: 80 units/frame into ≤9 cells (peak
  17.9–25.7, total 80). Total impulse is conserved exactly; the peak
  drops ~3–4×. This is the same trade BOMB made in v0.3, in reverse:
  BOMB's vanilla pressure was spread flat (0.1 over ~201 px, total
  ~20), so falloff *raised* its peak to 0.5 (total ~21); DEST's vanilla
  pressure was concentrated (80 in 1 cell), so falloff *lowers* its
  peak. A DEST sitting in one place still pressurises its neighbourhood
  at 80/frame in total; the push is spread instead of spiked.
- **Flagged, not fixed — inverted blast resistance in v0.3:**
  `BlastKillProbability` uses `lambda_eff = 3 + 6 * resistance`, so
  hard materials get a *longer* falloff length and are *more* likely to
  be killed at range than soft material (iron 0.225 vs soft 0.130 at
  r = 2.83) — the opposite of the "hard materials survive further out"
  intent documented in `RealisticPhysics.h` (whose own numbers show
  iron 0.76 vs soft 0.51 at r = 2). DEST uses the shared helper as-is
  so a single fix there corrects BOMB, BANG and DEST together; the
  `RealisticPhysics.h` owner should flip the sign (e.g.
  `lambda_eff = lambda0 / (1 + k * resistance)` or subtract). This
  affects BOMB/BANG too and is outside this worker's scope.

### 10.7 Per-frame cost of each v0.4 change

- IRON / WTRV threshold changes: **zero** — one float constant each,
  same comparisons as before.
- `TransitionTempK` clamp targets: **zero** — same one call per
  temperature transition (already wired in v0.3), different constants.
- Latent-heat band re-centring: **zero** per frame — the entry table is
  built once on first use; `LatentHeatMultiplier` is the same two
  comparisons + table lookup as v0.3.
- DEST kill falloff: one `sqrt` + one tabulated table lookup per DEST
  particle per frame, only when a non-immune neighbour exists (the
  `BlastExpFactor` table, no `expf()`). DEST is a rare element.
- DEST pressure distribution: 9 `sqrt` + 9 table lookups + 9 multiplies
  per DEST particle per frame (the +80 call runs every frame DEST
  updates); one division, hoisted as `amount / sum`. Negligible next to
  the per-particle conduction loop; BOMB already does a `sqrt` per pixel
  in its blast loop.
- LAVA glow wobble: one sine-table lookup per hot LAVA particle per
  frame, only when gated on (see `REALISM-visuals.md` §v0.4).

### 10.8 Deferred with reason

- **STNE melt + LAVA solidify to ~1273 K together** — needs a worker
  owning `Simulation.cpp` (hardcoded 973 K solidus, lines 2750/2770)
  plus `STNE.cpp`; STNE alone was deliberately not moved (§10.4).
- **MIRON solidify 1687 → 1811 K** — needs the `MIRON.cpp` owner
  (new-element file, out of scope); the 124 K hysteresis is safe
  meanwhile, and the clamp fix (§10.5) makes it behave correctly.
- **WATR / DSTW boil 373.0 → 373.15 K** — needs those files' owner;
  unlocks the true 373.15 K condensation point for WTRV (§10.3).
- **INWR / NSCN / NTCT / PSCN / PTCT melt 1687 K** — vanilla
  electronics files, out of scope; generic "metal melts" value, wrong
  per metal, needs per-material values (copper 1358 K, tungsten
  3695 K, …).
- **`RealisticLiquids.h` / `RealisticChemistry.h` comments citing
  1687 K** — now stale after the IRON change; files out of scope,
  flagged for the coordinator.
- **BMTL melt 1273 K vs real ~1173–1213 K** — out of scope, no 1687 K
  involvement; noted only.
- **Full heat shimmer** — see `REALISM-visuals.md` §v0.4: the resample
  pass needs `Renderer.cpp`/`Renderer.h`, outside this worker's scope;
  the honest alternative (LAVA glow wobble) is what was done instead.

## 9. API / build uncertainties (for the build agent)

- `RealisticThermal.h` includes `"ElementNumbers.h"`, which meson
  generates at build time from the element files. This is the same include
  `Element.h` already uses, so it should resolve wherever `Element.h`
  does — but confirm the generated header is on the include path for
  `Simulation.cpp` (it already is, via `ElementClasses.h`).
- All 15 `PT_*` constants used in the table were verified to have a
  matching `Element::Element_<name>` definition in
  `src/simulation/elements/`.
- `restrict_flt`, `ID(r)` / `TYP(r)`, `gel_scale` and `rng` were already in
  scope in `TransitionPhase`; no new dependencies were introduced.
- `memcpy` was already used in `Air.cpp`; `opv` is fully overwritten by
  the final loop in `update_air` before being copied back into `pv`
  (verified: the final loop covers all `y < YCELLS`, `x < XCELLS`).
- Performance: the heat block now runs every frame for every
  non-insulator particle (previously gated by a `HeatConduct/250` chance).
  Cost is ~8 neighbour checks + up to 2 small table lookups per particle
  per frame. Watch frame time on dense saves; if it matters, the gate can
  be reintroduced as a diffusivity-scaled chance.
- The `-1` brace/paren count from a naive scan of `Simulation.cpp`
  pre-exists in the pristine v100.1 copy (braces inside comments/strings)
  and is unchanged by this edit.
