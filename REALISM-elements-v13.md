# REALISM — v0.13 new elements

v0.13 adds 8 new elements, appended after PENT in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.12 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. One
existing element changes: SODA heated now decomposes
to real SODC instead of a SALT proxy (carbonate cycle,
below).

## ID table

v0.12 ended at PENT = 283. v0.13: SODC = **284**,
BLEA = 285, FORA = 286, KCLO = 287, PALL = 288,
BENZ = 289, ZIRC = 290, PRPE = **291** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 284 | SODC | powder | Sodium carbonate, Na₂CO₃. Density ~2.54 g/cm³, mp 851 °C (1124 K), cp ~1.04 J/g/K ~, 1% solution pH ~11.6. Washing soda. | CRC Handbook; NIST Chemistry WebBook |
| 285 | BLEA | liquid | Sodium hypochlorite bleach, NaOCl(aq) ~3–8%. Density ~1.08 g/cm³, parcel pH ~12.0, decomposes/boils ~100 °C (373 K), cp ~3.9 J/g/K ~. | CRC Handbook; NIST Chemistry WebBook |
| 286 | FORA | liquid | Formic acid, HCOOH. Density ~1.22 g/cm³, bp 100.8 °C (374 K), cp ~2.15 J/g/K ~, pKa 3.75, parcel pH ~2.2. Reducing acid. | CRC Handbook; NIST Chemistry WebBook |
| 287 | KCLO | powder | Potassium chlorate, KClO₃. Density ~2.32 g/cm³, mp/decomposes ~356 °C (629 K), cp ~0.8 J/g/K ~. Oxygen preparation, matches. | CRC Handbook; NIST Chemistry WebBook |
| 288 | PALL | solid metal | Palladium, Pd. Density ~12.02 g/cm³, mp 1555 °C (1828 K), cp ~0.244 J/g/K, k ~72 W/m/K. Catalyst metal. | CRC Handbook; NIST Chemistry WebBook |
| 289 | BENZ | liquid | Benzene, C₆H₆. Density ~0.877 g/cm³, bp 80.1 °C (353 K), cp ~1.74 J/g/K, flash point −11 °C, auto-ignition ~498 °C. Carcinogen. | CRC Handbook; NIST Chemistry WebBook |
| 290 | ZIRC | solid metal | Zirconium, Zr. Density ~6.52 g/cm³, mp 1855 °C (2128 K), cp ~0.278 J/g/K, k ~23 W/m/K. Nuclear cladding. | CRC Handbook; NIST Chemistry WebBook |
| 291 | PRPE | gas | Propene, C₃H₆. Density ~1.74 kg/m³, bp −47.6 °C, cp ~1.52 J/g/K ~, auto-ignition ~455 °C (728 K). Alkene feedstock. | CRC Handbook; NIST Chemistry WebBook |

## Reactions (57 new)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | SODC+WATR | BASE pH 11.6 | SODC.cpp | 1/20 |
| 2 | SODC+ACID | CO2+SALT | SODC.cpp | 1/10 |
| 3 | SODC+HSO4 | CO2+SALT | SODC.cpp | 1/10 |
| 4 | SODC+ACOH | CO2+SALT | SODC.cpp | 1/20 |
| 5 | SODC+CALH | CALC+BASE pH 13.0 causticising | SODC.cpp | 1/50 |
| 6 | SODC+CO2 | 2xSODA carbonation | SODC.cpp | 1/200 |
| 7 | SODC+CUSO | 2xSALT CuCO3 precipitate | SODC.cpp | 1/20 |
| 8 | BLEA+ACID | CHLO+SALT chlorine release | BLEA.cpp | 1/10 |
| 9 | BLEA+AMMO | GAS+SALT chloramine | BLEA.cpp | 1/20 |
| 10 | BLEA+HPOX | O2+SALT | BLEA.cpp | 1/10 |
| 11 | BLEA+THIO | 2xSALT dechlorination | BLEA.cpp | 1/20 |
| 12 | BLEA+PLNT | SALT+ASH bleaching | BLEA.cpp | 1/50 |
| 13 | BLEA+H2S | SALT+SULF | BLEA.cpp | 1/20 |
| 14 | BLEA+IRON | SALT+RUST corrosion | BLEA.cpp | 1/100 |
| 15 | FORA+BASE | pH model SALT/WATR | FORA.cpp | pH-scaled |
| 16 | FORA+SODA | CO2+SALT | FORA.cpp | 1/20 |
| 17 | FORA+CALC | CO2+SALT | FORA.cpp | 1/50 |
| 18 | FORA+HSO4 | CMON+WATR dehydration | FORA.cpp | 1/50 |
| 19 | FORA+PERM | CO2+ASH | FORA.cpp | 1/50 |
| 20 | FORA+BLEA | CO2+SALT | FORA.cpp | 1/20 |
| 21 | FORA+ETOH | GAS+WATR ethyl formate | FORA.cpp | 1/100 |
| 22 | KCLO thermal >629K | SALT+O2 spawned | KCLO.cpp | 1/100 |
| 23 | KCLO+MNDX >500K | SALT+O2, MNDX kept (catalyst) | KCLO.cpp | 1/20 |
| 24 | KCLO+SULF | SALT+SO2, +80K | KCLO.cpp | 1/50 |
| 25 | KCLO+PHOS | SALT+ASH, +100K | KCLO.cpp | 1/20 |
| 26 | KCLO+GLUC | SALT+CO2, +60K | KCLO.cpp | 1/50 |
| 27 | KCLO+ACID | SALT+CHLO (ClO2 proxy) | KCLO.cpp | 1/50 |
| 28 | KCLO+HSO4 | SALT+CHLO, +50K | KCLO.cpp | 1/20 |
| 29 | KCLO+ALUM/LAVA(ALUM) >700K | ASH+SALT flash powder | KCLO.cpp | 1/50 |
| 30 | PALL+HPOX | PALL+O2 (catalyst) | PALL.cpp | 1/20 |
| 31 | PALL+CMON >400K | PALL+CO2 (catalyst) | PALL.cpp | 1/100 |
| 32 | PALL+HNO3 | SALT+NO2 | PALL.cpp | 1/100 |
| 33 | PALL+CHLO >500K | 2xSALT PdCl2 | PALL.cpp | 1/100 |
| 34 | PALL+FLUO | 2xSALT PdF2 | PALL.cpp | 1/50 |
| 35 | PALL+SULF >600K | 2xSOOT PdS poison | PALL.cpp | 1/100 |
| 36 | PALL+OZON | ASH+O2 PdO | PALL.cpp | 1/100 |
| 37 | BENZ+HNO3 | OIL+WATR nitrobenzene | BENZ.cpp | 1/100 |
| 38 | BENZ+BROM | OIL+ACID bromobenzene | BENZ.cpp | 1/100 |
| 39 | BENZ+CHLO | OIL+ACID chlorobenzene | BENZ.cpp | 1/200 |
| 40 | BENZ+HSO4 >330K | OIL+WATR sulfonation | BENZ.cpp | 1/200 |
| 41 | BENZ+FLUO | SOOT+ACID, +80K | BENZ.cpp | 1/20 |
| 42 | BENZ+OZON | CO2+WATR ring cleavage | BENZ.cpp | 1/50 |
| 43 | BENZ+WAX | 2xOIL dissolving | BENZ.cpp | 1/50 |
| 44 | ZIRC+O2 >800K | 2xASH ZrO2 | ZIRC.cpp | 1/50 |
| 45 | ZIRC+WTRV >900K | ASH+H2 steam oxidation | ZIRC.cpp | 1/20 |
| 46 | ZIRC+HFAC | SALT+H2 | ZIRC.cpp | 1/20 |
| 47 | ZIRC+CHLO >600K | 2xSALT ZrCl4 | ZIRC.cpp | 1/50 |
| 48 | ZIRC+FLUO | 2xSALT ZrF4 | ZIRC.cpp | 1/20 |
| 49 | ZIRC+SULF >700K | 2xSOOT ZrS2 | ZIRC.cpp | 1/100 |
| 50 | ZIRC+HSO4 >500K | SALT+SO2 | ZIRC.cpp | 1/200 |
| 51 | PRPE+O2 >728K | CO2+WTRV auto-ignition | PRPE.cpp | 1/20 |
| 52 | PRPE+BROM | 2xOIL dibromopropane | PRPE.cpp | 1/20 |
| 53 | PRPE+CHLO | OIL+ACID | PRPE.cpp | 1/50 |
| 54 | PRPE+HPOX | OIL+WATR propylene oxide | PRPE.cpp | 1/100 |
| 55 | PRPE+OZON | CO2+WATR ozonolysis | PRPE.cpp | 1/20 |
| 56 | PRPE+ACID | OIL+WATR isopropanol | PRPE.cpp | 1/100 |
| 57 | PRPE+NO2 >600K | CO2+ACID | PRPE.cpp | 1/50 |

Every new element has 7–8 interactions (SODC 7,
BLEA 7, FORA 7, KCLO 8, PALL 7, BENZ 7, ZIRC 7,
PRPE 7); no orphans. Phase changes: BLEA boils/
decomposes to GAS at 373.15 K; FORA boils to GAS at
373.95 K; BENZ boils to GAS at 353.25 K; PALL melts
to LAVA(ctype) at 1828.15 K; ZIRC melts to
LAVA(ctype) at 2128.15 K; SODC/KCLO/PRPE are ITH
with thermal-decomposition (KCLO) or hot gates
(PRPE auto-ignition) in update(). Integration change
(not counted above): SODA heated above 353 K now
decomposes to SODC + CO2 instead of SALT + CO2
(SODA.cpp) — the product finally has its own element.

## System deepened: carbonate cycle + pH weak-base end

`DefaultPH(SODC) = 11.6` makes washing soda the
weakest base parcel in the model, below CALH
limewater (12.4) and BASE (13.0), mirroring BORC
(5.1) at the weak-acid end in v0.12: SODC dissolving
becomes a BASE parcel with stored pH 11.6
(`tmp2 = StorePH(11.6)`), so MixPH neutralisation
against a strong acid is asymmetric in the base's
disfavour. `DefaultPH(BLEA) = 12.0` and
`DefaultPH(FORA) = 2.2` are recorded alongside (FORA
uses the pH model against BASE; BLEA + ACID releases
Cl2 instead of neutralising, so its pH has no MixPH
call site yet). The carbonate cycle closes in the
same round: SODA --heat--> SODC + CO2 (SODA.cpp),
SODC + CO2 --> 2 SODA (carbonation, 1/200), and
SODC + CALH --> CALC + BASE pH 13.0 (causticising)
links the cycle to the lime cycle. Thermal table
gained the 8 v0.13 rows. Reaction-site arithmetic
only, no per-frame cost.

## Dead-gate check

- SODC branches ungated, ITH (mp 1124 K, thermally
  stable) ✓.
- BLEA branches ungated, below its 373.15 K
  boiling/decomposition transition ✓.
- FORA branches ungated, below its 373.95 K boiling
  transition ✓.
- KCLO decomposition 629 K and MNDX-catalysed gate
  500 K, flash-powder gate 700 K on the ITH side,
  accepting solid or molten LAVA(ALUM) aluminium ✓.
- PALL gates 400/500/600 K, far below melt 1828 K ✓.
- BENZ sulfonation gate 330 K < boil 353.25 K; no
  auto-ignition branch (771 K unreachable for the
  liquid — the ACET/PENT precedent) ✓.
- ZIRC gates 500–900 K, far below melt 2128 K ✓.
- PRPE auto-ignition 728 K and NO2 gate 600 K, ITH ✓.

Deliberate non-reactions: BLEA + BASE (alkali
stabilises bleach); BENZ + PERM (benzene resists
permanganate — the classic distinguishing test);
BENZ + WATR (immiscible, floats — modelled by
Weight); PALL + ACID/WATR (noble); ZIRC + ACID/BASE/
cold WATR (protective ZrO2 film — HFAC is the
exception, and it is fast). Proxies: SALT for
carbonates/chlorate products/Pd and Zr halides,
ASH for P4O10/PdO/ZrO2, GAS for chloramine/ethyl
formate, SOOT for PdS/ZrS2/ring carbon, OIL for
nitro-/bromo-/chlorobenzene, benzenesulfonic acid,
dibromopropane, propylene oxide and isopropanol,
CHLO for ClO2. KCLO fuel reactions and BENZ + FLUO
carry capped exotherms (+50…+100 K, +80 K). MNDX and
PALL catalysis leave the catalyst unconsumed (YEST
pattern), bounded by contact; PALL + CMON compresses
the oxygen out (implicit ambient air, documented in
the file header).

Loop note: SODA --heat--> SODC + CO2 and
SODC + CO2 --> 2 SODA form a real cycle, but it is
not free: one direction consumes heat above 353 K,
the other consumes CO2 and runs at 1/200 without
pressure; net particle count is conserved (the CO2
spawned one way is the CO2 consumed the other).
Nothing regenerates BLEA, FORA, KCLO, PALL, BENZ,
ZIRC or PRPE.

## Build + headless tests (v0.13)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **523/523, exit 0,
  11m39s, binary 15 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: SODC 284, BLEA 285,
  FORA 286, KCLO 287, PALL 288, BENZ 289, ZIRC 290,
  PRPE 291.
- **New-elements scene** (`run-v13-new/`, Xvfb): frame
  1200, "done", no crash; totals 23350 → 18203 (600)
  → 17791 (1200); all 8 present at frame 1; by 1200
  SALT 3642, CO2 2465, BASE 443, SODA 233, GAS 785,
  ASH 110. Screenshot `screenshot-v13-600.png`.
  Caveats: FORA 0 by frame 600 (reacted/boiled —
  bp 374 K) and OIL only 9 at every snapshot (BENZ
  substitution at 1/100–1/200 loses to boiling and
  mixing in this scene; PRPE + BROM → OIL is verified
  in the micro scene instead); PALL nearly unchanged
  (2316 → 2297 — catalyst branches keep it, the rest
  are slow), CMON 137 → 136 (the hot PALL + CMON
  patch lost contact as the gas drifted).
- **Micro scene** (`run-v13-micro/`): carbonate cycle
  SODA 597 → 142 heated at 400 K with SODC in the
  SODA region 132 → 400 (frame 1 overlap is patch
  spread from the neighbouring SODC patch); SODC +
  WATR BASE 0 → 660 (pH 11.6 stamp); BLEA + ACID
  CHLO 2 → 244; KCLO 597 → 146 at 550 K with MNDX
  exactly constant at 354 and O2 0 → 152 (catalysis
  below the 629 K thermal gate); PALL exactly
  constant at 597 while HPOX 354 → 244; FORA + HSO4
  CMON 1 → 352; PRPE + BROM OIL transient 110 at
  frame 60, 0 by frame 150 (contact exhaustion, OIL
  then burns/disperses). Frame 300, "done".
- **Efficiency:** 8 neighbour-scan updates, pH
  arithmetic only at reaction sites, thermal rows read
  once at cache build. No frame-time measurement
  (Xvfb render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

