# REALISM — v0.32 new elements

v0.32 adds 8 new elements, appended after CORT in
`src/simulation/elements/meson.build`
(list order = ID order, existing IDs unchanged, old
saves still load). Each follows the v0.3–v0.31 pattern:
one element `.cpp`, registration only in the meson.build
list, `//@ ...` comments on every reaction line, real
approximate properties with sources in the file header.
Four integration branches in existing elements: GLUC
(third YEST branch), CITR, GLUT (second YEST branch),
ASCO (second O2 branch).

## ID table

v0.31 ended at CORT = 435. v0.32: PYRU = **436**,
LACO = 437, ISOC = 438, AKET = 439, SUCC = 440,
FUMA = 441, MALC = 442, OXAL = **443** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 436 | PYRU | powder | Sodium pyruvate C3H3NaO3, glycolysis end product. Density ~1.5 g/cm³, decomposes ~300 °C, cp ~1.2 J/g/K, very soluble; pyruvic acid is a liquid, salt is the powder form. | Biochemistry references |
| 437 | LACO | powder | Calcium lactate C6H10CaO6, fermentation product. Density ~1.5 g/cm³, decomposes on heating, cp ~1.2 J/g/K, soluble; lactic acid is a liquid, salt is the powder form. | Biochemistry references |
| 438 | ISOC | powder | Isocitrate salt, Krebs intermediate. Density ~1.6 g/cm³, decarboxylates on heating, cp ~1.2 J/g/K, soluble as salt. | Biochemistry references |
| 439 | AKET | powder | Alpha-ketoglutarate salt, Krebs/nitrogen hub. Density ~1.5 g/cm³, decarboxylates on heating, cp ~1.2 J/g/K, soluble as salt. | Biochemistry references |
| 440 | SUCC | powder | Succinic acid C4H6O4. Density 1.56 g/cm³, mp 185 °C, sublimes, cp ~1.2 J/g/K, solubility ~58 g/L. | CRC Handbook |
| 441 | FUMA | powder | Fumaric acid C4H4O4, food acid. Density 1.63 g/cm³, sublimes ~287 °C, cp ~1.1 J/g/K, very sparingly soluble ~6 g/L, ethanol-soluble. | CRC Handbook |
| 442 | MALC | powder | Malic acid C4H6O5, apple acid. Density 1.60 g/cm³, mp 130 °C, decomposes ~180 °C, cp ~1.2 J/g/K, very soluble ~558 g/L. | CRC Handbook |
| 443 | OXAL | powder | Oxalic acid dihydrate C2H2O4·2H2O, rhubarb acid. Density 1.90 g/cm³, decomposes ~189 °C to CO + CO2 + H2O, cp ~1.1 J/g/K, solubility ~37 g/L, pKa1 1.25. | CRC Handbook |

All eight are ITH powders, so every hot gate below is
reachable. Melting/sublimation is compressed out, as in
v0.18–v0.31.

## Reactions (68 new: 64 in the new elements + 4 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | PYRU -> GAS + CO2 (thermal decomposition, 540 K) | PYRU.cpp |
| 2 | PYRU + WATR -> BRIN + WATR (dissolves) | PYRU.cpp |
| 3 | PYRU + ACID -> BRIN + WATR (pyruvic acid) | PYRU.cpp |
| 4 | PYRU + YEST -> LACO + DYST (lactate dehydrogenase proxy) | PYRU.cpp |
| 5 | PYRU + ATPS -> CITR + BRIN (PDH + citrate synthase compressed, Krebs entry) | PYRU.cpp |
| 6 | PYRU + HPOX -> ACOH + CO2 (peroxide oxidative decarboxylation to acetate) | PYRU.cpp |
| 7 | PYRU + FERO -> BRIN + BRIN (iron pyruvate chelate, slow) | PYRU.cpp |
| 8 | PYRU + BLEA -> CO2 + SALT (oxidative destruction) | PYRU.cpp |
| 9 | LACO -> SOOT + CO2 (thermal decomposition, 520 K) | LACO.cpp |
| 10 | LACO + WATR -> BRIN + WATR (dissolves) | LACO.cpp |
| 11 | LACO + ACID -> BRIN + WATR (lactic acid) | LACO.cpp |
| 12 | LACO + BASE -> BRIN + WATR (alkaline lactate) | LACO.cpp |
| 13 | LACO + YEST -> PYRU + DYST (lactate oxidation back to pyruvate) | LACO.cpp |
| 14 | LACO + O2 -> BRIN + WATR (very slow air oxidation) | LACO.cpp |
| 15 | LACO + HPOX -> BRIN + WATR (peroxide oxidation) | LACO.cpp |
| 16 | LACO + BLEA -> CO2 + SALT (oxidative destruction) | LACO.cpp |
| 17 | ISOC -> AKET + CO2 (thermal decarboxylation, 500 K) | ISOC.cpp |
| 18 | ISOC + WATR -> BRIN + WATR (dissolves) | ISOC.cpp |
| 19 | ISOC + BASE -> BRIN + WATR (isocitrate salt) | ISOC.cpp |
| 20 | ISOC + ACID -> BRIN + WATR (slow, isocitric acid) | ISOC.cpp |
| 21 | ISOC + YEST -> AKET + DYST (isocitrate dehydrogenase proxy) | ISOC.cpp |
| 22 | ISOC + FERO -> CITR + BRIN (aconitase Fe–S reverse proxy) | ISOC.cpp |
| 23 | ISOC + HPOX -> BRIN + WATR (peroxide oxidation) | ISOC.cpp |
| 24 | ISOC + BLEA -> CO2 + SALT (oxidative destruction) | ISOC.cpp |
| 25 | AKET -> SUCC + CO2 (thermal decarboxylation, 520 K) | AKET.cpp |
| 26 | AKET + WATR -> BRIN + WATR (dissolves) | AKET.cpp |
| 27 | AKET + BASE -> BRIN + WATR (salt in alkali) | AKET.cpp |
| 28 | AKET + AMMO -> GLUT + WATR (reductive amination to glutamate) | AKET.cpp |
| 29 | AKET + YEST -> SUCC + DYST (AKGDH proxy) | AKET.cpp |
| 30 | AKET + HPOX -> SUCC + CO2 (peroxide oxidative decarboxylation) | AKET.cpp |
| 31 | AKET + ACID -> BRIN + WATR (slow in acid) | AKET.cpp |
| 32 | AKET + BLEA -> CO2 + SALT (oxidative destruction) | AKET.cpp |
| 33 | SUCC -> SOOT + CO2 (thermal decomposition, 560 K) | SUCC.cpp |
| 34 | SUCC + WATR -> BRIN + WATR (moderately soluble) | SUCC.cpp |
| 35 | SUCC + BASE -> BRIN + WATR (sodium succinate, fast) | SUCC.cpp |
| 36 | SUCC + ACID -> BRIN + WATR (near-non, weak acid) | SUCC.cpp |
| 37 | SUCC + YEST -> FUMA + DYST (succinate dehydrogenase proxy) | SUCC.cpp |
| 38 | SUCC + O2 -> FUMA + WATR (slow oxidative dehydrogenation) | SUCC.cpp |
| 39 | SUCC + FERO -> BRIN + BRIN (iron succinate chelate, slow) | SUCC.cpp |
| 40 | SUCC + BLEA -> CO2 + SALT (oxidative destruction) | SUCC.cpp |
| 41 | FUMA -> SOOT + CO2 (thermal decomposition, 560 K) | FUMA.cpp |
| 42 | FUMA + WATR -> MALC + WATR (slow hydration, fumarase compressed) | FUMA.cpp |
| 43 | FUMA + BASE -> BRIN + WATR (sodium fumarate, fast) | FUMA.cpp |
| 44 | FUMA + ETOH -> BRIN + BRIN (dissolves in ethanol) | FUMA.cpp |
| 45 | FUMA + YEST -> MALC + DYST (fumarase proxy) | FUMA.cpp |
| 46 | FUMA + HPOX -> BRIN + WATR (peroxide epoxidation proxy) | FUMA.cpp |
| 47 | FUMA + ACID -> BRIN + WATR (near-non, weak acid) | FUMA.cpp |
| 48 | FUMA + BLEA -> CO2 + SALT (oxidative destruction) | FUMA.cpp |
| 49 | MALC -> FUMA + WTRV (thermal dehydration, 450 K) | MALC.cpp |
| 50 | MALC + WATR -> BRIN + WATR (very soluble) | MALC.cpp |
| 51 | MALC + BASE -> BRIN + WATR (sodium malate, fast) | MALC.cpp |
| 52 | MALC + YEST -> CITR + DYST (MDH + citrate synthase compressed, cycle closure) | MALC.cpp |
| 53 | MALC + ACID -> BRIN + WATR (slow in acid) | MALC.cpp |
| 54 | MALC + FERO -> BRIN + BRIN (iron malate chelate, slow) | MALC.cpp |
| 55 | MALC + HPOX -> BRIN + WATR (peroxide oxidation) | MALC.cpp |
| 56 | MALC + BLEA -> CO2 + SALT (oxidative destruction) | MALC.cpp |
| 57 | OXAL -> CO2 + CMON (thermal decomposition to CO + CO2, 460 K) | OXAL.cpp |
| 58 | OXAL + WATR -> BRIN + WATR (dissolves) | OXAL.cpp |
| 59 | OXAL + BASE -> BRIN + WATR (sodium oxalate, fast) | OXAL.cpp |
| 60 | OXAL + CACL -> CALC + BRIN (calcium oxalate precipitate, CALC proxy) | OXAL.cpp |
| 61 | OXAL + FERO -> BRIN + BRIN (ferrioxalate, rust remover) | OXAL.cpp |
| 62 | OXAL + PHOT -> CO2 + PHOT (photodecarboxylation; photon kept) | OXAL.cpp |
| 63 | OXAL + HPOX -> BRIN + WATR (peroxide oxidation) | OXAL.cpp |
| 64 | OXAL + BLEA -> CO2 + SALT (hypochlorite oxidation, fast) | OXAL.cpp |
| 65 | GLUC + YEST -> PYRU + YEST (glycolysis to pyruvate; third YEST branch, yeast kept) | GLUC.cpp |
| 66 | CITR + YEST -> ISOC + DYST (aconitase proxy) | CITR.cpp |
| 67 | GLUT + YEST -> AKET + DYST (glutamate dehydrogenase; second YEST branch) | GLUT.cpp |
| 68 | ASCO + O2 -> OXAL + WATR (ascorbate catabolism to oxalate; second O2 branch) | ASCO.cpp |

8 interactions each. Formation: PYRU from glucose
glycolysis, LACO from PYRU, ISOC from citrate, AKET
from ISOC/glutamate, SUCC from AKET, FUMA from SUCC,
MALC from FUMA, OXAL from ascorbate; no orphans, none
purely seeded.

## System deepened: Krebs cycle closure

The cycle now runs end to end as a closed loop with
an energy cost at every enzyme step: GLUC -> PYRU
(glycolysis, yeast kept as catalyst) -> CITR (spends
ATPS, PDH + citrate synthase compressed) -> ISOC
(aconitase, spends YEST) -> AKET -> SUCC -> FUMA ->
MALC -> CITR (MDH + citrate synthase compressed,
spends YEST). Each YEST step converts the yeast parcel
to DYST, so the loop cannot run for free; thermal
decarboxylation shortcuts ISOC -> AKET and AKET ->
SUCC vent CO2 without enzymes, and MALC dehydrates
back to FUMA when hot. Nitrogen enters at AKET + AMMO
-> GLUT and leaves at GLUT -> AKET, tying the cycle to
the v0.28 amino acids. Solubility follows the real
acids: MALC fastest in water (1/50), FUMA the floor
(hydration 1/500, but ethanol-soluble), all free acids
fast in BASE (1/20) and near-non in ACID, while the
salts PYRU/LACO release their liquid acids in ACID.
OXAL sits outside the cycle as the ascorbate-catabolism
end product: calcium oxalate precipitation, ferrioxalate
rust removal, and thermal CO + CO2 venting. Neutral
parcels, no pH change; thermal table gained the 8
v0.32 rows. Reaction-site arithmetic only.

## Dead-gate check

- All eight are ITH powders; self gates 450–560 K
  reachable ✓. No hot neighbour gates ✓.
- Formation gates vs product decomposition gates: all
  formation branches ungated at ambient; thermal
  ISOC (500 K) -> AKET (gate 520 K) and AKET (520 K)
  -> SUCC (560 K) and MALC (450 K) -> FUMA (560 K)
  form products below their own gates ✓.
- PHOT branch (OXAL) reads `sim->photons` when `pmap`
  is empty, photon kept as light field ✓.
- Partner-side gates: third YEST branch in GLUC,
  second YEST branch in GLUT and second O2 branch in
  ASCO roll after earlier same-partner branches, so
  all stay reachable ✓.
- Loops: every cycle step spends YEST or ATPS; PYRU
  <-> LACO spends YEST both ways; no free cycle.

Deliberate non-reactions: SUCC/FUMA in ACID near-non
(already weak acids), OXAL in ACID none (pKa1 1.25).
Proxies: BRIN for solutions/salts/chelates, CALC for
calcium oxalate, DYST for enzyme residue, GAS for
acetaldehyde. Compressions: enzymes (LDH, PDH,
aconitase, ICDH, AKGDH, SDH, fumarase, MDH, citrate
synthase, GDH), acetyl-CoA and oxaloacetate
intermediates, succinyl-CoA step.

## Build + headless tests (v0.32)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated after VM restart,
  meson/ninja from `~/.local/bin`), `ninja -j1
  powder`: **674/674, exit 0, 17m56s, binary 145 MB**
  (debug-flavoured prebuilt subproject this run).
  Runtime IDs PYRU 436 … OXAL 443 verified from
  `build/src/ElementNumbers.h`. `build/` removed after.
- **New-elements scene** (`run-v32-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28501 ->
  24377 (600) -> 24132 (1200); all 8 present at
  frame 1. By frame 1200: PYRU 444, LACO 1710,
  ISOC 2239, AKET 2001, SUCC 820, FUMA 1013,
  MALC 2547, OXAL 2379, BRIN 4100, SALT 409,
  CITR 86, CALC 40. Screenshot
  `screenshot-v32-600.png`. Caveat: rows settle and
  mix, late counts plateau.
- **Micro scene** (`run-v32-micro/`, frame 300):
  "done", no crash; hot blocks 1003 each — PYRU
  560 K -> 43, LACO 540 K -> 51, ISOC 520 K -> 454,
  AKET 540 K -> 729, SUCC 580 K -> 880, FUMA 580 K
  -> 1045, MALC 470 K -> 52, OXAL 480 K -> 39,
  CO2 3525, SOOT 2115, CMON 416 (ISOC/AKET/SUCC/FUMA
  counts include chain products from neighbours).
- **Formation micro scene** (`run-v32-micro2/`,
  frame 300): "done", no crash; LACO 0 -> 15,
  ISOC 1 -> 11, AKET 0 -> 11, OXAL 0 -> 24
  (PYRU/SUCC/FUMA/MALC seeded as substrates,
  GLUC 1002 -> 965, CITR 1004 -> 1023).
