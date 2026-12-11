# REALISM — v0.9 new elements

v0.9 adds 8 new elements, appended after GLUC in `src/simulation/elements/meson.build` (list order =
ID order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.8 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header.

## ID table

v0.8 ended at GLUC = 251. v0.9: COBT = **252**, MANG = 253,
NO2 = 254, HNO3 = 255, CITR = 256, CUOX = 257, ZNOX = 258,
MTOH = **259** (runtime ID = list index + 1; removed WIND
slot at ID 146). Verified by counting the meson.build list:
259 quoted entries, all unique; runtime IDs re-verified
from `build/src/ElementNumbers.h` after the build (see
Verification).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 252 | COBT | solid metal | Cobalt, Co. Density ~8.90 g/cm³, mp 1495 °C (1768 K), bp 2927 °C, cp ~0.42 J/g/K, k ~100 W/m/K. Ferromagnetic superalloy/pigment metal. | CRC Handbook; NIST Chemistry WebBook |
| 253 | MANG | solid metal | Manganese, Mn. Density ~7.21 g/cm³, mp 1246 °C (1519 K), cp ~0.479 J/g/K, k ~7.8 W/m/K (poor conductor for a metal). Steel hardening. | CRC Handbook; NIST Chemistry WebBook |
| 254 | NO2 | gas | Nitrogen dioxide, NO₂. Brown, density ~1.88 kg/m³ at 25 °C, bp 21.2 °C (294.3 K), cp ~0.85 J/g/K, k ~0.015 W/m/K, strong oxidiser, acid-rain precursor. | CRC Handbook; NIST Chemistry WebBook |
| 255 | HNO3 | liquid | Nitric acid. Density ~1.51 g/cm³, mp −42 °C, bp 83 °C (356 K) with decomposition to NO₂, cp ~1.72 J/g/K, k ~0.37 W/m/K. Oxidising acid. | CRC Handbook; NIST Chemistry WebBook |
| 256 | CITR | powder | Citric acid, C₆H₈O₇. Density ~1.665 g/cm³, mp 153 °C (426 K), decomposes ~175 °C, pKa1 3.13, ~0.1 M solution pH ~2.1. | CRC Handbook; NIST Chemistry WebBook |
| 257 | CUOX | powder | Copper(II) oxide, CuO. Density ~6.31 g/cm³, decomposes to Cu₂O ~1326 °C (1599 K), cp ~0.535 J/g/K, k ~20 W/m/K. | CRC Handbook; NIST Chemistry WebBook |
| 258 | ZNOX | powder | Zinc oxide, ZnO. Density ~5.606 g/cm³, mp 1975 °C (2248 K), cp ~0.494 J/g/K, amphoteric white pigment/sunscreen. | CRC Handbook; NIST Chemistry WebBook |
| 259 | MTOH | liquid | Methanol, CH₃OH. Density ~0.792 g/cm³, bp 64.7 °C (337.85 K), cp ~2.53 J/g/K, k ~0.20 W/m/K, flash 11 °C, auto-ignition 464 °C, toxic. | CRC Handbook; NIST Chemistry WebBook |

## Reactions (36 new)

| # | Equation | In-game mapping | File | Rate / gate |
|---|----------|-----------------|------|-------------|
| 1 | 3 Co + 2 O₂ → Co₃O₄ | COBT + O₂ → 2×ASH | COBT.cpp | 1/100, >1000 K |
| 2 | Co + 2 HCl → CoCl₂ + H₂ | COBT + ACID → SALT + H₂ | COBT.cpp | 1/50 |
| 3 | Co + Cl₂ → CoCl₂ | COBT + CHLO → 2×SALT | COBT.cpp | 1/50 |
| 4 | Co + S → CoS | COBT + SULF → 2×SOOT | COBT.cpp | 1/100, >700 K |
| 5 | Mn + 2 HCl → MnCl₂ + H₂ | MANG + ACID → SALT + H₂ | MANG.cpp | 1/20 |
| 6 | Mn + 2 H₂O → Mn(OH)₂ + H₂ | MANG + WATR → ASH + H2 (hot water only) | MANG.cpp | 1/200, >360 K |
| 7 | 3 Mn + 2 O₂ → Mn₃O₄ | MANG + O₂ → 2×ASH | MANG.cpp | 1/100, >800 K |
| 8 | Mn + Cl₂ → MnCl₂ | MANG + CHLO → 2×SALT | MANG.cpp | 1/50 |
| 9 | 2 NO₂ → 2 NO + O₂ | NO2 → O2 (NO not tracked) | NO2.cpp | 1/200, >900 K |
| 10 | 3 NO₂ + H₂O → 2 HNO₃ + NO | NO2 + WATR → HNO3 + ACID | NO2.cpp | 1/20 |
| 11 | 2 NO₂ + 2 NaOH → NaNO₂ + NaNO₃ + H₂O | NO2 + BASE → SALT + WATR | NO2.cpp | 1/20 |
| 12 | NO₂ oxidises H₂S → S | NO2 + H2S → WATR + SULF | NO2.cpp | 1/50 |
| 13 | HNO₃ + NaOH → NaNO₃ + H₂O | HNO3 + BASE → SALT + WATR via pH model (MixPH) | HNO3.cpp | pH-scaled |
| 14 | Cu + 4 HNO₃ → Cu(NO₃)₂ + 2 NO₂ + 2 H₂O | HNO3 + COPR → NO2 + SALT (no H₂) | HNO3.cpp | 1/50 |
| 15 | Ag + 2 HNO₃ → AgNO₃ + NO₂ + H₂O | HNO3 + SILV → NO2 + SALT | HNO3.cpp | 1/100 |
| 16 | Co + 4 HNO₃ → Co(NO₃)₂ + 2 NO₂ + 2 H₂O | HNO3 + COBT → NO2 + SALT | HNO3.cpp | 1/50 |
| 17 | CaCO₃ + 2 HNO₃ → Ca(NO₃)₂ + CO₂ + H₂O | HNO3 + CALC → CO2 + SALT | HNO3.cpp | 1/20 |
| 18 | C₆H₈O₇ → char + volatiles | CITR → SOOT | CITR.cpp | 1/200, >450 K |
| 19 | C₆H₈O₇(s) → C₆H₈O₇(aq) | CITR + WATR → ACID at pH 2 (tmp2) | CITR.cpp | 1/100 |
| 20 | C₆H₈O₇ + 3 NaHCO₃ → citrate + 3 CO₂ + 3 H₂O | CITR + SODA → CO2 + SALT | CITR.cpp | 1/20 |
| 21 | 2 C₆H₈O₇ + 3 CaCO₃ → Ca citrate + 3 CO₂ | CITR + CALC → CO2 + SALT | CITR.cpp | 1/50 |
| 22 | C₆H₈O₇ + 3 NaOH → citrate + 3 H₂O | CITR + BASE → SALT + WATR | CITR.cpp | 1/20 |
| 23 | 3 CuO + 2 Al → 3 Cu + Al₂O₃ | CUOX + ALUM/LAVA(ALUM) → COPR + ASH, both 1600 K | CUOX.cpp | 1/20, >1000 K |
| 24 | CuO + H₂ → Cu + H₂O | CUOX + H2 → COPR + WTRV | CUOX.cpp | 1/50, >500 K |
| 25 | CuO + CO → Cu + CO₂ | CUOX + CMON → COPR + CO2 | CUOX.cpp | 1/50, >600 K |
| 26 | 2 CuO + C → 2 Cu + CO₂ | CUOX + COAL → COPR + CO2 | CUOX.cpp | 1/100, >900 K |
| 27 | CuO + 2 HCl → CuCl₂ + H₂O | CUOX + ACID → SALT + WATR | CUOX.cpp | 1/50 |
| 28 | ZnO + 2 HCl → ZnCl₂ + H₂O | ZNOX + ACID → SALT + WATR | ZNOX.cpp | 1/50 |
| 29 | ZnO + 2 KOH → K₂[Zn(OH)₄] | ZNOX + KOH/BASE → SALT + WATR (amphoteric) | ZNOX.cpp | 1/100 |
| 30 | ZnO + H₂S → ZnS + H₂O | ZNOX + H2S → ASH (pale ZnS) + WTRV | ZNOX.cpp | 1/50 |
| 31 | ZnO + C → Zn + CO | ZNOX + COAL → ZINC (1300 K) + CO2 | ZNOX.cpp | 1/100, >1200 K |
| 32 | CH₃OH + H₂O miscible | MTOH + WATR → 2×WATR | MTOH.cpp | 1/200 |
| 33 | 2 CH₃OH + 2 Na → 2 CH₃ONa + H₂ | MTOH + SODM → SALT + H2 | MTOH.cpp | 1/20 |
| 34 | CaO + 2 CH₃OH → Ca(OCH₃)₂ + H₂O | MTOH + CAO → SALT + WATR | MTOH.cpp | 1/100 |
| 35 | CH₃OH + 3 H₂O₂ → CO₂ + 5 H₂O | MTOH + HPOX → CO2 + WATR | MTOH.cpp | 1/100 |
| 36 | CH₃OH + NO₂ → CO₂ + nitrous products | MTOH + NO2 → CO2 + ACID | MTOH.cpp | 1/50 |

Every new element has 4–5 interactions (COBT 5 counting
#16, MANG 4, NO2 5 counting #36, HNO3 6 counting #10,
CITR 5, CUOX 5, ZNOX 4, MTOH 5); no orphans. Phase
changes: COBT/MANG melt to LAVA(ctype); HNO3 boils/
decomposes to NO2 at 356 K; MTOH boils to generic GAS at
337.85 K (ACET precedent, no vapour element); CITR/CUOX/
ZNOX decompose/sublime (ITH); NO2 is an oxidising gas.

## Dead-gate check

- COBT gates 1000/700 K < melt 1768 K ✓.
- MANG gates 360/800 K < melt 1519 K ✓.
- NO2 decomposition 900 K, ITH ✓.
- HNO3 branches ungated, below its 356 K boil/decompose
  transition ✓; no auto-ignition-style dead branch.
- CITR charring 450 K, ITH ✓.
- CUOX gates 1000/500/600/900 K, ITH; aluminium accepted
  solid or LAVA(ALUM) ✓.
- ZNOX smelting 1200 K, ITH ✓.
- MTOH: no temperature gate; auto-ignition (737 K) is
  deliberately not a branch — liquid boils at 337.85 K
  first (v0.7 rule, ACET/GLYC precedent) ✓.

Deliberate non-reactions: concentrated HNO3 passivates
IRON/ALUM (no branch); MANG in cold water near-inert
(hot-water gate); NO2 dimer N2O4 not modelled; methanol
vapour not tracked. Proxies: SALT for soluble
chlorides/nitrates/citrates/methoxides/zincate, ASH for
Co3O4/Mn3O4/Mn(OH)2/Al2O3/pale ZnS, SOOT for CoS, ACID
for NO/nitrous ensemble and dissolved citric acid.

Loop note: NO2 + WATR → HNO3 and HNO3 →(heat) NO2 is a
real cycle, but it consumes water and needs heat input;
no product regenerates a reactant for free.

## Realism system deepened: pH model extended to new acids

`DefaultPH` in `src/simulation/RealisticChemistry.h` now
returns 0.0 for HNO3 (concentrated nitric acid, pH ~0 or
below; model clamps at 0), HNO3 + BASE neutralisation
uses the same `MixPH`/`NeutralisationChancePerTick`
outcome rules as ACID + BASE (mismatched pairs spend only
the weaker reagent, survivor pH stored in tmp2), and
CITR dissolving in water produces ACID at pH 2.0
(`StorePH(2.0)`), so ACID.cpp's pH-scaled dissolve rate
and life cost make citric solution genuinely weaker than
pH 1 acid. Cost: integer/powf arithmetic only at reaction
sites, no per-frame cost. Thermal table gained 8 rows
(COBT…MTOH), read only when the pair cache is built.

## Test scene

`run-v9-new/autorun.lua`: eight rows, overlapping reactant
ellipses, Lua thermostats for hot gates (COBT 1050 K,
MANG 370 K, NO2 950 K, CITR 460 K, CUOX 1050/550 K,
ZNOX 1250 K), counts at frames 1/300/600/1200, screenshot
at 600. `run-v9-micro/`: floor patches verifying
HNO3+COPR, CITR+SODA, CUOX thermite, CITR+WATR,
ZNOX+KOH, MTOH+SODM at frames 1/60/150/300.

## Verification

- Build: Meson (`~/.local/bin`, `PYTHONPATH` to user
  site-packages), `meson setup build --buildtype=plain
  -Dcan_install=no -Dlua=lua5.2`, `ninja -C build -j1
  powder`: **491/491 targets, exit 0, 11m01s, binary
  14 MB**. Runtime IDs verified from
  `build/src/ElementNumbers.h`: COBT 252, MANG 253,
  NO2 254, HNO3 255, CITR 256, CUOX 257, ZNOX 258,
  MTOH 259.
- New-elements scene (`run-v9-new/`, Xvfb): reached frame
  1200, "done", no crash. Totals 19024 (frame 1) → 15207
  (600) → 14309 (1200); all 8 new elements present at
  frame 1 (COBT 1769, MANG 1766, NO2 2304, HNO3 1772,
  CITR 1769, CUOX 1772, ZNOX 2315, MTOH 1768). By frame
  1200: SALT 902, ASH 135, SOOT 191, H2 136, CO2 197,
  SULF 124, NO2 3317 (grown from HNO3 + COPR/CALC/BASE
  chemistry), MTOH 0 (reacted/diluted), CITR 292.
  Screenshot at frame 600: `screenshot-v09-600.png`
  (repo root, not pushed). Honest caveats: ZINC read 0
  (coke-smelt patch did not produce surviving ZINC in
  this scene — COAL is consumed by competing paths);
  CUOX fell only ~90 (thermite contact exhausts, see
  micro scene); powder/liquid rows mix as they fall.
- Micro scene (`run-v9-micro/`, frames 1/60/150/300):
  HNO3 597→515 and COPR 354→286 with NO2 0→82 (1:1
  nitric dissolution, no H2 from that pair); CITR+SODA
  CO2 2→73; CUOX thermite CUOX −14, ALUM −14, ASH +14
  by frame 60 (then contact exhausted); ZNOX+KOH:
  KOH 354→2; MTOH+SODM: H2 0→102, SODM 354→252;
  CITR+WATR: ACID transiently 5 at frame 60, consumed
  downstream by frame 300.
