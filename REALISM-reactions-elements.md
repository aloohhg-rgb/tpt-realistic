# REALISM-reactions-elements.md — New Elements & Reactions (Area 4, part 2)

**Fork:** `~/workspace/tpt-realistic/` — The Powder Toy v100.1
(commit `d768aeb`), GPL-3.0. This note covers the second chemistry
pass: 11 new elements and 20 new reactions. It extends
`RealisticChemistry.h` (reactions 7–20 there); this file is the
readable record, the header is the in-code record. Where they
disagree, the header wins for the implemented behaviour.

**Sources used throughout:** CRC Handbook of Chemistry and Physics
(densities, melting/boiling points, enthalpies); UNESCO / Millero &
Poisson seawater tables (brine); standard textbook chemistry
(acid–base, redox, cement chemistry — Taylor, *Cement Chemistry*;
glass-technology references for molten glass). All values are
approximate; the game compresses them onto per-particle, per-frame
chances, and every compression is noted where it happens.

**Conventions (same as RealisticChemistry.h):** one particle is a
parcel, not a molecule; ratios are per particle, not per mole.
"Mass-conserving" means particle-count conserving at the reaction
site unless explicitly counted otherwise.

## 1. New elements

All 11 names were appended at the **end** of `simulation_elem_names`
in `src/simulation/elements/meson.build` (after `SEED`), so every
existing element keeps its ID and old saves still load. Generated
IDs: RUST 196, BRIN 197, MGLS 198, MIRON 199, ASH 200, SOOT 201,
CHLO 202, AMMO 203, LIME 204, CAO 205, CNCR 206 (PT_NUM is 512, so
there is ample room). Registration is automatic: the meson list
generates the `PT_*` constants, the `Element_*()` declarations and
the `.cpp` compilation — no other file needs a hand-written entry.

| Element | Menu | Real basis | Density | Key game values |
|---|---|---|---|---|
| RUST | Powders | Fe2O3·nH2O, hematite 5.26 g/cm³, rust ~3.9–4.3 | ~4000 kg/m³ | Weight 80, HeatConduct 30, Hardness 5, melts 1838 K → LAVA |
| BRIN | Liquids | Saturated NaCl brine, ~26 % salt | ~1200 kg/m³ | Weight 40, Loss 0.93, HeatCapacity 1.8, freezes 252 K, boils 382 K |
| MGLS | Liquids | Molten soda-lime glass | ~2500 kg/m³ | Weight 70, Loss 0.65, sets 1473 K → GLAS, hot glow |
| MIRON | Liquids | Liquid iron | ~7000 kg/m³ | Weight 100, Loss 0.90, HeatConduct 251, freezes 1687 K → IRON, hot glow, conducts |
| ASH | Powders | Wood ash, ~25–45 % CaCO3, ~10 % K2CO3 | bulk ~0.5–0.9 g/cm³ | Weight 20, HeatConduct 10, Hardness 1 |
| SOOT | Powders | Elemental carbon, true density ~1.8–2.1 g/cm³ | fluffy | Weight 15, Flammable 20, Hardness 1 |
| CHLO | Gases | Cl2, 3.2 kg/m³, bp −34 °C | 2.5× air | Weight 3, Gravity 0.15, Diffusion 1.5, deadly |
| AMMO | Gases | NH3, 0.73 kg/m³, bp −33 °C | lighter than air | Weight 1, Gravity −0.05, Diffusion 2.0 |
| LIME | Powders | Limestone, CaCO3, 2710 kg/m³ | — | Weight 80, Hardness 3, calcines > 1098 K |
| CAO | Powders | Quicklime, CaO, 3350 kg/m³ | — | Weight 85, Hardness 5 |
| CNCR | Powders | Fresh concrete | ~2400 kg/m³ | Weight 70, Loss 0.90, Hardness 10, cures → STNE |

### Notes on choices

- **SOAP and H2O2 were NOT added.** SOAP already exists (with
  soap+oil foam/emulsification in `SOAP.cpp`), and BASE + OIL →
  SOAP (saponification) already exists in `BASE.cpp`. H2O2
  (hydrogen peroxide) was dropped: it would need a second new
  element family (peroxide chemistry) for one reaction, and its
  decomposition (2 H2O2 → 2 H2O + O2) has no clean in-game trigger
  without a catalyst element. It remains a candidate for later.
- **No HYGN element was added:** hydrogen already exists as H2
  (display name HYGN, `H2.cpp`), so electrolysis and the H2 + Cl2
  reaction use `PT_H2`.
- **MIRON freezes at 1687 K, not the real 1811 K,** to match the
  upstream IRON melting point in `IRON.cpp` (1687 K). The real
  value (1538 °C / 1811 K) is recorded in `RealisticLiquids.h`
  (`Real::IronMeltingK`) and in the REALISM.md gap list.
- **MGLS sets at 1473 K (1200 °C),** a single game value for the
  real softening range (~1400–1600 °C); glass has no sharp melting
  point.
- **BRIN freezes at 252.15 K** (eutectic −21.1 °C) to ICEI and
  boils at 382 K, mirroring SLTW (252.05 K / 383 K).

## 2. New reactions

Equations, implementation site, and simplification for each.
Full detail (including ratios) is in `RealisticChemistry.h`
reactions 7–20.

| # | Reaction | Equation | Site |
|---|---|---|---|
| R1 | Rusting (brine) | 4 Fe + 3 O2 + 6 H2O → 4 Fe(OH)3 | IRON.cpp (BRIN → RUST, 1/100) |
| R2 | Rusting (solid metal) | same | BMTL.cpp (BRIN 1/300, WATR 1/3000, solid only) |
| R3 | Molten-iron oxidation | Fe + O2 → Fe oxide (scale) | MIRON.cpp (> 1273 K, 1/200) |
| R4 | Chloride corrosion | Cl2 + Fe → rust | CHLO.cpp (IRON/METL, 1/500) |
| R5 | Rust reduction | Fe2O3 + 3 H2 → 2 Fe + 3 H2O | RUST.cpp (> 773 K, 1/100; RUST → IRON, H2 → WTRV) |
| R6 | Electrolysis | 2 H2O → 2 H2 + O2 | WATR.cpp (SPRK neighbour, 1/200; WATR → H2, neighbour WATR → O2) |
| R7 | Brine dilution | brine + water → salt water | BRIN.cpp (BRIN + WATR → 2×SLTW, 1/100) |
| R8 | Brine evaporation | brine → salt (dry) | BRIN.cpp (> 373 K, 1/500; BRIN → SALT) |
| R9 | Limestone + acid | CaCO3 + 2 HCl → CaCl2 + CO2 + H2O | ACID.cpp (LIME → CO2, acid pays dissolve cost 2) |
| R10 | Calcination | CaCO3 → CaO + CO2 (> 825 °C) | LIME.cpp (> 1098 K, 1/200; LIME → CAO + CO2 if a free cell exists) |
| R11 | Quicklime slaking | CaO + H2O → Ca(OH)2, ΔH ≈ −63.7 kJ/mol | CAO.cpp (1/30; CAO → BASE, +150 K, water consumed) |
| R12 | Ash lye leaching | K2CO3 + H2O → KHCO3 + KOH (simplified) | ASH.cpp (1/200; ASH → BASE, water is solvent, unchanged) |
| R13 | Ammonia + acid | NH3 + HCl → NH4Cl | AMMO.cpp (1/20; AMMO → SALT, acid consumed) |
| R14 | Ammonia fertiliser | NH3 uptake → growth | AMMO.cpp (PLNT neighbour, 1/100; new PLNT sprout) |
| R15 | Chlorine hydrolysis | Cl2 + H2O ⇌ HCl + HOCl | CHLO.cpp (1/100; CHLO → ACID, water unchanged) |
| R16 | Hydrogen + chlorine | H2 + Cl2 → 2 HCl | CHLO.cpp (1/50; both → ACID) |
| R17 | Photosynthesis growth | 6 CO2 + 6 H2O + light → C6H12O6 + 6 O2 | PLNT.cpp (CO2 uptake, 1/20 extra sprout; light not checked) |
| R18 | Soot oxidation | C + O2 → CO2 | SOOT.cpp (> 800 K, 1/50; both → CO2) |
| R19 | Molten-iron quench | Fe(l) + H2O → Fe(s) + steam | MIRON.cpp (1/10; MIRON → IRON, WATR → WTRV) |
| R20 | Molten-glass quench | glass(l) + H2O → glass(s) | MGLS.cpp (1/20; → GLAS 3/4, BGLA 1/4 thermal shock; water → WTRV 1/2) |
| R21 | Concrete curing | 2 C3S + 6 H2O → C3S2H3 + 3 Ca(OH)2 | CNCR.cpp (WATR neighbour 1/100 → STNE +20 K; self-cure 1/10000) |

### Pre-existing reactions documented (not changed here)

- BASE + OIL → SOAP (saponification, `BASE.cpp`, upstream).
- SOAP + OIL foam / emulsification (`SOAP.cpp`, upstream).
- WATR + SALT → SLTW; SLTW + SALT → 2×SLTW (upstream).
- PLNT + WATR → 2×PLNT; PLNT + CO2/SMKE → O2 (upstream).
- CO2 + WATR/DSTW → CBNW (upstream).
- H2 + O2 → WTRV via FIRE tmp bits (upstream).
- IRON → BMTL breakdown by SALT/SLTW/WATR/O2 (upstream; the
  new RUST routes are additional, not replacements).
- LAVA + WATR → STNE (upstream; the missing steam product is an
  Area 1 gap, noted in `RealisticChemistry.h` reaction 3).

## 3. Files changed / added (this pass only)

Added (11 element files):

- `src/simulation/elements/RUST.cpp`
- `src/simulation/elements/BRIN.cpp`
- `src/simulation/elements/MGLS.cpp`
- `src/simulation/elements/MIRON.cpp`
- `src/simulation/elements/ASH.cpp`
- `src/simulation/elements/SOOT.cpp`
- `src/simulation/elements/CHLO.cpp`
- `src/simulation/elements/AMMO.cpp`
- `src/simulation/elements/LIME.cpp`
- `src/simulation/elements/CAO.cpp`
- `src/simulation/elements/CNCR.cpp`

Edited (build list + reaction hooks, all additive):

- `src/simulation/elements/meson.build` — 11 names appended after
  `SEED` (IDs 196–206; no existing ID moved).
- `src/simulation/elements/WATR.cpp` — electrolysis (R6).
- `src/simulation/elements/IRON.cpp` — brine rusting (R1).
- `src/simulation/elements/BMTL.cpp` — solid-metal corrosion (R2).
- `src/simulation/elements/ACID.cpp` — limestone → CO2 (R9).
- `src/simulation/elements/PLNT.cpp` — photosynthesis growth (R17).
- `src/simulation/RealisticChemistry.h` — reactions 7–20 +
  pre-existing list (documentation only, no code).
- `src/simulation/RealisticLiquids.h` — `Real::Brine*`,
  `Real::MoltenGlass*`, `Real::LiquidIron*` constants, source
  notes [B1]/[G1]/[I1], game-scale mapping entries.

NOT touched (per task boundaries): `Simulation.cpp`, `Air.cpp`,
`Air.h`, `Renderer.cpp`, `RendererSettings.h`,
`RealisticThermal.h`, `~/workspace/powder-toy/` (original),
`~/workspace/tpt-rust/` (abandoned Rust version).

## 4. Verification

- `g++ -std=c++20 -fsyntax-only` passes on all 11 new files, on
  all 5 edited element files (WATR, IRON, BMTL, ACID, PLNT) and
  on `ElementClasses.cpp` (which exercises the generated
  `ELEMENT_NUMBERS` macro over the full list).
- `ElementNumbers.h` is generated by meson, so the syntax check
  used a throwaway stub generated from the meson list into
  `/tmp/tpt-stub/ElementNumbers.h` (never written into the source
  tree): `g++ -std=c++20 -fsyntax-only -Isrc -I/tmp/tpt-stub
  src/simulation/elements/<FILE>.cpp`.
- No full meson build was run (coordinator's job). Registration
  needs no other step: the meson list is the single source of
  truth for element IDs, `PT_*` constants, `Element_*()`
  declarations and compilation.

## 5. What remains unrealistic

- **No fire-produced ash/soot.** Real fires leave ASH and SOOT,
  but FIRE.cpp (Area 1's file) decides combustion products; WOOD /
  PLNT / OIL burning still yields FIRE → SMKE, not ASH/SOOT.
  Needs a one-line-class change in FIRE.cpp's burn-out path.
- **No pH, no molar masses, no gas law** (same as v0.1 gaps).
  Ammonia dissolving in water (NH3 + H2O ⇌ NH4+ + OH−) is not
  modelled; AMMO only reacts with ACID and PLNT.
- **Oxygen is ambient, not consumed**, in the rusting reactions
  (R1–R4): iron rusts in air without depleting any O2 particle.
  An explicit oxygen field (see REALISM.md gaps) would fix this.
- **Chlorine hydrolysis equilibrium** (Cl2 + H2O ⇌ HCl + HOCl)
  is one-way here; real pool chemistry is pH-dependent.
- **H2 + Cl2 light initiation** is not modelled (no PHOT check);
  the reaction runs on plain contact.
- **Photosynthesis light check** is not modelled (PHOT moves too
  fast to catch in a neighbour scan); daylight is assumed.
- **Cured concrete is STNE** (basalt-like stone), not a distinct
  cured-concrete material; the aggregate/cement distinction is
  not modelled.
- **Iron melting point 1687 K** (upstream) vs real 1811 K;
  MIRON follows the game value for consistency.
- **Calcination CO2 is lost** when no empty neighbouring cell is
  free; the 1 LIME → 1 CAO + (0–1) CO2 bookkeeping is approximate.
- **H2O2 (hydrogen peroxide)** was not added; its decomposition
  (2 H2O2 → 2 H2O + O2) still has no in-game route.
- **No sulfur element**, so sulfur + oxygen (S + O2 → SO2) still
  has no in-game route either.
