# REALISM-core-physics.md — Core physics realism: status, costs, next steps

Companion to `REALISM.md` (which covers the whole fork) and
`EFFICIENCY.md` (which covers this round's performance work). This
file is about the core-physics area only: heat conduction,
air/pressure, and the material-property tables that drive them —
`src/simulation/Simulation.cpp` (`TransitionPhase` + `UpdateParticles`),
`src/simulation/Air.cpp` / `Air.h`, `src/simulation/RealisticThermal.h`.

## 1. What is real now (unchanged by the efficiency round)

- **Pairwise Fourier-law conduction** (`TransitionPhase`): heat flux
  between neighbours is proportional to the harmonic-mean interface
  conductivity times the temperature difference, and each particle
  moves the same fraction of the way towards the pair-equilibrium
  temperature weighted by volumetric heat capacity (`rho·cp`), so
  the exchange conserves energy exactly and cannot overshoot.
  Material values are approximate textbook values at ~room
  temperature, 1 atm (see `RealisticThermal.h` for sources).
- **Game-time compression (deliberate):** the exchange fraction
  scales with `sqrt(a_pair / a_iron)`, compressing the real ~180:1
  iron:wood diffusivity ratio to ~13:1 in game time. Ordering is
  preserved; this is a gameplay compromise, not a physics claim.
  The efficiency round removed the *per-frame cost* of that `sqrt`
  (it is now evaluated once per type pair at table-build time), not
  the compression itself.
- **Air:** explicit pressure/velocity grid (4 px cells), Boussinesq
  convection in `update_airh`, plus the fork's checkerboard-mode
  pressure damping (`AIR_PRESSURE_SMOOTH = 0.05` in `Air.cpp`).
- **Ambient-heat exchange** is still vanilla: gated on the vanilla
  `HeatConduct` chance, ignores that there are `CELL²` air pixels
  per cell, and uses vanilla `HeatCapacityOf` (default 1.0 for most
  elements), not the table's `rho·cp`.

## 2. What the efficiency round changed (physics: nothing)

No behaviour change. The cached tables in `RealisticThermal.h`
(`CachedProps`, `PairExchangeFraction`) return **bit-identical**
values to the per-pair evaluation they replaced — verified for all
512 types and all 262,144 type pairs (see `EFFICIENCY.md` §4.1).
Temperatures, phase transitions, pressure and wind are unchanged.
The only physics-relevant consequence is a constraint on future
work (see §4).

## 3. Still unrealistic in this area (from `REALISM.md` §7, core items)

- **No latent heat.** Melting/boiling/freezing happen instantly at
  the threshold with no energy absorbed or released; there is no
  solid/liquid mixture state.
- **No temperature dependence of k, rho, cp.** Tables use constants.
- **No real gas law.** Pressure is not computed from temperature
  and density (`pV = nRT`); hot air rises only via the Boussinesq
  term (weight capped at 0.01). Heating air does not raise its
  pressure.
- **No radiation.** Heat moves only by conduction to neighbours
  and by the ambient-heat (`hv`) exchange.
- **Coarse air grid.** 4 px cells, no sub-grid turbulence model.
- **Compressed time.** The `sqrt()` diffusivity scaling (§1) and the
  compressed `HeatCapacity` values (2.0 / 0.8 / 1.3 vs real
  volumetric 4.19 / 1.65 / 2.7 MJ/m³/K).

## 4. Deferred improvements, with their costs

Each item below was considered in this round and deferred
deliberately. The cost notes are the point of this file: read them
before starting the work.

### 4.1 Latent heat at phase transitions

- **What:** when a particle changes type on a temperature threshold
  in `TransitionPhase`, absorb/release `L/cp` of temperature
  (equivalently: hold the particle at the transition temperature
  while a per-particle "melt fraction" accumulates), so melting
  ice does not instantly become 0 °C water with no energy cost,
  and boiling water does not vanish without cooling its neighbours.
- **Cost:** needs per-material latent-heat values (fusion +
  vaporisation, J/kg — a new column in `RealisticThermal.h`, with
  sources) *and* edits to the long phase-transition chain in
  `TransitionPhase` (the `HighTemperature` / `LowTemperature`
  branches), which is the most behaviour-sensitive code in the
  file. A per-particle melt-fraction state would need a field
  (`tmp` is already used by several elements; `tmp2`/`life` are
  candidates but each has existing semantics to check). No
  per-particle allocation is needed — the state fits in existing
  fields — but every transition branch must be audited, and the
  lava→stone, water→steam and ice→water scenes in `REALISM.md` §8
  must be re-verified, because transition timing changes.
  Estimated: half a day of careful work + re-testing, not a quick
  patch.
- **Interaction with the caches:** none — latent heat applies at
  the transition step, after conduction. Safe to add without
  touching §2's tables.

### 4.2 Temperature-dependent k / rho / cp

- **What:** `k(T)`, `rho(T)`, `cp(T)` instead of constants — e.g.
  water `cp` rising with temperature, metal `k` falling, air
  properties varying strongly. Real values drift by 10–50% over
  the game's temperature range, so this is a second-order
  correction, not a first-order one.
- **Cost:** **invalidates the pair table.** `PairExchangeFraction`
  is a pure function of `(type, type)` only because properties are
  temperature-independent. With `k(T)`, a pair's fraction depends
  on both particles' temperatures, so the table must be deleted
  and the per-pair `sqrt` + divisions return (or be replaced by a
  coarser approximation, e.g. per-type `k` evaluated at a few
  temperature bands with the pair fraction computed on demand —
  which reintroduces per-pair cost exactly for hot pairs, the
  expensive case). The per-type cache can stay if it stores
  banded values. Also needs a data source: temperature-dependent
  tables per material (NIST / textbook fits), not single numbers.
  Estimated: a day, plus re-tuning of the `sqrt()` compression,
  because the effective diffusivity ratios change with temperature.
- **Recommendation:** do this only together with a re-measurement
  of conduction rates (the §8 scenes), and accept the performance
  regression or design the banded approximation first.

### 4.3 Real gas law (pV = nRT) for air pressure

- **What:** compute pressure from air temperature (`hv`) and
  density instead of evolving it purely from velocity divergence,
  so heating air raises its pressure and drives wind, and
  compressing air heats it.
- **Cost:** the air update is an explicit, loosely-coupled scheme
  (`update_air` → `update_airh` → particle loop). Adding a
  temperature→pressure term couples the two passes and risks
  oscillation: the existing scheme already sustains a checkerboard
  mode that needed the `AIR_PRESSURE_SMOOTH` damping. A naive
  `pv += c·(hv − ambient)` term with too large a `c` will ring or
  blow up; with too small a `c` it is unnoticeable. It also needs
  a density field (currently there is no air-density array — `pv`
  is the only pressure-like quantity, and particle counts per cell
  would have to be accumulated each frame). Estimated: the term
  itself is ~5 lines, but stability tuning across hot/cold/dense
  scenes is the real work; do it as its own round with the Xvfb
  harness watching pressure extremes.
- **Interaction with the caches:** none.

### 4.4 Radiation

- **What:** heat transfer across empty space (line-of-sight or
  diffusive grey-body), so a hot object warms distant objects
  without contact.
- **Cost:** a new pass, not a tweak. Line-of-sight radiation is
  O(particles × directions) and needs occlusion handling; a
  diffusive approximation (radiation as extra conductivity in
  empty cells) is cheaper but is really just conduction with a
  different constant. Either way it is a new field/pass with its
  own stability and tuning, outside a single efficiency round.
  The heat-shimmer visual (`REALISM.md` §9) is the cheap visual
  cousin and does not transfer heat.

### 4.5 Finer air grid / better pressure step

- **What:** sub-4-px air resolution, or a less dissipative /
  more accurate pressure step.
- **Cost:** the air arrays are sized by `XCELLS × YCELLS` from
  `CELL = 4` in `SimulationConfig.h`; halving the cell size
  quadruples the air work per frame (both convolutions, the
  pressure/velocity loops, `update_airh`) and changes every wall /
  `bmap` interaction. Not a local change. The current
  `AIR_PRESSURE_SMOOTH` damping is the cheap version of "better
  pressure step" and is already in place.

## 5. Design notes for whoever touches this area next

- **The caches assume temperature-independent properties.**
  Anything that makes `k`, `rho` or `cp` depend on temperature,
  pressure, composition or per-particle state must revisit
  `RealisticThermal.h` §"Cached per-type / per-pair thermal data"
  first. The per-type cache survives banded properties; the pair
  table does not.
- **The GEL factor stays per-particle.** `gel_scale` depends on
  `parts[i].tmp` (0–100), so it is applied in `Simulation.cpp`
  after the table lookup. Do not bake per-particle state into the
  tables.
- **Determinism:** all conduction inputs are the two types, the
  two temperatures, and `rng` (only for the vanilla ambient-heat
  chance and the liquid-convection swap). The tables add no
  randomness and no thread-safety concerns (function-local statics,
  read-only after construction; the sim is single-threaded —
  `UpdateParticles` is called from `GameModel.cpp` in one thread).
- **Where to verify:** `REALISM.md` §8 scenes (lava vs iron /
  stone / wood conduction rates; lava+water steam; ice melt).
  After any change in this area, re-check the §8 expected
  outcomes and the frame-30/600/1200 particle counts, not just
  that the game compiles.
