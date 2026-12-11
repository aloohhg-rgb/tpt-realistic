# REALISM — v0.17 new elements

v0.17 adds 8 new elements, appended after PEWT in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.16 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Four existing
elements change: SAND and BORX and COAL gain formation
branches, and ZIRC's two oxidation branches now yield
real ZROC instead of the old ASH proxy (product upgrade,
not counted as new reactions).

## ID table

v0.16 ended at PEWT = 315. v0.17: KAOL = **316**,
FELS = 317, PORC = 318, ZROC = 319, SICB = 320,
BNIT = 321, GRPH = 322, ZEOL = **323** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 316 | KAOL | powder | Kaolinite Al2Si2O5(OH)4. Density ~2.6 g/cm³, cp ~1.0 J/g/K, k ~0.3 W/m/K dry, dehydroxylates ~550 °C, vitrifies >1200–1400 °C. | CRC Handbook; ceramic references |
| 317 | FELS | powder | Feldspar KAlSi3O8 family. Density ~2.56 g/cm³, cp ~0.8 J/g/K, k ~2 W/m/K, melts ~1150 °C. | CRC Handbook |
| 318 | PORC | solid ceramic | Porcelain. Density ~2.4 g/cm³, cp ~0.8 J/g/K, k ~1.5 W/m/K, melts ~1600 °C. Insulator. | Ceramic references |
| 319 | ZROC | solid refractory | Zirconia ZrO2. Density 5.68 g/cm³, cp ~0.46 J/g/K, k ~2 W/m/K, melts 2715 °C. Insulator. | CRC Handbook |
| 320 | SICB | solid refractory | Silicon carbide SiC. Density ~3.21 g/cm³, cp ~0.69 J/g/K, k ~120 W/m/K, decomposes ~2700 °C (ITH). | CRC Handbook |
| 321 | BNIT | solid ceramic | Boron nitride BN. Density ~2.1 g/cm³, cp ~0.8 J/g/K, k ~30 W/m/K approx. (anisotropic), sublimes ~2970 °C (ITH). | CRC Handbook |
| 322 | GRPH | solid conductor | Graphite. Density ~2.26 g/cm³, cp ~0.71 J/g/K, k ~100 W/m/K in-plane approx., sublimes ~3650 °C (ITH), conducts. | CRC Handbook |
| 323 | ZEOL | powder | Zeolite, microporous aluminosilicate. Framework density ~2.0 g/cm³, cp ~0.9 J/g/K approx., k ~0.3 W/m/K, dehydrates/collapses hot. | Zeolite references |

## Reactions (59 new: 56 in the new elements + 3 integration)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | KAOL (self) >1400K | PORC+WTRV spawn (firing) | KAOL.cpp | 1/50 |
| 2 | KAOL+FELS >1200K | 2xPORC (fluxed firing) | KAOL.cpp | 1/50 |
| 3 | KAOL+BASE >350K | ZEOL+WATR (hydrothermal) | KAOL.cpp | 1/100 |
| 4 | KAOL+ACID | SALT+ASH (acid activation) | KAOL.cpp | 1/200 |
| 5 | KAOL+HFAC | 2xSALT (HF silicate attack) | KAOL.cpp | 1/50 |
| 6 | KAOL+CAO >900K | CNCR+ASH (pozzolanic cement) | KAOL.cpp | 1/100 |
| 7 | KAOL+CALC >1100K | CNCR+CO2 (cement raw meal) | KAOL.cpp | 1/100 |
| 8 | FELS (self) >1400K | MGLS (flux melting) | FELS.cpp | 1/100 |
| 9 | FELS+CO2 | KAOL+SALT (carbonic weathering) | FELS.cpp | 1/500 |
| 10 | FELS+ACID | KAOL+SALT (acid weathering) | FELS.cpp | 1/500 |
| 11 | FELS+HFAC | SALT+ASH (HF etching) | FELS.cpp | 1/50 |
| 12 | FELS+SAND >1400K | 2xMGLS (eutectic flux melt) | FELS.cpp | 1/50 |
| 13 | FELS+SODC >1300K | MGLS+CO2 (glass batch) | FELS.cpp | 1/100 |
| 14 | FELS+BASE | ZEOL+WATR (alkali activation) | FELS.cpp | 1/200 |
| 15 | PORC+HFAC | SALT+ASH | PORC.cpp | 1/50 |
| 16 | PORC+FLUO | 2xSALT | PORC.cpp | 1/20 |
| 17 | PORC+BASE >600K | ASH+SALT (hot alkali) | PORC.cpp | 1/200 |
| 18 | PORC+HSO4 >500K | ASH+SO2 (hot acid, very slow) | PORC.cpp | 1/500 |
| 19 | PORC+WATR >800K | BGLA+WTRV (thermal shock) | PORC.cpp | 1/20 |
| 20 | PORC+CAO >1300K | CNCR+ASH (lime slag) | PORC.cpp | 1/100 |
| 21 | PORC+CHLO >1000K | SALT+ASH (hot chlorination) | PORC.cpp | 1/200 |
| 22 | ZROC+HFAC | SALT+WATR | ZROC.cpp | 1/50 |
| 23 | ZROC+HSO4 >600K | SALT+SO2 | ZROC.cpp | 1/100 |
| 24 | ZROC+CAO >1400K | ZROC+ASH (calcia stabilisation) | ZROC.cpp | 1/100 |
| 25 | ZROC+GRPH/COAL >1800K | ZIRC+CMON (carbothermal) | ZROC.cpp | 1/100 |
| 26 | ZROC+CHLO >900K | SALT+O2 (chlorination) | ZROC.cpp | 1/100 |
| 27 | ZROC+BASE >700K | ASH+SALT (alkali fusion) | ZROC.cpp | 1/200 |
| 28 | ZROC+ALUM/LAVA(ALUM) >1800K | ZIRC+ALOX (aluminothermic) | ZROC.cpp | 1/100 |
| 29 | SICB+O2 >1200K | SAND+CO2 (passive oxidation) | SICB.cpp | 1/100 |
| 30 | SICB+WTRV >1200K | SAND+H2 (steam oxidation) | SICB.cpp | 1/100 |
| 31 | SICB+FLUO | SALT+ASH | SICB.cpp | 1/20 |
| 32 | SICB+CHLO >900K | SALT+GRPH (chlorination carbon) | SICB.cpp | 1/50 |
| 33 | SICB+BASE >600K | SALT+ASH (molten alkali) | SICB.cpp | 1/100 |
| 34 | SICB+HSO4 >600K | SAND+SO2 (hot acid) | SICB.cpp | 1/200 |
| 35 | SICB+CAO >1300K | CNCR+CMON (lime slag) | SICB.cpp | 1/100 |
| 36 | BNIT+O2 >1100K | BORX+NO2 (hot oxidation, N2 proxy) | BNIT.cpp | 1/100 |
| 37 | BNIT+WTRV >900K | BORC+AMMO (steam hydrolysis) | BNIT.cpp | 1/50 |
| 38 | BNIT+WATR | BORC+AMMO (cold hydrolysis) | BNIT.cpp | 1/1000 |
| 39 | BNIT+BASE >600K | BORX+SALT (alkali attack) | BNIT.cpp | 1/100 |
| 40 | BNIT+FLUO | SALT+ASH | BNIT.cpp | 1/20 |
| 41 | BNIT+HSO4 >500K | BORC+SO2 (hot acid) | BNIT.cpp | 1/200 |
| 42 | BNIT+ALUM/LAVA(ALUM) >1500K | ALOX+ASH (Al reduction) | BNIT.cpp | 1/100 |
| 43 | GRPH+O2 >900K | 2xCO2 (combustion) | GRPH.cpp | 1/50 |
| 44 | GRPH+WTRV >1100K | CMON+H2 (water-gas) | GRPH.cpp | 1/50 |
| 45 | GRPH+HSO4 >400K | ASH+SO2 (intercalation oxidation) | GRPH.cpp | 1/200 |
| 46 | GRPH+FLUO | SALT+ASH | GRPH.cpp | 1/20 |
| 47 | GRPH+HEMA >1000K | IRON+CO2 (carbothermal reduction) | GRPH.cpp | 1/50 |
| 48 | GRPH+CUOX >900K | COPR+CO2 (reduction) | GRPH.cpp | 1/50 |
| 49 | GRPH+KCLO >700K | SALT+CO2 (oxidiser burn) | GRPH.cpp | 1/20 |
| 50 | ZEOL (self) >900K | ASH+WTRV spawn (dehydration collapse) | ZEOL.cpp | 1/100 |
| 51 | ZEOL+AMMO | SALT+WATR (ammonium exchange) | ZEOL.cpp | 1/50 |
| 52 | ZEOL+BRIN | SALT+WATR (water softening) | ZEOL.cpp | 1/100 |
| 53 | ZEOL+ACID | ASH+SALT (dealumination) | ZEOL.cpp | 1/50 |
| 54 | ZEOL+HFAC | SALT+ASH | ZEOL.cpp | 1/20 |
| 55 | ZEOL+H2S | SOOT+WATR (desulfurisation) | ZEOL.cpp | 1/50 |
| 56 | ZEOL+CHLO | SALT+ASH (chlorine uptake) | ZEOL.cpp | 1/100 |
| 57 | SAND+GRPH >1800K | SICB+CMON (Acheson process) | SAND.cpp | 1/50 |
| 58 | BORX+AMMO >850K | BNIT+WATR (BN synthesis) | BORX.cpp | 1/50 |
| 59 | COAL (self) >1600K | GRPH (graphitisation) | COAL.cpp | 1/100 |

Plus 2 product upgrades in ZIRC.cpp (not counted):
ZIRC+O2 >800K now ZROC+ASH and ZIRC+WTRV >900K now
ZROC+H2, replacing the ASH proxy for ZrO2. Every new
element has 7 interactions plus a formation route
(KAOL from FELS weathering, FELS seeded mineral, PORC
from KAOL firing, ZROC from ZIRC oxidation, SICB from
SAND+GRPH, BNIT from BORX+AMMO, GRPH from COAL
graphitisation / SICB chlorination, ZEOL from
KAOL/FELS+BASE); no orphans.

## System deepened: ceramics, refractories, weathering

The materials chain now runs ore -> oxide -> metal ->
alloy -> ceramic/refractory. Firing is physical: KAOL
vitrifies to PORC at 1400 K, but FELS flux drops that
to 1200 K and itself melts to MGLS / fluxes SAND and
SODC glass batches — flux identity matters, as in a
real kiln. The reverse geological arrow also exists:
FELS weathers to KAOL in CO2/ACID at 1/500 (where clay
comes from), and KAOL/FELS + BASE hydrothermally
becomes ZEOL, whose ion exchange then softens BRIN
to WATR and strips AMMO/H2S — adsorption as a
consumable, spent zeolite leaving as SALT/ASH.
Refractory identity separates in one environment:
PORC/ZROC/SICB/BNIT all ignore cold ACID/BRIN/WATR
and yield only to their specific attackers (HF for
silicates and zirconia, steam hydrolysis for BN,
oxidation to a SAND scale for SiC, hot alkali/slag
for all), while GRPH is the conducting exception that
burns and reduces oxides hot yet ignores cold acid
and alkali. Thermal shock (hot PORC + WATR -> BGLA)
is a failure mode no metal here has. Ceramics are
neutral parcels, so no `DefaultPH` change; thermal
table gained the 8 v0.17 rows. Reaction-site
arithmetic only, no per-frame cost beyond neighbour
scans (COAL gains one temperature check before its
existing pyrolysis check).

## Dead-gate check

- Powders KAOL/FELS/ZEOL are ITH; solids SICB/BNIT/
  GRPH are ITH (decompose/sublime, no melt), so all
  their hot gates are reachable ✓.
- PORC gates 500–1300 K < 1873 K melt; ZROC gates
  600–1800 K < 2988 K melt ✓.
- Formation gates below the scanning element's melt:
  SAND 1800 < 1973 K, BORX 850 < 1016 K (and below
  its 950 K vitrification check, so BN synthesis is
  not pre-empted), ZIRC oxidation 800/900 < 2128 K,
  COAL ITH ✓. Molten partners accepted where the
  gate is above their melt: ALUM (933 K) at
  1500/1800 K as LAVA(ctype) ✓.
- BNIT+WATR cold hydrolysis 1/1000 vs steam 1/50:
  both reachable, rate contrast intended ✓.

Deliberate non-reactions: KAOL + WATR/BRIN (plastic,
not dissolved); FELS + WATR/BRIN alone (weathering
needs CO2/acid); PORC/ZROC/SICB/BNIT + cold ACID
(SICB also HNO3), BRIN, O2 below their oxidation
gates; GRPH + cold ACID/BASE/BRIN; ZEOL + BASE
(alkali-stable, synthesised in alkali) and WATR
(pore filling is reversible). Proxies: SALT for
soluble fluorides/chlorides/exchanged zeolite, ASH
for collapsed framework/slag residue, NO2 for the N2
from BN oxidation, CNCR for calcium silicate slag/
cement, BGLA for thermal-shock-cracked porcelain.

Loop note: FELS -> KAOL -> PORC/ZEOL, SICB -> GRPH ->
SICB (needs SAND >1800 K), ZIRC <-> ZROC (reduction
>1800 K, re-oxidation >800 K) and BNIT -> BORX ->
BNIT (needs AMMO >850 K) all cost heat or reagents;
nothing cycles for free.

## Build + headless tests (v0.17)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt`, `ninja -C build -j1 powder`:
  **556/556, exit 0, 12m25s, binary 54 MB**. The
  `-Dstatic=prebuilt` addition (and a locally built
  Lua 5.2 pkg-config entry) was necessary this round
  because the VM lacked the system lua5.2/libcurl
  development packages the plain command needs; the
  prebuilt tpt-libs bundle supplies them statically,
  which also explains the larger binary (15 MB ->
  54 MB). Runtime IDs from
  `build/src/ElementNumbers.h`: KAOL 316, FELS 317,
  PORC 318, ZROC 319, SICB 320, BNIT 321, GRPH 322,
  ZEOL 323.
- **New-elements scene** (`run-v17-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28496 ->
  22097 (600) -> 21927 (1200); all 8 present at
  frame 1 (2722-2940 each); by 1200 SALT 1280, ASH
  203, BGLA 201 (thermal shock), CMON 87, ZIRC 17
  (ZROC reduction), PORC net 2722 -> 2923 (KAOL
  firing outpaces PORC attack), ZEOL 2726 -> 833
  (exchange/collapse). Screenshot
  `screenshot-v17-600.png`. Caveats: BORC 0 at every
  snapshot (BNIT hydrolysis product dissolves/reacts
  onward; BORX 13 shows BNIT oxidation instead),
  MGLS only 1 (flux melt flows away as LAVA(MGLS)
  / cools to glass; FELS+SAND eutectic contact-
  limited here), CNCR 8 (slag/cement contact-
  limited in this layout).
- **Micro scene** (`run-v17-micro/`, Xvfb, frame
  300, "done"): formation — KAOL 2049 -> 1207 with
  PORC 683 -> 1199 (firing + fluxed firing), ZROC
  0 -> 24 (ZIRC oxidation, real product), BNIT
  0 -> 30 (BORX+AMMO), GRPH 208 -> 544 (COAL
  graphitisation + SICB chlorination), BGLA 0 -> 49
  (PORC thermal shock), ZEOL 1366 -> 489 (collapse
  + brine softening, SALT 0 -> 156), CMON 0 -> 22
  (Acheson SAND+GRPH competing with SICB
  chlorination, SICB net 683 -> 666).
- **Efficiency:** 8 neighbour-scan updates, one
  extra branch each in SAND/BORX scans, one
  temperature check in COAL, thermal rows read once
  at cache build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.
