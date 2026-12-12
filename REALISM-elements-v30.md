# REALISM — v0.30 new elements

v0.30 adds 8 new elements, appended after LEUC in
`src/simulation/elements/meson.build`
(list order = ID order, existing IDs unchanged, old
saves still load). Each follows the v0.3–v0.29 pattern:
one element `.cpp`, registration only in the meson.build
list, `//@ ...` comments on every reaction line, real
approximate properties with sources in the file header.
Seven integration branches in existing elements: ETOH
(x2), HUMS (x3), GLUC (x2); DEOX formation is the
ribonucleotide-reductase branch inside RIBO.cpp.

## ID table

v0.29 ended at LEUC = 419. v0.30: ADEN = **420**,
GUAN = 421, CYTS = 422, THYN = 423, URAC = 424,
RIBO = 425, DEOX = 426, ATPS = **427** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.
THYN is thymine because THYM is already thymol (v0.26).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 420 | ADEN | powder | Adenine C5H5N5, purine nucleobase. Density ~1.45 g/cm³, decomposes ~360 °C, cp ~1.2 J/g/K, soluble only ~0.1 g/100 mL. | CRC Handbook; nucleobase references |
| 421 | GUAN | powder | Guanine C5H5N5O, purine nucleobase. Density ~1.6 g/cm³, decomposes ~360 °C, cp ~1.2 J/g/K, almost insoluble ~0.0007 g/100 mL, alkali-soluble. | CRC Handbook; nucleobase references |
| 422 | CYTS | powder | Cytosine C4H5N3O, pyrimidine nucleobase. Density ~1.55 g/cm³, decomposes ~320 °C, cp ~1.2 J/g/K, soluble ~0.77 g/100 mL. | CRC Handbook; nucleobase references |
| 423 | THYN | powder | Thymine C5H6N2O2, DNA pyrimidine base. Density ~1.3 g/cm³, decomposes ~316 °C, cp ~1.3 J/g/K, soluble ~0.37 g/100 mL, acidic NH pKa ~9.9. | CRC Handbook; nucleobase references |
| 424 | URAC | powder | Uracil C4H4N2O2, RNA pyrimidine base. Density ~1.32 g/cm³, decomposes ~335 °C, cp ~1.3 J/g/K, soluble ~0.36 g/100 mL, acidic NH pKa ~9.5. | CRC Handbook; nucleobase references |
| 425 | RIBO | powder | Ribose C5H10O5, RNA pentose sugar. Density ~1.68 g/cm³, mp ~95 °C, cp ~1.3 J/g/K, very soluble. | CRC Handbook; sugar references |
| 426 | DEOX | powder | Deoxyribose C5H10O4, DNA pentose sugar, no 2'-OH. Density ~1.5 g/cm³, mp ~91 °C, cp ~1.3 J/g/K, very soluble. | CRC Handbook; sugar references |
| 427 | ATPS | powder | Adenosine triphosphate C10H16N5O13P3, energy currency. Density ~1.7 g/cm³, decomposes ~187 °C, cp ~1.4 J/g/K, soluble, acid-labile phosphoanhydride bonds. | Biochemistry references |

All eight are ITH powders, so every hot gate below is
reachable. Melting is compressed out (nucleobases
decompose rather than melt; pentose melting is not
modelled), as in v0.18–v0.29.

## Reactions (71 new: 64 in the new elements + 7 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | ADEN -> SOOT + AMMO (thermal pyrolysis, ammonia vented, 600 K) | ADEN.cpp |
| 2 | ADEN + WATR -> BRIN + WATR (very sparingly soluble 1/1000, water kept) | ADEN.cpp |
| 3 | ADEN + ACID -> BRIN + WATR (adenine hydrochloride) | ADEN.cpp |
| 4 | ADEN + BASE -> BRIN + WATR (sodium adeninate, slow) | ADEN.cpp |
| 5 | ADEN + THYN -> BRIN + BRIN (A-T base pair proxy, two hydrogen bonds) | ADEN.cpp |
| 6 | ADEN + URAC -> BRIN + BRIN (A-U base pair proxy, RNA pairing) | ADEN.cpp |
| 7 | ADEN + YEST -> BRIN + AMMO (adenine deaminase, hypoxanthine proxy) | ADEN.cpp |
| 8 | ADEN + BLEA -> CO2 + SALT (chloramine oxidation) | ADEN.cpp |
| 9 | GUAN -> SOOT + AMMO (thermal pyrolysis, ammonia vented, 600 K) | GUAN.cpp |
| 10 | GUAN + WATR -> BRIN + WATR (almost insoluble 1/2000, water kept) | GUAN.cpp |
| 11 | GUAN + ACID -> BRIN + WATR (guanine hydrochloride) | GUAN.cpp |
| 12 | GUAN + BASE -> BRIN + WATR (sodium guaninate, alkali-soluble) | GUAN.cpp |
| 13 | GUAN + CYTS -> BRIN + BRIN (G-C base pair proxy, three hydrogen bonds, strongest 1/50) | GUAN.cpp |
| 14 | GUAN + YEST -> BRIN + AMMO (guanine deaminase, xanthine proxy) | GUAN.cpp |
| 15 | GUAN + HPOX -> BRIN + WATR (8-oxoguanine proxy, oxidative DNA damage) | GUAN.cpp |
| 16 | GUAN + BLEA -> CO2 + SALT (chloramine oxidation) | GUAN.cpp |
| 17 | CYTS -> SOOT + AMMO (thermal pyrolysis, ammonia vented, 560 K) | CYTS.cpp |
| 18 | CYTS + WATR -> BRIN + WATR (sparingly soluble 1/500, water kept) | CYTS.cpp |
| 19 | CYTS + WATR -> URAC + AMMO (hydrolytic deamination, hot water >350 K; second WATR branch) | CYTS.cpp |
| 20 | CYTS + ACID -> BRIN + WATR (cytosine hydrochloride) | CYTS.cpp |
| 21 | CYTS + BASE -> BRIN + WATR (sodium cytosine salt, slow) | CYTS.cpp |
| 22 | CYTS + YEST -> URAC + AMMO (cytosine deaminase) | CYTS.cpp |
| 23 | CYTS + PHOT -> BRIN + PHOT (photohydrate, UV damage; photon kept) | CYTS.cpp |
| 24 | CYTS + BLEA -> CO2 + SALT (chloramine oxidation) | CYTS.cpp |
| 25 | THYN -> SOOT + CO2 (thermal pyrolysis, 560 K) | THYN.cpp |
| 26 | THYN + WATR -> BRIN + WATR (sparingly soluble 1/1000, water kept) | THYN.cpp |
| 27 | THYN + BASE -> BRIN + WATR (sodium thymine salt, acidic NH) | THYN.cpp |
| 28 | THYN + ACID -> BRIN + WATR (slow in acid 1/1000, no basic amino group) | THYN.cpp |
| 29 | THYN + PHOT -> BRIN + PHOT (cyclobutane photodimer proxy, classic UV lesion; photon kept) | THYN.cpp |
| 30 | THYN + DEOX -> BRIN + BRIN (thymidine nucleoside proxy, >320 K) | THYN.cpp |
| 31 | THYN + O2 -> CO2 + WTRV (burning >500 K, window below self gate) | THYN.cpp |
| 32 | THYN + BLEA -> CO2 + SALT (oxidative destruction) | THYN.cpp |
| 33 | URAC -> SOOT + CO2 (thermal pyrolysis, 580 K) | URAC.cpp |
| 34 | URAC + WATR -> BRIN + WATR (sparingly soluble 1/1000, water kept) | URAC.cpp |
| 35 | URAC + BASE -> BRIN + WATR (sodium uracilate, acidic NH) | URAC.cpp |
| 36 | URAC + ACID -> BRIN + WATR (slow in acid 1/1000) | URAC.cpp |
| 37 | URAC + PHOT -> BRIN + PHOT (photohydrate, UV damage; photon kept) | URAC.cpp |
| 38 | URAC + YEST -> ALAN + CO2 (uracil catabolism to beta-alanine proxy) | URAC.cpp |
| 39 | URAC + YEST -> THYN + DYST (thymidylate synthase proxy, methylation; second YEST branch) | URAC.cpp |
| 40 | URAC + BLEA -> CO2 + SALT (oxidative destruction) | URAC.cpp |
| 41 | RIBO -> SOOT + WTRV (caramelisation and charring, 420 K) | RIBO.cpp |
| 42 | RIBO + WATR -> BRIN + WATR (very soluble 1/20, water kept) | RIBO.cpp |
| 43 | RIBO + YEST -> ETOH + YEST (pentose fermentation, slow; yeast kept) | RIBO.cpp |
| 44 | RIBO + YEST -> DEOX + DYST (ribonucleotide reductase proxy; second YEST branch) | RIBO.cpp |
| 45 | RIBO + ADEN -> BRIN + BRIN (adenosine nucleoside proxy, >320 K) | RIBO.cpp |
| 46 | RIBO + ACID -> ACOH + WATR (acid dehydration to furfural proxy, pentose test) | RIBO.cpp |
| 47 | RIBO + GLYN -> SOOT + SOOT (Maillard browning >400 K, most reactive sugar 1/50) | RIBO.cpp |
| 48 | RIBO + HPOX -> CO2 + WATR (peroxide oxidation) | RIBO.cpp |
| 49 | DEOX -> SOOT + WTRV (caramelisation and charring, 420 K) | DEOX.cpp |
| 50 | DEOX + WATR -> BRIN + WATR (very soluble 1/20, water kept) | DEOX.cpp |
| 51 | DEOX + YEST -> ETOH + YEST (pentose fermentation, slowest 1/1000; yeast kept) | DEOX.cpp |
| 52 | DEOX + ACID -> ACOH + WATR (acid dehydration, Dische reaction proxy) | DEOX.cpp |
| 53 | DEOX + BASE -> BRIN + WATR (alkaline isomerisation, deoxyribulose proxy) | DEOX.cpp |
| 54 | DEOX + CYTS -> BRIN + BRIN (deoxycytidine nucleoside proxy, >320 K) | DEOX.cpp |
| 55 | DEOX + GLYN -> SOOT + SOOT (Maillard browning >400 K, slower than ribose 1/200) | DEOX.cpp |
| 56 | DEOX + HPOX -> CO2 + WATR (peroxide oxidation) | DEOX.cpp |
| 57 | ATPS -> BRIN + CO2 (thermal decomposition, ADP and phosphate proxy, 460 K) | ATPS.cpp |
| 58 | ATPS + WATR -> BRIN + BRIN (hydrolysis to ADP and phosphate proxy, water consumed) | ATPS.cpp |
| 59 | ATPS + ACID -> BRIN + WATR (acid-labile phosphoanhydride hydrolysis, fast 1/50) | ATPS.cpp |
| 60 | ATPS + BASE -> BRIN + WATR (alkali-stable, slowest hydrolysis 1/1000) | ATPS.cpp |
| 61 | ATPS + YEST -> ADEN + BRIN (ATP consumption and adenine salvage proxy) | ATPS.cpp |
| 62 | ATPS + CALC -> BRIN + BRIN (calcium-ATP chelate) | ATPS.cpp |
| 63 | ATPS + HPOX -> BRIN + WATR (oxidative damage to ribose ring proxy) | ATPS.cpp |
| 64 | ATPS + BLEA -> CO2 + SALT (oxidative destruction) | ATPS.cpp |
| 65 | ETOH + YEST -> ADEN + DYST (yeast nucleic-acid adenine extraction; fifth YEST branch) | ETOH.cpp |
| 66 | ETOH + YEST -> GUAN + DYST (yeast nucleic-acid guanine extraction; sixth YEST branch) | ETOH.cpp |
| 67 | HUMS + PLNT -> CYTS + ASH (plant DNA turnover, cytosine release; second PLNT branch) | HUMS.cpp |
| 68 | HUMS + AMMO -> THYN + WATR (microbial thymine synthesis; third AMMO branch) | HUMS.cpp |
| 69 | HUMS + GLUC -> URAC + CO2 (microbial pyrimidine synthesis; fourth GLUC branch) | HUMS.cpp |
| 70 | GLUC + HPOX -> RIBO + WATR (oxidative pentose-phosphate proxy; second HPOX branch) | GLUC.cpp |
| 71 | GLUC + YEST -> ATPS + YEST (glycolysis ATP yield proxy; second YEST branch, yeast kept) | GLUC.cpp |

8 interactions each. Formation: ADEN/GUAN from yeast
nucleic-acid extraction, CYTS from plant DNA turnover,
THYN/URAC from microbial synthesis, RIBO from the
oxidative pentose-phosphate proxy, DEOX from RIBO
reduction, ATPS from glycolysis yield; no orphans,
none purely seeded. CYTS deamination and URAC
methylation also interconvert the pyrimidines.

## System deepened: nucleic-acid chemistry — pairing, deamination, UV lesions

Base-pair strength is structural: G-C pairing (three
hydrogen bonds) rolls 1/50, A-T and A-U (two bonds)
1/200, and mismatched pairs have no branch. Acid/base
solubility splits by ring chemistry: purines and
cytosine dissolve in ACID (hydrochlorides) and slowly
in BASE, while thymine/uracil carry an acidic NH and
invert the ladder (BASE 1/100, ACID 1/1000); guanine
is the solubility floor in water (1/2000) yet
alkali-soluble. Deamination is the mutation pathway:
CYTS -> URAC by enzyme (1/100) or hot water (1/500
above 350 K), ADEN/GUAN vent AMMO to hypoxanthine/
xanthine proxies, and URAC is either catabolised to
the beta-alanine proxy or methylated back to THYN
(thymidylate synthase proxy). UV lesions use the
photons map: THYN photodimerisation (1/200) is faster
than CYTS/URAC photohydration (1/500). The pentoses
split on the 2'-OH: RIBO is the fastest Maillard
sugar (1/50 with GLYN above 400 K) and ferments
slowly, DEOX is slower at both (1/200, 1/1000) but
condenses with THYN/CYTS to nucleoside proxies, as
RIBO does with ADEN. ATPS hydrolysis inverts the
usual ladder: acid-labile (ACID 1/50), water 1/200,
alkali-stable (BASE 1/1000), with Ca-ATP chelation
and yeast salvage back to ADEN. Neutral parcels, no
pH change; thermal table gained the 8 v0.30 rows.
Reaction-site arithmetic only.

## Dead-gate check

- All eight are ITH powders; self gates 420–600 K
  reachable ✓. Maillard gates 400 K are below the
  RIBO/DEOX 420 K self gates ✓. THYN burning >500 K
  is below its 560 K self gate, checked after the
  self branch ✓. Nucleoside condensation gates
  >320 K are below every partner self gate ✓.
  CYTS hot-water deamination >350 K is below its
  560 K self gate ✓.
- Formation gates vs product decomposition gates:
  all extraction/synthesis branches ungated at
  ambient, products stable there ✓; ETOH boils at
  351 K, below ADEN/GUAN self gates ✓.
- PHOT branches (CYTS/THYN/URAC) read
  `sim->photons` when `pmap` is empty, photon kept
  as light field ✓.
- Partner-side gates: fifth/sixth YEST branches in
  ETOH, second PLNT, third AMMO and fourth GLUC
  branches in HUMS, second YEST and second HPOX
  branches in GLUC, second WATR branch in CYTS and
  second YEST branches in URAC/RIBO are rolled after
  the earlier same-partner branches, so all stay
  reachable when the earlier chance fails ✓.
- Loops: CYTS -> URAC -> THYN is one-way (enzyme/
  methyl donor consumed as DYST); ATPS -> ADEN
  salvage and GLUC -> ATPS consume different
  partners, no free cycle; RIBO -> DEOX spends YEST.

Deliberate non-reactions: mismatched base pairs
(A-C, G-T wobble compressed out), THYN/URAC in ACID
near-non (acidic NH), ATPS in BASE near-non
(alkali-stable). Proxies: BRIN for solutions/salts/
base pairs/nucleosides/hypoxanthine/xanthine/
8-oxoguanine/photodimer/photohydrate/ADP/phosphate/
Ca-ATP, ACOH for furfural, ALAN for beta-alanine,
DYST/ASH for extraction and turnover residue.
Compressions: enzymes (deaminases, thymidylate
synthase, ribonucleotide reductase, glycolysis and
pentose-phosphate pathways), DNA/RNA polymers as
base-pair parcels.

## Build + headless tests (v0.30)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated pointing at the
  tpt-libs prebuilt bundle lua5.2), `ninja -j1
  powder`: **660/660, exit 0, 14m56s, binary
  57 MB**, plus an incremental rebuild (formation-rate
  tuning) exit 0. Runtime IDs ADEN 420 … ATPS 427
  verified from `build/src/ElementNumbers.h`.
  `build/` removed after.
- **New-elements scene** (`run-v30-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28493 ->
  23322 (600) -> 22560 (1200); all 8 present at
  frame 1. By frame 1200: ADEN 952, GUAN 859,
  CYTS 808, THYN 451, URAC 699, RIBO 2, DEOX 4
  (pentoses dissolve/react away fastest), ATPS 2462
  (most persistent), with BRIN 8937, SALT 932,
  AMMO 101. Screenshot `screenshot-v30-600.png`.
  Caveat: rows settle and mix, late counts plateau.
- **Micro scene** (`run-v30-micro/`, frame 300,
  "done"): hot blocks ~1003 each — ADEN 620 K ->
  11, GUAN 620 K -> 553, CYTS 580 K -> 441,
  THYN 580 K -> 368, URAC 600 K -> 14, RIBO 440 K
  -> 50, DEOX 440 K -> 19, ATPS 480 K -> 56, with
  AMMO 1172, SOOT 4903, CO2 1295, BRIN 1093.
- **Formation micro scene** (`run-v30-micro2/`,
  frame 300, "done", after rate tuning): ADEN
  6 -> 13, GUAN 5 -> 9, CYTS 1 -> 19, THYN 2 -> 64,
  URAC 2 -> 332, RIBO 1001 -> 1 (seeded block
  consumed; GLUC + HPOX formation masked by rapid
  RIBO dissolution/reaction), DEOX 2 -> 0
  (contact-limited, product masked), ATPS 0 -> 24.
