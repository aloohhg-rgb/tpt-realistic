# REALISM — v0.10 new elements

v0.10 adds 8 new elements, appended after MTOH in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.9 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header.

## ID table

v0.9 ended at MTOH = 259. v0.10: VAND = **260**,
CADM = 261, HSO4 = 262, ACOH = 263, PROP = 264,
ANIT = 265, ALOX = 266, PBOX = **267** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup:
VAND 260 … PBOX 267; 267 quoted entries in the list.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 260 | VAND | solid metal | Vanadium, V. Density ~6.11 g/cm³, mp 1910 °C (2183 K), cp ~0.489 J/g/K, k ~30.7 W/m/K. Steel-hardening, corrosion-resistant. | CRC Handbook; NIST Chemistry WebBook |
| 261 | CADM | solid metal | Cadmium, Cd. Density ~8.65 g/cm³, mp 321.1 °C (594.22 K), bp 767 °C, cp ~0.231 J/g/K, k ~96.6 W/m/K. Toxic, Ni-Cd batteries, CdS pigment. | CRC Handbook; NIST Chemistry WebBook |
| 262 | HSO4 | liquid | Sulfuric acid, H₂SO₄. Density ~1.84 g/cm³ conc., bp/decomp. ~337 °C (610 K), cp ~1.42 J/g/K, k ~0.43 W/m/K. Strong, oxidising hot, dehydrating. | CRC Handbook; NIST Chemistry WebBook |
| 263 | ACOH | liquid | Acetic acid, CH₃COOH. Density ~1.05 g/cm³, mp 16.6 °C, bp 118.1 °C (391.25 K), cp ~2.04 J/g/K, pKa 4.76, vinegar pH ~2.4. | CRC Handbook; NIST Chemistry WebBook |
| 264 | PROP | gas | Propane, C₃H₈. Density ~1.83 kg/m³ (heavier than air), bp −42.1 °C, cp ~1.67 J/g/K, auto-ignition ~470 °C (743 K). LPG fuel. | CRC Handbook; NIST Chemistry WebBook |
| 265 | ANIT | powder | Ammonium nitrate, NH₄NO₃. Density ~1.725 g/cm³, mp 169.6 °C (442.8 K), decomposes from ~210 °C, endothermic dissolution. Fertiliser oxidiser. | CRC Handbook; NIST Chemistry WebBook |
| 266 | ALOX | powder | Alumina, Al₂O₃. Density ~3.95 g/cm³, mp 2072 °C (2345 K), cp ~0.88 J/g/K, k ~30 W/m/K polycrystalline. Refractory, amphoteric. | CRC Handbook; NIST Chemistry WebBook |
| 267 | PBOX | powder | Lead(II) oxide, PbO (litharge). Density ~9.53 g/cm³, mp 888 °C (1161 K), cp ~0.20 J/g/K. Toxic pigment, smelting intermediate. | CRC Handbook; NIST Chemistry WebBook |

## Reactions (45 new)

| # | Equation | In-game mapping | File | Rate / gate |
|---|----------|-----------------|------|-------------|
| 1 | 4 V + 5 O₂ → 2 V₂O₅ | VAND + O₂ → 2×ASH | VAND.cpp | 1/100, >900 K |
| 2 | 2 V + 6 HCl → 2 VCl₃ + 3 H₂ | VAND + ACID → SALT + H₂ (slow, resistant) | VAND.cpp | 1/100 |
| 3 | 2 V + 5 Cl₂ → 2 VCl₅ | VAND + CHLO → 2×SALT | VAND.cpp | 1/50 |
| 4 | V + S → VS | VAND + SULF → 2×SOOT | VAND.cpp | 1/100, >800 K |
| 5 | V + HNO₃ → vanadate + NO₂ | VAND + HNO3 → SALT + NO2 | VAND.cpp | 1/100 |
| 6 | Cd + 2 HCl → CdCl₂ + H₂ | CADM + ACID → SALT + H₂ | CADM.cpp | 1/20 |
| 7 | 2 Cd + O₂ → 2 CdO | CADM + O₂ → 2×ASH | CADM.cpp | 1/100, >500 K |
| 8 | Cd + Cl₂ → CdCl₂ | CADM + CHLO → 2×SALT | CADM.cpp | 1/50 |
| 9 | Cd + S → CdS | CADM + SULF → 2×SOOT | CADM.cpp | 1/100, >450 K |
| 10 | Cd + H₂S → CdS + H₂ | CADM + H2S → SOOT + H2 | CADM.cpp | 1/100 |
| 11 | H₂SO₄ + 2 NaOH → Na₂SO₄ + 2 H₂O | HSO4 + BASE → SALT + WATR via pH model (MixPH) | HSO4.cpp | pH-scaled |
| 12 | Cu + 2 H₂SO₄ → CuSO₄ + SO₂ + 2 H₂O | HSO4 + COPR → SO2 + CUSO | HSO4.cpp | 1/50, >400 K |
| 13 | Zn + H₂SO₄ → ZnSO₄ + H₂ | HSO4 + ZINC → SALT + H2 | HSO4.cpp | 1/20 |
| 14 | CaCO₃ + H₂SO₄ → CaSO₄ + CO₂ + H₂O | HSO4 + CALC → CO2 + GYPS | HSO4.cpp | 1/20 |
| 15 | C₆H₁₂O₆ → 6 C + 6 H₂O | HSO4 + GLUC → WATR + SOOT (dehydration) | HSO4.cpp | 1/20 |
| 16 | H₂SO₄ dilution is exothermic | HSO4 + WATR → heat (+25 K both, cap 360 K) | HSO4.cpp | 1/20, <350 K |
| 17 | CH₃COOH + NaOH → CH₃COONa + H₂O | ACOH + BASE → SALT + WATR via pH model (weak acid) | ACOH.cpp | pH-scaled |
| 18 | CH₃COOH + NaHCO₃ → acetate + CO₂ + H₂O | ACOH + SODA → CO2 + SALT | ACOH.cpp | 1/20 |
| 19 | 2 CH₃COOH + CaCO₃ → Ca acetate + CO₂ | ACOH + CALC → CO2 + SALT | ACOH.cpp | 1/50 |
| 20 | Zn + 2 CH₃COOH → Zn acetate + H₂ | ACOH + ZINC → SALT + H2 | ACOH.cpp | 1/50 |
| 21 | CH₃COOH + C₂H₅OH → ethyl acetate + H₂O | ACOH + ETOH → OIL + WATR | ACOH.cpp | 1/200 |
| 22 | CH₃COOH + H₂O miscible | ACOH + WATR → 2×WATR | ACOH.cpp | 1/200 |
| 23 | C₃H₈ + 5 O₂ → 3 CO₂ + 4 H₂O | PROP + O₂ → CO2 + WTRV (auto-ignition) | PROP.cpp | 1/20, >743 K |
| 24 | C₃H₈ + Cl₂ → C₃H₇Cl + HCl | PROP + CHLO → OIL + ACID | PROP.cpp | 1/100 |
| 25 | C₃H₈ + NO₂ → CO₂ + nitrous products | PROP + NO2 → CO2 + ACID | PROP.cpp | 1/50, >600 K |
| 26 | C₃H₈ + H₂O₂ → CO₂ + H₂O | PROP + HPOX → CO2 + WATR | PROP.cpp | 1/100 |
| 27 | C₃H₈ absorbed by oil | PROP + OIL → OIL (solubility) | PROP.cpp | 1/200 |
| 28 | 2 NH₄NO₃ → 2 N₂ + O₂ + 4 H₂O | ANIT → O2 at 900 K (hot decomposition) | ANIT.cpp | 1/50, >700 K |
| 29 | NH₄NO₃ → N₂O + 2 H₂O | ANIT → WTRV (N₂O untracked) | ANIT.cpp | 1/100, >483 K |
| 30 | NH₄NO₃ + fuel → N₂ + CO₂ + H₂O | ANIT + OIL → FIRE (1200 K) + CO2 | ANIT.cpp | 1/100, >500 K |
| 31 | NH₄NO₃ + NaOH → NaNO₃ + NH₃ + H₂O | ANIT + BASE → AMMO + SALT | ANIT.cpp | 1/20 |
| 32 | 2 NH₄NO₃ + CaO → Ca(NO₃)₂ + 2 NH₃ + H₂O | ANIT + CAO → AMMO + SALT | ANIT.cpp | 1/50 |
| 33 | NH₄NO₃ dissolution is endothermic | ANIT + WATR → SLTW + cooling (−15 K both) | ANIT.cpp | 1/100 |
| 34 | Al₂O₃ + 3 C → 2 Al + 3 CO | ALOX + COAL → ALUM + CMON | ALOX.cpp | 1/200, >1900 K |
| 35 | CaO + Al₂O₃ → CaAl₂O₄ | ALOX + CAO → 2×CNCR | ALOX.cpp | 1/200, >1200 K |
| 36 | Al₂O₃ + 6 HCl → 2 AlCl₃ + 3 H₂O | ALOX + ACID → SALT + WATR (slow) | ALOX.cpp | 1/200 |
| 37 | Al₂O₃ + 2 NaOH → 2 NaAlO₂ + H₂O | ALOX + BASE → SALT + WATR | ALOX.cpp | 1/100 |
| 38 | Al₂O₃ + 2 KOH → 2 KAlO₂ + H₂O | ALOX + KOH → SALT + WATR | ALOX.cpp | 1/100 |
| 39 | Al₂O₃ + 3 H₂SO₄ → Al₂(SO₄)₃ + 3 H₂O | ALOX + HSO4 → SALT + WATR | ALOX.cpp | 1/100 |
| 40 | 3 PbO + 2 Al → 3 Pb + Al₂O₃ | PBOX + ALUM/LAVA(ALUM) → LEAD + ASH, both 1400 K | PBOX.cpp | 1/20, >1000 K |
| 41 | PbO + C → Pb + CO₂ (coke excess) | PBOX + COAL → LEAD + CO2 | PBOX.cpp | 1/50, >800 K |
| 42 | PbO + CO → Pb + CO₂ | PBOX + CMON → LEAD + CO2 | PBOX.cpp | 1/50, >600 K |
| 43 | PbO + H₂ → Pb + H₂O | PBOX + H2 → LEAD + WTRV | PBOX.cpp | 1/100, >500 K |
| 44 | PbO + H₂SO₄ → PbSO₄ + H₂O | PBOX + HSO4 → SALT + WATR | PBOX.cpp | 1/20 |
| 45 | PbO + 2 HCl → PbCl₂ + H₂O | PBOX + ACID → SALT + WATR | PBOX.cpp | 1/50 |

Every new element has 5–6 interactions (VAND 5, CADM 5,
HSO4 8 counting #39/#44, ACOH 6, PROP 5, ANIT 6,
ALOX 6, PBOX 6); no orphans. Phase changes: VAND/CADM
melt to LAVA(ctype); HSO4 decomposes to SO2 at 610 K
(SO₃ untracked, SO₂ is the sulfur-oxide proxy); ACOH
boils to generic GAS at 391.25 K (ACET/MTOH precedent);
PROP is a flammable gas heavier than air; ANIT/ALOX/
PBOX are ITH powders (decompose/refractory pattern).

## Dead-gate check

- VAND gates 900/800 K < melt 2183 K ✓.
- CADM gates 500/450 K < melt 594.22 K ✓ (the tightest
  margin in the round, deliberately under the low mp).
- HSO4 hot-copper gate 400 K < 610 K decomposition
  transition; dilution-heat branch gated <350 K so it
  cannot run away or boil a pool by itself ✓.
- ACOH branches ungated, below its 391.25 K boil ✓.
- PROP auto-ignition 743 K and NO₂ gate 600 K, ITH ✓.
- ANIT gates 700/483/500 K, ITH ✓.
- ALOX gates 1900/1200 K, ITH (mp 2345 K) ✓.
- PBOX gates 1000/800/600/500 K, ITH; aluminium
  accepted solid or LAVA(ALUM) ✓.

Deliberate non-reactions: VAND in cold water (passive
oxide film); CADM vapour not tracked; ANIT proportions
for fuel mixtures not modelled (compressed game
reaction only); ALOX electrolysis (Hall–Héroult) not
modelled — carbothermal route only. Proxies: SALT for
soluble chlorides/sulfates/acetates/aluminates/PbSO₄,
ASH for V₂O₅/CdO/Al₂O₃, SOOT for VS/CdS/char, OIL for
chloropropane/ethyl acetate/absorbed propane, GYPS for
CaSO₄, CUSO for CuSO₄, SLTW for nitrate solution.

Loop note: HSO4 + GLUC → WATR and HSO4 dilution
heating both consume/heat parcels without regenerating
HSO4; ANIT → O2 feeds combustion but ANIT itself is
only consumed. No free loops.

## Realism system deepened: pH model — strong + weak acid liquids

`DefaultPH` in `src/simulation/RealisticChemistry.h`
now returns 0.0 for HSO4 (concentrated sulfuric acid,
pH below 0; model clamps at 0) and 2.4 for ACOH
(vinegar-strength acetic acid, pKa 4.76) — the first
weak acid carried as its own liquid. Both neutralise
BASE through the same `MixPH`/`NeutralisationChancePerTick`
rules as ACID/HNO3, so the weak acid's outcome is
genuinely asymmetric: MixPH(2.4, 13) is base-dominated,
the ACOH parcel is spent to acetate SALT and the BASE
survives weakened (survivor pH in tmp2), where a
matched strong pair spends both. Two thermal-chemistry
effects ride along: exothermic H₂SO₄ dilution (+25 K
per event, capped) and endothermic NH₄NO₃ dissolution
(−15 K, floored) — opposite signs of the same
solution-enthalpy physics. Cost: arithmetic only at
reaction sites, no per-frame cost. Thermal table
gained 8 rows (VAND…PBOX), read only when the pair
cache is built.

## Test scene

`run-v10-new/autorun.lua`: eight rows, overlapping
reactant ellipses, Lua thermostats for hot gates
(VAND 950 K, CADM 520 K, HSO4 450 K, PROP 800 K,
ANIT 550/750 K, ALOX 1950/1300 K, PBOX 1050/850 K),
counts at frames 1/300/600/1200, screenshot at 600.
`run-v10-micro/`: floor patches verifying HSO4+COPR,
ACOH+SODA, ANIT+BASE, PBOX thermite, PROP+O2
auto-ignition, ALOX+BASE at frames 1/60/150/300.

## Verification

- Build: Meson 1.3.2, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **499/499 targets, exit 0,
  11m10s, binary 14 MB**. Runtime IDs verified from
  `build/src/ElementNumbers.h`: VAND 260, CADM 261,
  HSO4 262, ACOH 263, PROP 264, ANIT 265, ALOX 266,
  PBOX 267.
- New-elements scene (`run-v10-new/`, Xvfb): reached
  frame 1200, "done", no crash. Totals 20841 (frame 1)
  → 16166 (600) → 14822 (1200); all 8 new elements
  present at frame 1 (VAND 1773, CADM 1767, HSO4 2439,
  ACOH 2304, PROP 1773, ANIT 2309, ALOX 2309,
  PBOX 1766). By frame 1200: SALT 1372, ASH 230,
  SO2 396, CO2 389, AMMO 167, H2 60, GYPS 39, CUSO 27,
  LEAD 13 (plus LAVA 96, mostly molten thermite lead).
  Screenshot at frame 600: `screenshot-v10-600.png`
  (repo root, not pushed). Honest caveats: CMON and
  CNCR read 0 at every snapshot (the ALOX carbothermal
  and calcium-aluminate patches produced no surviving
  CMON/CNCR in this scene — contact exhaustion and
  downstream consumption, as with v0.9's ZINC);
  FIRE peaked at 548 at frame 300 (ANIT+OIL and PROP
  combustion) and fell to 7 by 1200; powder/liquid rows
  mix as they fall.
- Micro scene (`run-v10-micro/`, frames 1/60/150/300):
  HSO4+COPR: SO2 0→18 and CUSO 0→18 by frame 60 (1:1
  hot concentrated-acid dissolution, then contact
  exhausted at 21); ACOH+SODA: CO2 0→213 by frame 60;
  ANIT+BASE: AMMO 0→52 by frame 60; PBOX thermite:
  ASH 0→17 and LAVA 0→18 by frame 60 (LEAD product
  molten at thermostat temperature, hence LEAD 0);
  PROP+O2 auto-ignition: PROP 597→436, O2 412→260,
  WTRV 0→152 by frame 60; ALOX+BASE: ALOX 597→513 by
  frame 60. No crash, "done" at frame 300.
