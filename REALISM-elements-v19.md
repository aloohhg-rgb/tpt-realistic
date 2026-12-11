# REALISM — v0.19 new elements

v0.19 adds 8 new elements, appended after PETE in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.18 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Three
existing elements gain formation branches: SAWD,
GLUC, OIL (1 each).

## ID table

v0.18 ended at PETE = 331. v0.19: CELL = **332**,
PAPR = 333, COTT = 334, WOOL = 335, SILK = 336,
LETH = 337, STAR = 338, FATT = **339** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 332 | CELL | powder (pulp) | Cellulose (C6H10O5)n. Fibre density ~1.5 g/cm³, cp ~1.3 J/g/K, k ~0.1 W/m/K, decomposes ~300–350 °C, no melt. | Polymer references; CRC Handbook |
| 333 | PAPR | solid sheet | Paper. Density ~0.8 g/cm³, cp ~1.4 J/g/K, k ~0.05 W/m/K, ignites ~233 °C. | Paper references |
| 334 | COTT | solid fibre | Cotton, ~90% cellulose. Fibre density ~1.54 g/cm³, cp ~1.3 J/g/K, decomposes ~300 °C. | Textile references |
| 335 | WOOL | solid fibre | Wool keratin (sulfur-rich). Fibre density ~1.3 g/cm³, cp ~1.36 J/g/K, flame-resistant, smoulders. | Textile references |
| 336 | SILK | solid fibre | Silk fibroin. Fibre density ~1.34 g/cm³, cp ~1.38 J/g/K, decomposes ~300 °C. | Textile references |
| 337 | LETH | solid | Leather, tanned collagen. Density ~0.9 g/cm³, cp ~1.5 J/g/K, k ~0.15 W/m/K, chars >~300 °C. | Materials references |
| 338 | STAR | powder | Starch (C6H10O5)n. Density ~1.5 g/cm³, cp ~1.2 J/g/K, gelatinises in water ~60–70 °C. | Food-science references; CRC |
| 339 | FATT | liquid | Fat/oil triglycerides. Density ~0.91 g/cm³, cp ~2.0 J/g/K, k ~0.17 W/m/K, smoke point ~200–230 °C, decomposes ~350 °C. | Food-science references; CRC |

CELL/STAR are ITH powders and PAPR/COTT/WOOL/SILK/
LETH ITH solids (natural polymers decompose rather
than melt, so decomposition gates are reachable);
FATT is a liquid with a 620 K decomposition
transition to GAS, so its 500–550 K gates are
reachable. Deliberate limit, as v0.18.

## Reactions (60 new: 57 in the new elements + 3 integration)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | CELL (self) >600K | OIL+CO2 spawn (pyrolysis) | CELL.cpp | 1/50 |
| 2 | CELL+O2 >550K | CO2+WTRV (burning) | CELL.cpp | 1/50 |
| 3 | CELL+ACID >350K | GLUC+WATR (acid hydrolysis) | CELL.cpp | 1/100 |
| 4 | CELL+HSO4 | SOOT+SO2 (acid charring) | CELL.cpp | 1/50 |
| 5 | CELL+BASE >400K | SALT+GLUC (alkaline degradation) | CELL.cpp | 1/500 |
| 6 | CELL+BLEA | PAPR+WATR (bleached pulp to paper) | CELL.cpp | 1/100 |
| 7 | CELL+OZON | ASH+O2 (oxidative ageing) | CELL.cpp | 1/200 |
| 8 | CELL+PERM | ASH+SALT (permanganate oxidation) | CELL.cpp | 1/200 |
| 9 | PAPR (self) >500K | SOOT+CO2 spawn (pyrolysis) | PAPR.cpp | 1/50 |
| 10 | PAPR+O2 >500K | CO2+ASH (burning) | PAPR.cpp | 1/50 |
| 11 | PAPR+WATR | CELL+WATR (soaking to pulp) | PAPR.cpp | 1/100 |
| 12 | PAPR+ACID | GLUC+WATR (acid hydrolysis) | PAPR.cpp | 1/50 |
| 13 | PAPR+HSO4 | SOOT+SO2 (acid charring) | PAPR.cpp | 1/50 |
| 14 | PAPR+BASE | CELL+SALT (alkaline repulping) | PAPR.cpp | 1/200 |
| 15 | PAPR+OZON | ASH+O2 (yellowing) | PAPR.cpp | 1/500 |
| 16 | COTT (self) >600K | SOOT+WTRV spawn (pyrolysis) | COTT.cpp | 1/50 |
| 17 | COTT+O2 >550K | CO2+WTRV (burning) | COTT.cpp | 1/50 |
| 18 | COTT+ACID | GLUC+WATR (acid tendering) | COTT.cpp | 1/50 |
| 19 | COTT+HNO3 >400K | SOOT+NO2 (oxidising acid) | COTT.cpp | 1/200 |
| 20 | COTT+BLEA | CELL+WATR (over-bleaching) | COTT.cpp | 1/100 |
| 21 | COTT+CHLO | CELL+ACID (chlorine damage) | COTT.cpp | 1/200 |
| 22 | COTT+PERM | ASH+SALT (permanganate oxidation) | COTT.cpp | 1/100 |
| 23 | WOOL (self) >550K | SOOT+AMMO spawn (protein pyrolysis) | WOOL.cpp | 1/50 |
| 24 | WOOL+O2 >600K | CO2+SO2 (burning, keratin sulfur) | WOOL.cpp | 1/50 |
| 25 | WOOL+BASE | SALT+WATR (alkaline dissolution) | WOOL.cpp | 1/50 |
| 26 | WOOL+BLEA | ASH+SALT (bleach destroys wool) | WOOL.cpp | 1/20 |
| 27 | WOOL+CHLO | ASH+ACID (chlorination damage) | WOOL.cpp | 1/50 |
| 28 | WOOL+HSO4 >400K | SOOT+SO2 (acid charring) | WOOL.cpp | 1/200 |
| 29 | WOOL+WTRV >400K | OIL+AMMO (steam hydrolysis) | WOOL.cpp | 1/200 |
| 30 | SILK (self) >550K | SOOT+AMMO spawn (protein pyrolysis) | SILK.cpp | 1/50 |
| 31 | SILK+O2 >600K | CO2+NO2 (burning) | SILK.cpp | 1/50 |
| 32 | SILK+BASE >350K | SALT+WATR (alkaline dissolution) | SILK.cpp | 1/200 |
| 33 | SILK+ACID | SALT+WATR (acid hydrolysis) | SILK.cpp | 1/200 |
| 34 | SILK+BLEA | ASH+SALT (bleach damage) | SILK.cpp | 1/50 |
| 35 | SILK+OZON | ASH+O2 (yellowing) | SILK.cpp | 1/200 |
| 36 | SILK+PERM | ASH+SALT (permanganate oxidation) | SILK.cpp | 1/100 |
| 37 | LETH (self) >600K | SOOT+AMMO spawn (protein pyrolysis) | LETH.cpp | 1/50 |
| 38 | LETH+O2 >600K | CO2+NO2 (burning) | LETH.cpp | 1/50 |
| 39 | LETH+ACID | SALT+WATR (acid red rot) | LETH.cpp | 1/200 |
| 40 | LETH+BASE >400K | SALT+WATR (alkaline hydrolysis) | LETH.cpp | 1/200 |
| 41 | LETH+WATR | ASH+WATR (wet rot) | LETH.cpp | 1/500 |
| 42 | LETH+BLEA | ASH+SALT (bleach damage) | LETH.cpp | 1/100 |
| 43 | LETH+OZON | ASH+O2 (ozone cracking) | LETH.cpp | 1/500 |
| 44 | STAR (self) >550K | SOOT+WTRV spawn (charring) | STAR.cpp | 1/50 |
| 45 | STAR+WATR >340K | PSTE+WATR (gelatinisation) | STAR.cpp | 1/50 |
| 46 | STAR+ACID | GLUC+WATR (acid hydrolysis) | STAR.cpp | 1/50 |
| 47 | STAR+BASE | PSTE+SALT (alkaline gelatinisation) | STAR.cpp | 1/100 |
| 48 | STAR+BLEA | GLUC+SALT (oxidised starch) | STAR.cpp | 1/200 |
| 49 | STAR+HSO4 | SOOT+SO2 (acid charring) | STAR.cpp | 1/50 |
| 50 | STAR+O2 >500K | CO2+WTRV (burning) | STAR.cpp | 1/50 |
| 51 | FATT (self) >550K | GAS+ACOH spawn (thermal decomposition) | FATT.cpp | 1/100 |
| 52 | FATT+BASE >320K | SOAP+GLYC (saponification) | FATT.cpp | 1/50 |
| 53 | FATT+WTRV >450K | GLYC+OIL (steam fat-splitting) | FATT.cpp | 1/100 |
| 54 | FATT+ACID >400K | GLYC+OIL (acid hydrolysis) | FATT.cpp | 1/200 |
| 55 | FATT+O2 >500K | CO2+WTRV (grease fire) | FATT.cpp | 1/50 |
| 56 | FATT+OZON | ACOH+O2 (rancidity) | FATT.cpp | 1/200 |
| 57 | FATT+ETOH | OIL+GLYC (biodiesel transesterification) | FATT.cpp | 1/200 |
| 58 | SAWD+BASE >400K | CELL+SALT (kraft pulping) | SAWD.cpp | 1/100 |
| 59 | GLUC+PLNT | STAR+PLNT (starch storage, PLNT kept) | GLUC.cpp | 1/200 |
| 60 | OIL+GLYC | FATT+WATR (esterification) | OIL.cpp | 1/200 |

CELL has 8 interactions, the other seven 7 each.
Formation: CELL from SAWD+BASE (kraft pulping),
PAPR from CELL+BLEA, STAR from GLUC+PLNT, FATT
from OIL+GLYC; COTT/WOOL/SILK/LETH are seeded
(grown/spun/tanned — RUBR/FELS precedent); no
orphans.

## System deepened: natural polymers, fibre identity, saponification

The materials chain now runs past synthetic
polymers (v0.18) to the natural polymers they
imitate, and fibre identity separates in shared
environments exactly as polymer identity did.
The classic textile identification tests are the
rate table: in BASE, WOOL dissolves at 1/50,
SILK slower at 1/200 above 350 K, COTT not at
all (mercerisation); in ACID the order inverts —
COTT tenders at 1/50, SILK hydrolyses at 1/200,
WOOL resists (acid dyeing); BLEA destroys WOOL
fastest (1/20, chlorine bleach) while merely
over-bleaching COTT back to CELL pulp. Protein
identity shows in fire and pyrolysis: WOOL burns
to SO2 (keratin cystine sulfur, burnt-hair smell),
SILK/LETH to NO2, and all three proteins pyrolyse
venting AMMO where the cellulose family vents
WTRV/CO2. The cellulose chain closes a materials
loop: SAWD kraft-pulps to CELL, bleached CELL
presses to PAPR, PAPR soaks back to CELL (but
re-sheeting spends BLEA, so nothing cycles free),
and CELL/PAPR/COTT/STAR all hydrolyse to GLUC —
while STAR, the storage polymer, refuses YEST
(raw starch needs amylase; GLUC ferments, STAR
does not) and gelatinises to PSTE in hot water
or cold alkali. FATT's ester links mirror PETE's:
alkali saponifies to SOAP+GLYC, steam splits to
GLYC+OIL, ethanol transesterifies to biodiesel
(OIL+GLYC), and ozone makes it rancid (ACOH
proxy) — the same hydrolysis chemistry as v0.18
at kitchen temperature. Neutral parcels, so no
`DefaultPH` change; thermal table gained the 8
v0.19 rows. Reaction-site arithmetic only, no
per-frame cost beyond neighbour scans (OIL gains
one scan loop, SAWD gains an update).

## Dead-gate check

- CELL/STAR ITH powders, PAPR/COTT/WOOL/SILK/LETH
  ITH solids: every hot gate (320–600 K) reachable ✓.
- FATT liquid, 620 K GAS transition: self gate
  550 K and O2 gate 500 K below it ✓; FATT+ETOH
  ungated (ETOH boils 351 K — a hot gate would be
  dead, PETE+MTOH precedent) ✓.
- Partner-side gates: STAR+WATR 340 K < WATR boil
  373 K ✓; BLEA branches ungated (BLEA boils
  373 K) ✓; steam hydrolysis uses WTRV above
  400/450 K ✓; ACID/BASE/HSO4/HNO3/O2/OZON/CHLO/
  PERM partners are ITH ✓; GLUC+PLNT ungated
  (PLNT burns at 573 K) ✓; OIL+GLYC ungated (OIL
  boils 333 K) ✓; SAWD+BASE 400 K, both ITH ✓.
- OIL products at 450–600 K (CELL pyrolysis, WOOL
  steam hydrolysis, FATT splitting) flash to GAS
  onward — documented in FATT.cpp, PETE precedent.

Deliberate non-reactions: COTT+BASE/WATR (alkali-
proof, absorbs); WOOL+cold ACID/WATR; SILK+WATR/
cold BASE; LETH+BRIN (salt-curing preserves);
STAR+YEST/cold WATR; FATT+WATR/BRIN/cold ACID;
CELL+cold WATR/BASE; PAPR+BRIN/solvents.
Nitration of COTT to nitrocellulose is
deliberately not modelled (GLYC-nitration
precedent); hot HNO3 only degrades it.
Proxies: OIL for levoglucosan/fatty acids/
biodiesel, ACOH for acrolein/rancid aldehydes,
SALT for spent pulping liquor/protein salts,
ASH for bleach/rot residue, PSTE for starch paste.

Loop note: PAPR<->CELL spends BLEA each cycle;
FATT<->OIL+GLYC spends ETOH or vents WATR;
STAR->GLUC->STAR needs living PLNT. Nothing
cycles free.

## Build + headless tests (v0.19)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt` (v0.17 workaround reused:
  `PATH`/`PYTHONPATH` to the user site-packages for
  meson/ninja, `PKG_CONFIG_PATH=/tmp/luapc` — the
  Lua 5.2 pkg-config entry had been cleared from
  /tmp and was recreated pointing at the tpt-libs
  prebuilt bundle; the VM still lacks system
  lua5.2/libcurl dev packages), `ninja -C build -j1
  powder`: **572/572, exit 0, 13m41s, binary
  54 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: CELL 332, PAPR 333,
  COTT 334, WOOL 335, SILK 336, LETH 337, STAR 338,
  FATT 339.
- **New-elements scene** (`run-v19-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28489 ->
  22427 (300) -> 16200 (600) -> 12650 (1200); all 8
  present at frame 1 (2723-2735 each). Caveat: hot
  O2 rows ignite through the generic Flammable
  path and fire spreads (FIRE 1368 at frame 300),
  so CELL/STAR/FATT fall fastest; the survival
  ordering is itself the result: LETH 2729 -> 1178
  and SILK 2725 -> 1138 persist (slow rot/alkali),
  PAPR 2727 -> 27 (soaking + acid + fire), SOAP
  0 -> 558 with GLYC 0 -> 346 (saponification),
  PSTE 0 -> 90 (gelatinisation), SALT 975, SOOT
  279. Screenshot `screenshot-v19-600.png`.
- **Micro scene** (`run-v19-micro/`, Xvfb, frame
  300, "done"): PAPR net 684 -> 704 (CELL+BLEA
  formation outpaces soaking), SAWD 682 -> 457
  (kraft pulping; CELL net falls 682 -> 166 as
  bleaching consumes it), STAR 1366 -> 218 with
  PSTE 0 -> 93 (gelatinisation; GLUC+PLNT
  formation partly offsets), SOAP 0 -> 14
  (saponification, contact-limited), FATT
  677 -> 519, COTT 1364 -> 1201 vs WOOL
  1364 -> 1172 across the BASE/ACID contrast rows,
  SALT 0 -> 392. Caveat: total grows 10682 ->
  15292 because PLNT grows in the GLUC block.
- **Efficiency:** 8 neighbour-scan updates, one
  new scan in OIL, a new update in SAWD, one
  branch in GLUC, thermal rows read once at cache
  build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.
