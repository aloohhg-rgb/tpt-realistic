# REALISM — v0.23 new elements

v0.23 adds 8 new elements, appended after SEPR in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.22 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Six
integration branches in existing elements: AMMO, PHAC,
SAWD (x2), UREA, GYPS. Three precipitate/decomposition
products are upgraded from the SALT proxy (PHAC+CALC
-> SSPH, KOH+ACID -> POTC, KCLO decomposition/fuel
branches -> POTC; not counted as new reactions, TITN
precedent).

## ID table

v0.22 ended at SEPR = 363. v0.23: AMSU = **364**,
MAPH = 365, DAPH = 366, POTC = 367, SSPH = 368,
APAT = 369, HUMS = 370, PEAT = **371** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 364 | AMSU | powder | Ammonium sulfate (NH4)2SO4 fertiliser. Density 1.77 g/cm³, cp ~1.4 J/g/K, decomposes above ~235 °C releasing NH3, very soluble. | CRC Handbook; fertiliser references |
| 365 | MAPH | powder | Monoammonium phosphate NH4H2PO4 (MAP). Density 1.80 g/cm³, cp ~1.1 J/g/K, acidic solution, decomposes above ~190 °C. | CRC Handbook; fertiliser references |
| 366 | DAPH | powder | Diammonium phosphate (NH4)2HPO4 (DAP). Density 1.62 g/cm³, cp ~1.2 J/g/K, loses NH3 from ~155 °C back to MAP. | CRC Handbook; fertiliser references |
| 367 | POTC | powder | Potassium chloride KCl, muriate of potash. Density 1.98 g/cm³, cp 0.69 J/g/K, melts 770 °C. | CRC Handbook |
| 368 | SSPH | powder | Single superphosphate, monocalcium phosphate + gypsum. Density ~2.2 g/cm³, cp ~1.0 J/g/K, only the monocalcium part is water-soluble. | Fertiliser references |
| 369 | APAT | powder | Apatite fluorapatite Ca5(PO4)3F, phosphate rock. Density ~3.2 g/cm³, cp ~0.8 J/g/K, near-insoluble in water. | CRC Handbook; mineral references |
| 370 | HUMS | powder | Humus/compost, soil organic matter. Bulk density ~0.6 g/cm³, cp ~1.5 J/g/K, alkali-extractable humate, pyrolyses to biochar. | Soil-science references |
| 371 | PEAT | solid | Peat, waterlogged plant matter. Bulk density ~0.4 g/cm³, cp ~1.9 J/g/K, fuel, smoulders, coalifies to coal + CH4. | Soil-science references |

Seven ITH powders and one ITH solid (PEAT), so every
hot gate below is reachable. Deliberate limit, as
v0.18–v0.22.

## Reactions (70 new: 64 in the new elements + 6 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | AMSU -> AMMO + SALT (thermal decomposition) | AMSU.cpp |
| 2 | AMSU + WATR -> 2xBRIN (dissolution) | AMSU.cpp |
| 3 | AMSU + BASE -> AMMO + SALT (volatilisation) | AMSU.cpp |
| 4 | AMSU + CAO -> AMMO + GYPS (quicklime volatilisation) | AMSU.cpp |
| 5 | AMSU + KOH -> AMMO + SALT (volatilisation) | AMSU.cpp |
| 6 | AMSU + ASH -> AMMO + SALT (wood-ash volatilisation) | AMSU.cpp |
| 7 | AMSU + PHAC -> MAPH + SALT (phosphate metathesis) | AMSU.cpp |
| 8 | AMSU + PLNT -> WATR + 2xPLNT (nitrogen uptake) | AMSU.cpp |
| 9 | MAPH -> PHAC + AMMO (thermal decomposition) | MAPH.cpp |
| 10 | MAPH + WATR -> 2xBRIN (dissolution) | MAPH.cpp |
| 11 | MAPH + AMMO -> DAPH + WATR (ammoniation, below 400 K) | MAPH.cpp |
| 12 | MAPH + BASE -> DAPH + WATR (neutralisation step) | MAPH.cpp |
| 13 | MAPH + CALC -> SSPH + CO2 (calcareous reversion) | MAPH.cpp |
| 14 | MAPH + LIME -> APAT + AMMO (lime fixation) | MAPH.cpp |
| 15 | MAPH + RUST -> ASH + WATR (iron-oxide P fixation) | MAPH.cpp |
| 16 | MAPH + PLNT -> WATR + 2xPLNT (phosphorus uptake) | MAPH.cpp |
| 17 | DAPH -> MAPH + AMMO (thermal ammonia loss) | DAPH.cpp |
| 18 | DAPH + WATR -> 2xBRIN (dissolution) | DAPH.cpp |
| 19 | DAPH + ACID -> MAPH + SALT (acidification) | DAPH.cpp |
| 20 | DAPH + HSO4 -> MAPH + SALT (acidification) | DAPH.cpp |
| 21 | DAPH + BASE -> AMMO + SALT (volatilisation) | DAPH.cpp |
| 22 | DAPH + CALC -> SSPH + AMMO (calcareous reversion) | DAPH.cpp |
| 23 | DAPH + CAO -> APAT + AMMO (lime fixation) | DAPH.cpp |
| 24 | DAPH + PLNT -> WATR + 2xPLNT (starter uptake) | DAPH.cpp |
| 25 | POTC + WATR -> 2xBRIN (dissolution) | POTC.cpp |
| 26 | POTC + HSO4 -> SALT + ACID (Mannheim process) | POTC.cpp |
| 27 | POTC + HNO3 -> KNO3 + ACID (nitrate conversion) | POTC.cpp |
| 28 | POTC + PHAC -> SALT + ACID (hot acid, KH2PO4 proxy) | POTC.cpp |
| 29 | POTC + AGNO -> AGCL + SALT (chloride test) | POTC.cpp |
| 30 | POTC + FLUO -> SALT + CHLO (fluorination) | POTC.cpp |
| 31 | POTC + PLNT -> WATR + 2xPLNT (potassium uptake) | POTC.cpp |
| 32 | SSPH -> GYPS + WTRV (gypsum dehydration) | SSPH.cpp |
| 33 | SSPH + WATR -> GYPS + PHAC (soluble P leaches) | SSPH.cpp |
| 34 | SSPH + AMMO -> DAPH + GYPS (ammoniated superphosphate) | SSPH.cpp |
| 35 | SSPH + BASE -> APAT + SALT (alkali reversion) | SSPH.cpp |
| 36 | SSPH + CALC -> APAT + CO2 (calcareous reversion) | SSPH.cpp |
| 37 | SSPH + ACID -> PHAC + GYPS (further acidulation) | SSPH.cpp |
| 38 | SSPH + RUST -> ASH + GYPS (iron-oxide P fixation) | SSPH.cpp |
| 39 | SSPH + PLNT -> WATR + 2xPLNT (slow P uptake) | SSPH.cpp |
| 40 | APAT + HSO4 -> SSPH + GYPS (wet-process acidulation) | APAT.cpp |
| 41 | APAT + PHAC -> SSPH + WATR (triple-superphosphate route) | APAT.cpp |
| 42 | APAT + ACID -> PHAC + SALT (hydrochloric dissolution) | APAT.cpp |
| 43 | APAT + HNO3 -> PHAC + SALT (nitrophosphate route) | APAT.cpp |
| 44 | APAT + ACOH -> SSPH + CO2 (weak-acid dissolution) | APAT.cpp |
| 45 | APAT + COAL -> PHOS + CMON (furnace reduction) | APAT.cpp |
| 46 | APAT + HUMS -> SSPH + ASH (humic-acid weathering) | APAT.cpp |
| 47 | APAT + PLNT -> WATR + 2xPLNT (root-acid uptake, very slow) | APAT.cpp |
| 48 | HUMS -> SOOT + CO2 (pyrolysis to biochar) | HUMS.cpp |
| 49 | HUMS + O2 -> CO2 + ASH (smouldering) | HUMS.cpp |
| 50 | HUMS + BASE -> BRIN + WATR (humate extraction) | HUMS.cpp |
| 51 | HUMS + ACID -> ASH + CO2 (acid hydrolysis) | HUMS.cpp |
| 52 | HUMS + CALC -> ASH + CO2 (liming mineralisation) | HUMS.cpp |
| 53 | HUMS + OZON -> CO2 + ASH (ozone oxidation) | HUMS.cpp |
| 54 | HUMS + BLEA -> ASH + SALT (bleach destruction) | HUMS.cpp |
| 55 | HUMS + SEED -> ASH + PLNT (compost germination) | HUMS.cpp |
| 56 | HUMS + PLNT -> ASH + 2xPLNT (mineralisation feeds plant) | HUMS.cpp |
| 57 | PEAT -> COAL + CH4 (coalification) | PEAT.cpp |
| 58 | PEAT -> SOOT + CO2 (pyrolysis / smouldering char) | PEAT.cpp |
| 59 | PEAT + O2 -> CO2 + ASH (peat fuel burning) | PEAT.cpp |
| 60 | PEAT + WATR -> HUMS + BRIN (waterlogged decay) | PEAT.cpp |
| 61 | PEAT + BASE -> BRIN + WATR (humate extraction) | PEAT.cpp |
| 62 | PEAT + ACID -> SOOT + CO2 (acid charring) | PEAT.cpp |
| 63 | PEAT + CALC -> HUMS + CO2 (limed peat compost) | PEAT.cpp |
| 64 | PEAT + PLNT -> HUMS + 2xPLNT (growing medium) | PEAT.cpp |
| 65 | AMMO + HSO4 -> AMSU + WATR (ammonium sulfate) | AMMO.cpp |
| 66 | PHAC + AMMO -> MAPH + WATR (MAP fertiliser) | PHAC.cpp |
| 67 | SAWD + AMMO -> HUMS + WATR (composting) | SAWD.cpp |
| 68 | SAWD + WATR -> PEAT + BRIN (peat accumulation) | SAWD.cpp |
| 69 | UREA + HUMS -> AMMO + CO2 (soil urease hydrolysis) | UREA.cpp |
| 70 | GYPS + AMMO -> AMSU + CALC (Merseburg process) | GYPS.cpp |

POTC has 7 interactions, HUMS 9, the other six 8
each. Formation: AMSU from AMMO+HSO4 and GYPS+AMMO,
MAPH from PHAC+AMMO, DAPH from MAPH ammoniation,
POTC from KOH+ACID and KCLO decomposition (upgrades),
SSPH from APAT+HSO4 and PHAC+CALC (upgrade), APAT
from lime fixation of MAPH/DAPH/SSPH, HUMS from
SAWD composting and PEAT decay, PEAT from waterlogged
SAWD; no orphans, none purely seeded.

## System deepened: fertilisers + soil — nutrient availability ladder

The chain reaches plant nutrition. Phosphorus
availability is a structural ladder: APAT ignores
water and feeds PLNT at 1/500 (root acids only),
SSPH leaches at 1/200 uptake, MAPH/DAPH dissolve
and feed at 1/100–1/50 — and every rung can fall
back down: CALC reverts MAPH/DAPH to SSPH and SSPH
to APAT, LIME/CAO fix MAPH/DAPH straight to APAT
while driving off AMMO, RUST fixes MAPH/SSPH
phosphate as the FePO4 proxy. Nitrogen is volatile:
AMSU/DAPH lose AMMO to BASE, KOH, CAO, ASH and heat
(the surface-application loss), DAPH thermally
reverts to MAPH at 430 K, and MAPH ammoniation is
gated below 400 K (cooled reactor) so decomposition
ammonia cannot re-form DAPH hot — no mass loop.
Soil biology closes the loop: HUMS urease
hydrolyses UREA at 1/50 (vs 1/500 in plain water),
composting SAWD+AMMO makes HUMS, waterlogged SAWD
accumulates PEAT, PEAT decays back to HUMS or
coalifies to COAL+CH4 at 700 K. POTC is the neutral
salt: alkali/cold acid do nothing, hot HSO4 runs
the Mannheim process to SALT+ACID. Neutral parcels,
no pH change; thermal table gained the 8 v0.23 rows.

## Dead-gate check

- All eight new elements ITH; PEAT coalification
  gate 700 K is checked before its 550 K pyrolysis
  gate, so both are reachable ✓.
- Formation gates vs product decomposition gates:
  MAPH+AMMO below 400 K, under DAPH's 430 K ammonia
  -loss gate (also blocks the DAPH->MAPH+AMMO->
  DAPH mass loop); AMMO+HSO4, PHAC+AMMO, SAWD,
  UREA+HUMS, GYPS+AMMO ungated (HSO4 transition
  610 K, PHAC 431 K, WATR 373 K all above ambient
  formation) ✓.
- Partner-side gates: POTC+HSO4 at 400 K below
  HSO4's 610 K transition; POTC+PHAC at 400 K below
  PHAC's 431 K transition; APAT+COAL at 900 K (both
  ITH); HUMS/PEAT+O2 at 450 K (O2 ITH); WATR, PLNT,
  SEED, ACOH, HNO3 branches ungated (boil/decompose
  low) ✓.
- HUMS/PEAT are Flammable (30/40) as well as having
  O2 gates: generic ignition next to FIRE is real
  smouldering behaviour, accepted.

Deliberate non-reactions: APAT in WATR/BRIN
(near-insoluble rock), POTC in BASE/cold ACID
(neutral salt), AMSU/MAPH/DAPH in BRIN, PEAT in
BRIN. Proxies: BRIN for fertiliser solution, SALT
for K2SO4/KH2PO4/KF/metal salts, ASH for FePO4,
SOOT for biochar, ACID for HCl. Compressions:
CO2 in the Merseburg process, silica in furnace
phosphorus, microbes/moisture in composting and
urease, geological time/pressure in coalification.

Loop note: APAT -> SSPH -> APAT spends acid then
limestone; MAPH -> DAPH -> MAPH spends AMMO then
heat, with the 400 K gate preventing hot re-formation;
PEAT -> HUMS spends WATR and HUMS cannot return to
PEAT. Nothing cycles free.

## Build + headless tests (v0.23)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround), `ninja -j1 powder`: **604/604, exit 0,
  13m56s, binary 55 MB**. Runtime IDs AMSU 364 …
  PEAT 371 verified from `build/src/ElementNumbers.h`.
- **New-elements scene** (`run-v23-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28505 ->
  26643 (600) -> 25746 (1200); all 8 present at
  frame 1 (~2727 each, HUMS 2936 with the APAT-row
  partner block). By frame 1200: AMSU -> 1901,
  MAPH -> 2110, DAPH -> 1592 (dissolution/
  volatilisation/uptake), POTC -> 2276 (neutral-salt
  persistence; Mannheim block thermostatted only in
  the micro scene), SSPH -> 2000, APAT -> 2331
  (near-insoluble persistence; PHOS 21 from the
  950 K APAT+COAL block), HUMS -> 1413, PEAT ->
  1944, with BRIN 2327, SALT 1479, GYPS 866,
  AMMO 556, PLNT 1458 -> 1917 (fertiliser-fed
  growth), SOOT 212. Screenshot
  `screenshot-v23-600.png`. Caveat: powders fall
  and rows mix.
- **Micro scene** (`run-v23-micro/`, frame 300,
  "done"): hot blocks of ~1003 each — DAPH 445 K
  -> 48 (ammonia loss), MAPH 445 K -> 296 (net,
  includes DAPH -> MAPH inflow), AMSU 520 K -> 67,
  SSPH 470 K -> 462 with GYPS 545, PEAT 720 K ->
  21 with CH4 78 + SOOT 422 (coalification/
  pyrolysis), HUMS 620 K -> 289, APAT+COAL 950 K
  -> 958 with PHOS 5 (furnace reduction is slow),
  POTC+HSO4 420 K -> 758 with SALT 868 (Mannheim;
  ACID product does not accumulate). AMMO 1915
  collected from the volatilisation/decomposition
  blocks.
- **Formation micro scene** (`run-v23-micro2/`,
  frame 300, "done"): AMSU 5 -> 105 (AMMO+HSO4,
  GYPS+AMMO), DAPH 8 -> 235 (MAPH ammoniation),
  POTC 4 -> 381 (KOH+ACID + hot KCLO upgrade),
  PEAT 0 -> 19 (waterlogged SAWD); seeded blocks
  net-consume as designed — MAPH 1000 -> 697,
  SSPH 1004 -> 914 (APAT+HSO4 and PHAC+CALC
  formation vs SSPH+AMMO consumption), APAT
  1000 -> 852, HUMS 315 -> 88 (UREA urease
  hydrolysis consumes faster than SAWD composting
  adds in this layout), CO2 2 -> 236.
