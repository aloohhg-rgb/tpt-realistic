# REALISM — v0.33 new elements

v0.33 adds 8 new elements, appended after OXAL in
`src/simulation/elements/meson.build`
(list order = ID order, existing IDs unchanged, old
saves still load). Each follows the v0.3–v0.32 pattern:
one element `.cpp`, registration only in the meson.build
list, `//@ ...` comments on every reaction line, real
approximate properties with sources in the file header.
Five integration branches in existing elements: ARGN
(second YEST branch), GLYN, LYSN, CYST, GLUT.

## ID table

v0.32 ended at OXAL = 443. v0.33: ORNI = **444**,
CITL = 445, ARGS = 446, CREA = 447, CARN = 448,
TAUR = 449, PUTR = 450, GLTH = **451** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 444 | ORNI | powder | Ornithine C5H12N2O2, urea-cycle carrier, non-protein amino acid. Density ~1.2 g/cm³, decomposes on heating, cp ~1.3 J/g/K, very soluble as hydrochloride. | Biochemistry references |
| 445 | CITL | powder | Citrulline C6H13N3O3, urea-cycle intermediate. Density ~1.3 g/cm³, decomposes ~222 °C, cp ~1.3 J/g/K, soluble. | Biochemistry references |
| 446 | ARGS | powder | Argininosuccinate salt C10H18N4O6, urea-cycle intermediate. Density ~1.4 g/cm³, decomposes on heating, cp ~1.3 J/g/K, soluble as salt. | Biochemistry references |
| 447 | CREA | powder | Creatine C4H9N3O2, muscle energy buffer. Density ~1.3 g/cm³, decomposes ~303 °C, cp ~1.3 J/g/K, sparingly soluble ~14 g/L. | CRC Handbook |
| 448 | CARN | powder | L-Carnitine C7H15NO3, fatty-acid shuttle zwitterion. Density ~1.2 g/cm³, decomposes ~197 °C, cp ~1.3 J/g/K, very soluble, hygroscopic. | Biochemistry references |
| 449 | TAUR | powder | Taurine C2H7NO3S, sulfonic-acid osmolyte. Density ~1.7 g/cm³, decomposes ~300 °C, cp ~1.2 J/g/K, solubility ~64 g/L. | CRC Handbook |
| 450 | PUTR | powder | Putrescine dihydrochloride C4H12N2·2HCl, polyamine salt. Density ~1.2 g/cm³, decomposes on strong heating, cp ~1.3 J/g/K, very soluble. | Biochemistry references |
| 451 | GLTH | powder | Glutathione C10H17N3O6S, thiol antioxidant tripeptide. Density ~1.4 g/cm³, decomposes ~195 °C, cp ~1.3 J/g/K, soluble. | Biochemistry references |

All eight are ITH powders, so every hot gate below is
reachable. Melting is compressed out, as in
v0.18–v0.32.

## Reactions (69 new: 64 in the new elements + 5 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | ORNI -> PUTR + CO2 (thermal decarboxylation to putrescine, 450 K) | ORNI.cpp |
| 2 | ORNI + WATR -> BRIN + WATR (dissolves readily) | ORNI.cpp |
| 3 | ORNI + ACID -> BRIN + WATR (basic amino acid, fast salt) | ORNI.cpp |
| 4 | ORNI + BASE -> BRIN + WATR (already protonated, slowest in alkali) | ORNI.cpp |
| 5 | ORNI + ATPS -> CITL + BRIN (ornithine transcarbamylase proxy, carbamoyl-phosphate ATP cost) | ORNI.cpp |
| 6 | ORNI + YEST -> PUTR + DYST (ornithine decarboxylase proxy) | ORNI.cpp |
| 7 | ORNI + GLUC -> SOOT + SOOT (slow Maillard, above 420 K) | ORNI.cpp |
| 8 | ORNI + BLEA -> CO2 + SALT (chloramine oxidation) | ORNI.cpp |
| 9 | CITL -> GAS + CO2 (thermal decarboxylation, 540 K) | CITL.cpp |
| 10 | CITL + WATR -> BRIN + WATR (dissolves) | CITL.cpp |
| 11 | CITL + ACID -> BRIN + WATR (salt formation) | CITL.cpp |
| 12 | CITL + BASE -> BRIN + WATR (ureido group, slow in alkali) | CITL.cpp |
| 13 | CITL + ASPA -> ARGS + WATR (argininosuccinate synthetase proxy) | CITL.cpp |
| 14 | CITL + YEST -> ORNI + DYST (microbial citrulline catabolism) | CITL.cpp |
| 15 | CITL + HPOX -> BRIN + WATR (slow peroxide oxidation) | CITL.cpp |
| 16 | CITL + BLEA -> CO2 + SALT (chloramine oxidation) | CITL.cpp |
| 17 | ARGS -> GAS + CO2 (thermal decarboxylation, 500 K) | ARGS.cpp |
| 18 | ARGS + WATR -> BRIN + WATR (dissolves) | ARGS.cpp |
| 19 | ARGS + ACID -> BRIN + WATR (salt in acid) | ARGS.cpp |
| 20 | ARGS + BASE -> BRIN + WATR (salt in alkali) | ARGS.cpp |
| 21 | ARGS + YEST -> ARGN + FUMA (argininosuccinate lyase proxy) | ARGS.cpp |
| 22 | ARGS + COPR -> BRIN + BRIN (copper chelate, slow) | ARGS.cpp |
| 23 | ARGS + HPOX -> BRIN + WATR (slow peroxide oxidation) | ARGS.cpp |
| 24 | ARGS + BLEA -> CO2 + SALT (chloramine oxidation) | ARGS.cpp |
| 25 | CREA -> GAS + CO2 (thermal decomposition, 570 K) | CREA.cpp |
| 26 | CREA + WATR -> BRIN + WATR (sparingly soluble) | CREA.cpp |
| 27 | CREA + ACID -> BRIN + WATR (acid cyclisation to creatinine proxy) | CREA.cpp |
| 28 | CREA + BASE -> BRIN + WATR (alkaline salt) | CREA.cpp |
| 29 | CREA + ATPS -> BRIN + BRIN (creatine kinase proxy, phosphocreatine solution) | CREA.cpp |
| 30 | CREA + GLUC -> SOOT + SOOT (very slow Maillard, above 420 K) | CREA.cpp |
| 31 | CREA + YEST -> UREA + DYST (microbial degradation to urea) | CREA.cpp |
| 32 | CREA + BLEA -> CO2 + SALT (chloramine oxidation) | CREA.cpp |
| 33 | CARN -> GAS + CO2 (thermal decomposition, trimethylamine proxy, 520 K) | CARN.cpp |
| 34 | CARN + WATR -> BRIN + WATR (very soluble) | CARN.cpp |
| 35 | CARN + ACID -> BRIN + WATR (salt formation) | CARN.cpp |
| 36 | CARN + BASE -> BRIN + WATR (zwitterionic, slow in alkali) | CARN.cpp |
| 37 | CARN + FATT -> BRIN + BRIN (acylcarnitine shuttle proxy) | CARN.cpp |
| 38 | CARN + YEST -> GAS + DYST (microbial trimethylamine proxy) | CARN.cpp |
| 39 | CARN + ETOH -> BRIN + BRIN (sparingly soluble in ethanol) | CARN.cpp |
| 40 | CARN + BLEA -> CO2 + SALT (oxidative destruction) | CARN.cpp |
| 41 | TAUR -> SO2 + GAS (thermal decomposition, 570 K) | TAUR.cpp |
| 42 | TAUR + WATR -> BRIN + WATR (dissolves) | TAUR.cpp |
| 43 | TAUR + BASE -> BRIN + WATR (sulfonate salt) | TAUR.cpp |
| 44 | TAUR + ACID -> BRIN + WATR (already acidic, near-non) | TAUR.cpp |
| 45 | TAUR + BLEA -> BRIN + SALT (taurine chloramine, hypochlorite scavenger, fast) | TAUR.cpp |
| 46 | TAUR + HPOX -> BRIN + WATR (peroxide floor) | TAUR.cpp |
| 47 | TAUR + GLUC -> SOOT + SOOT (slow Maillard, above 420 K) | TAUR.cpp |
| 48 | TAUR + YEST -> SO2 + AMMO (microbial degradation to sulfite proxy) | TAUR.cpp |
| 49 | PUTR -> GAS + AMMO (thermal decomposition, 540 K) | PUTR.cpp |
| 50 | PUTR + WATR -> BRIN + WATR (very soluble) | PUTR.cpp |
| 51 | PUTR + ACID -> BRIN + WATR (diamine salt, fast) | PUTR.cpp |
| 52 | PUTR + BASE -> BRIN + WATR (already protonated, slowest in alkali) | PUTR.cpp |
| 53 | PUTR + GLUC -> SOOT + SOOT (Maillard, two amino groups, above 420 K) | PUTR.cpp |
| 54 | PUTR + BLEA -> CO2 + SALT (chloramine oxidation, fast) | PUTR.cpp |
| 55 | PUTR + O2 -> GAS + WATR (diamine oxidase proxy toward GABA) | PUTR.cpp |
| 56 | PUTR + YEST -> GAS + DYST (microbial catabolism, GABA proxy) | PUTR.cpp |
| 57 | GLTH -> H2S + SOOT (thermal decomposition, 500 K) | GLTH.cpp |
| 58 | GLTH + WATR -> BRIN + WATR (dissolves readily) | GLTH.cpp |
| 59 | GLTH + ACID -> BRIN + WATR (peptide salt in acid) | GLTH.cpp |
| 60 | GLTH + BASE -> BRIN + WATR (peptide salt in alkali) | GLTH.cpp |
| 61 | GLTH + HPOX -> BRIN + WATR (glutathione peroxidase proxy, fastest peroxide scavenger) | GLTH.cpp |
| 62 | GLTH + O2 -> BRIN + WATR (slow air oxidation to oxidised glutathione proxy) | GLTH.cpp |
| 63 | GLTH + COPR -> BRIN + BRIN (copper-thiol binding) | GLTH.cpp |
| 64 | GLTH + BLEA -> CO2 + SALT (thiol oxidative destruction, fast) | GLTH.cpp |
| 65 | ARGN + YEST -> ORNI + UREA (arginase proxy, urea-cycle closure; second YEST branch) | ARGN.cpp |
| 66 | GLYN + ARGN -> CREA + ORNI (AGAT plus methylation compressed) | GLYN.cpp |
| 67 | LYSN + YEST -> CARN + DYST (trimethyllysine pathway compressed) | LYSN.cpp |
| 68 | CYST + O2 -> TAUR + WATR (cysteine dioxygenase plus decarboxylase compressed) | CYST.cpp |
| 69 | GLUT + CYST -> GLTH + WATR (glutathione synthesis compressed) | GLUT.cpp |

8 interactions each. Formation: ORNI from arginine
(arginase / creatine synthesis), CITL from ORNI,
ARGS from CITL + ASPA, CREA from GLYN + ARGN, CARN
from LYSN, TAUR from CYST, PUTR from ORNI, GLTH from
GLUT + CYST; no orphans, none purely seeded.

## System deepened: urea cycle closure

The cycle now runs end to end and interlocks with
the v0.32 Krebs cycle: ORNI -> CITL (spends ATPS,
carbamoyl-phosphate synthesis compressed) -> ARGS
(consumes ASPA, the second nitrogen donor) -> ARGN
+ FUMA (lyase step spends YEST and vents fumarate
into the Krebs pool) -> ORNI + UREA (arginase,
second YEST branch in ARGN). Every turn therefore
costs ATPS, ASPA and YEST and excretes one UREA, so
the loop cannot run for free; FUMA is the real
Krebs–urea link (the "Krebs bicycle"). Nitrogen
side-paths branch off the same pool: GLYN + ARGN ->
CREA + ORNI feeds the creatine/phosphocreatine
energy buffer (CREA + ATPS) and returns ornithine,
ORNI decarboxylates to the polyamine PUTR (enzyme
or heat), LYSN is methylated toward CARN which
shuttles FATT as acylcarnitine proxy, and CYST
splits between TAUR (oxygenase) and GLTH (with
GLUT). Antioxidant roles are structural: GLTH is
the fastest peroxide scavenger (1/20) yet TAUR is
the peroxide floor (1/1000) while being the fastest
hypochlorite scavenger (taurine chloramine, 1/20).
Solubility follows the real compounds: CARN/PUTR
fastest in water (1/20), CREA the floor (1/500),
basic ORNI/PUTR fast in ACID and slowest in BASE,
acidic TAUR the mirror. Neutral parcels, no pH
change; thermal table gained the 8 v0.33 rows.
Reaction-site arithmetic only.

## Dead-gate check

- All eight are ITH powders; self gates 450–570 K
  reachable ✓. Maillard gates 420 K below every
  self gate ✓. No other hot neighbour gates ✓.
- Formation gates vs product decomposition gates:
  all formation branches ungated at ambient;
  thermal ORNI (450 K) -> PUTR (gate 540 K) forms
  the product below its own gate ✓.
- No PHOT branches this round.
- Partner-side gates: second YEST branch in ARGN
  rolls after the deiminase branch, so it stays
  reachable ✓.
- Loops: every urea-cycle turn spends ATPS, ASPA
  and YEST and excretes UREA; CITL -> ORNI spends
  YEST; no free cycle.

Deliberate non-reactions: TAUR in ACID near-non
(sulfonic acid), CREA in water near-non (sparingly
soluble). Proxies: BRIN for solutions/salts/
chelates/phosphocreatine/creatinine/acylcarnitine/
oxidised glutathione, GAS for amines/GABA/
trimethylamine, DYST for enzyme residue, SO2 for
sulfite. Compressions: enzymes (OTC, ASS, ASL,
arginase, AGAT/GAMT, ODC, CDO/CSAD, GCL/GS,
creatine kinase, diamine oxidase), carbamoyl
phosphate and trimethyllysine intermediates.

## Build + headless tests (v0.33)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present, meson/ninja from
  `~/.local/bin`), `ninja -j1 powder`: **682/682,
  exit 0, 17m27s, binary 147 MB** (debug-flavoured
  prebuilt subproject, as v0.32). Runtime IDs ORNI
  444 … GLTH 451 verified from
  `build/src/ElementNumbers.h`. `build/` removed after.
- **New-elements scene** (`run-v33-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28505 ->
  27241 (600) -> 26991 (1200); all 8 present at
  frame 1. By frame 1200: ORNI 389, CITL 2001,
  ARGS 2446, CREA 1604, CARN 1984, TAUR 1972,
  PUTR 337, GLTH 2304, BRIN 5987, SALT 964,
  ARGN 20, FUMA 24 (lyase step in-scene), UREA 3.
  Screenshot `screenshot-v33-600.png`. Caveat: rows
  settle and mix, late counts plateau.
- **Micro scene** (`run-v33-micro/`, frame 300):
  "done", no crash; hot blocks 1003 each — ORNI
  470 K -> 38, CITL 560 K -> 9, ARGS 520 K -> 26,
  CREA 590 K -> 52, CARN 540 K -> 196, TAUR 590 K
  -> 24, PUTR 560 K -> 764 (includes ORNI -> PUTR
  chain product), GLTH 520 K -> 44, CO2 2246,
  GAS 633, H2S 271, SO2 899, AMMO 489.
- **Formation micro scene** (`run-v33-micro2/`,
  frame 300): "done", no crash; ARGS 0 -> 63,
  CREA 1 -> 48, CARN 1 -> 6 (contact-limited),
  TAUR 0 -> 51, PUTR 0 -> 5, GLTH 3 -> 237,
  UREA 0 -> 30 (arginase closure; ORNI/CITL seeded
  as substrates, ORNI 2006 -> 1366, CITL 1004 ->
  916).
