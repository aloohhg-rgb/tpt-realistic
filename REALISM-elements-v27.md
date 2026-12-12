# REALISM — v0.27 new elements

v0.27 adds 8 new elements, appended after RESN in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.26 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Six
integration branches in existing elements: ETOH (x4),
PLNT, HUMS.

## ID table

v0.26 ended at RESN = 395. v0.27: ASCO = **396**,
CARO = 397, RETI = 398, TOCP = 399, ERGO = 400,
VITD = 401, FOLA = 402, THIA = **403** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 396 | ASCO | powder | Ascorbic acid C6H8O6, vitamin C. Density 1.65 g/cm³, decomposes ~190 °C, pKa1 ~4.2, cp ~1.2 J/g/K, very water-soluble. | CRC Handbook; vitamin references |
| 397 | CARO | powder | β-Carotene C40H56, provitamin A. Density ~1.0 g/cm³, mp 183 °C, cp ~1.8 J/g/K, eleven conjugated double bonds. | CRC Handbook; vitamin references |
| 398 | RETI | liquid | Retinol C20H30O, vitamin A. Density ~0.95 g/cm³, mp 62 °C, decomposes on heating, cp ~1.9 J/g/K. | CRC Handbook; vitamin references |
| 399 | TOCP | liquid | α-Tocopherol C29H50O2, vitamin E. Density 0.95 g/cm³, viscous oil, cp ~1.9 J/g/K. | CRC Handbook; vitamin references |
| 400 | ERGO | powder | Ergosterol C28H44O, fungal sterol/provitamin D2. Density ~1.04 g/cm³, mp 160 °C, cp ~1.7 J/g/K. | CRC Handbook; vitamin references |
| 401 | VITD | powder | Cholecalciferol C27H44O, vitamin D (D2/D3 proxy). Density ~0.97 g/cm³, mp 84 °C, cp ~1.7 J/g/K. | CRC Handbook; vitamin references |
| 402 | FOLA | powder | Folic acid C19H19N7O6, vitamin B9. Density ~1.68 g/cm³, decomposes ~250 °C, cp ~1.3 J/g/K. | CRC Handbook; vitamin references |
| 403 | THIA | powder | Thiamine C12H17ClN4OS (hydrochloride), vitamin B1. Density ~1.3 g/cm³, decomposes ~248 °C, cp ~1.4 J/g/K. | CRC Handbook; vitamin references |

Liquids transition to GAS at 620 K (decomposition
proxy, as v0.25 lipids); powders are ITH, so every
hot gate below is reachable. Melting of
CARO/ERGO/VITD is compressed out (powder above mp),
as in v0.18–v0.26.

## Reactions (70 new: 64 in the new elements + 6 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | ASCO -> ACOH + CO2 (thermal decomposition, 450 K) | ASCO.cpp |
| 2 | ASCO + WATR -> BRIN + WATR (dissolves readily 1/20, water kept) | ASCO.cpp |
| 3 | ASCO + BASE -> BRIN + WATR (ascorbate, alkali destroys vitamin) | ASCO.cpp |
| 4 | ASCO + O2 -> ACOH + WATR (slow air oxidation 1/500) | ASCO.cpp |
| 5 | ASCO + RUST -> 2xBRIN (reductive rust dissolution) | ASCO.cpp |
| 6 | ASCO + BLEA -> CO2 + SALT (sacrificial antioxidant, fast) | ASCO.cpp |
| 7 | ASCO + HPOX -> ACOH + WATR (peroxide scavenging) | ASCO.cpp |
| 8 | ASCO + IODN -> BRIN + SALT (reduces iodine to iodide) | ASCO.cpp |
| 9 | CARO -> SOOT + GAS (thermal decomposition, 440 K) | CARO.cpp |
| 10 | CARO + O2 -> CO2 + WTRV (burning, >420 K) | CARO.cpp |
| 11 | CARO + O2 -> RETI + WATR (oxidative cleavage to retinol) | CARO.cpp |
| 12 | CARO + OZON -> ACOH + O2 (ozonolysis, eleven double bonds, 1/20) | CARO.cpp |
| 13 | CARO + FATT -> BRIN + FATT (fat-soluble, fat kept) | CARO.cpp |
| 14 | CARO + ETOH -> 2xBRIN (sparingly soluble) | CARO.cpp |
| 15 | CARO + BLEA -> CO2 + SALT (pigment bleaching) | CARO.cpp |
| 16 | CARO + PHOT -> ACOH + PHOT (photodegradation, photon kept) | CARO.cpp |
| 17 | RETI -> GAS + ACOH (thermal decomposition, 520 K) | RETI.cpp |
| 18 | RETI + O2 -> CO2 + WTRV (burning, >470 K) | RETI.cpp |
| 19 | RETI + O2 -> ACOH + WATR (air oxidation, retinal proxy, 1/500) | RETI.cpp |
| 20 | RETI + OZON -> ACOH + O2 (polyene ozonolysis) | RETI.cpp |
| 21 | RETI + FATT -> BRIN + FATT (fat storage, fat kept) | RETI.cpp |
| 22 | RETI + ETOH -> 2xBRIN (dissolves) | RETI.cpp |
| 23 | RETI + BLEA -> CO2 + SALT (oxidative destruction) | RETI.cpp |
| 24 | RETI + PHOT -> ACOH + PHOT (photodegradation, photon kept) | RETI.cpp |
| 25 | TOCP -> GAS + SOOT (thermal decomposition, 550 K) | TOCP.cpp |
| 26 | TOCP + O2 -> CO2 + WTRV (burning, >500 K) | TOCP.cpp |
| 27 | TOCP + LINO -> OIL + LINO (antioxidant protection, oil kept) | TOCP.cpp |
| 28 | TOCP + ASCO -> TOCP + ACOH (ascorbate regenerates tocopherol) | TOCP.cpp |
| 29 | TOCP + FATT -> BRIN + FATT (dissolves in fat, fat kept) | TOCP.cpp |
| 30 | TOCP + ETOH -> 2xBRIN (dissolves) | TOCP.cpp |
| 31 | TOCP + BLEA -> CO2 + SALT (oxidative destruction) | TOCP.cpp |
| 32 | TOCP + OZON -> ACOH + O2 (ozone oxidation) | TOCP.cpp |
| 33 | ERGO -> SOOT + CO2 (pyrolysis, 500 K) | ERGO.cpp |
| 34 | ERGO + PHOT -> VITD + PHOT (UV conversion, photon kept) | ERGO.cpp |
| 35 | ERGO + ETOH -> 2xBRIN (dissolves) | ERGO.cpp |
| 36 | ERGO + FATT -> BRIN + FATT (dissolves in fat, fat kept) | ERGO.cpp |
| 37 | ERGO + O2 -> CO2 + WTRV (burning, >470 K) | ERGO.cpp |
| 38 | ERGO + BLEA -> CO2 + SALT (oxidative destruction) | ERGO.cpp |
| 39 | ERGO + HSO4 -> SOOT + SO2 (sterol dehydration) | ERGO.cpp |
| 40 | ERGO + OZON -> ACOH + O2 (oxysterol proxy) | ERGO.cpp |
| 41 | VITD -> SOOT + CO2 (pyrolysis, 520 K) | VITD.cpp |
| 42 | VITD + FATT -> BRIN + FATT (dissolves in fat, fat kept) | VITD.cpp |
| 43 | VITD + ETOH -> 2xBRIN (dissolves) | VITD.cpp |
| 44 | VITD + O2 -> CO2 + WTRV (burning, >490 K) | VITD.cpp |
| 45 | VITD + PHOT -> ACOH + PHOT (over-irradiation, 1/200, photon kept) | VITD.cpp |
| 46 | VITD + BLEA -> CO2 + SALT (oxidative destruction) | VITD.cpp |
| 47 | VITD + ACID -> ACOH + WATR (acid isomerisation, slow) | VITD.cpp |
| 48 | VITD + OIL -> BRIN + OIL (dissolves in oil, oil kept) | VITD.cpp |
| 49 | FOLA -> SOOT + CO2 (thermal decomposition, 500 K) | FOLA.cpp |
| 50 | FOLA + WATR -> BRIN + WATR (sparingly soluble 1/500, water kept) | FOLA.cpp |
| 51 | FOLA + BASE -> BRIN + WATR (folate salt, alkali-soluble) | FOLA.cpp |
| 52 | FOLA + PHOT -> ACOH + PHOT (photolysis, photon kept) | FOLA.cpp |
| 53 | FOLA + BLEA -> CO2 + SALT (oxidative destruction) | FOLA.cpp |
| 54 | FOLA + HPOX -> ACOH + WATR (peroxide oxidation) | FOLA.cpp |
| 55 | FOLA + ETOH -> 2xBRIN (sparingly soluble) | FOLA.cpp |
| 56 | FOLA + O2 -> CO2 + WTRV (burning, >470 K) | FOLA.cpp |
| 57 | THIA -> SOOT + CO2 (thermal decomposition, 500 K) | THIA.cpp |
| 58 | THIA + WATR -> ACOH + WATR (hot-water destruction, >360 K, water kept) | THIA.cpp |
| 59 | THIA + WATR -> BRIN + WATR (cold-water dissolution, water kept) | THIA.cpp |
| 60 | THIA + BASE -> ACOH + WATR (alkali-labile) | THIA.cpp |
| 61 | THIA + BLEA -> ACOH + SALT (thiochrome proxy) | THIA.cpp |
| 62 | THIA + SO2 -> ACOH + SALT (sulfite cleavage) | THIA.cpp |
| 63 | THIA + ETOH -> 2xBRIN (slightly soluble) | THIA.cpp |
| 64 | THIA + O2 -> CO2 + WTRV (burning, >470 K) | THIA.cpp |
| 65 | ETOH + PLNT -> ASCO + SAWD (fruit vitamin C extraction; fifth PLNT branch) | ETOH.cpp |
| 66 | PLNT + PHOT -> CARO + PHOT (photosynthetic carotenoid synthesis) | PLNT.cpp |
| 67 | ETOH + SEED -> TOCP + SAWD (seed-oil tocopherol extraction; second SEED branch) | ETOH.cpp |
| 68 | ETOH + YEST -> ERGO + DYST (yeast ergosterol extraction) | ETOH.cpp |
| 69 | HUMS + GLUC -> FOLA + CO2 (microbial folate synthesis) | HUMS.cpp |
| 70 | ETOH + YEST -> THIA + DYST (yeast-extract thiamine; second YEST branch) | ETOH.cpp |

8 interactions each. Formation: ASCO from fruit
extraction, CARO from photosynthesis, RETI from
CARO cleavage, TOCP from seed oil, ERGO/THIA from
yeast extraction, VITD from ERGO UV conversion,
FOLA from microbial synthesis; no orphans, none
purely seeded.

## System deepened: vitamins — solubility / antioxidant / light ladders

The chain reaches micronutrients. Solubility is
structural: water-soluble ASCO/THIA dissolve in
WATR fast (1/20, 1/50) and ignore FATT, FOLA is
the sparing rung (1/500, but BASE folate at
1/100), and fat-soluble CARO/RETI/TOCP/ERGO/VITD
ignore WATR and dissolve in FATT instead — the
classic A/D/E vs B/C split. The antioxidant
network is a relay, not a sink: TOCP spends
itself protecting LINO from drying oxidation
(oil kept), ASCO regenerates TOCP and is spent
to ACOH, and ASCO also sacrificially reduces
BLEA/HPOX/IODN/RUST in the water phase. Light is
double-edged at three rates: PHOT builds CARO
in PLNT and converts ERGO to VITD (1/20), but
photodegrades CARO/RETI/FOLA (1/200–1/500) and
over-irradiation destroys VITD itself (1/200).
Fragility ladder for cooking: THIA is destroyed
by hot water (>360 K), BASE and SO2 sulfite,
FOLA by light, ASCO by alkali/air, while the
fat-soluble set survives water entirely. Neutral
parcels, no pH change; thermal table gained the
8 v0.27 rows.

## Dead-gate check

- Liquids: RETI GAS at 620 K above its 520 K self
  and 470 K burning gates ✓; TOCP GAS at 620 K
  above 550/500 K ✓. Powders ASCO/CARO/ERGO/VITD/
  FOLA/THIA are ITH; self gates 440–520 K
  reachable ✓. CARO burning >420 K is below its
  440 K self gate and checked after it, so the
  420–440 K burning window is reachable, and
  cleavage (ungated, rolled after burning) runs
  below it ✓. RETI air oxidation is rolled after
  its >470 K burning branch ✓. THIA hot-water
  branch (>360 K, below WATR's 373 K boil) is
  rolled before cold dissolution ✓.
- Formation gates vs product decomposition gates:
  all extractions ungated with ETOH boiling at
  351 K and products stable at ambient ✓; PLNT+
  PHOT ungated makes CARO (self 440 K; a hot plant
  parcel could form CARO that then decomposes,
  ambient formation is the norm); CARO+O2
  cleavage ungated makes RETI (self 520 K, GAS
  620 K) ✓; ERGO+PHOT ungated makes VITD (self
  520 K) ✓; HUMS+GLUC ungated makes FOLA (self
  500 K) ✓; YEST dies at 373 K, below ERGO/THIA
  self gates ✓.
- PHOT lives in `sim->photons`, not `pmap`: the
  five new-element scans and PLNT fall back to the
  photons map when `pmap` is empty (DTEC pattern),
  otherwise every light branch would be dead —
  caught by the first formation run (VITD 0 -> 0)
  and fixed before commit ✓.
- Partner-side gates: ETOH fifth PLNT branch,
  second SEED branch and second YEST branch are
  rolled after the earlier same-partner branches,
  so all stay reachable when the earlier chance
  fails ✓. PHOT is kept in every light branch
  (light-field proxy), so a photon stream keeps
  converting/degrading rather than being consumed
  by the first parcel ✓.
- Loops: TOCP+ASCO spends ASCO to ACOH (no free
  regeneration cycle); ERGO->VITD is one-way and
  over-irradiation destroys VITD; CARO->RETI
  cleavage vents WATR and RETI does not
  re-dimerise. Nothing cycles free.

Deliberate non-reactions: CARO/RETI/TOCP/ERGO/
VITD+WATR (fat-soluble), ASCO/THIA+FATT
(water-soluble), ERGO/VITD+BASE (unsaponifiable
sterols, as CHOL), ASCO+ACID (acid-stable, it is
the preservative). Proxies: BRIN for solutions/
ascorbate/folate, ACOH for dehydroascorbic/
retinal/oxysterol/thiochrome/photolysis products,
OIL for spent tocopherol, SAWD/DYST for extraction
residue, VITD for both D2 and D3. Compressions:
dioxygenase and microbial synthesis enzymes,
photon kept as light field, powder-above-mp,
fruit/seed/yeast feedstocks as PLNT/SEED/YEST.

## Build + headless tests (v0.27)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated), `ninja -j1
  powder`: **636/636, exit 0, 14m05s, binary
  56 MB**, plus incremental rebuilds (PHOT
  photons-map fix, light-rate tuning) exit 0.
  Runtime IDs ASCO 396 … THIA 403 verified from
  `build/src/ElementNumbers.h`. `build/` removed
  after.
- **New-elements scene** (`run-v27-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28497 ->
  9823 (600) -> 8940 (1200); all 8 present at
  frame 1 (~2730 each, ASCO 2934 with TOCP-block
  ASCO partner). By frame 1200: ASCO 490, CARO
  163, RETI 5, TOCP 8, ERGO 245, VITD 317, FOLA
  1204 (sparing solubility persists longest),
  THIA 501, with BRIN 2467, SALT 1013. Screenshot
  `screenshot-v27-600.png`. Caveat: liquids/powders
  fall and rows mix; PHOT branches were dead in
  this run (photons map, fixed after — see below),
  so light reactions are not exercised here.
- **Micro scene** (`run-v27-micro/`, frame 300,
  "done"): hot blocks ~1003 each — ASCO 470 K ->
  65, CARO 460 K -> 51, RETI 540 K -> 449, TOCP
  570 K -> 249, ERGO 520 K -> 308, VITD 540 K ->
  203, FOLA 520 K -> 70, THIA 520 K -> 54, with
  GAS 3187, SOOT 4941, CO2 2002.
- **Formation micro scene** (`run-v27-micro2/`,
  frame 300, "done", after photons-map fix):
  ASCO 0 -> 3 (fruit extraction, contact-limited),
  RETI 0 -> 17 (carotene cleavage), TOCP 0 -> 16
  (seed-oil extraction), VITD 2 -> 6 (UV
  conversion), FOLA 0 -> 34 (microbial synthesis),
  THIA 0 -> 1 (yeast extraction, fragile product);
  seeded CARO/ERGO net-consume (1003 -> 215,
  1001 -> 421) as formation partners also consume
  them, so CARO/ERGO formation is masked, not
  absent.
