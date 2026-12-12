# REALISM — v0.25 new elements

v0.25 adds 8 new elements, appended after CASE in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.24 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Six
integration branches in existing elements: FATT (x3:
two product changes + seed-oil pressing), ETOH, LACT,
WOOL.

## ID table

v0.24 ended at CASE = 379. v0.25: OLEA = **380**,
STEA = 381, LINO = 382, PALA = 383, LECI = 384,
CHOL = 385, BWAX = 386, LANO = **387** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 380 | OLEA | liquid | Oleic acid C18H34O2, cis-monounsaturated. Density 0.895 g/cm³, mp 13 °C, cp ~2.0 J/g/K, decomposes ~360 °C, non-drying. | CRC Handbook; lipid references |
| 381 | STEA | powder | Stearic acid C18H36O2, saturated. Density 0.94 g/cm³, mp 69 °C, cp ~2.1 J/g/K, candle/soap stock. | CRC Handbook; lipid references |
| 382 | LINO | liquid | Linoleic acid C18H32O2, polyunsaturated. Density 0.90 g/cm³, mp −5 °C, cp ~2.0 J/g/K, drying oil. | CRC Handbook; lipid references |
| 383 | PALA | powder | Palmitic acid C16H32O2, saturated. Density 0.85 g/cm³, mp 63 °C, cp ~2.1 J/g/K. | CRC Handbook; lipid references |
| 384 | LECI | powder | Lecithin, phosphatidylcholine-rich phospholipid. Density ~1.03 g/cm³, cp ~1.9 J/g/K, decomposes ~250 °C, emulsifier. | Lipid/food-science references |
| 385 | CHOL | powder | Cholesterol C27H46O, animal sterol. Density 1.05 g/cm³, mp 148 °C, cp ~1.8 J/g/K, unsaponifiable. | CRC Handbook; lipid references |
| 386 | BWAX | powder | Beeswax, mainly cetyl palmitate wax esters. Density 0.96 g/cm³, mp 62–64 °C, cp ~2.4 J/g/K. | CRC Handbook; apiculture references |
| 387 | LANO | liquid | Lanolin, wool wax sterol esters. Density 0.94 g/cm³, mp 38–44 °C, cp ~2.0 J/g/K, absorbs ~its weight in water. | CRC Handbook; cosmetic-science references |

Liquids (OLEA/LINO/LANO) transition to GAS at 620 K
like FATT; powders are ITH, so every hot gate below
is reachable. Melting of STEA/PALA/BWAX is compressed
out (powder above mp), as in v0.18–v0.24.

## Reactions (70 new: 64 in the new elements + 6 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | OLEA -> GAS + ACOH (thermal decomposition, 550 K) | OLEA.cpp |
| 2 | OLEA + BASE -> SOAP + WATR (sodium oleate) | OLEA.cpp |
| 3 | OLEA + CALC -> GEL + SALT (calcium oleate grease) | OLEA.cpp |
| 4 | OLEA + H2 -> STEA + H2 (hydrogenation) | OLEA.cpp |
| 5 | OLEA + O2 -> CO2 + WTRV (burning, 500 K) | OLEA.cpp |
| 6 | OLEA + OZON -> ACOH + O2 (ozonolysis/rancidity) | OLEA.cpp |
| 7 | OLEA + GLYC -> FATT + WATR (esterification) | OLEA.cpp |
| 8 | OLEA + ETOH -> OIL + WATR (ethyl oleate biodiesel) | OLEA.cpp |
| 9 | STEA -> GAS + CO2 (decarboxylation, 573 K) | STEA.cpp |
| 10 | STEA + BASE -> SOAP + WATR (sodium stearate) | STEA.cpp |
| 11 | STEA + CALC -> GEL + SALT (calcium stearate lubricant) | STEA.cpp |
| 12 | STEA + GLYC -> FATT + WATR (tristearin) | STEA.cpp |
| 13 | STEA + ETOH -> OIL + WATR (ethyl stearate, slow) | STEA.cpp |
| 14 | STEA + O2 -> CO2 + WTRV (candle burning, 550 K) | STEA.cpp |
| 15 | STEA + HSO4 -> SOOT + SO2 (charring) | STEA.cpp |
| 16 | STEA + BLEA -> CO2 + SALT (oxidation) | STEA.cpp |
| 17 | LINO -> GAS + ACOH (thermal decomposition, 550 K) | LINO.cpp |
| 18 | LINO + O2 -> CO2 + WTRV (burning, >500 K) | LINO.cpp |
| 19 | LINO + O2 -> 2xGEL (drying-oil polymerisation, ≤500 K) | LINO.cpp |
| 20 | LINO + BASE -> SOAP + WATR (sodium linoleate) | LINO.cpp |
| 21 | LINO + OZON -> ACOH + O2 (rancidity, fastest 1/50) | LINO.cpp |
| 22 | LINO + H2 -> OLEA + H2 (partial hydrogenation) | LINO.cpp |
| 23 | LINO + GLYC -> FATT + WATR (esterification) | LINO.cpp |
| 24 | LINO + ETOH -> OIL + WATR (ethyl linoleate biodiesel) | LINO.cpp |
| 25 | PALA -> GAS + CO2 (decarboxylation, 550 K) | PALA.cpp |
| 26 | PALA + BASE -> SOAP + WATR (sodium palmitate) | PALA.cpp |
| 27 | PALA + CALC -> GEL + SALT (calcium palmitate) | PALA.cpp |
| 28 | PALA + GLYC -> FATT + WATR (tripalmitin) | PALA.cpp |
| 29 | PALA + ETOH -> BWAX + WATR (wax-ester formation) | PALA.cpp |
| 30 | PALA + O2 -> CO2 + WTRV (candle burning, 550 K) | PALA.cpp |
| 31 | PALA + HSO4 -> SOOT + SO2 (charring) | PALA.cpp |
| 32 | PALA + BLEA -> CO2 + SALT (oxidation) | PALA.cpp |
| 33 | LECI -> SOOT + CO2 (pyrolysis, 523 K) | LECI.cpp |
| 34 | LECI + WATR -> GEL + BRIN (emulsion gel) | LECI.cpp |
| 35 | LECI + FATT -> GEL + FATT (emulsifies fat) | LECI.cpp |
| 36 | LECI + OIL -> GEL + OIL (emulsifies oil) | LECI.cpp |
| 37 | LECI + BASE -> SOAP + BRIN (saponification) | LECI.cpp |
| 38 | LECI + ACID -> BRIN + WATR (acid hydrolysis) | LECI.cpp |
| 39 | LECI + O2 -> CO2 + ASH (burning, 500 K) | LECI.cpp |
| 40 | LECI + BLEA -> BRIN + SALT (oxidation) | LECI.cpp |
| 41 | CHOL -> GAS + SOOT (thermal decomposition, 550 K) | CHOL.cpp |
| 42 | CHOL + ETOH -> 2xBRIN (dissolves in ethanol) | CHOL.cpp |
| 43 | CHOL + FATT -> BRIN + FATT (dissolves in fat) | CHOL.cpp |
| 44 | CHOL + O2 -> CO2 + WTRV (burning, 550 K) | CHOL.cpp |
| 45 | CHOL + HSO4 -> SOOT + SO2 (Salkowski proxy) | CHOL.cpp |
| 46 | CHOL + BLEA -> CO2 + SALT (oxidation) | CHOL.cpp |
| 47 | CHOL + OZON -> ACOH + O2 (oxysterol proxy) | CHOL.cpp |
| 48 | CHOL + HPOX -> ACOH + WATR (peroxide oxidation) | CHOL.cpp |
| 49 | BWAX -> GAS + ACOH (thermal decomposition, 550 K) | BWAX.cpp |
| 50 | BWAX + BASE -> SOAP + GLYC (slow hot saponification, >340 K) | BWAX.cpp |
| 51 | BWAX + ETOH -> 2xBRIN (sparingly soluble, slow) | BWAX.cpp |
| 52 | BWAX + O2 -> CO2 + WTRV (candle burning, 500 K) | BWAX.cpp |
| 53 | BWAX + FATT -> 2xGEL (balm thickening) | BWAX.cpp |
| 54 | BWAX + OIL -> GEL + OIL (wax polish) | BWAX.cpp |
| 55 | BWAX + BLEA -> BWAX + SALT (bleaching, wax kept) | BWAX.cpp |
| 56 | BWAX + HSO4 -> SOOT + SO2 (charring) | BWAX.cpp |
| 57 | LANO -> GAS + ACOH (thermal decomposition, 550 K) | LANO.cpp |
| 58 | LANO + WATR -> GEL + BRIN (ointment emulsion) | LANO.cpp |
| 59 | LANO + BASE -> SOAP + GLYC (slow saponification) | LANO.cpp |
| 60 | LANO + ETOH -> 2xBRIN (dissolves in ethanol) | LANO.cpp |
| 61 | LANO + O2 -> CO2 + WTRV (burning, 500 K) | LANO.cpp |
| 62 | LANO + FATT -> GEL + FATT (ointment blending) | LANO.cpp |
| 63 | LANO + BLEA -> BRIN + SALT (oxidation/bleaching) | LANO.cpp |
| 64 | LANO + OZON -> ACOH + O2 (slow rancidity) | LANO.cpp |
| 65 | FATT + WTRV -> GLYC + OLEA (steam fat-splitting, oleic fraction; was OIL) | FATT.cpp |
| 66 | FATT + ACID -> GLYC + PALA (acid hydrolysis, saturated fraction; was OIL) | FATT.cpp |
| 67 | FATT + PLNT -> LINO + SAWD (seed-oil pressing) | FATT.cpp |
| 68 | ETOH + SEED -> LECI + SAWD (lecithin solvent extraction) | ETOH.cpp |
| 69 | LACT + FATT -> CHOL + BRIN (milk-fat cholesterol extraction) | LACT.cpp |
| 70 | WOOL + WATR -> LANO + WOOL (lanolin scouring, wool kept) | WOOL.cpp |

8 interactions each. Formation: OLEA from FATT steam
splitting and LINO partial hydrogenation, STEA from
OLEA hydrogenation, LINO from seed-oil pressing,
PALA from FATT acid hydrolysis, LECI from ETOH+SEED,
CHOL from LACT+FATT, BWAX from PALA+ETOH wax-ester
formation, LANO from wool scouring; no orphans, none
purely seeded.

## System deepened: lipids — saturation / saponification / emulsification ladders

The chain reaches the fat phase. Saturation is
structural: LINO (2 double bonds) dries in air to a
GEL linoxyn film and rancidifies fastest (OZON
1/50), OLEA (1 double bond) is non-drying and
ozonises at 1/200, STEA/PALA (saturated) do neither
— no OZON or ambient-O2 branch at all. Hydrogenation
walks the ladder down one rung at a time
(LINO+H2 -> OLEA, OLEA+H2 -> STEA; catalyst and
excess H2 compressed, H2 parcel kept), turning
liquids into the solid candle/soap stock, mirroring
margarine manufacture. Every free fatty acid
saponifies fast with BASE (1/50, SOAP+WATR) and
forms calcium-soap GEL greases with CALC, wax esters
(BWAX/LANO) saponify only slowly/hot, and CHOL is
the unsaponifiable fraction — BASE does nothing to
it, a deliberate non-reaction. Esterification with
GLYC rebuilds FATT (tristearin/tripalmitin), ETOH
gives biodiesel OIL proxy except PALA+ETOH, whose
wax ester is BWAX. LECI and LANO are the emulsifier
pole: they gel FATT/OIL/WATR mixtures (GEL) instead
of letting fat separate, where plain fatty acids
stay immiscible with WATR. Neutral parcels, no pH
change; thermal table gained the 8 v0.25 rows.

## Dead-gate check

- Liquids OLEA/LINO/LANO transition to GAS at 620 K;
  self gates 550 K and O2 burning gates 500 K are
  below that ✓. Powders STEA/PALA/LECI/CHOL/BWAX are
  ITH; self gates 523–573 K reachable ✓.
- Formation gates vs product decomposition gates:
  FATT+WTRV >450 K makes OLEA (self gate 550 K, GAS
  at 620 K — OLEA survives formation); FATT+ACID
  >400 K makes PALA (ITH, self gate 550 K);
  FATT+PLNT, ETOH+SEED, LACT+FATT, WOOL+WATR,
  PALA+ETOH, hydrogenations ungated (partners
  boil/die low or react at ambient; ETOH boils
  351 K, WATR 373 K) ✓.
- Partner-side gates: LINO+O2 polymerisation ≤500 K
  vs burning >500 K (checked in that order, disjoint);
  BWAX+BASE >340 K with BWAX ITH; O2 burning gates
  500/550 K (O2 ITH) ✓.
- Loops: hydrogenation is one-way down the ladder
  (no dehydrogenation branch); esterification vents
  WATR and saponification spends BASE, so the
  FATT<->fatty-acid cycle consumes alkali/water
  parcels, nothing cycles free. LECI/LANO emulsify
  without consuming FATT/OIL (catalytic interface,
  compressed), but LECI/LANO themselves are consumed
  to GEL.

Deliberate non-reactions: STEA/PALA+OZON and ambient
O2 (saturated, no drying/rancidity), OLEA+O2 ambient
(non-drying), CHOL+BASE (unsaponifiable), fatty
acids+WATR (immiscible), BWAX+WATR (waterproof wax).
Proxies: SOAP for fatty-acid salts, GEL for calcium
soaps/linoxyn film/emulsions/balm, OIL for ethyl
ester biodiesel, ACOH for rancidity aldehydes/oxysterols,
BRIN for solutions, SAWD for seed meal. Compressions:
hydrogenation catalyst, cetyl alcohol as ETOH, soy as
SEED, milk solids as LACT, powder-above-mp for
STEA/PALA/BWAX, emulsifier interface stoichiometry.

## Build + headless tests (v0.25)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **619/619, exit 0, 14m29s, binary 58 MB**.
  Runtime IDs OLEA 380 … LANO 387 verified from
  `build/src/ElementNumbers.h`. `build/` removed after.
- **New-elements scene** (`run-v25-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28498 ->
  20991 (600) -> 20201 (1200); all 8 present at
  frame 1 (~2727 each). By frame 1200: OLEA 1453,
  STEA 1965, LINO 689 (drying/rancidity/saponification
  consume it fastest), PALA 1975, LECI 70 (emulsifier
  consumed to GEL), CHOL 2040, BWAX 2133, LANO 2064,
  with SOAP 1508 (saponification), GEL 2008 (calcium
  soaps/linoxyn/emulsions), BRIN 883. Screenshot
  `screenshot-v25-600.png`. Caveat: liquids/powders
  fall and rows mix.
- **Micro scene** (`run-v25-micro/`, frame 300,
  "done"): decomposition hot blocks ~1003 each —
  OLEA 580 K -> 5, STEA 600 K -> 26, LINO 580 K ->
  23, PALA 580 K -> 29, LECI 550 K -> 62, CHOL
  580 K -> 25, BWAX 580 K -> 0, LANO 580 K -> 2,
  with GAS 142, SOOT 1002, CO2 1043.
- **Formation micro scene** (`run-v25-micro2/`,
  frame 300, "done"): STEA 0 -> 64 (hydrogenation),
  LECI 0 -> 5 (solvent extraction, slow 1/500),
  CHOL 1 -> 94 (milk-fat extraction), BWAX 3 -> 23
  (wax ester), LANO 0 -> 1 (wool scouring, slow
  1/500, solid contact limited), GLYC 0 -> 120
  (FATT acid hydrolysis to PALA), SAWD 27 (seed-oil
  pressing/lecithin residue); seeded OLEA/LINO/PALA
  net-consume or hold (997/942/393) as hydrogenation
  and esterification partners also consume them, so
  their formation is masked, not absent.
