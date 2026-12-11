# REALISM — Chemistry (Area 4)

Fork: `~/workspace/tpt-realistic/` (The Powder Toy v100.1). Reaction table with
real-world basis: `src/simulation/RealisticChemistry.h`. No element IDs or
names were changed, so old saves still load. No full build was run (separate
build agent); a syntax-only check of `THRM.cpp` fails only on the missing
generated header `ElementNumbers.h`, which is produced by the build system,
not by this area's code.

## What was changed (file + function)

| File | Function / site | Change |
|---|---|---|
| `src/simulation/RealisticChemistry.h` | (new file, comments only) | Documented reaction table: real equation, in-game simplification, ratio used, and what is still simplified, for all 6 reaction groups below. Included by every edited element file. |
| `src/simulation/elements/ACID.cpp` | `update()` | Dissolving now costs `ACID_DISSOLVE_COST = 2` life instead of 1. One ACID particle (life 75, dissolves only while life > 50) dissolves at most 13 target particles, then dies. Was: at most 25. Pool life-sharing by diffusion is unchanged and conserves the total budget. |
| `src/simulation/elements/O2.cpp` | `update()`, `TYP(r)==PT_FIRE` branch | O2 next to FIRE is still consumed, but only 2/3 of the time does the flame advance into it (`O2 -> FIRE`); 1/3 of the time it is fully reacted to CO2 (`O2 -> CO2`) and the flame does not advance there. The fire's temperature boost is unchanged. |
| `src/simulation/elements/CO2.cpp` | (header comment only) | No behaviour change: CO2 smothering of FIRE and 1:1 carbonation (`CO2 + WATR -> CBNW`) were already mass-conserving. Documented as such. |
| `src/simulation/elements/THRM.cpp` | new `update()`, `Element_THRM()` gains `Update = &update` | THRM now self-ignites when its own temperature reaches 1473 K (~1200 C, the real thermite ignition temperature), converting to `LAVA(THRM)` at 3500 K with `life = 400`, `tmp = 20` — the exact burn state `FIRE.cpp` already uses for flame-contact ignition. `Simulation.cpp` then holds it at 3500 K while `tmp > 0` and solidifies it to BMTL (iron) on cooling. |
| `src/simulation/elements/GUNP.cpp` | `Element_GUNP()` properties | `Flammable` 600 -> 400. Ignition chance per tick per adjacent flame is `Flammable/1000`, so a pile now burns as a visible front over several ticks instead of flashing in 1-2 ticks, while staying 20x more ignitable than OIL/WOOD (20). `Explosive = 1` and auto-ignition at 673 K kept. |

## Not changed

- `BOMB.cpp`, `DEST.cpp`, `BANG.cpp`: no explosion-mechanic changes.
  BOMB still destroys everything in a fixed radius of 8 with no falloff and
  flat +0.1 pressure per cell; BANG still adds +0.5 pressure at its own cell.
  DEST already consumes its own life as it destroys (life −= 4 per kill,
  −= 12 for solids), which is a built-in falloff. Distance falloff for
  BOMB/BANG is left to Area 1 (explosion falloff) — Area 1 has not touched
  `FIRE.cpp`/`DEST.cpp` yet in this tree, so there is no conflict, just an
  open coordination item.
- `WATR.cpp`, `LAVA.cpp`, `FIRE.cpp`, `OIL.cpp`, `WOOD.cpp`: read-only
  (Area 1 owns them). Other areas have edited `WATR.cpp`/`LAVA.cpp`/
  `OIL.cpp` in this tree (density/viscosity/heat-capacity work); this area
  did not touch those edits.
- No other files. `~/workspace/powder-toy/` and `~/workspace/tpt-rust/`
  untouched. Nothing pushed to GitHub; no repo created.

## Reaction equations + ratios used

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
   ~2600 kJ/kg). In game (`FIRE.cpp` `updateLegacy`, Area 1's file, not
   edited here): already `1 LAVA + 1 WATR -> 1 STNE`, i.e. 1:1 per
   particle, kept as a gameplay simplification — **but no steam is
   produced; the water just vanishes**. See open item for Area 1 below.
4. **Thermite** — real: `Fe2O3 + 2 Al -> 2 Fe + Al2O3`, ignites
   ~1200 C, burns ~2500 C, leaves molten iron, needs no air. In game:
   `1 THRM -> 1 LAVA(THRM, 3500 K, tmp 20) -> 1 BMTL`. Ignition routes:
   flame/lava/plasma contact (`FIRE.cpp`, 1/500 per tick per neighbour)
   plus the new 1473 K self-ignition in `THRM.cpp`.
5. **Gunpowder** — real (idealised): `2 KNO3 + S + 3 C -> K2S + N2 +
   3 CO2 + heat`. Deflagration, not detonation; internal oxidiser, so no
   air needed. In game: ignition 40% per adjacent flame per tick,
   `1 GUNP -> 1 FIRE` (+ pressure via `Explosive = 1`), auto-ignition
   673 K.
6. **Explosions** — documented only, not changed (see above). Real blast
   overpressure falls off roughly as 1/r^3; the game uses flat radii.

## What is still simplified (do not claim full chemistry)

- No pH, no acid/base strength scale, no molar masses per particle.
- No real gas law: pressure (`pv`) is a game field, not PV = nRT; gas
  particles carry no mole counts.
- No reaction kinetics beyond per-tick chances; temperature is the only
  rate variable.
- No multi-step mechanisms: reactions are one-step particle swaps with at
  most one by-product (e.g. no Al2O3 slag from thermite, no K2S/N2 split
  from gunpowder, no salt/water products from acid — the target just
  vanishes, except LITH -> H2).
- Lava+water uses 1:1 per particle, not the real ~1:0.2–0.35 mass ratio.
- O2 -> CO2 1/3 branching ratio is a tuning choice, not a measured rate.

## Open items / coordination for Area 1

1. **Lava + water produces no steam.** In `FIRE.cpp` `updateLegacy()`,
   where the water particle is killed and lava becomes STNE, add one
   line before killing the water: create a WTRV particle at the water's
   position, giving `1 LAVA + 1 WATR -> 1 STNE + 1 WTRV`.
2. **Fire does not check for oxygen.** `FIRE.cpp` (`Element_FIRE_update`)
   burns out only by its life countdown, so a fire in a sealed,
   oxygen-free box keeps burning. Suggested patch: shorten FIRE life (or
   convert FIRE to SMKE) when no O2 / flammable-fuel neighbour has been
   seen for several ticks; the tmp bits already record O2 (bit 2) and H2
   (bit 1) contact and can be reused for this.
3. **Explosion falloff (BOMB/BANG):** flat radius / flat pressure, no
   1/r falloff. Left for Area 1; this area changed nothing there.

## API uncertainties (noted, not blocking)

- `sim->rng.chance(1, 3)`, `sim->create_part(i, x, y, PT_CO2)`,
  `sim->part_change_type(i, x, y, PT_LAVA)`, and the
  `static int update(UPDATE_FUNC_ARGS)` + `Update = &update` pattern are
  all copied from existing code in neighbouring element files
  (ACID/BOMB/BANG/O2), so they follow established usage; no new API was
  introduced.
- `create_part(i, ...)` on an already-typed particle is used exactly as
  upstream O2.cpp did (replace in place, then adjust `temp`/`tmp`).
  For the new CO2 branch, `tmp` is deliberately not set: CO2 does not
  use `tmp` (it uses `ctype`).
- THRM's `Meltable = 2` means the legacy melt path in `FIRE.cpp` can
  also turn hot THRM into `LAVA(THRM)` (life 240–359, no `tmp`), while
  this area's ignition path sets life 400, `tmp = 20`. Both end as BMTL
  via `Simulation.cpp`; the burn duration differs slightly between the
  two paths. Upstream behaviour, left as is.
- `RealisticChemistry.h` is comments-only (plus `#pragma once`), so
  including it cannot affect the build; it is included by the five
  edited element files so the table travels with the code.
- `ElementNumbers.h` (generated by the build system) is absent in a
  bare checkout, so a single-file syntax check could not be completed;
  the build agent's full build is the verification step.

## Expected manual test outcomes

- **Acid is consumed:** draw a small pool of ACID on a large block of
  STNE (or WOOD). The acid dissolves a limited patch (~13 target
  particles per acid particle) and then disappears; it does not eat
  through an arbitrarily large block. A larger acid pool dissolves
  proportionally more (life is shared by diffusion, so the total budget
  scales with the amount of acid).
- **Fire in pure oxygen decays:** fill a sealed box with O2, ignite one
  corner. The fire spreads a short distance, throws off CO2, and dies
  out instead of converting the whole O2 cloud into a self-sustaining
  fireball. (Full "fire dies without oxygen" still needs the Area 1
  FIRE.cpp patch above: a fire in a sealed box with no O2 at all
  currently still burns out only by its life countdown.)
- **CO2 smothers fire:** a FIRE in/near CO2 is extinguished, as before.
- **Lava + water ratio:** pour 1 lava particle onto 1 water particle
  (or equal small amounts): 1:1 conversion to STNE. Note: no steam
  appears yet — that is the open Area 1 item, not a bug in this area's
  code.
- **Thermite burns hotter/longer than gunpowder:** ignite a THRM pile
  and a GUNP pile side by side. THRM converts to white-hot
  `LAVA(THRM)` held at 3500 K, sustains, and cools into solid BMTL
  (iron); it also ignites when heated to 1473 K with no flame in
  contact (e.g. placed on very hot metal). GUNP burns as a fast visible
  front over several ticks, produces FIRE + pressure, and is gone —
  no lingering molten metal, lower peak temperature.
- **Gunpowder needs no air:** a GUNP pile ignites and burns in a vacuum
  / sealed box with no O2, as real black powder does (internal
  oxidiser).

## v0.4 (2026-12-11) — chemistry worker: pH wiring, oxygen accounting, bounded base, fire residue, light proxy

All five REALISM.md §9 deferred items for this area are addressed. No
element IDs or names changed. Full equations, values and the remaining
simplifications live in `src/simulation/RealisticChemistry.h` (§2, §7,
§15, §16, §21–§24); this section is the summary.

| File | Site | Change |
|---|---|---|
| `src/simulation/RealisticChemistry.h` | §2, §7, §15, §16, §21 | Reaction table updated to the v0.4 models; new §22 (daylight proxy + `HasDaylight` / `FindOxidantNeighbour` helpers), §23 (bounded BASE dilution), §24 (fire ash/soot). Still comments plus inline helpers only. |
| `src/simulation/elements/ACID.cpp` | `update()`, `rt == PT_BASE` branch (new) | pH neutralisation wired in, owned by this side: per-tick chance `NeutralisationChancePerTick` (max 1/20 at \|dpH\| = 12), outcome from `MixPH`. Matched strengths (MixPH 6.5–7.5, e.g. default pH 1 acid vs pH 13 base): `1 ACID + 1 BASE -> 1 SALT + 1 WATR`. Acid dominates (MixPH < 6.5): BASE spent to SALT, ACID survives with pH raised toward the mixture (tmp2 set via `StorePH`). Base dominates (MixPH > 7.5): mirror image. 2 -> 2 particles in every case; neutral products carry tmp2 = 0. |
| `src/simulation/elements/BASE.cpp` | `update()`, dilution branch; old ACID branch removed | Dilution bounded: only BASE with life >= `BASE_DILUTE_MIN_LIFE` (40) shares alkalinity with neighbouring water; the split still halves the source's life, so one seed (life <= 100) yields at most 4 BASE particles by dilution (a default life-76 seed yields 2), and total alkalinity (sum of life) is conserved. Old `BASE + ACID -> 2xSLTW` life-decrement branch removed — ACID.cpp now owns neutralisation, so the rate is counted once and the products match `HCl + NaOH -> NaCl + H2O`. CAUS branch, soap, rusting and GOO/BCOL branches unchanged. |
| `src/simulation/elements/O2.cpp` | `update()`, `TYP(r)==PT_FIRE` branch | Oxygen is an oxidiser, not a fuel: an O2 particle next to FIRE is now consumed (1/3 per tick -> CO2) only when a flammable fuel neighbour is present, and never when H2 is near (H2 + O2 goes through the FIRE tmp-bit path to WTRV). With no fuel nearby the O2 is only heated, not consumed, and a flame front no longer advances through pure oxygen. The old 2/3 `O2 -> FIRE` / 1/3 `O2 -> CO2` split is gone. FIRE temperature boost from O2 contact and the tmp-bit O2 flag are unchanged; PLSM branch unchanged. |
| `src/simulation/elements/IRON.cpp`, `BMTL.cpp`, `MIRON.cpp`, `CHLO.cpp` | rust routes | Rusting now requires and consumes a neighbouring oxidant (O2 gas or WATR/DSTW, via `FindOxidantNeighbour`): `1 iron + 1 oxidant -> 2 RUST`. IRON + BRIN (1/100) and BMTL + BRIN (1/300) need an oxidant neighbour in addition to the brine (brine itself is not consumed); BMTL + WATR (1/3000) consumes the water neighbour; MIRON + O2 (1/200, > 1273 K) consumes the O2; CHLO + IRON/METL (1/500) treats chloride as a catalyst (not consumed) and consumes the oxidant instead. The upstream IRON -> BMTL embrittlement path is unchanged (O2/SALT/WATR there are catalysts, not reagents). |
| `src/simulation/elements/FIRE.cpp` | `Element_FIRE_update`, ignition branch + `PT_FIRE` death branch | Fuel type is recorded in the new FIRE particle's ctype at ignition (free storage; FIRE already carries ctype in saves and nothing reads it). When a fuel-derived flame dies (life <= 1, not the H2 + O2 -> WTRV case), WOOD/PLNT -> ASH with chance 1/20, OIL/GUNP -> SOOT with chance 1/30; otherwise it becomes SMKE exactly as before (including the hot-ember branch). The dying FIRE particle itself becomes the residue (1:1); its temperature is kept. SMKE branches now reset ctype to 0 so a fuel ctype does not leak into smoke. |
| `src/simulation/elements/CHLO.cpp` | `update()`, H2 branch | `H2 + Cl2 -> 2 HCl` (1/50) now requires light via the `HasDaylight` proxy (open sky above, or an adjacent PHOT particle); in the dark it does not run. Hydrolysis (CHLO + WATR -> ACID) and chloride corrosion unchanged except the corrosion now consumes an oxidant (see above). |
| `src/simulation/elements/PLNT.cpp` | `update()`, usual-PLNT CO2 branch | The CO2 sprout growth (1/20 on CO2 absorption) now requires light via the same `HasDaylight` proxy. The CO2 uptake and the O2 release themselves are still light-independent (documented simplification). |

### Equations used (v0.4)

- Neutralisation: `HCl + NaOH -> NaCl + H2O`; mixture pH from
  `[H+]`/`[OH-]` (`MixPH`; `MixPH(1, 13) = 7.0`, `MixPH(1, 7) ~= 1.3`).
  Rate per tick per pair: `(1/20) * (|dpH| / 12)`.
- Combustion: `2 C8H18 + 25 O2 -> 16 CO2 + 18 H2O + heat`, compressed to
  `1 O2 + fuel -> 1 CO2` (1/3 per tick, fuel present); H2O product not
  spawned. `H2 + O2 -> H2O` still via FIRE tmp bits.
- Rusting: `4 Fe + 3 O2 + 6 H2O -> 4 Fe(OH)3`, compressed to
  `1 Fe + 1 O2/H2O -> 2 RUST` (real 4:3 Fe:O2 ratio ≈ 1:1 per parcel).
- Ash/soot: wood/plant -> ash (mineral residue, ~1–5% of dry wood mass);
  oil/gunpowder -> soot (elemental carbon). Game rates 1/20 (ASH) and
  1/30 (SOOT) are tuning choices, not measured yields.
- Photochemistry: `H2 + Cl2 -> 2 HCl` (light-initiated, explosive in
  sunlight); photosynthesis `6 CO2 + 6 H2O + light -> C6H12O6 + 6 O2`.

### Behaviour changes to expect (supersedes the v0.1 notes above)

- **Fire in pure oxygen no longer spreads:** fill a sealed box with O2,
  ignite one corner. The flame does not advance through the O2 at all
  (no fuel), it just heats the gas and dies by its life countdown
  (FIRE.cpp already shortens life without fuel and starves flames in
  near-vacuum). The old expectation ("spreads a short distance, throws
  off CO2") is superseded.
- **Fire in oxygen-rich air with fuel** converts nearby O2 to CO2
  (1/3 per tick per O2 with a fuel neighbour); the fire is fed (life
  bonus 1/30 per tick near O2, unchanged).
- **Rusting is slower and needs air/water:** iron in brine with no O2
  or water neighbour does not rust; iron in water rusts only by
  consuming a neighbouring O2/water particle (which also becomes rust).
  Rust now appears at both the iron's and the oxidant's positions.
- **BASE no longer floods water:** one BASE particle in a lake makes at
  most 2 (life 76) to 4 (life 100) BASE particles. Ash-lye (ASH + WATR
  -> BASE, 1/200) and slaking (CAO + WATR -> BASE, 1/30) still work and
  still create BASE; a fresh BASE particle from those routes can itself
  dilute at most once.
- **Acid + base gives salt + water:** ACID meeting BASE neutralises to
  SALT + WATR (or leaves a weakened acid/base behind, with the new pH
  stored in tmp2) instead of the old 2xSLTW life-decrement reaction.
- **Fires leave a little ash/soot:** a burning wood pile leaves ASH
  (~1/20 of dying flames) and burning oil/gunpowder leaves SOOT
  (~1/30). Fires do not drown in residue.
- **H2 + Cl2 and plant sprouting need daylight:** the same mixtures
  sealed in a solid box (or buried under solid particles) do not react
  / do not sprout; in open air they behave as before. Plants still
  absorb CO2 and release O2 in the dark (uptake is not light-gated).

### What is still simplified (v0.4; do not claim more)

- No per-cell oxygen field: oxygen accounting is particle-based, not a
  continuous field. A full O2 concentration grid (with diffusion) is
  still deferred; the particle version covers fuel + flame + O2 meeting
  at one site. Ambient air is still implicit — only near-vacuum
  suffocates a fire.
- The daylight check is a proxy, not a light field (see
  `RealisticChemistry.h` §22): no propagation around corners, no
  attenuation, no day/night cycle, liquids/gases do not block it, walls
  other than WL_STREAM do block it, and a PHOT particle only counts
  while adjacent. Do not describe it as a light field.
- pH: the ACID dissolve chance does not yet scale with pH
  (`AcidStrengthFactor` exists but is not wired in); BASE pH does not
  yet vary with concentration (life); spent acid (life <= 50) can still
  neutralise via pH even though its dissolve budget is exhausted.
- BASE dilution bound has one slow loophole: boiling re-concentrates
  dilute base (evaporation branch, +1 life per boil tick, capped at
  100), so a hot, dilute pool can slowly become concentrated enough to
  dilute again. That is a real physical cycle (evaporation concentrates
  a solution), not unbounded creation.
- Fire residue: COAL/BCOL leave no residue (coal burns through its own
  slow-life path in COAL.cpp, which creates FIRE with ctype 0); fuel
  ignited by SMKE embers, by a pressure explosion, or by auto-ignition
  (e.g. GUNP at 673 K) keeps ctype 0 and leaves no residue — only the
  flame-ignition path in FIRE.cpp records the fuel.
- The stale comments in `ASH.cpp` / `SOOT.cpp` ("FIRE does not produce
  ASH/SOOT yet") are now out of date; those files were out of scope for
  this worker and were not edited — see the coordinator note below.
- Nothing was deferred outright: the H2 + Cl2 proxy and the
  photosynthesis sprout gate were both implemented with the shared
  `HasDaylight` helper. No new element files were touched; no new
  elements, IDs or names.

## Expected manual test outcomes (v0.4 additions)

- **Acid + base neutralises:** place ACID next to BASE. They convert to
  SALT + WATR (matched strengths) at up to 1/20 per tick per pair; a
  weak base against strong acid is spent first and the acid survives,
  visibly weaker (its stored pH rises toward the mixture pH).
- **Oxygen is consumed by fire only with fuel:** O2 next to a flame
  with no fuel stays O2; O2 next to a flame burning WOOD/OIL becomes
  CO2 (1/3 per tick). O2 next to H2 + flame is left alone (the FIRE
  tmp-bit path turns the flame into WTRV instead).
- **Rusting consumes its oxidant:** IRON in BRIN with an O2 neighbour
  rusts and the O2 particle also becomes RUST; the same setup with no
  O2/water neighbour does not rust.
- **BASE dilution is bounded:** one BASE particle in a large water body
  produces at most a few BASE particles, not an ocean of them.
- **Ash/soot:** burning a WOOD pile leaves scattered ASH; burning OIL
  leaves scattered SOOT. Most flames still end as SMKE.
- **Light gate:** H2 + CHLO in open air becomes ACID; the same mixture
  inside a sealed IRON box does not. PLNT next to CO2 in open air
  sprouts; the same plant under a solid roof does not sprout (but still
  absorbs CO2 and releases O2).
