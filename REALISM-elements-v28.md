# REALISM — v0.28 new elements

v0.28 adds 8 new elements, appended after THIA in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.27 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Eight
integration branches in existing elements: GELT, CASE
(x2), WOOL, HUMS (x2), ETOH (x2).

## ID table

v0.27 ended at THIA = 403. v0.28: GLYN = **404**,
ALAN = 405, LYSN = 406, CYST = 407, TRYP = 408,
GLUT = 409, HIST = 410, TYRO = **411** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 404 | GLYN | powder | Glycine C2H5NO2, simplest amino acid, ~1/3 of gelatin residues. Density 1.61 g/cm³, decomposes ~290 °C, cp ~1.2 J/g/K, soluble ~25 g/100 mL. | CRC Handbook; amino-acid references |
| 405 | ALAN | powder | Alanine C3H7NO2. Density 1.42 g/cm³, decomposes ~297 °C, cp ~1.3 J/g/K, soluble ~17 g/100 mL. | CRC Handbook; amino-acid references |
| 406 | LYSN | powder | Lysine C6H14N2O2, basic amino acid. Density ~1.1 g/cm³, decomposes ~224 °C, cp ~1.5 J/g/K, very water-soluble. | CRC Handbook; amino-acid references |
| 407 | CYST | powder | Cysteine C3H7NO2S, thiol amino acid. Density ~1.3 g/cm³, decomposes ~240 °C, cp ~1.3 J/g/K, sparingly soluble. | CRC Handbook; amino-acid references |
| 408 | TRYP | powder | Tryptophan C11H12N2O2, indole amino acid. Density 1.34 g/cm³, decomposes ~289 °C, cp ~1.4 J/g/K, soluble ~1.1 g/100 mL. | CRC Handbook; amino-acid references |
| 409 | GLUT | powder | Glutamic acid C5H9NO4, acidic amino acid. Density 1.46 g/cm³, decomposes ~205 °C, cp ~1.3 J/g/K, sparingly soluble ~0.9 g/100 mL. | CRC Handbook; amino-acid references |
| 410 | HIST | powder | Histidine C6H9N3O2, imidazole amino acid. Density ~1.5 g/cm³, decomposes ~287 °C, cp ~1.4 J/g/K, soluble ~4 g/100 mL. | CRC Handbook; amino-acid references |
| 411 | TYRO | powder | Tyrosine C9H11NO3, phenolic amino acid. Density 1.46 g/cm³, decomposes ~343 °C, cp ~1.3 J/g/K, least soluble ~0.045 g/100 mL. | CRC Handbook; amino-acid references |

All eight are ITH powders, so every hot gate below is
reachable. Melting is compressed out (amino acids
decompose rather than melt), as in v0.18–v0.27.

## Reactions (72 new: 64 in the new elements + 8 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | GLYN -> GAS + CO2 (thermal decarboxylation, methylamine proxy, 520 K) | GLYN.cpp |
| 2 | GLYN + WATR -> BRIN + WATR (dissolves readily 1/50, water kept) | GLYN.cpp |
| 3 | GLYN + BASE -> BRIN + WATR (sodium glycinate) | GLYN.cpp |
| 4 | GLYN + COPR -> BRIN + BRIN (copper glycinate chelate) | GLYN.cpp |
| 5 | GLYN + GLUC -> SOOT + SOOT (Maillard browning, >420 K) | GLYN.cpp |
| 6 | GLYN + GLYN -> GELT + WATR (peptide condensation, >400 K) | GLYN.cpp |
| 7 | GLYN + BLEA -> CO2 + SALT (chloramine oxidation) | GLYN.cpp |
| 8 | GLYN + ACID -> BRIN + WATR (glycine hydrochloride) | GLYN.cpp |
| 9 | ALAN -> GAS + CO2 (thermal decarboxylation, ethylamine proxy, 530 K) | ALAN.cpp |
| 10 | ALAN + WATR -> BRIN + WATR (dissolves 1/100, water kept) | ALAN.cpp |
| 11 | ALAN + BASE -> BRIN + WATR (sodium alaninate) | ALAN.cpp |
| 12 | ALAN + GLUC -> SOOT + SOOT (Maillard browning, >430 K) | ALAN.cpp |
| 13 | ALAN + YEST -> ACOH + CO2 (microbial deamination, pyruvate proxy) | ALAN.cpp |
| 14 | ALAN + BLEA -> CO2 + SALT (chloramine oxidation) | ALAN.cpp |
| 15 | ALAN + ACID -> BRIN + WATR (alanine hydrochloride) | ALAN.cpp |
| 16 | ALAN + O2 -> CO2 + WTRV (burning, >500 K) | ALAN.cpp |
| 17 | LYSN -> GAS + CO2 (thermal decarboxylation, cadaverine proxy, 480 K) | LYSN.cpp |
| 18 | LYSN + WATR -> BRIN + WATR (very soluble 1/20, water kept) | LYSN.cpp |
| 19 | LYSN + GLUC -> SOOT + SOOT (fastest Maillard, epsilon-amino group, >400 K) | LYSN.cpp |
| 20 | LYSN + ACID -> BRIN + WATR (lysine hydrochloride) | LYSN.cpp |
| 21 | LYSN + BASE -> BRIN + WATR (already basic, slow) | LYSN.cpp |
| 22 | LYSN + BLEA -> CO2 + SALT (chloramine oxidation) | LYSN.cpp |
| 23 | LYSN + HSO4 -> SOOT + SO2 (acid charring) | LYSN.cpp |
| 24 | LYSN + O2 -> CO2 + WTRV (burning, >450 K) | LYSN.cpp |
| 25 | CYST -> H2S + SOOT (thermal decomposition, sulfur volatiles, 480 K) | CYST.cpp |
| 26 | CYST + WATR -> BRIN + WATR (sparingly soluble 1/500, water kept) | CYST.cpp |
| 27 | CYST + IODN -> BRIN + SALT (iodine oxidises thiol to disulfide) | CYST.cpp |
| 28 | CYST + HPOX -> BRIN + WATR (cysteic acid) | CYST.cpp |
| 29 | CYST + COPR -> BRIN + BRIN (copper-thiol binding) | CYST.cpp |
| 30 | CYST + AGNO -> BRIN + BRIN (silver thiolate) | CYST.cpp |
| 31 | CYST + GLUC -> SOOT + H2S (Maillard, sulfur volatiles, >420 K) | CYST.cpp |
| 32 | CYST + BLEA -> CO2 + SALT (oxidative destruction) | CYST.cpp |
| 33 | TRYP -> GAS + CO2 (thermal decarboxylation, tryptamine proxy, 520 K) | TRYP.cpp |
| 34 | TRYP + WATR -> BRIN + WATR (sparingly soluble 1/200, water kept) | TRYP.cpp |
| 35 | TRYP + PHOT -> ACOH + PHOT (photodegradation, photon kept) | TRYP.cpp |
| 36 | TRYP + HSO4 -> SOOT + SO2 (strong acid destroys indole ring) | TRYP.cpp |
| 37 | TRYP + OZON -> ACOH + O2 (indole ozonolysis) | TRYP.cpp |
| 38 | TRYP + ETOH -> BRIN + BRIN (dissolves in ethanol) | TRYP.cpp |
| 39 | TRYP + GLUC -> SOOT + SOOT (Maillard browning, >430 K) | TRYP.cpp |
| 40 | TRYP + BLEA -> CO2 + SALT (oxidative destruction) | TRYP.cpp |
| 41 | GLUT -> GAS + CO2 (thermal decarboxylation, GABA proxy, 470 K) | GLUT.cpp |
| 42 | GLUT + WATR -> BRIN + WATR (sparingly soluble free acid 1/200, water kept) | GLUT.cpp |
| 43 | GLUT + BASE -> BRIN + WATR (MSG proxy, fast 1/20) | GLUT.cpp |
| 44 | GLUT + CALC -> BRIN + CO2 (calcium glutamate) | GLUT.cpp |
| 45 | GLUT + ACOH -> ALAN + BRIN (transamination, pyruvate proxy) | GLUT.cpp |
| 46 | GLUT + YEST -> GAS + CO2 (microbial decarboxylation to GABA proxy) | GLUT.cpp |
| 47 | GLUT + GLUC -> SOOT + SOOT (slowest Maillard, >440 K) | GLUT.cpp |
| 48 | GLUT + BLEA -> CO2 + SALT (chloramine oxidation) | GLUT.cpp |
| 49 | HIST -> GAS + CO2 (thermal decarboxylation, histamine proxy, 520 K) | HIST.cpp |
| 50 | HIST + WATR -> BRIN + WATR (dissolves 1/100, water kept) | HIST.cpp |
| 51 | HIST + COPR -> BRIN + BRIN (strong copper chelation) | HIST.cpp |
| 52 | HIST + NICK -> BRIN + BRIN (nickel chelation, His-tag proxy) | HIST.cpp |
| 53 | HIST + ACID -> BRIN + WATR (histidine hydrochloride) | HIST.cpp |
| 54 | HIST + BASE -> BRIN + WATR (sodium histidinate) | HIST.cpp |
| 55 | HIST + PHOT -> ACOH + PHOT (photooxidation, photon kept) | HIST.cpp |
| 56 | HIST + BLEA -> CO2 + SALT (oxidative destruction) | HIST.cpp |
| 57 | TYRO -> GAS + CO2 (thermal decarboxylation, tyramine proxy, 540 K) | TYRO.cpp |
| 58 | TYRO + WATR -> BRIN + WATR (least soluble 1/1000, water kept) | TYRO.cpp |
| 59 | TYRO + BASE -> BRIN + WATR (phenolate, alkali-soluble) | TYRO.cpp |
| 60 | TYRO + HNO3 -> BRIN + WATR (xanthoproteic nitration) | TYRO.cpp |
| 61 | TYRO + IODN -> BRIN + SALT (iodotyrosine) | TYRO.cpp |
| 62 | TYRO + O2 -> SOOT + WATR (slow oxidation to melanin proxy) | TYRO.cpp |
| 63 | TYRO + PHOT -> ACOH + PHOT (photodegradation, photon kept) | TYRO.cpp |
| 64 | TYRO + GLUC -> SOOT + SOOT (Maillard browning, >440 K) | TYRO.cpp |
| 65 | GELT + ACID -> GLYN + BRIN (gelatin acid hydrolysis; second ACID branch) | GELT.cpp |
| 66 | CASE + ACID -> LYSN + BRIN (casein acid hydrolysis; second ACID branch) | CASE.cpp |
| 67 | CASE + BASE -> TYRO + BRIN (casein alkaline hydrolysis; second BASE branch) | CASE.cpp |
| 68 | WOOL + BASE -> CYST + BRIN (keratin alkaline hydrolysis; second BASE branch) | WOOL.cpp |
| 69 | HUMS + GLUC -> ALAN + CO2 (microbial alanine synthesis; second GLUC branch) | HUMS.cpp |
| 70 | HUMS + AMMO -> GLUT + WATR (microbial glutamate fermentation) | HUMS.cpp |
| 71 | ETOH + YEST -> HIST + DYST (yeast-extract histidine; third YEST branch) | ETOH.cpp |
| 72 | ETOH + SEED -> TRYP + SAWD (seed-protein tryptophan; third SEED branch) | ETOH.cpp |

8 interactions each. Formation: GLYN from gelatin
hydrolysis, ALAN from microbial synthesis and GLUT
transamination, LYSN/TYRO from casein hydrolysis,
CYST from keratin, TRYP/HIST from extraction, GLUT
from glutamate fermentation; no orphans, none purely
seeded.

## System deepened: amino acids — solubility / Maillard / decarboxylation ladders

The chain reaches protein monomers. Solubility in
WATR is a ladder in real order: LYSN 1/20 > GLYN
1/50 > ALAN/HIST 1/100 > TRYP/GLUT 1/200 > CYST
1/500 > TYRO 1/1000, and acid/base flips it
structurally — basic LYSN dissolves fastest in ACID
(lysine HCl), acidic GLUT fastest in BASE (MSG),
phenolic TYRO only in BASE (phenolate), while GLUT
ignores ACID. Maillard browning with GLUC is a rate
ladder by amino-group availability: LYSN (side-chain
epsilon-amino) 1/50 above 400 K, GLYN/CYST 1/100,
ALAN/TRYP/TYRO 1/200, GLUT (protonated amino group)
1/500 above 440 K; CYST browning vents H2S. Thermal
decarboxylation names the biogenic amines: GLYN ->
methylamine, ALAN -> ethylamine, LYSN -> cadaverine,
TRYP -> tryptamine, GLUT -> GABA, HIST -> histamine,
TYRO -> tyramine (all GAS proxy + CO2), CYST instead
vents H2S. Side-chain chemistry is specific: CYST
thiol is oxidised by IODN to disulfide and binds
COPR/AGNO, HIST imidazole chelates COPR/NICK, TYRO
phenol nitrates (xanthoproteic), iodinates and
oxidises to melanin proxy, TRYP indole is destroyed
by HSO4 and PHOT. Hydrolysis closes the protein
loop: GELT/CASE/WOOL + ACID/BASE yield the amino
acids their proteins are rich in, and GLYN + GLYN
condenses back toward GELT when hot. Neutral
parcels, no pH change; thermal table gained the
8 v0.28 rows.

## Dead-gate check

- All eight are ITH powders; self gates 470–540 K
  reachable ✓. Maillard gates 400–440 K are below
  every self gate, so the browning window is
  reachable ✓. ALAN burning >500 K is below its
  530 K self gate and LYSN burning >450 K below
  480 K, both checked after the self branch, so
  the burning windows are reachable ✓. GLYN
  peptide condensation >400 K is below its 520 K
  self gate ✓. TYRO + O2 melanin oxidation is
  ungated and slow (1/1000) ✓.
- Formation gates vs product decomposition gates:
  all hydrolysis/extraction/fermentation branches
  ungated at ambient, products stable there ✓;
  ETOH boils at 351 K, below TRYP/HIST self gates
  ✓; GLUT + ACOH transamination ungated makes ALAN
  (self 530 K) ✓.
- PHOT lives in `sim->photons`, not `pmap`: TRYP,
  HIST and TYRO fall back to the photons map when
  `pmap` is empty (DTEC pattern, v0.27 lesson) ✓.
- Partner-side gates: second ACID branches in
  GELT/CASE, second BASE branches in CASE/WOOL,
  second GLUC branch in HUMS and third YEST/SEED
  branches in ETOH are rolled after the earlier
  same-partner branches, so all stay reachable
  when the earlier chance fails ✓. PHOT is kept
  in every light branch ✓.
- Loops: GLYN condensation to GELT and GELT
  hydrolysis back to GLYN both consume a partner
  (GLYN/WATR-side ACID) and need opposite
  conditions (hot dry vs cold acid), no free cycle;
  GLUT -> ALAN transamination is one-way.

Deliberate non-reactions: GLUT + ACID (already the
free acid, isoelectric sparing), TYRO + ACID (phenol
not protonated into solution), LYSN + WATR is fast
but LYSN + BASE slow (already basic). Proxies: BRIN
for solutions/salts/chelates, GAS for biogenic
amines, SOOT for Maillard melanoidins and melanin,
ACOH for pyruvate/photooxidation products, GELT for
peptide condensate, SAWD/DYST for extraction
residue. Compressions: enzymes (transaminase,
decarboxylase, fermentation microbes), protein
composition as single-amino-acid yield, photon kept
as light field.

## Build + headless tests (v0.28)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **644/644, exit 0, 14m21s, binary
  56 MB**, plus incremental rebuilds (formation-rate
  tuning) exit 0. Runtime IDs GLYN 404 … TYRO 411
  verified from `build/src/ElementNumbers.h`.
  `build/` removed after.
- **New-elements scene** (`run-v28-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28497 ->
  19557 (600) -> 18970 (1200); all 8 present at
  frame 1 (~2730 each). By frame 1200: GLYN 1292,
  ALAN 290, LYSN 79 (most soluble, reacts away
  fastest), CYST 442, TRYP 751, GLUT 1423, HIST
  819, TYRO 1718 (least soluble, persists longest),
  with BRIN 3956, SALT 915. Screenshot
  `screenshot-v28-600.png`. Caveat: powders fall
  and rows mix.
- **Micro scene** (`run-v28-micro/`, frame 300,
  "done"): hot blocks ~1003 each — GLYN 540 K ->
  6, ALAN 550 K -> 234, LYSN 500 K -> 44, CYST
  500 K -> 38, TRYP 540 K -> 50, GLUT 490 K -> 41,
  HIST 540 K -> 59, TYRO 560 K -> 191, with GAS
  1272, CO2 2979, H2S 965 (CYST sulfur), SOOT 494.
- **Formation micro scene** (`run-v28-micro2/`,
  frame 300, "done", after rate tuning): GLYN
  0 -> 41 (gelatin hydrolysis), ALAN 0 -> 119
  (microbial synthesis), LYSN 1 -> 76 (casein acid
  hydrolysis), CYST 2 -> 5 (keratin hydrolysis,
  contact-limited), TRYP 0 -> 25 (seed extraction),
  GLUT 0 -> 27 (glutamate fermentation), HIST
  2 -> 4 (yeast extraction, fragile product), TYRO
  1 -> 38 (casein alkaline hydrolysis).
