# REALISM — v0.31 new elements

v0.31 adds 8 new elements, appended after ATPS in
`src/simulation/elements/meson.build`
(list order = ID order, existing IDs unchanged, old
saves still load). Each follows the v0.3–v0.30 pattern:
one element `.cpp`, registration only in the meson.build
list, `//@ ...` comments on every reaction line, real
approximate properties with sources in the file header.
Five integration branches in existing elements: TYRO
(x2), TRYP, CHOL (x2); ADRE/MELA/ESTR formation is
inside DOPA/SERO/TEST respectively.

## ID table

v0.30 ended at ATPS = 427. v0.31: DOPA = **428**,
ADRE = 429, SERO = 430, MELA = 431, THYR = 432,
TEST = 433, ESTR = 434, CORT = **435** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 428 | DOPA | powder | Dopamine C8H11NO2, catecholamine neurotransmitter. Density ~1.3 g/cm³, mp ~128 °C (dec), cp ~1.3 J/g/K, soluble as hydrochloride, catechol autoxidises. | Biochemistry references |
| 429 | ADRE | powder | Adrenaline C9H13NO3, fight-or-flight hormone. Density ~1.4 g/cm³, decomposes ~211 °C, cp ~1.3 J/g/K, sparingly soluble, oxidises to adrenochrome. | Biochemistry references |
| 430 | SERO | powder | Serotonin C10H12N2O, indoleamine neurotransmitter. Density ~1.3 g/cm³, mp ~167 °C, cp ~1.3 J/g/K, soluble as salt, from tryptophan. | Biochemistry references |
| 431 | MELA | powder | Melatonin C13H16N2O2, sleep hormone. Density ~1.3 g/cm³, mp ~117 °C, cp ~1.3 J/g/K, sparingly soluble in water, ethanol-soluble, antioxidant. | Biochemistry references |
| 432 | THYR | powder | Thyroxine C15H11I4NO4, thyroid hormone (4 iodine atoms). Density ~1.9 g/cm³, decomposes ~235 °C, cp ~1.0 J/g/K, almost insoluble, alkali-soluble. | Biochemistry references |
| 433 | TEST | powder | Testosterone C19H28O2, androgen steroid. Density ~1.2 g/cm³, mp ~155 °C, cp ~1.4 J/g/K, almost insoluble in water, ethanol-soluble. | Biochemistry references |
| 434 | ESTR | powder | Estradiol C18H24O2, estrogen steroid, phenolic A ring. Density ~1.2 g/cm³, mp ~178 °C, cp ~1.4 J/g/K, alkali-soluble as phenolate. | Biochemistry references |
| 435 | CORT | powder | Cortisol C21H30O5, glucocorticoid. Density ~1.3 g/cm³, mp ~220 °C, cp ~1.4 J/g/K, slightly soluble in water, ethanol-soluble. | Biochemistry references |

All eight are ITH powders, so every hot gate below is
reachable. Melting is compressed out, as in
v0.18–v0.30.

## Reactions (69 new: 64 in the new elements + 5 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | DOPA -> SOOT + AMMO (thermal decomposition, 500 K) | DOPA.cpp |
| 2 | DOPA + WATR -> BRIN + WATR (dissolves, water kept) | DOPA.cpp |
| 3 | DOPA + ACID -> BRIN + WATR (dopamine hydrochloride) | DOPA.cpp |
| 4 | DOPA + BASE -> SOOT + WATR (alkaline catechol oxidation to melanin proxy) | DOPA.cpp |
| 5 | DOPA + O2 -> SOOT + WATR (autoxidation to quinone/melanin proxy) | DOPA.cpp |
| 6 | DOPA + FERO -> BRIN + BRIN (iron-catecholate chelate) | DOPA.cpp |
| 7 | DOPA + ATPS -> ADRE + BRIN (methylation pathway to adrenaline proxy) | DOPA.cpp |
| 8 | DOPA + BLEA -> CO2 + SALT (oxidative destruction) | DOPA.cpp |
| 9 | ADRE -> SOOT + AMMO (thermal decomposition, 540 K) | ADRE.cpp |
| 10 | ADRE + WATR -> BRIN + WATR (sparingly soluble, water kept) | ADRE.cpp |
| 11 | ADRE + ACID -> BRIN + WATR (adrenaline hydrochloride) | ADRE.cpp |
| 12 | ADRE + BASE -> SOOT + WATR (alkaline oxidation to adrenochrome/melanin proxy) | ADRE.cpp |
| 13 | ADRE + O2 -> SOOT + WATR (autoxidation to adrenochrome proxy, fastest catecholamine 1/100) | ADRE.cpp |
| 14 | ADRE + YEST -> BRIN + AMMO (monoamine-oxidase deamination proxy) | ADRE.cpp |
| 15 | ADRE + HPOX -> BRIN + WATR (peroxide oxidation) | ADRE.cpp |
| 16 | ADRE + BLEA -> CO2 + SALT (oxidative destruction) | ADRE.cpp |
| 17 | SERO -> SOOT + AMMO (thermal decomposition, 520 K) | SERO.cpp |
| 18 | SERO + WATR -> BRIN + WATR (dissolves as salt, water kept) | SERO.cpp |
| 19 | SERO + ACID -> BRIN + WATR (serotonin hydrochloride) | SERO.cpp |
| 20 | SERO + BASE -> BRIN + WATR (free base, slow alkaline oxidation) | SERO.cpp |
| 21 | SERO + O2 -> SOOT + WATR (slow indole oxidation, no catechol ring) | SERO.cpp |
| 22 | SERO + YEST -> MELA + DYST (acetylation and methylation to melatonin proxy) | SERO.cpp |
| 23 | SERO + HPOX -> BRIN + WATR (peroxide oxidation) | SERO.cpp |
| 24 | SERO + BLEA -> CO2 + SALT (oxidative destruction) | SERO.cpp |
| 25 | MELA -> SOOT + CO2 (thermal decomposition, 500 K) | MELA.cpp |
| 26 | MELA + WATR -> BRIN + WATR (sparingly soluble, water kept) | MELA.cpp |
| 27 | MELA + ETOH -> BRIN + BRIN (dissolves in ethanol) | MELA.cpp |
| 28 | MELA + ACID -> BRIN + WATR (slow acid hydrolysis of amide) | MELA.cpp |
| 29 | MELA + PHOT -> BRIN + PHOT (photodegradation; photon kept) | MELA.cpp |
| 30 | MELA + HPOX -> BRIN + WATR (antioxidant radical scavenging, fastest peroxide quench 1/50) | MELA.cpp |
| 31 | MELA + O2 -> BRIN + WATR (very slow air oxidation, antioxidant protected) | MELA.cpp |
| 32 | MELA + BLEA -> CO2 + SALT (oxidative destruction) | MELA.cpp |
| 33 | THYR -> SOOT + IODN (thermal decomposition, iodine vented, 560 K) | THYR.cpp |
| 34 | THYR + WATR -> BRIN + WATR (almost insoluble 1/2000, water kept) | THYR.cpp |
| 35 | THYR + BASE -> BRIN + WATR (sodium thyroxine, alkali-soluble phenol) | THYR.cpp |
| 36 | THYR + ACID -> BRIN + WATR (slow in acid 1/1000) | THYR.cpp |
| 37 | THYR + YEST -> BRIN + IODN (deiodinase proxy to T3, iodine vented) | THYR.cpp |
| 38 | THYR + PHOT -> BRIN + PHOT (photodeiodination proxy; photon kept) | THYR.cpp |
| 39 | THYR + HPOX -> BRIN + WATR (peroxide oxidation) | THYR.cpp |
| 40 | THYR + BLEA -> CO2 + SALT (oxidative destruction) | THYR.cpp |
| 41 | TEST -> SOOT + CO2 (thermal decomposition, 520 K) | TEST.cpp |
| 42 | TEST + WATR -> BRIN + WATR (almost insoluble steroid 1/2000, water kept) | TEST.cpp |
| 43 | TEST + ETOH -> BRIN + BRIN (dissolves in ethanol) | TEST.cpp |
| 44 | TEST + O2 -> ESTR + WATR (aromatase proxy to estradiol, oxygen consumed) | TEST.cpp |
| 45 | TEST + BASE -> BRIN + WATR (slow 1/1000, no acidic group) | TEST.cpp |
| 46 | TEST + HSO4 -> SOOT + SO2 (concentrated-acid dehydration/charring) | TEST.cpp |
| 47 | TEST + HPOX -> BRIN + WATR (peroxide oxidation) | TEST.cpp |
| 48 | TEST + BLEA -> CO2 + SALT (oxidative destruction) | TEST.cpp |
| 49 | ESTR -> SOOT + CO2 (thermal decomposition, 540 K) | ESTR.cpp |
| 50 | ESTR + WATR -> BRIN + WATR (sparingly soluble, water kept) | ESTR.cpp |
| 51 | ESTR + BASE -> BRIN + WATR (sodium estradiol phenolate, alkali-soluble) | ESTR.cpp |
| 52 | ESTR + ACID -> BRIN + WATR (slow in acid 1/1000, phenol not protonated) | ESTR.cpp |
| 53 | ESTR + ETOH -> BRIN + BRIN (dissolves in ethanol) | ESTR.cpp |
| 54 | ESTR + O2 -> SOOT + WATR (slow phenol oxidation) | ESTR.cpp |
| 55 | ESTR + HPOX -> BRIN + WATR (peroxide oxidation of phenol) | ESTR.cpp |
| 56 | ESTR + BLEA -> CO2 + SALT (oxidative destruction) | ESTR.cpp |
| 57 | CORT -> SOOT + CO2 (thermal decomposition, 560 K) | CORT.cpp |
| 58 | CORT + WATR -> BRIN + WATR (slightly soluble, water kept) | CORT.cpp |
| 59 | CORT + ETOH -> BRIN + BRIN (dissolves in ethanol) | CORT.cpp |
| 60 | CORT + ACID -> BRIN + WATR (slow acid degradation) | CORT.cpp |
| 61 | CORT + BASE -> BRIN + WATR (alkaline degradation of side chain) | CORT.cpp |
| 62 | CORT + YEST -> BRIN + DYST (11beta-HSD inactivation to cortisone proxy) | CORT.cpp |
| 63 | CORT + HPOX -> BRIN + WATR (peroxide oxidation) | CORT.cpp |
| 64 | CORT + BLEA -> CO2 + SALT (oxidative destruction) | CORT.cpp |
| 65 | TYRO + IODN -> THYR + SALT (iodination and coupling to thyroxine proxy; second IODN branch) | TYRO.cpp |
| 66 | TYRO + YEST -> DOPA + DYST (tyrosine hydroxylase and decarboxylase proxy to dopamine) | TYRO.cpp |
| 67 | TRYP + YEST -> SERO + DYST (tryptophan hydroxylase and decarboxylase proxy to serotonin) | TRYP.cpp |
| 68 | CHOL + YEST -> TEST + DYST (steroidogenesis proxy to testosterone) | CHOL.cpp |
| 69 | CHOL + YEST -> CORT + DYST (steroidogenesis proxy to cortisol; second YEST branch) | CHOL.cpp |

8 interactions each. Formation: DOPA/THYR from
tyrosine, SERO from tryptophan, TEST/CORT from
cholesterol steroidogenesis, ADRE from DOPA
methylation, MELA from SERO, ESTR from TEST
aromatisation; no orphans, none purely seeded.

## System deepened: endocrine biosynthesis pathways

Three precursor trees now run end to end. Tyrosine
splits to DOPA (enzyme proxy) then ADRE (methylation,
noradrenaline compressed out), or iodinates/couples to
THYR; tryptophan gives SERO then MELA; cholesterol
steroidogenesis gives TEST and CORT, and TEST
aromatises to ESTR consuming O2. Solubility follows
structure: amine hormones dissolve in ACID as
hydrochlorides (DOPA/SERO water-soluble, ADRE
sparingly), phenolic THYR/ESTR dissolve in BASE as
phenolates and invert the acid ladder, steroids are
the water floor (TEST/THYR 1/2000) but dissolve in
ETOH. Oxidation follows the ring: catecholamines
autoxidise fastest (ADRE 1/100, DOPA 1/200, alkali
faster still, to melanin/adrenochrome SOOT), indole
SERO slower (1/500), MELA is the antioxidant floor in
air (1/1000) yet the fastest peroxide scavenger
(1/50). THYR carries its iodine out on decomposition
and deiodination (IODN vented). Neutral parcels, no
pH change; thermal table gained the 8 v0.31 rows.
Reaction-site arithmetic only.

## Dead-gate check

- All eight are ITH powders; self gates 500–560 K
  reachable ✓. No hot neighbour gates, so nothing is
  shadowed by a self gate ✓.
- Formation gates vs product decomposition gates:
  all formation branches ungated at ambient, products
  stable there ✓.
- PHOT branches (MELA/THYR) read `sim->photons` when
  `pmap` is empty, photon kept as light field ✓.
- Partner-side gates: second IODN branch in TYRO and
  second YEST branch in CHOL are rolled after the
  earlier same-partner branches, so both stay
  reachable when the earlier chance fails ✓.
- Loops: TEST -> ESTR is one-way (O2 consumed);
  DOPA -> ADRE spends ATPS; SERO -> MELA spends YEST;
  no free cycle.

Deliberate non-reactions: TEST in BASE near-non (no
acidic group), THYR/ESTR in ACID near-non (phenol),
steroids in WATR near-non. Proxies: BRIN for
solutions/salts/chelates/T3/cortisone/5-HIAA, SOOT
for melanin/adrenochrome, DYST for enzyme residue.
Compressions: enzymes (hydroxylases, decarboxylases,
MAO, deiodinase, aromatase, 11beta-HSD,
steroidogenesis), noradrenaline and pregnenolone
intermediates.

## Build + headless tests (v0.31)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **668/668, exit 0, 14m50s, binary 57 MB**. Runtime IDs DOPA 428 …
  CORT 435 verified from
  `build/src/ElementNumbers.h`. `build/` removed
  after.
- **New-elements scene** (`run-v31-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28505 -> 20494 (600) -> 19754 (1200); all 8 present at frame 1. By frame 1200: DOPA 570, ADRE 2091, SERO 1412, MELA 492, THYR 2486 (most persistent), TEST 1443, ESTR 1441, CORT 2384, with BRIN 1541, SALT 878. Caveat: rows settle and mix, late counts plateau. Screenshot `screenshot-v31-600.png`.
- **Micro scene** (`run-v31-micro/`, frame 300):
  "done", no crash; hot blocks 1003 each — DOPA 520 K -> 1, ADRE 560 K -> 60, SERO 540 K -> 48, MELA 520 K -> 52, THYR 580 K -> 7, TEST 540 K -> 55, ESTR 560 K -> 52, CORT 580 K -> 146, with AMMO 1262, SOOT 5610, CO2 1723.
- **Formation micro scene** (`run-v31-micro2/`,
  frame 300): "done", no crash; ADRE 0 -> 61, MELA 0 -> 11, THYR 0 -> 11, ESTR 0 -> 16, CORT 0 -> 9 (DOPA/SERO/TEST seeded as formation substrates, TYRO 2006 -> 1951, TRYP 1003 -> 985, CHOL 2004 -> 1986).
