# REALISM — v0.4 new elements

v0.4 adds 6 new elements, appended after GYPS in
`src/simulation/elements/meson.build` (list order = ID order, so all
existing IDs are unchanged and old saves still load). Each element
follows the v0.3 pattern exactly: one `Element_<NAME>.cpp` file,
registration only in the meson.build list, `//@ ...` comments on every
reaction line, real approximate properties with sources in the file
header comment.

## A note on IDs: the v0.2/v0.3 docs are off by one

The v0.2/v0.3 docs state RUST = 196, SULF = 207, GYPS = 214. The
Meson generation in `src/meson.build` assigns `elem_id` starting at 0
and increments it once per entry in `simulation_elem_names`, so the
true ID of an element is its 0-based index in that list. Counting the
list (verified against git history at commits `cb40e6a` and `8cddfd4`):

- Base game: 195 entries (indices 0–194, `NONE` … `SEED`)
- v0.2 (11 elements): RUST = **195**, BRIN = 196, MGLS = 197,
  MIRON = 198, ASH = 199, SOOT = 200, CHLO = 201, AMMO = 202,
  LIME = 203, CAO = 204, CNCR = **205**
- v0.3 (8 elements): SULF = **206**, HPOX = 207, SODA = 208,
  SO2 = 209, ZINC = 210, ETOH = 211, GLYC = 212, GYPS = **213**
- v0.4 (6 elements): TITN = **214**, LEAD = 215, BRAS = 216,
  MAGN = 217, PHOS = 218, ETHN = **219**

So the v0.4 elements are IDs **214–219**, not 215–220 as the work
order assumed. Nothing else changes: the elements were appended at
the end of the list in both cases, so no existing ID moves. The
v0.2/v0.3 documentation values should be treated as one too high.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 214 | TITN | solid metal | Titanium, Ti. Density ~4.50 g/cm³, mp 1668 °C (1941 K), bp 3287 °C (3560 K), cp ~0.523 J/g/K, k ~21.9 W/m/K. Corrosion-resistant (protective TiO₂ film). | CRC Handbook |
| 215 | LEAD | solid metal | Lead, Pb. Density ~11.34 g/cm³, mp 327.5 °C (600.6 K), bp 1749 °C (2022 K), cp ~0.129 J/g/K, k ~35.3 W/m/K. Densest common metal in the game. **Toxic** — no safe exposure level (WHO). | CRC Handbook; WHO |
| 216 | BRAS | solid metal | Brass, Cu–Zn alloy (~67% Cu, ~33% Zn). Density ~8.4–8.7 g/cm³, melting range ~900–940 °C (1173–1213 K), cp ~0.38 J/g/K, k ~109–125 W/m/K. | CRC Handbook; MatWeb |
| 217 | MAGN | solid metal | Magnesium, Mg. Density ~1.74 g/cm³, mp 650 °C (923 K), bp 1090 °C (1363 K), cp ~1.02 J/g/K, k ~156 W/m/K. Lightest structural metal in the game. | CRC Handbook |
| 218 | PHOS | powder | White phosphorus, P₄. Density ~1.82 g/cm³, mp 44.1 °C (317.3 K), bp 280.5 °C (553.7 K), cp ~0.77 J/g/K, k ~0.24 W/m/K. Pyrophoric, auto-ignition ~34 °C (307 K). **Extremely toxic.** | CRC Handbook |
| 219 | ETHN | gas | Ethene / ethylene, C₂H₄. Density ~1.18 kg/m³ at STP (slightly lighter than air), mp −169.2 °C (104 K), bp −103.7 °C (169.5 K), cp ~1.53 J/g/K, k ~0.02 W/m/K, auto-ignition ~450 °C (723 K). Colourless in reality; pale blue-grey here so it is visible (same convention as SO₂). | CRC Handbook; NIST |

## Reactions (12 new — requirement was ≥ 10)

| # | Equation | In-game mapping | File | Rate |
|---|----------|-----------------|------|------|
| 1 | Ti + O₂ → TiO₂ | TITN + O₂ → 2×ASH (TiO₂ proxy), only above ~1473 K | TITN.cpp | 1/10 per tick |
| 2 | Pb + 2 HCl → PbCl₂ + H₂ | LEAD + ACID → H₂ + SALT (PbCl₂ proxy) | LEAD.cpp | 1/50 per tick |
| 3 | 2 Pb + O₂ → 2 PbO | LEAD + O₂ → 2×ASH (PbO/litharge proxy), only above 800 K | LEAD.cpp | 1/20 per tick |
| 4 | Mg + 2 H₂O → Mg(OH)₂ + H₂ | MAGN + WATR → H₂ + ASH (Mg(OH)₂ proxy) | MAGN.cpp | 1/100 cold, 1/10 above 373 K |
| 5 | 2 Mg + O₂ → 2 MgO | MAGN + O₂ → 2×ASH (MgO proxy), only above 883 K, left at 2500 K | MAGN.cpp | 1/5 per tick |
| 6 | Mg + 2 HCl → MgCl₂ + H₂ | MAGN + ACID → H₂ + SALT (MgCl₂ proxy) | MAGN.cpp | 1/10 per tick |
| 7 | P₄ + 5 O₂ → P₄O₁₀ | PHOS + O₂ → 2×SMKE (P₄O₁₀ white-smoke proxy), only above 307 K | PHOS.cpp | 1/5 per tick |
| 8 | C₂H₄ + 3 O₂ → 2 CO₂ + 2 H₂O | ETHN + O₂ → CO₂ + WTRV, only above 723 K | ETHN.cpp | 1/20 per tick |
| 9 | C₂H₄ + O₂ (short) → C (soot) + H₂O | ETHN + FIRE → SOOT (incomplete combustion; FIRE unchanged) | ETHN.cpp | 1/10 per tick |
| 10 | Zn (in brass) + 2 HCl → ZnCl₂ + H₂ | BRAS + ACID → METL (dezincified copper sponge proxy) + SALT (ZnCl₂ proxy) | BRAS.cpp | 1/100 per tick |
| 11 | Brass + salt water → tarnish crust | BRAS + BRIN → ASH (patina proxy) | BRAS.cpp | 1/1000 per tick |
| 12 | Cu–Zn alloying (seeded) | BRAS + ZINC → 2×BRAS, only above 700 K | BRAS.cpp | 1/20 per tick |

Reactivity-series cross-check (acid rates): MAGN 1/10 > ZINC 1/20 (v0.3)
> LEAD 1/50 — matching Mg > Zn > Pb. TITN has deliberately **no**
acid or brine reaction: its protective oxide film is the point of the
element, and the slow LEAD rate models the real passivating PbCl₂
coating.

## Behaviour notes (not reactions)

- **PHOS under water is safe.** Reaction 7 needs an O₂ neighbour, so
  PHOS fully surrounded by WATR cannot ignite — exactly how white
  phosphorus is stored in reality. Its ignition temperature (307 K)
  is below its melting point (317 K), so in air it burns before it
  can melt; molten phosphorus is not modelled (`HighTemperature =
  ITH`).
- **ETHN below auto-ignition** still ignites from an adjacent flame
  via the generic `Flammable = 100` path in FIRE.cpp (untouched);
  reaction 8 is the high-temperature auto-ignition path.
- **MAGN fire + water:** real magnesium fires cannot be put out with
  water — water feeds reaction 4. The game does not add a special
  punishment, but the water reaction is the reason.
- **BRAS alloying is seeded.** There is no copper element in this
  fork (COPR/COPP does not exist), so brass cannot be made from
  copper + zinc. Reaction 12 models zinc diffusing into existing
  hot brass; the copper half is treated as already present in the
  seed.

## What is simplified

- **1:1 particle compression everywhere.** Real stoichiometries
  (1:2, 1:3, 1:5) are compressed to one particle + one particle →
  one or two particles, as in v0.2/v0.3.
- **Proxies for missing product elements.** TiO₂, PbO, MgO,
  Mg(OH)₂ → ASH (white-powder proxy); PbCl₂, MgCl₂, ZnCl₂ → SALT;
  P₄O₁₀ → SMKE; dezincified copper sponge → METL; brass patina
  (real: green basic copper carbonate) → ASH. Each proxy is stated
  in the source-file header comment.
- **No health/toxicity model.** LEAD and PHOS are toxic in reality
  (stated in their descriptions and header comments); the game
  models no health effects.
- **ETHN liquefaction not modelled** (`LowTemperature = ITL`):
  liquid ethene (bp 169.5 K) has no element.
- **PHOS chemiluminescence omitted.** White phosphorus glows faint
  green in the dark in reality; the game has no glow model for
  powders.
- **PHOS melting not modelled** (see above: it ignites first in air).
- **TITN water feedback omitted.** Real titanium fires are worsened
  by water; not modelled.
- **BRAS melting point** is a single value (1200 K) although real
  brass melts over a range (~1173–1213 K).

## Candidates checked and rejected

- **NITR (nitrogen gas)** — already exists: `NITR.cpp` is
  nitroglycerin, not nitrogen. Rejected; ETHN chosen instead as the
  gas/organic element.
- **COPP/COPR (copper)** — no copper element exists in this fork, so
  BRAS could not be made from copper + zinc; the seeded-alloying
  reaction 12 was used instead.
- **Glycerol nitration (GLYC + ACID → nitroglycerin)** — explosives
  synthesis; explicitly out of scope, as in v0.3.
- **PHOS + steam → phosphine** — real but the product (PH₃, highly
  toxic gas) has no element and the reaction adds a toxicity path
  with no good proxy; left out.
- **ETHN polymerisation → polyethylene** — needs a catalyst and
  pressure; not modelled.

## Files changed

Added (6):

- `src/simulation/elements/TITN.cpp`
- `src/simulation/elements/LEAD.cpp`
- `src/simulation/elements/BRAS.cpp`
- `src/simulation/elements/MAGN.cpp`
- `src/simulation/elements/PHOS.cpp`
- `src/simulation/elements/ETHN.cpp`

Edited (1):

- `src/simulation/elements/meson.build` — appended the six names
  after `'GYPS'`, with a comment recording the corrected ID range
  214–219.

Not touched: `ACID.cpp`, `BASE.cpp`, `FIRE.cpp`, `O2.cpp`,
`Simulation.cpp`, `Renderer.cpp`, `RealisticThermal.h`,
`RealisticChemistry.h`, `DEST.cpp`, and every other existing element
file. No commit made.

## Verification

Full project build was not run (coordinator builds). Each new file
was syntax-checked with `g++ -std=c++20 -fsyntax-only` against a
stub `ElementNumbers.h` generated in `/tmp` from the meson.build list
(the real header is generated by Meson at build time and does not
exist in the tree). All six files pass; the control file
`SULF.cpp` passes with the same stub. The stub confirmed the list
has 220 entries (indices 0–219), which is how the ID correction
above was established.
