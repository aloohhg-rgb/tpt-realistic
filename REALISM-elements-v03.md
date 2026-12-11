# REALISM — v0.3 new elements & reactions (worker B)

v0.3 adds 7 new elements, IDs 207–213, appended after CNCR in
`src/simulation/elements/meson.build` (order = ID order, so all
existing IDs are unchanged and old saves still load). Reaction
numbers 21–39 continue from `RealisticChemistry.h` (1–20); the
full v0.3 table is in `src/simulation/RealisticReactionsV03.h`,
and each reaction is also annotated inline at its site with
`//@`.

## New elements

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 207 | SULF | powder | Sulfur, S. Density ~2.07 g/cm³, mp 115.2 °C, bp 444.6 °C, cp ~0.71 J/g/K, k ~0.27 W/m/K, auto-ignition ~232 °C | CRC Handbook |
| 208 | HPOX | liquid | Hydrogen peroxide, H₂O₂. Density ~1.45 g/cm³, mp −0.43 °C, bp 150.2 °C (decomposes), cp ~2.6 J/g/K | CRC Handbook / NIST |
| 209 | SODA | powder | Sodium bicarbonate, NaHCO₃. Density ~2.20 g/cm³, cp ~1.05 J/g/K, k ~0.5 W/m/K, decomposes > ~80 °C, solution pH ~8.3 | CRC Handbook |
| 210 | SO2 | gas | Sulfur dioxide, SO₂. Density ~2.63 kg/m³ at STP (~2.3× air), bp −10 °C, cp ~0.62 J/g/K, k ~0.0086 W/m/K; real gas is colourless (pale colour here is for visibility only) | CRC Handbook |
| 211 | ZINC | metal (solid) | Zinc, Zn. Density ~7.14 g/cm³, mp 419.5 °C, bp 907 °C, cp ~0.388 J/g/K, k ~116 W/m/K | CRC Handbook |
| 212 | ETOH | liquid | Ethanol, C₂H₅OH. Density ~0.789 g/cm³, mp −114.1 °C, bp 78.4 °C, cp ~2.44 J/g/K, k ~0.17 W/m/K, flash point 13 °C, auto-ignition 363 °C | CRC Handbook / NIST |
| 213 | GLYC | liquid | Glycerol, C₃H₈O₃. Density ~1.26 g/cm³, mp 17.8 °C, bp 290 °C (decomposes), viscosity ~1.5 Pa·s (~1500× water), cp ~2.43 J/g/K, k ~0.29 W/m/K, flash point 160 °C, auto-ignition 370 °C | CRC Handbook |

Coverage of the brief's type requirement: gas — SO2; liquids —
HPOX, ETOH, GLYC; metal/solid — ZINC; powders — SULF, SODA.

## New reactions

| # | Equation | Where implemented | Rate / chance |
|---|----------|-------------------|---------------|
| 21 | S + O₂ → SO₂ (sulfur combustion) | SULF.cpp | 1/10 per tick, SULF > 505 K, O₂ neighbour; both → SO₂ |
| 22 | Fe + S → FeS (as BMTL proxy; SULF consumed) | SULF.cpp | 1/50 per tick, SULF > 505 K, IRON neighbour |
| 23 | 2 H₂O₂ → 2 H₂O + O₂, catalysed by MIRON / RUST / CAO (catalyst unchanged) | HPOX.cpp | 1/50 per tick with catalyst neighbour; O₂ spawned into free neighbour cell if one exists |
| 24 | 2 H₂O₂ → 2 H₂O + O₂, uncatalysed (very slow) | HPOX.cpp | 1/5000 per tick; O₂ not spawned |
| 25 | H₂O₂ + WOOD → H₂O + SAWD (bleaching / lignin oxidation) | HPOX.cpp | 1/1000 per tick |
| 26 | H₂O₂ + PLNT → H₂O (plant oxidised away) | HPOX.cpp | 1/500 per tick |
| 27 | NaHCO₃ + HCl → NaCl + CO₂ + H₂O (SODA → CO₂, ACID → SALT proxy) | SODA.cpp | 1/20 per tick |
| 28 | 2 NaHCO₃ → Na₂CO₃ + CO₂ + H₂O, heated (SODA → SALT proxy + CO₂) | SODA.cpp | 1/200 per tick, SODA > 353 K |
| 29 | SO₂ + H₂O ⇌ H₂SO₃ (SO₂ → ACID, water = solvent, unchanged) | SO2.cpp | 1/100 per tick |
| 30 | SO₂ smothers FIRE (fire killed, SO₂ unchanged) | SO2.cpp | 1/30 per tick |
| 31 | SO₂ damages PLNT (plant destroyed, SO₂ unchanged) | SO2.cpp | 1/500 per tick |
| 32 | Zn + 2 HCl → ZnCl₂ + H₂ (ZINC → H₂, ACID → SALT proxy) | ZINC.cpp | 1/20 per tick |
| 33a | ZINC + RUST → white rust (ASH proxy) + IRON (sacrificial restoration) | ZINC.cpp | 1/100 per tick |
| 33b | ZINC + BRIN → ASH (sacrificial corrosion; neighbouring iron untouched) | ZINC.cpp | 1/500 per tick |
| 34 | C₂H₅OH + 3 O₂ → 2 CO₂ + 3 H₂O (ETOH → CO₂, O₂ → WTRV) | ETOH.cpp | 1/20 per tick, ETOH > 636 K, O₂ neighbour |
| 35 | ETOH + WATR → 2 WATR (dilution; no mixture element) | ETOH.cpp | 1/200 per tick |
| 36 | ETOH + SOAP + OIL → dispersed OIL (carried; no particle changes type) | ETOH.cpp | 1/10 per tick; SOAP must also be adjacent |
| 37 | 2 C₃H₈O₃ + 7 O₂ → 6 CO₂ + 8 H₂O (GLYC → CO₂, O₂ → WTRV) | GLYC.cpp | 1/200 per tick, GLYC > 643 K (slow burn) |
| 38 | GLYC + WATR → 2 WATR (dilution) | GLYC.cpp | 1/100 per tick |
| 39 | GLYC + WTRV → GLYC (water vapour absorbed; GLYC unchanged) | GLYC.cpp | 1/100 per tick |

19 reactions in total (requirement was ≥ 12). Particle-count
conservation is documented per reaction in
`RealisticReactionsV03.h`; where the real stoichiometry is not
1:1 it is compressed to 1:1 per particle, as in v0.2. The
catalyst family for HPOX (reaction 23) is MIRON / RUST / CAO —
iron oxides (Fenton-type catalysis) and alkali — because v0.2
deliberately left H₂O₂ out until a catalyst family existed, and
this round adds that family with the element.

Proxies used (each documented at its site): BMTL for FeS (22);
SALT for NaCl / Na₂CO₃ / ZnCl₂ (27, 28, 32); ASH for ZnO /
Zn(OH)₂ "white rust" (33); PT_GAS for ethanol/glycerol vapour
(ETOH/GLYC boiling); WATR for dilute ethanol/glycerol mixtures
(35, 38).

## What was deliberately NOT added, and why

- **GYPS (gypsum, CaSO₄·2H₂O) and plaster setting**
  (`CaSO₄·½H₂O + ³⁄₂ H₂O → CaSO₄·2H₂O`). GYPS was in the
  candidate list, but v0.3 allows only 7 new elements
  (IDs 207–213) and requires at least one gas. Sulfur
  combustion needs a real SO₂ gas product, so **SO2 took
  GYPS's slot**. GYPS is deferred to a later round (it would
  be ID 214), not rejected — the equation is recorded in
  `RealisticReactionsV03.h` so the next round can implement
  it directly.
- **Glycerol nitration (GLYC + ACID → nitroglycerin).**
  Explosive synthesis; explicitly out of scope. ACID next to
  GLYC does nothing. GLYC is modelled only as a viscous sweet
  liquid that burns slowly.
- **SO₂ → SO₃ oxidation (Contact process).** Real, but needs
  a vanadium-pentoxide catalyst and a separate SO₃ element;
  neither exists. Deferred.
- **Zn + O₂ → ZnO (zinc burning in air).** Real (bright white
  flame), but needs FIRE.cpp ignition handling owned by
  another worker. Deferred.
- **H₂O₂ as a rocket monopropellant / H₂O₂ + ACID.** Real,
  but out of scope; HPOX is modelled only as an oxidiser,
  bleach and slow decomposer.
- **Dedicated ethanol-vapour, glycerol-vapour, Na₂CO₃, ZnCl₂
  or ZnO elements.** Each would cost an element slot; the
  proxies above (PT_GAS, SALT, ASH) are used instead and
  documented.

## Files changed (worker B only)

- New: `src/simulation/elements/SULF.cpp`, `HPOX.cpp`,
  `SODA.cpp`, `SO2.cpp`, `ZINC.cpp`, `ETOH.cpp`, `GLYC.cpp`
- New: `src/simulation/RealisticReactionsV03.h` (reaction
  table 21–39 + not-added list)
- New: `REALISM-elements-v03.md` (this file)
- Edited (append only): `src/simulation/elements/meson.build`
  — 7 names appended after `CNCR`, `#` comments only
- Not touched: `REALISM.md`, `EFFICIENCY.md`,
  `RealisticThermal.h`, `RealisticChemistry.h`,
  `src/simulation/Air.cpp`, `Simulation.cpp`, renderer files,
  `~/workspace/tpt-rust/`, `~/workspace/powder-toy/`.

## Syntax check

`g++ -fsyntax-only` was run per file (see report). A full
meson build was not run, per the brief (takes ~10 min and
conflicts with other workers).
