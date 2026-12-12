# REALISM — v0.29 new elements

v0.29 adds 8 new elements, appended after TYRO in
`src/simulation/elements/meson.build`
(list order = ID order, existing IDs unchanged, old
saves still load). Each follows the v0.3–v0.28 pattern:
one element `.cpp`, registration only in the meson.build
list, `//@ ...` comments on every reaction line, real
approximate properties with sources in the file header.
Eight integration branches in existing elements: ETOH
(x2), GELT, HUMS (x2), CASE (x2), WOOL.

## ID table

v0.28 ended at TYRO = 411. v0.29: PHEN = **412**,
PROL = 413, ARGN = 414, ASPA = 415, SERI = 416,
THRN = 417, VALN = 418, LEUC = **419** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 412 | PHEN | powder | Phenylalanine C9H11NO2, aromatic hydrophobic amino acid. Density 1.29 g/cm³, decomposes ~283 °C, cp ~1.3 J/g/K, soluble ~3 g/100 mL. | CRC Handbook; amino-acid references |
| 413 | PROL | powder | Proline C5H9NO2, secondary-amine amino acid, abundant in collagen. Density 1.35 g/cm³, decomposes ~221 °C, cp ~1.3 J/g/K, extremely soluble ~162 g/100 mL. | CRC Handbook; amino-acid references |
| 414 | ARGN | powder | Arginine C6H14N4O2, most basic amino acid, guanidinium side chain. Density ~1.1 g/cm³, decomposes ~222 °C, cp ~1.4 J/g/K, soluble ~15 g/100 mL. | CRC Handbook; amino-acid references |
| 415 | ASPA | powder | Aspartic acid C4H7NO4, acidic amino acid, aspartame component. Density 1.66 g/cm³, decomposes ~270 °C, cp ~1.3 J/g/K, sparingly soluble ~0.5 g/100 mL. | CRC Handbook; amino-acid references |
| 416 | SERI | powder | Serine C3H7NO3, hydroxyl amino acid. Density ~1.5 g/cm³, decomposes ~228 °C, cp ~1.3 J/g/K, soluble ~5 g/100 mL. | CRC Handbook; amino-acid references |
| 417 | THRN | powder | Threonine C4H9NO3, hydroxyl amino acid. Density ~1.1 g/cm³, decomposes ~256 °C, cp ~1.3 J/g/K, soluble ~9 g/100 mL. | CRC Handbook; amino-acid references |
| 418 | VALN | powder | Valine C5H11NO2, branched-chain hydrophobic amino acid. Density 1.32 g/cm³, decomposes ~315 °C, cp ~1.4 J/g/K, soluble ~8.8 g/100 mL. | CRC Handbook; amino-acid references |
| 419 | LEUC | powder | Leucine C6H13NO2, branched-chain hydrophobic amino acid. Density 1.29 g/cm³, decomposes ~293 °C, cp ~1.4 J/g/K, soluble ~2.2 g/100 mL. | CRC Handbook; amino-acid references |

All eight are ITH powders, so every hot gate below is
reachable. Melting is compressed out (amino acids
decompose rather than melt), as in v0.18–v0.28.

## Reactions (72 new: 64 in the new elements + 8 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | PHEN -> GAS + CO2 (thermal decarboxylation, phenethylamine proxy, 530 K) | PHEN.cpp |
| 2 | PHEN + WATR -> BRIN + WATR (sparingly soluble 1/200, water kept) | PHEN.cpp |
| 3 | PHEN + BASE -> BRIN + WATR (sodium phenylalaninate) | PHEN.cpp |
| 4 | PHEN + ACID -> BRIN + WATR (phenylalanine hydrochloride) | PHEN.cpp |
| 5 | PHEN + GLUC -> SOOT + SOOT (Maillard browning, >440 K) | PHEN.cpp |
| 6 | PHEN + BLEA -> CO2 + SALT (chloramine oxidation) | PHEN.cpp |
| 7 | PHEN + OZON -> ACOH + O2 (aromatic ring ozonolysis) | PHEN.cpp |
| 8 | PHEN + ETOH -> BRIN + BRIN (slightly soluble in ethanol) | PHEN.cpp |
| 9 | PROL -> GAS + CO2 (thermal decarboxylation, pyrrolidine proxy, 470 K) | PROL.cpp |
| 10 | PROL + WATR -> BRIN + WATR (most soluble amino acid 1/10, water kept) | PROL.cpp |
| 11 | PROL + ETOH -> BRIN + BRIN (soluble in ethanol, unlike most amino acids) | PROL.cpp |
| 12 | PROL + GLUC -> SOOT + SOOT (slowest Maillard, secondary amine, >450 K) | PROL.cpp |
| 13 | PROL + HPOX -> BRIN + WATR (hydroxylation, hydroxyproline proxy) | PROL.cpp |
| 14 | PROL + BLEA -> CO2 + SALT (slow chloramine oxidation, secondary amine) | PROL.cpp |
| 15 | PROL + ACID -> BRIN + WATR (proline hydrochloride) | PROL.cpp |
| 16 | PROL + BASE -> BRIN + WATR (sodium prolinate) | PROL.cpp |
| 17 | ARGN -> GAS + CO2 (thermal decarboxylation, agmatine proxy, 480 K) | ARGN.cpp |
| 18 | ARGN + WATR -> BRIN + WATR (dissolves readily 1/50, water kept) | ARGN.cpp |
| 19 | ARGN + ACID -> BRIN + WATR (fastest acid dissolution 1/20, guanidinium salt) | ARGN.cpp |
| 20 | ARGN + BASE -> BRIN + WATR (already protonated, slowest in alkali 1/1000) | ARGN.cpp |
| 21 | ARGN + GLUC -> SOOT + SOOT (Maillard browning, guanidino group, >420 K) | ARGN.cpp |
| 22 | ARGN + YEST -> BRIN + AMMO (arginine deiminase, citrulline proxy + ammonia) | ARGN.cpp |
| 23 | ARGN + BLEA -> CO2 + SALT (chloramine oxidation) | ARGN.cpp |
| 24 | ARGN + COPR -> BRIN + BRIN (copper argininate chelate) | ARGN.cpp |
| 25 | ASPA -> ALAN + CO2 (thermal decarboxylation, beta-alanine proxy, 520 K) | ASPA.cpp |
| 26 | ASPA + WATR -> BRIN + WATR (sparingly soluble free acid 1/500, water kept) | ASPA.cpp |
| 27 | ASPA + BASE -> BRIN + WATR (sodium aspartate, fast 1/20) | ASPA.cpp |
| 28 | ASPA + CALC -> BRIN + CO2 (calcium aspartate) | ASPA.cpp |
| 29 | ASPA + PHEN -> BRIN + BRIN (aspartame proxy, Asp-Phe condensation, >350 K) | ASPA.cpp |
| 30 | ASPA + GLUC -> SOOT + SOOT (slow Maillard, acidic amino acid, >440 K) | ASPA.cpp |
| 31 | ASPA + YEST -> ALAN + CO2 (aspartate decarboxylase, beta-alanine proxy) | ASPA.cpp |
| 32 | ASPA + BLEA -> CO2 + SALT (chloramine oxidation) | ASPA.cpp |
| 33 | SERI -> GAS + CO2 (thermal decarboxylation, ethanolamine proxy, 480 K) | SERI.cpp |
| 34 | SERI + WATR -> BRIN + WATR (dissolves 1/100, water kept) | SERI.cpp |
| 35 | SERI + YEST -> ACOH + AMMO (serine dehydratase, pyruvate proxy + ammonia) | SERI.cpp |
| 36 | SERI + GLUC -> SOOT + SOOT (Maillard browning, >430 K) | SERI.cpp |
| 37 | SERI + HSO4 -> SOOT + SO2 (acid dehydration and charring) | SERI.cpp |
| 38 | SERI + BASE -> BRIN + WATR (sodium serinate) | SERI.cpp |
| 39 | SERI + ACID -> BRIN + WATR (serine hydrochloride) | SERI.cpp |
| 40 | SERI + BLEA -> CO2 + SALT (chloramine oxidation) | SERI.cpp |
| 41 | THRN -> GAS + CO2 (thermal decarboxylation, aminopropanol proxy, 510 K) | THRN.cpp |
| 42 | THRN + WATR -> BRIN + WATR (dissolves readily 1/50, water kept) | THRN.cpp |
| 43 | THRN + YEST -> GLYN + ACOH (threonine aldolase, glycine + acetaldehyde proxy) | THRN.cpp |
| 44 | THRN + GLUC -> SOOT + SOOT (Maillard browning, >430 K) | THRN.cpp |
| 45 | THRN + HPOX -> BRIN + WATR (slow oxidation of hydroxyl group) | THRN.cpp |
| 46 | THRN + BASE -> BRIN + WATR (sodium threoninate) | THRN.cpp |
| 47 | THRN + ACID -> BRIN + WATR (threonine hydrochloride) | THRN.cpp |
| 48 | THRN + BLEA -> CO2 + SALT (chloramine oxidation) | THRN.cpp |
| 49 | VALN -> GAS + CO2 (thermal decarboxylation, isobutylamine proxy, 560 K) | VALN.cpp |
| 50 | VALN + WATR -> BRIN + WATR (dissolves 1/100, water kept) | VALN.cpp |
| 51 | VALN + ETOH -> BRIN + BRIN (hydrophobic side chain dissolves in ethanol) | VALN.cpp |
| 52 | VALN + GLUC -> SOOT + SOOT (slow Maillard, hydrophobic, >450 K) | VALN.cpp |
| 53 | VALN + O2 -> CO2 + WTRV (burning, >520 K, window below self gate) | VALN.cpp |
| 54 | VALN + BASE -> BRIN + WATR (sodium valinate) | VALN.cpp |
| 55 | VALN + ACID -> BRIN + WATR (valine hydrochloride) | VALN.cpp |
| 56 | VALN + BLEA -> CO2 + SALT (chloramine oxidation) | VALN.cpp |
| 57 | LEUC -> GAS + CO2 (thermal decarboxylation, isoamylamine proxy, 530 K) | LEUC.cpp |
| 58 | LEUC + WATR -> BRIN + WATR (sparingly soluble 1/200, water kept) | LEUC.cpp |
| 59 | LEUC + YEST -> ETOH + CO2 (Ehrlich pathway, isoamyl alcohol proxy) | LEUC.cpp |
| 60 | LEUC + ETOH -> BRIN + BRIN (hydrophobic side chain dissolves in ethanol) | LEUC.cpp |
| 61 | LEUC + GLUC -> SOOT + SOOT (Maillard browning, >440 K) | LEUC.cpp |
| 62 | LEUC + O2 -> CO2 + WTRV (burning, >500 K, window below self gate) | LEUC.cpp |
| 63 | LEUC + BASE -> BRIN + WATR (sodium leucinate) | LEUC.cpp |
| 64 | LEUC + BLEA -> CO2 + SALT (chloramine oxidation) | LEUC.cpp |
| 65 | ETOH + SEED -> PHEN + SAWD (seed-protein phenylalanine; fourth SEED branch) | ETOH.cpp |
| 66 | GELT + BASE -> PROL + BRIN (collagen alkaline hydrolysis; second BASE branch) | GELT.cpp |
| 67 | HUMS + AMMO -> ARGN + WATR (microbial arginine fermentation; second AMMO branch) | HUMS.cpp |
| 68 | CASE + BASE -> ASPA + BRIN (casein alkaline hydrolysis; third BASE branch) | CASE.cpp |
| 69 | HUMS + GLUC -> SERI + CO2 (microbial serine synthesis; third GLUC branch) | HUMS.cpp |
| 70 | ETOH + YEST -> THRN + DYST (yeast-extract threonine; fourth YEST branch) | ETOH.cpp |
| 71 | WOOL + BASE -> VALN + BRIN (keratin alkaline hydrolysis; third BASE branch) | WOOL.cpp |
| 72 | CASE + ACID -> LEUC + BRIN (casein acid hydrolysis, leucine-rich; third ACID branch) | CASE.cpp |

8 interactions each. Formation: PHEN/THRN from
extraction, PROL from collagen hydrolysis, ARGN/SERI
from microbial synthesis, ASPA/LEUC from casein
hydrolysis, VALN from keratin hydrolysis; no orphans,
none purely seeded.

## System deepened: amino acids part 2 — side-chain class ladders

The chain completes the common protein amino acids.
Side-chain class is structural: basic ARGN dissolves
fastest in ACID (1/20, guanidinium) and slowest in
BASE (1/1000, already protonated), acidic ASPA is the
mirror (BASE 1/20, sparing free acid, no ACID branch),
hydroxyl SERI/THRN dissolve readily and are split by
enzymes (dehydratase to pyruvate proxy + AMMO,
aldolase to GLYN + acetaldehyde proxy), hydrophobic
PHEN/VALN/LEUC are sparingly soluble but dissolve in
ETOH, and secondary-amine PROL is the solubility pole
(1/10 in WATR, soluble in ETOH) yet the slowest
Maillard reactant (1/1000 above 450 K, no free amino
group). Maillard rates run ARGN 1/100 > SERI/THRN
1/200 > PHEN/LEUC 1/200 above 440 K > ASPA/VALN
1/500 > PROL 1/1000. Thermal decarboxylation names
the biogenic amines (phenethylamine, pyrrolidine,
agmatine, ethanolamine, aminopropanol, isobutylamine,
isoamylamine as GAS proxy + CO2); ASPA instead
decarboxylates to beta-alanine (ALAN proxy). ASPA +
PHEN condenses to the aspartame proxy when warm.
Microbial routes are specific: ARGN deiminase vents
AMMO, LEUC Ehrlich pathway yields fusel alcohol
(ETOH proxy). Neutral parcels, no pH change; thermal
table gained the 8 v0.29 rows.

## Dead-gate check

- All eight are ITH powders; self gates 470–560 K
  reachable ✓. Maillard gates 420–450 K are below
  every self gate ✓. VALN burning >520 K is below
  its 560 K self gate and LEUC burning >500 K below
  530 K, both checked after the self branch, so the
  burning windows are reachable ✓. ASPA + PHEN
  aspartame gate >350 K is below both self gates
  (520/530 K) ✓.
- Formation gates vs product decomposition gates:
  all hydrolysis/extraction/fermentation branches
  ungated at ambient, products stable there ✓;
  ETOH boils at 351 K, below PHEN/THRN self gates ✓.
- No PHOT branches this round.
- Partner-side gates: second BASE branch in GELT
  (first needs >350 K, so the PROL branch is also
  reachable cold), third BASE branches in CASE/WOOL,
  third ACID branch in CASE, second AMMO and third
  GLUC branches in HUMS, fourth YEST/SEED branches
  in ETOH are rolled after the earlier same-partner
  branches, so all stay reachable when the earlier
  chance fails ✓.
- Loops: ASPA -> ALAN and THRN -> GLYN are one-way
  enzyme/thermal routes; LEUC -> ETOH and ETOH
  extraction of PHEN/THRN consume different partners,
  no free cycle.

Deliberate non-reactions: ASPA + ACID (already the
free acid), ARGN + BASE near-non (already
protonated), PROL Maillard/BLEA slow (secondary
amine). Proxies: BRIN for solutions/salts/chelates/
aspartame/citrulline/hydroxyproline, GAS for biogenic
amines, SOOT for Maillard melanoidins, ACOH for
pyruvate/acetaldehyde/ozonolysis products, ALAN for
beta-alanine, ETOH for isoamyl alcohol, SAWD/DYST
for extraction residue. Compressions: enzymes
(deiminase, dehydratase, aldolase, Ehrlich pathway,
fermentation microbes), protein composition as
single-amino-acid yield.

## Build + headless tests (v0.29)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **651/651, exit 0, 14m38s, binary
  59 MB**, plus an incremental rebuild (formation-rate
  tuning) exit 0. Runtime IDs PHEN 412 … LEUC 419
  verified from `build/src/ElementNumbers.h`.
  `build/` removed after.
- **New-elements scene** (`run-v29-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28493 ->
  26124 (600) -> 25999 (1200); all 8 present at
  frame 1 (~2725 each). By frame 1200: PHEN 2440,
  PROL 195 (most soluble, reacts away fastest),
  ARGN 2373, ASPA 2040, SERI 573, THRN 520,
  VALN 2142, LEUC 2476, with BRIN 4930, SALT 1115.
  Screenshot `screenshot-v29-600.png`. Caveat:
  powders fall and rows settle apart, so late
  counts plateau.
- **Micro scene** (`run-v29-micro/`, frame 300,
  "done"): hot blocks ~1003 each — PHEN 550 K ->
  459, PROL 490 K -> 50, ARGN 500 K -> 45, ASPA
  540 K -> 46, SERI 500 K -> 43, THRN 530 K -> 81,
  VALN 580 K -> 460, LEUC 550 K -> 55, with GAS
  2377, CO2 4042, ALAN 156 (ASPA decarboxylation).
- **Formation micro scene** (`run-v29-micro2/`,
  frame 300, "done", after rate tuning): PHEN
  0 -> 80 (seed extraction), PROL 2 -> 5 (collagen
  hydrolysis; product dissolves fast), ARGN 2 -> 3,
  ASPA 1 -> 23 (casein alkaline hydrolysis), SERI
  0 -> 70 (microbial synthesis), THRN 1 -> 1,
  VALN 0 -> 1, LEUC 0 -> 62 (casein acid
  hydrolysis); PROL/ARGN/THRN/VALN formation is
  contact-limited and masked by product dissolution.
