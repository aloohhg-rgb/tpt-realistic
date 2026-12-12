# REALISM — v0.26 new elements

v0.26 adds 8 new elements, appended after LANO in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.25 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Five
integration branches in existing elements: ETOH (x3),
WOOD, PLNT, SAWD.

## ID table

v0.25 ended at LANO = 387. v0.26: LIMN = **388**,
PINN = 389, CAMP = 390, MENT = 391, THYM = 392,
EUGN = 393, VANL = 394, RESN = **395** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 388 | LIMN | liquid | Limonene C10H16, citrus monoterpene. Density 0.84 g/cm³, bp 176 °C, flash 43 °C, cp ~1.8 J/g/K, two double bonds. | CRC Handbook; terpene references |
| 389 | PINN | liquid | α-Pinene C10H16, turpentine main component. Density 0.86 g/cm³, bp 156 °C, flash 33 °C, cp ~1.8 J/g/K. | CRC Handbook; terpene references |
| 390 | CAMP | powder | Camphor C10H16O, bicyclic ketone. Density 0.99 g/cm³, mp 179 °C, sublimes ~204 °C, cp ~1.6 J/g/K. | CRC Handbook; terpene references |
| 391 | MENT | powder | Menthol C10H20O, mint alcohol. Density 0.89 g/cm³, mp 42 °C, bp 212 °C, cp ~1.9 J/g/K. | CRC Handbook; terpene references |
| 392 | THYM | powder | Thymol C10H14O, phenolic antiseptic. Density 0.97 g/cm³, mp 50 °C, bp 232 °C, pKa ~10.6, cp ~1.7 J/g/K. | CRC Handbook; terpene references |
| 393 | EUGN | liquid | Eugenol C10H12O2, clove-oil phenol. Density 1.06 g/cm³ (sinks), bp 254 °C, pKa ~10.2, cp ~1.8 J/g/K. | CRC Handbook; flavour references |
| 394 | VANL | powder | Vanillin C8H8O3, vanilla aldehyde-phenol. Density 1.06 g/cm³, mp 82 °C, pKa ~7.4, cp ~1.5 J/g/K. | CRC Handbook; flavour references |
| 395 | RESN | powder | Rosin, mainly abietic acid C20H30O2. Density ~1.07 g/cm³, softens ~70–80 °C, cp ~1.7 J/g/K. | CRC Handbook; resin references |

Liquids transition to GAS at their boiling points
(LIMN 449 K, PINN 429 K, EUGN 527 K); powders are
ITH, so every hot gate below is reachable. Melting
of CAMP/MENT/THYM/VANL/RESN is compressed out
(powder above mp), as in v0.18–v0.25.

## Reactions (70 new: 64 in the new elements + 6 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | LIMN -> GAS + ACOH (thermal decomposition, 420 K) | LIMN.cpp |
| 2 | LIMN + O2 -> CO2 + WTRV (burning, >380 K) | LIMN.cpp |
| 3 | LIMN + OZON -> ACOH + O2 (ozonolysis, fast 1/50) | LIMN.cpp |
| 4 | LIMN + RUBR -> 2xOIL (solvent dissolves rubber) | LIMN.cpp |
| 5 | LIMN + PLST -> 2xOIL (solvent dissolves polystyrene) | LIMN.cpp |
| 6 | LIMN + ACID -> RESN + WATR (acid resinification) | LIMN.cpp |
| 7 | LIMN + H2 -> OIL + H2 (hydrogenation, p-menthane proxy) | LIMN.cpp |
| 8 | LIMN + ETOH -> 2xBRIN (perfume solution) | LIMN.cpp |
| 9 | PINN -> GAS + ACOH (thermal decomposition, 410 K) | PINN.cpp |
| 10 | PINN + O2 -> CO2 + WTRV (burning, >370 K) | PINN.cpp |
| 11 | PINN + OZON -> ACOH + O2 (ozonolysis) | PINN.cpp |
| 12 | PINN + ACID -> CAMP + ACID (isomerisation toward camphor, catalyst kept, slow) | PINN.cpp |
| 13 | PINN + HSO4 -> RESN + SO2 (strong-acid terpene resin) | PINN.cpp |
| 14 | PINN + RUBR -> 2xOIL (turpentine solvent) | PINN.cpp |
| 15 | PINN + H2 -> OIL + H2 (hydrogenation, pinane proxy) | PINN.cpp |
| 16 | PINN + BLEA -> ACOH + SALT (oxidation) | PINN.cpp |
| 17 | CAMP -> 2xGAS (sublimation, 470 K) | CAMP.cpp |
| 18 | CAMP + O2 -> CO2 + WTRV (burning, >430 K) | CAMP.cpp |
| 19 | CAMP + ETOH -> 2xBRIN (camphorated spirit) | CAMP.cpp |
| 20 | CAMP + OIL -> BRIN + OIL (liniment, oil kept) | CAMP.cpp |
| 21 | CAMP + PLST -> GEL + PLST (celluloid plasticiser, plastic kept) | CAMP.cpp |
| 22 | CAMP + H2 -> BRIN + H2 (reduction, borneol proxy) | CAMP.cpp |
| 23 | CAMP + WATR -> BRIN + WATR (sparingly soluble) | CAMP.cpp |
| 24 | CAMP + BLEA -> ACOH + SALT (slow oxidation) | CAMP.cpp |
| 25 | MENT -> GAS + ACOH (thermal decomposition, 470 K) | MENT.cpp |
| 26 | MENT + O2 -> THYM + WTRV (oxidative dehydrogenation, >430 K) | MENT.cpp |
| 27 | MENT + ACID -> LIMN + WATR (acid dehydration) | MENT.cpp |
| 28 | MENT + ETOH -> 2xBRIN (dissolves) | MENT.cpp |
| 29 | MENT + FATT -> BRIN + FATT (ointment, fat kept) | MENT.cpp |
| 30 | MENT + WATR -> BRIN + WATR (sparingly soluble) | MENT.cpp |
| 31 | MENT + BLEA -> ACOH + SALT (menthone proxy) | MENT.cpp |
| 32 | MENT + HSO4 -> SOOT + SO2 (charring) | MENT.cpp |
| 33 | THYM -> GAS + SOOT (thermal decomposition, 490 K) | THYM.cpp |
| 34 | THYM + H2 -> MENT + H2 (industrial menthol hydrogenation) | THYM.cpp |
| 35 | THYM + BASE -> BRIN + WATR (phenolate, alkali-soluble) | THYM.cpp |
| 36 | THYM + O2 -> CO2 + WTRV (burning, >450 K) | THYM.cpp |
| 37 | THYM + ETOH -> 2xBRIN (antiseptic tincture) | THYM.cpp |
| 38 | THYM + CHLO -> ACOH + ACID (chlorothymol proxy) | THYM.cpp |
| 39 | THYM + BLEA -> ACOH + SALT (oxidation) | THYM.cpp |
| 40 | THYM + HSO4 -> SOOT + SO2 (sulfonation/charring) | THYM.cpp |
| 41 | EUGN -> GAS + ACOH (thermal decomposition, 500 K) | EUGN.cpp |
| 42 | EUGN + ZNOX -> GEL + WATR (zinc oxide-eugenol dental cement) | EUGN.cpp |
| 43 | EUGN + OZON -> VANL + O2 (oxidative cleavage to vanillin) | EUGN.cpp |
| 44 | EUGN + HPOX -> VANL + WATR (peroxide oxidation, slow) | EUGN.cpp |
| 45 | EUGN + BASE -> BRIN + WATR (phenolate) | EUGN.cpp |
| 46 | EUGN + O2 -> CO2 + WTRV (burning, >470 K) | EUGN.cpp |
| 47 | EUGN + ETOH -> 2xBRIN (dissolves) | EUGN.cpp |
| 48 | EUGN + BLEA -> ACOH + SALT (oxidation) | EUGN.cpp |
| 49 | VANL -> SOOT + CO2 (pyrolysis, 500 K) | VANL.cpp |
| 50 | VANL + WATR -> BRIN + WATR (dissolves, water kept) | VANL.cpp |
| 51 | VANL + ETOH -> 2xBRIN (vanilla extract) | VANL.cpp |
| 52 | VANL + BASE -> BRIN + WATR (phenolate) | VANL.cpp |
| 53 | VANL + FATT -> BRIN + FATT (flavouring, fat kept) | VANL.cpp |
| 54 | VANL + O2 -> CO2 + WTRV (burning, >470 K) | VANL.cpp |
| 55 | VANL + BLEA -> CO2 + SALT (flavour destroyed) | VANL.cpp |
| 56 | VANL + HSO4 -> SOOT + SO2 (charring) | VANL.cpp |
| 57 | RESN -> GAS + SOOT (thermal decomposition, 550 K) | RESN.cpp |
| 58 | RESN + BASE -> SOAP + WATR (rosin soap) | RESN.cpp |
| 59 | RESN + SOLD/LAVA(SOLD) -> GEL + SOLD (rosin flux, >400 K, solder kept) | RESN.cpp |
| 60 | RESN + ETOH -> 2xBRIN (tincture/varnish) | RESN.cpp |
| 61 | RESN + OIL -> GEL + OIL (rosin-oil varnish, oil kept) | RESN.cpp |
| 62 | RESN + RUBR -> GEL + RUBR (tackifier, rubber kept) | RESN.cpp |
| 63 | RESN + CALC -> GEL + SALT (calcium resinate) | RESN.cpp |
| 64 | RESN + O2 -> CO2 + WTRV (burning, >500 K) | RESN.cpp |
| 65 | ETOH + PLNT -> LIMN + SAWD (citrus extraction; third PLNT branch) | ETOH.cpp |
| 66 | ETOH + WOOD -> RESN + SAWD (rosin extraction) | ETOH.cpp |
| 67 | WOOD + WTRV -> SAWD + PINN (steam distillation of turpentine, <400 K) | WOOD.cpp |
| 68 | PLNT + WTRV -> EUGN + WATR (steam distillation of clove oil, <490 K) | PLNT.cpp |
| 69 | SAWD + BASE -> VANL + SALT (lignin oxidation, 400–490 K; after kraft branch) | SAWD.cpp |
| 70 | ETOH + PLNT -> THYM + SAWD (thyme extraction; fourth PLNT branch) | ETOH.cpp |

8 interactions each. Formation: LIMN from citrus
extraction and MENT dehydration, PINN from steam
distillation, CAMP from PINN isomerisation, MENT
from THYM hydrogenation, THYM from MENT hot
dehydrogenation and thyme extraction, EUGN from clove steam
distillation, VANL from EUGN oxidation and lignin,
RESN from acid resinification and wood extraction;
no orphans, none purely seeded.

## System deepened: terpenes — volatility / phenolic / resinification ladders

The chain reaches volatile plant secondary
metabolites. Hydrocarbon terpenes (LIMN/PINN) are
the volatile solvent pole: lowest flash points
(burning gates 370–380 K, GAS at their real boiling
points 429/449 K), fast ozonolysis (LIMN 1/50, two
double bonds), they dissolve RUBR/PLST to OIL, and
BASE/WATR do nothing to them (deliberate
non-reactions). Oxygenated non-phenolics
(CAMP/MENT) sublime or dissolve in ETOH/OIL/FATT
but still ignore BASE. Phenolics (THYM/EUGN/VANL)
are the alkali-soluble pole: BASE gives BRIN
phenolate at 1/50, exactly the contrast the
hydrocarbons lack, and their pKa order is in the
headers. Acid strength splits PINN: weak ACID
isomerises it toward CAMP (catalyst kept, slow
1/500, industrial camphor route compressed),
strong HSO4 polymerises it to RESN; LIMN+ACID also
resinifies. RESN is the non-volatile endpoint:
rosin soap with BASE, flux for solid or molten
SOLD, varnish/tackifier GEL with OIL/RUBR.
Formation mirrors real extraction technology:
steam distillation (WOOD/PLNT + WTRV -> PINN/EUGN),
solvent extraction (ETOH + PLNT/WOOD -> LIMN/RESN),
lignin oxidation (SAWD + BASE -> VANL) and
interconversion (THYM <-> MENT by H2 vs hot O2,
MENT -> LIMN by acid dehydration). Neutral parcels,
no pH change; thermal table gained the 8 v0.26 rows.

## Dead-gate check

- Liquids: LIMN GAS at 449 K above its 420 K self
  and 380 K burning gates ✓; PINN GAS at 429 K
  above 410/370 K ✓; EUGN GAS at 527 K above
  500/470 K ✓. Powders CAMP/MENT/THYM/VANL/RESN
  are ITH; self gates 470–550 K reachable ✓.
  RESN burning >500 K is below its 550 K self gate
  and checked after it, so 500–550 K burning is
  reachable ✓. MENT+O2 dehydrogenation >430 K is
  below its 470 K self gate ✓.
- Formation gates vs product decomposition gates:
  WOOD+WTRV capped <400 K (PINN self 410 K, GAS
  429 K) ✓; PLNT+WTRV capped <490 K (EUGN self
  500 K, GAS 527 K; PLNT itself FIRE at 573 K) ✓;
  SAWD+BASE 400–490 K (VANL pyrolysis 500 K) ✓;
  ETOH extractions ungated (ETOH boils 351 K,
  products stable at ambient) ✓; PINN+ACID,
  THYM+H2, MENT+ACID ungated with partners that
  die/boil low ✓; MENT+O2 >430 K makes THYM
  (self 490 K) ✓; EUGN+OZON/HPOX ungated makes
  VANL (pyrolysis 500 K, EUGN GAS 527 K — a hot
  EUGN parcel could form VANL above 500 K, which
  then pyrolyses; ambient formation is the norm).
- Partner-side gates: RESN flux >400 K accepts
  PT_SOLD and PT_LAVA with ctype PT_SOLD (molten
  solder) ✓; ETOH third PLNT branch and SAWD
  second BASE branch are rolled after the earlier
  same-partner branches, so all stay reachable
  when the earlier chance fails ✓.
- Loops: THYM<->MENT consumes H2 one way and O2
  the other; MENT->LIMN vents WATR and LIMN does
  not rehydrate; PINN->CAMP keeps the acid catalyst
  but is slow (1/500) and CAMP does not revert;
  resinification is one-way. Nothing cycles free.

Deliberate non-reactions: LIMN/PINN/CAMP/MENT+BASE
(non-phenolic), LIMN/PINN+WATR (immiscible
hydrocarbons), VANL+ACID (stable flavour acid
conditions), RESN+WATR (waterproof resin).
Proxies: OIL for dissolved rubber/plastic and
hydrogenated terpenes, BRIN for solutions/
phenolates, GEL for dental cement/plasticised
plastic/varnish/tackifier/flux, ACOH for oxidation
aldehydes/menthone/chlorothymol, SAWD for spent
peel/wood. Compressions: camphor industrial route
(camphene/ester steps), citrus/clove/pine as
PLNT/WOOD, lignin as SAWD, powder-above-mp,
hydrogenation catalyst.

## Build + headless tests (v0.26)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` recreated), `ninja -j1
  powder`: **628/628, exit 0, 14m34s, binary
  56 MB**, plus one incremental rebuild (ETOH
  extraction-rate tuning) exit 0. Runtime IDs LIMN
  388 … RESN 395 verified from
  `build/src/ElementNumbers.h`. `build/` removed
  after.
- **New-elements scene** (`run-v26-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28499 ->
  9450 (600) -> 7917 (1200); all 8 present at
  frame 1 (~2728 each). By frame 1200: LIMN 0,
  PINN 0 (volatile solvents dissolve/react away
  fastest), CAMP 86, MENT 5, THYM 452, EUGN 858,
  VANL 648, RESN 1075, with BRIN 2010 (solutions/
  phenolates), GEL 189, SOAP 191. Screenshot
  `screenshot-v26-600.png`. Caveat: liquids/powders
  fall and rows mix; the steep total drop is
  dissolution/burning of flammable volatiles.
- **Micro scene** (`run-v26-micro/`, frame 300,
  "done"): hot blocks ~1003 each — LIMN 435 K ->
  537, PINN 420 K -> 249, CAMP 490 K -> 40
  (sublimation), MENT 490 K -> 267, THYM 510 K ->
  175, EUGN 515 K -> 429, VANL 520 K -> 122, RESN
  570 K -> 200, with GAS 289, SOOT 1701, CO2 414,
  ACOH 479.
- **Formation micro scene** (`run-v26-micro2/`,
  frame 300, "done", after extraction-rate tuning):
  LIMN 2 -> 5 (citrus extraction, contact-limited),
  CAMP 0 -> 8 (pinene isomerisation, slow 1/500),
  VANL 0 -> 43 (eugenol oxidation + lignin),
  RESN 3 -> 3 (rosin extraction, contact-limited);
  seeded PINN/MENT/THYM/EUGN net-consume or hold
  (606/298/23/899) as formation partners also
  consume them, so PINN/MENT/THYM/EUGN formation
  is masked, not absent.
