# REALISM — v0.24 new elements

v0.24 adds 8 new elements, appended after PEAT in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.23 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Six
integration branches in existing elements: STAR, CITR,
SAWD, ETOH, GLUC, GELT.

## ID table

v0.23 ended at PEAT = 371. v0.24: SUCR = **372**,
FRUC = 373, LACT = 374, MALT = 375, PECT = 376,
AGAR = 377, CAFF = 378, CASE = **379** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 372 | SUCR | powder | Sucrose C12H22O11, table/transport sugar. Density 1.59 g/cm³, cp ~1.25 J/g/K, caramelises ~160 °C, non-reducing. | CRC Handbook; food-science references |
| 373 | FRUC | powder | Fructose C6H12O6, fruit sugar. Density 1.69 g/cm³, cp ~1.3 J/g/K, caramelises ~110 °C, most soluble sugar. | CRC Handbook; food-science references |
| 374 | LACT | powder | Lactose C12H22O11, milk sugar / milk-solids proxy. Density 1.52 g/cm³, cp ~1.2 J/g/K, decomposes ~202 °C, least soluble common sugar. | CRC Handbook; food-science references |
| 375 | MALT | powder | Maltose C12H22O11, malt sugar. Density ~1.54 g/cm³, cp ~1.2 J/g/K, caramelises ~180 °C. | CRC Handbook; brewing references |
| 376 | PECT | powder | Pectin, plant cell-wall polysaccharide. Density ~1.5 g/cm³, cp ~1.3 J/g/K, gels with sugar/acid or calcium. | Food-science references |
| 377 | AGAR | powder | Agar, red-algae polysaccharide. Density ~1.5 g/cm³, cp ~1.4 J/g/K, dissolves near boiling, sets ~35 °C (hysteresis). | Food-science/microbiology references |
| 378 | CAFF | powder | Caffeine C8H10N4O2. Density 1.23 g/cm³, cp ~1.2 J/g/K, sublimes ~178 °C. | CRC Handbook |
| 379 | CASE | powder | Casein, milk protein. Density ~1.3 g/cm³, cp ~1.5 J/g/K, water-insoluble, alkali-soluble, curdles at pH 4.6. | Food-science references |

All eight are ITH powders, so every hot gate below is
reachable. Deliberate limit, as v0.18–v0.23.

## Reactions (70 new: 64 in the new elements + 6 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | SUCR -> SOOT + WTRV (caramelisation, 433 K) | SUCR.cpp |
| 2 | SUCR + WATR -> 2xBRIN (dissolution, syrup) | SUCR.cpp |
| 3 | SUCR + ACID -> GLUC + FRUC (acid inversion) | SUCR.cpp |
| 4 | SUCR + CITR -> GLUC + FRUC (citric inversion) | SUCR.cpp |
| 5 | SUCR + YEST -> ETOH/CO2 + YEST (slow fermentation) | SUCR.cpp |
| 6 | SUCR + HSO4 -> SOOT + SO2 (sugar-snake dehydration) | SUCR.cpp |
| 7 | SUCR + PLNT -> GLUC + PLNT (plant invertase) | SUCR.cpp |
| 8 | SUCR + BLEA -> CO2 + SALT (oxidation) | SUCR.cpp |
| 9 | FRUC -> SOOT + WTRV (caramelisation, 383 K, lowest) | FRUC.cpp |
| 10 | FRUC + WATR -> 2xBRIN (fastest dissolution) | FRUC.cpp |
| 11 | FRUC + YEST -> ETOH/CO2 + YEST (fermentation) | FRUC.cpp |
| 12 | FRUC + ACID -> SOOT + WATR (HMF dehydration) | FRUC.cpp |
| 13 | FRUC + CASE -> 2xSOOT (Maillard, fastest, 400 K) | FRUC.cpp |
| 14 | FRUC + BASE -> GLUC + BASE (Lobry de Bruyn) | FRUC.cpp |
| 15 | FRUC + HPOX -> CO2 + WATR (oxidation) | FRUC.cpp |
| 16 | FRUC + GLUC -> SUCR + WATR (condensation, <350 K) | FRUC.cpp |
| 17 | LACT -> SOOT + WTRV (caramelisation, 476 K, highest) | LACT.cpp |
| 18 | LACT + WATR -> 2xBRIN (slowest dissolution) | LACT.cpp |
| 19 | LACT + ACID -> CASE + BRIN (acid curdling) | LACT.cpp |
| 20 | LACT + CITR -> GLUC + BRIN (hydrolysis) | LACT.cpp |
| 21 | LACT + CASE -> 2xSOOT (Maillard, dulce de leche) | LACT.cpp |
| 22 | LACT + BASE -> BRIN + SALT (alkaline degradation) | LACT.cpp |
| 23 | LACT + AMMO -> SOOT + WATR (caramel colour E150c) | LACT.cpp |
| 24 | LACT + HSO4 -> SOOT + SO2 (charring) | LACT.cpp |
| 25 | MALT -> SOOT + WTRV (caramelisation, 453 K) | MALT.cpp |
| 26 | MALT + WATR -> 2xBRIN (malt syrup) | MALT.cpp |
| 27 | MALT + YEST -> ETOH/CO2 + YEST (brewing) | MALT.cpp |
| 28 | MALT + ACID -> 2xGLUC (hydrolysis) | MALT.cpp |
| 29 | MALT + CASE -> 2xSOOT (Maillard, malt crust) | MALT.cpp |
| 30 | MALT + O2 -> CO2 + WTRV (burning, 500 K) | MALT.cpp |
| 31 | MALT + HSO4 -> SOOT + SO2 (charring) | MALT.cpp |
| 32 | MALT + BASE -> GLUC + SALT (alkaline degradation) | MALT.cpp |
| 33 | PECT -> SOOT + CO2 (pyrolysis, 473 K) | PECT.cpp |
| 34 | PECT + WATR -> GEL + BRIN (hot gel, >330 K) | PECT.cpp |
| 35 | PECT + CITR -> GEL + BRIN (acid-set jam gel) | PECT.cpp |
| 36 | PECT + CALC -> 2xGEL (calcium pectate gel) | PECT.cpp |
| 37 | PECT + SUCR -> 2xGEL (sugar jam gel) | PECT.cpp |
| 38 | PECT + BASE -> BRIN + SALT (beta-elimination) | PECT.cpp |
| 39 | PECT + ACID -> GLUC + WATR (hydrolysis) | PECT.cpp |
| 40 | PECT + PLNT -> HUMS + PLNT (compost return) | PECT.cpp |
| 41 | AGAR -> SOOT + CO2 (pyrolysis, 473 K) | AGAR.cpp |
| 42 | AGAR + WATR -> GEL + BRIN (near-boil gel, >355 K) | AGAR.cpp |
| 43 | AGAR + ACID -> GLUC + WATR (hydrolysis) | AGAR.cpp |
| 44 | AGAR + BASE -> GEL + SALT (alkali-treated gel) | AGAR.cpp |
| 45 | AGAR + BLEA -> BRIN + SALT (oxidative degradation) | AGAR.cpp |
| 46 | AGAR + SUCR -> 2xGEL (sweet agar gel) | AGAR.cpp |
| 47 | AGAR + PLNT -> HUMS + PLNT (algae decay) | AGAR.cpp |
| 48 | AGAR + O2 -> CO2 + ASH (burning, 500 K) | AGAR.cpp |
| 49 | CAFF -> GAS (sublimation, 451 K) | CAFF.cpp |
| 50 | CAFF + WATR -> 2xBRIN (dissolution) | CAFF.cpp |
| 51 | CAFF + ETOH -> 2xBRIN (ethanol dissolution) | CAFF.cpp |
| 52 | CAFF + ACID -> SALT + WATR (caffeine salt) | CAFF.cpp |
| 53 | CAFF + BASE -> BRIN + SALT (slow hydrolysis) | CAFF.cpp |
| 54 | CAFF + BLEA -> CO2 + SALT (oxidative destruction) | CAFF.cpp |
| 55 | CAFF + HSO4 -> SOOT + SO2 (charring) | CAFF.cpp |
| 56 | CAFF + O2 -> CO2 + ASH (burning, 550 K) | CAFF.cpp |
| 57 | CASE -> SOOT + CO2 (pyrolysis, 473 K) | CASE.cpp |
| 58 | CASE + BASE -> BRIN + SALT (sodium caseinate) | CASE.cpp |
| 59 | CASE + ACID -> BRIN + WATR (protein hydrolysis) | CASE.cpp |
| 60 | CASE + FATT -> LACT + WATR (milk-solids drying) | CASE.cpp |
| 61 | CASE + GLUC -> 2xSOOT (Maillard, 420 K) | CASE.cpp |
| 62 | CASE + LIME -> GEL + SALT (lime-casein paint/glue) | CASE.cpp |
| 63 | CASE + YEST -> BRIN + YEST (cheese ripening proxy) | CASE.cpp |
| 64 | CASE + BLEA -> BRIN + SALT (oxidative destruction) | CASE.cpp |
| 65 | STAR + SEED -> MALT + SEED (malting) | STAR.cpp |
| 66 | CITR + PLNT -> PECT + SAWD (peel extraction) | CITR.cpp |
| 67 | SAWD + WATR -> AGAR + BRIN (hot extraction, >355 K) | SAWD.cpp |
| 68 | ETOH + PLNT -> CAFF + SAWD (solvent extraction) | ETOH.cpp |
| 69 | GLUC + BASE -> FRUC + SALT (alkaline isomerisation) | GLUC.cpp |
| 70 | GELT + SUCR -> 2xGEL (sweet gelatin gel) | GELT.cpp |

8 interactions each. Formation: SUCR from FRUC+GLUC,
FRUC from SUCR inversion and GLUC+BASE, LACT from
CASE+FATT milk-solids drying, MALT from malting,
PECT from CITR+PLNT, AGAR from hot SAWD+WATR, CAFF
from ETOH+PLNT, CASE from LACT+ACID curdling; no
orphans, none purely seeded.

## System deepened: sugars + food biopolymers — browning/fermentation/gel ladders

Three ladders share one kitchen. Caramelisation
temperature is structural: FRUC 383 K < SUCR 433 K <
MALT 453 K < LACT 476 K (GLUC's existing 450 K char
sits inside the ladder), while dissolution rate runs
the other way (FRUC 1/10 fastest, LACT 1/500 slowest
— solubility order). Maillard browning needs a
reducing sugar plus protein: FRUC+CASE at 400 K
1/50, LACT/MALT/GLUC+CASE at 420 K 1/100, and SUCR
(non-reducing) does not brown with CASE at all until
inverted to GLUC+FRUC by ACID/CITR — inversion is
the gate. Fermentation selectivity: FRUC/MALT/GLUC
ferment at 1/200, SUCR at 1/500 (invertase first),
LACT and AGAR never (no lactase; agar is the
culture-medium gel precisely because microbes leave
it alone), STAR still needs malting to MALT first.
Gelation: PECT gels hot (>330 K), with acid, sugar
or calcium; AGAR only near boiling (>355 K, under
WATR's 373 K boil) with hysteresis compressed out,
and acid destroys agar gel instead of setting it —
the pectin/agar contrast. CASE is the protein pole:
water-insoluble, alkali-soluble caseinate, lime-casein
paint, curdled from LACT by acid. CAFF sublimes at
451 K instead of caramelising. Neutral parcels, no
pH change; thermal table gained the 8 v0.24 rows.

## Dead-gate check

- All eight new elements ITH; self gates 383–476 K
  all reachable ✓.
- Formation gates vs product decomposition gates:
  FRUC+GLUC condensation below 350 K, under FRUC's
  383 K caramelisation and SUCR's 433 K gate (no hot
  SUCR<->FRUC+GLUC loop); SAWD+WATR agar extraction
  above 355 K with WATR boiling at 373 K (narrow but
  reachable, checked before the SAWD peat branch);
  STAR+SEED, CITR+PLNT, ETOH+PLNT, GLUC+BASE,
  GELT+SUCR, CASE+FATT, LACT+ACID ungated (partners
  boil/die low or react at ambient) ✓.
- Partner-side gates: PECT+WATR >330 K and
  AGAR+WATR >355 K, both under WATR's 373 K boil;
  Maillard gates 400/420 K with CASE ITH; LACT+AMMO
  400 K (AMMO ITH); MALT/AGAR+O2 500 K and CAFF+O2
  550 K (O2 ITH); YEST branches ungated (yeast dies
  at 373 K, fermentation is ambient) ✓.
- GLUC+BASE consumes BASE to SALT while FRUC+BASE
  keeps it: the GLUC<->FRUC isomerisation cycle
  spends alkali each turn, nothing cycles free.

Deliberate non-reactions: LACT+YEST (no lactase),
AGAR+YEST (culture-medium gel), SUCR+CASE (non-
reducing, no direct Maillard), CASE+WATR (insoluble
protein), PECT/AGAR in cold WATR (gel gates are hot).
Proxies: BRIN for syrup/sugar/protein solutions and
whey, SOOT for caramel/melanoidin/char, GEL for set
gels, GAS for caffeine vapour, SAWD for peel/leaf
residue, LACT for milk solids in curdling/drying.
Compressions: enzymatic sucrose synthesis, seaweed
as plant litter, cheese-ripening microbes as YEST,
agar hysteresis, hot/cold caffeine solubility.

## Build + headless tests (v0.24)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **612/612, exit 0, 13m52s, binary 55 MB**.
  Runtime IDs SUCR 372 … CASE 379 verified from
  `build/src/ElementNumbers.h`. `build/` removed after.
- **New-elements scene** (`run-v24-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28502 ->
  19975 (600) -> 18321 (1200); all 8 present at
  frame 1. By frame 1200: SUCR 3138 -> 1238, FRUC
  2726 -> 1575, LACT 2732 -> 1344, MALT 2730 ->
  1201, PECT 2727 -> 876, AGAR 2728 -> 1013, CAFF
  2730 -> 1129, CASE 3352 -> 1242, with BRIN 1258,
  GEL 766 (pectin/agar/gelatin gels), SOOT 176,
  SALT 1286, ETOH 65 + CO2 183 (fermentation).
  Screenshot `screenshot-v24-600.png`. Caveat:
  powders fall and rows mix; dissolution/fermentation
  consume most sugar by frame 300.
- **Micro scene** (`run-v24-micro/`, frame 300,
  "done"): caramelisation ladder hot blocks ~1003
  each — FRUC 400 K -> 52, SUCR 450 K -> 29, MALT
  470 K -> 43, LACT 490 K -> 100, PECT 490 K ->
  479, AGAR 490 K -> 171, CAFF 470 K -> 47 with
  GAS 956 (sublimation), CASE+GLUC 440 K Maillard
  CASE -> 328, GLUC 316 -> 124, SOOT 5783 (caramel/
  melanoidin/char proxy, includes spawn products).
- **Formation micro scene** (`run-v24-micro2/`,
  frame 300, "done"): MALT 2 -> 185 (malting), CAFF
  1 -> 6 (solvent extraction, slow 1/500), FRUC
  1003 -> 1113 (isomerisation outruns condensation),
  GEL 2 -> 319 (hot PECT/AGAR gel + GELT+SUCR);
  seeded SUCR/LACT/PECT/AGAR/CASE net-consume in
  this layout (66/837/788/885/687) as dissolution,
  gelation and curdling partners also consume them,
  so their formation is masked, not absent.
