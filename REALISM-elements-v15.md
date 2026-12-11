# REALISM — v0.15 new elements

v0.15 adds 8 new elements, appended after CERI in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.14 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. One
existing element changes: SAND can now be reduced to
silicon (carbothermal and magnesiothermic), joining
the ore chains below.

## ID table

v0.14 ended at CERI = 299. v0.15: BAUX = **300**,
HEMA = 301, MAGT = 302, SPHA = 303, CASS = 304,
MALA = 305, CHAL = 306, RUTI = **307** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 300 | BAUX | powder | Bauxite, hydrated alumina ore. Density ~2.5 g/cm³, cp ~1.0 J/g/K ~, calcines >~700 K. Aluminium ore; Bayer process. | CRC Handbook; NIST Chemistry WebBook; USGS |
| 301 | HEMA | powder | Hematite, Fe₂O₃. Density ~5.26 g/cm³, cp ~0.65 J/g/K, decomposes ~1565 °C. Principal iron ore; thermite. | CRC Handbook; NIST Chemistry WebBook |
| 302 | MAGT | powder | Magnetite, Fe₃O₄. Density ~5.17 g/cm³, cp ~0.67 J/g/K, mp ~1597 °C, ferrimagnetic (recorded, not simulated). | CRC Handbook; NIST Chemistry WebBook |
| 303 | SPHA | powder | Sphalerite, ZnS. Density ~4.09 g/cm³, cp ~0.47 J/g/K ~. Principal zinc ore; roasts to ZnO + SO₂. | CRC Handbook; NIST Chemistry WebBook |
| 304 | CASS | powder | Cassiterite, SnO₂. Density ~6.95 g/cm³, cp ~0.35 J/g/K, mp 1630 °C. Tin ore; resists cold acid. | CRC Handbook; NIST Chemistry WebBook |
| 305 | MALA | powder | Malachite, Cu₂(CO₃)(OH)₂. Density ~4.0 g/cm³, cp ~0.8 J/g/K ~, decomposes from ~220 °C. Green copper carbonate ore. | CRC Handbook; NIST Chemistry WebBook |
| 306 | CHAL | powder | Chalcopyrite, CuFeS₂. Density ~4.19 g/cm³, cp ~0.53 J/g/K ~. Main copper ore; needs oxidative leaching. | CRC Handbook; NIST Chemistry WebBook |
| 307 | RUTI | powder | Rutile, TiO₂. Density ~4.23 g/cm³, cp ~0.69 J/g/K, mp 1843 °C. Titanium ore; famously inert oxide. | CRC Handbook; NIST Chemistry WebBook |

## Reactions (58 new: 56 in the new elements + 2 SAND integration)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | BAUX thermal >800K | ALOX+WTRV spawned (calcination) | BAUX.cpp | 1/100 |
| 2 | BAUX+BASE | ALOX+WATR (Bayer refining) | BAUX.cpp | 1/50 |
| 3 | BAUX+KOH | ALOX+WATR (alkali refining) | BAUX.cpp | 1/50 |
| 4 | BAUX+ACID | SALT+WATR (acid leaching) | BAUX.cpp | 1/50 |
| 5 | BAUX+HSO4 | SALT+WATR (acid leaching) | BAUX.cpp | 1/20 |
| 6 | BAUX+HFAC | SALT+WATR (fluoroaluminate) | BAUX.cpp | 1/20 |
| 7 | BAUX+CAO >900K | 2xCNCR (lime sintering) | BAUX.cpp | 1/100 |
| 8 | HEMA+CMON >700K | MIRON+CO2 (blast furnace) | HEMA.cpp | 1/20 |
| 9 | HEMA+COAL >900K | MIRON+CO2 (carbothermal) | HEMA.cpp | 1/50 |
| 10 | HEMA+ALUM/LAVA(ALUM) >900K | MIRON+ASH thermite, +80K | HEMA.cpp | 1/20 |
| 11 | HEMA+H2 >600K | MIRON+WTRV (hydrogen reduction) | HEMA.cpp | 1/50 |
| 12 | HEMA+ACID | SALT+WATR (slow dissolution) | HEMA.cpp | 1/100 |
| 13 | HEMA+HSO4 | SALT+WATR (dissolution) | HEMA.cpp | 1/50 |
| 14 | HEMA+H2S | FESU+WTRV (sulfidation) | HEMA.cpp | 1/100 |
| 15 | MAGT+O2 >800K | HEMA+O2 (oxidation to hematite) | MAGT.cpp | 1/50 |
| 16 | MAGT+CMON >700K | MIRON+CO2 (blast furnace) | MAGT.cpp | 1/20 |
| 17 | MAGT+COAL >900K | MIRON+CO2 (carbothermal) | MAGT.cpp | 1/50 |
| 18 | MAGT+ALUM/LAVA(ALUM) >900K | MIRON+ASH thermite, +80K | MAGT.cpp | 1/20 |
| 19 | MAGT+H2 >600K | MIRON+WTRV (hydrogen reduction) | MAGT.cpp | 1/50 |
| 20 | MAGT+ACID | SALT+WATR (slow dissolution) | MAGT.cpp | 1/100 |
| 21 | MAGT+HSO4 | SALT+WATR (dissolution) | MAGT.cpp | 1/50 |
| 22 | SPHA+O2 >800K | ZNOX+SO2 (roasting) | SPHA.cpp | 1/20 |
| 23 | SPHA+CAO >900K | ZNOX+ASH (lime roasting, CaS proxy) | SPHA.cpp | 1/100 |
| 24 | SPHA+ACID | SALT+H2S (slow, passivating) | SPHA.cpp | 1/100 |
| 25 | SPHA+HNO3 | SALT+SULF (oxidative leaching) | SPHA.cpp | 1/50 |
| 26 | SPHA+HPOX | SALT+WATR (sulfate leaching) | SPHA.cpp | 1/50 |
| 27 | SPHA+BLEA | 2xSALT (oxidative leaching) | SPHA.cpp | 1/50 |
| 28 | SPHA+FLUO | SALT+SO2 | SPHA.cpp | 1/20 |
| 29 | CASS+COAL >900K | TIN+CO2 (smelting) | CASS.cpp | 1/20 |
| 30 | CASS+CMON >800K | TIN+CO2 (reduction) | CASS.cpp | 1/50 |
| 31 | CASS+H2 >600K | TIN+WTRV (hydrogen reduction) | CASS.cpp | 1/50 |
| 32 | CASS+ALUM/LAVA(ALUM) >900K | TIN+ASH aluminothermic, +60K | CASS.cpp | 1/50 |
| 33 | CASS+BASE | SALT+WATR (stannate fusion) | CASS.cpp | 1/100 |
| 34 | CASS+HFAC | SALT+WATR (fluorostannate) | CASS.cpp | 1/50 |
| 35 | CASS+HSO4 >450K | SALT+WATR (hot acid only) | CASS.cpp | 1/200 |
| 36 | MALA thermal >523K | CUOX+CO2 spawned (calcination) | MALA.cpp | 1/50 |
| 37 | MALA+HSO4 | CUSO+CO2 (heap leaching) | MALA.cpp | 1/10 |
| 38 | MALA+ACID | CUSO+CO2 (effervescence) | MALA.cpp | 1/10 |
| 39 | MALA+HNO3 | SALT+CO2 (copper nitrate) | MALA.cpp | 1/20 |
| 40 | MALA+AMMO | SALT+WATR (ammine complex) | MALA.cpp | 1/50 |
| 41 | MALA+COAL >800K | COPR+CO2 (direct smelting) | MALA.cpp | 1/50 |
| 42 | MALA+H2S | SOOT+CO2 (black sulfide tarnish) | MALA.cpp | 1/50 |
| 43 | CHAL+O2 >800K | CUOX+SO2 (roasting) | CHAL.cpp | 1/20 |
| 44 | CHAL+HNO3 | CUSO+SULF (oxidative leaching) | CHAL.cpp | 1/50 |
| 45 | CHAL+BLEA | CUSO+SALT (oxidative leaching) | CHAL.cpp | 1/50 |
| 46 | CHAL+HPOX | CUSO+ACID (acid mine drainage) | CHAL.cpp | 1/100 |
| 47 | CHAL+FLUO | SALT+SO2 | CHAL.cpp | 1/20 |
| 48 | CHAL+CHLO >500K | SALT+SULF (chlorination leaching) | CHAL.cpp | 1/100 |
| 49 | CHAL+HSO4 >450K | CUSO+SO2 (hot acid leaching) | CHAL.cpp | 1/100 |
| 50 | RUTI+MAGN/LAVA(MAGN) >1000K | TITN+MGOX magnesiothermic, +60K | RUTI.cpp | 1/50 |
| 51 | RUTI+ALUM/LAVA(ALUM) >1000K | TITN+ASH aluminothermic, +60K | RUTI.cpp | 1/100 |
| 52 | RUTI+COAL >1200K | TITN+CO2 (carbothermal, TiC proxy) | RUTI.cpp | 1/100 |
| 53 | RUTI+HFAC | SALT+WATR (fluorotitanate) | RUTI.cpp | 1/20 |
| 54 | RUTI+HSO4 >450K | SALT+WATR (sulfate process) | RUTI.cpp | 1/100 |
| 55 | RUTI+BASE | SALT+WATR (alkali fusion) | RUTI.cpp | 1/100 |
| 56 | RUTI+CAO >1000K | 2xASH (calcium titanate) | RUTI.cpp | 1/100 |
| 57 | SAND+COAL >1700K | SLCN+CO2 (carbothermal silicon) | SAND.cpp | 1/100 |
| 58 | SAND+MAGN/LAVA(MAGN) >900K | SLCN+MGOX (magnesiothermic silicon) | SAND.cpp | 1/50 |

Every new element has 7 interactions; no orphans.
All 8 are ITH powders with hot gates in update().

## System deepened: extractive metallurgy (ore -> oxide -> metal)

Earlier rounds built oxide -> metal reductions
(ALOX + COAL -> ALUM, FERO/CUOX/ZNOX + reductants)
and sulfide roasting to SO2 (PYRT/GALN/FESU, v0.14),
but the ores themselves were missing. v0.15 adds the
front of the chain and a reactivity ladder across
ore classes: carbonate MALA effervesces in cold acid
and calcines at 523 K; sulfide SPHA/CHAL must be
roasted or oxidatively leached (cold dilute acid is
a deliberate non-reaction, like PYRT); oxide ores
HEMA/MAGT/CASS reduce directly with CMON/COAL/H2/ALUM
(blast furnace, green-steel hydrogen reduction and
thermite in one family); BAUX must be alkali-refined
to ALOX before any metal can be won (no direct COAL
branch — why aluminium was once precious); RUTI is
the inert end member (only Mg/Al/C at furnace heat,
HF, hot concentrated acid or alkali fusion). Roast
SO2 feeds the v0.14 Contact process; MAGT oxidises
to HEMA hot (the one inter-ore step, oxidation
only). SAND joins as the silicon ore (carbothermal
below its 1973 K glass melt, magnesiothermic at
900 K). Ores are neutral parcels, so no
`DefaultPH` change; thermal table gained the 8
v0.15 rows. Reaction-site arithmetic only, no
per-frame cost beyond the neighbour scans (SAND
gains one, same shape as every fork element).

## Dead-gate check

- All 8 ores are ITH powders; every hot gate
  (450–1200 K) sits in update() and is reachable ✓.
- Neighbours at hot gates: CMON/COAL/H2/CHLO/CAO are
  ITH; ALUM (melts 933 K) and MAGN (melts 923 K) are
  accepted solid or molten LAVA(ctype) at the
  900–1000 K gates ✓.
- SAND carbothermal gate 1700 K is below SAND's own
  1973 K melt to LAVA(GLAS); magnesiothermic gate
  900 K accepts solid or molten MAGN ✓.
- CASS smelting products: TIN parcel is above tin's
  505 K melt at the 600–900 K gates and liquefies to
  LAVA(TIN) next frame (molten run-off, intended) ✓.
- MALA calcination 523 K and BAUX calcination 800 K
  are self branches on ITH powders ✓.

Deliberate non-reactions: BAUX + COAL (refine
first) and BAUX/MALA + WATR (insoluble ores);
HEMA + O2 (already fully oxidised, unlike MAGT);
SPHA + IRON (zinc above iron in the reactivity
series — contrast GALN + IRON); CASS + cold ACID
and RUTI + cold ACID/HNO3 (resistant oxides);
CHAL + cold dilute ACID (sulfide needs oxidation).
Proxies: SALT for soluble sulfates/nitrates/
chlorides/stannate/titanate/ammine complex, ASH for
Al2O3/CaS/calcium titanate, SOOT for CuS, MIRON for
blast-furnace iron (FERO precedent), TITN for the
carbothermal TiC product. Exotherms capped
(+60…+80 K).

Loop note: MAGT -> HEMA is one-way oxidation;
nothing regenerates BAUX, HEMA, MAGT, SPHA, CASS,
MALA, CHAL or RUTI, and SAND -> SLCN has no return
path in update(). Ore -> oxide -> metal drains
forward; re-oxidation of metals (RUST, CUOX from
COPR in earlier rounds) does not recreate ores.

## Build + headless tests (v0.15)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **539/539, exit 0,
  11m55s, binary 15 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: BAUX 300, HEMA 301,
  MAGT 302, SPHA 303, CASS 304, MALA 305, CHAL 306,
  RUTI 307.
- **New-elements scene** (`run-v15-new/`, Xvfb):
  frame 1200, "done", no crash; totals 23619 →
  20701 (300) → 20488 (600) → 20352 (1200); all 8
  present at frame 1 (2299–2318 each); by 1200
  ALOX 859, CUOX 1108, SALT 1155, SO2 638, CO2 909,
  ZNOX 446, CUSO 222, TITN 24. Screenshot
  `screenshot-v15-600.png`. Caveats: MIRON 0 at
  every snapshot (below 1811 K it freezes to IRON,
  which was not in the watch list — IRON verified
  in micro2); ASH/CNCR 0 in this scene (thermite
  aluminium melts and flows away from contact;
  BAUX calcination outruns lime sintering — both
  verified in micro/micro2); CASS only fell
  2315 → 2062 (slow branches, contact-limited).
- **Micro scene** (`run-v15-micro/`): thermite
  ASH 0 → 18; MAGT oxidation HEMA 379 → 456 net
  (MAGT 545 → 450); SPHA roast ZNOX 0 → 107,
  SO2 0 → 315; MALA + HSO4 CUSO 2 → 31 (contact
  exhausted); CASS smelting LAVA 0 → 15 (molten
  TIN run-off, TIN itself 0 as predicted); RUTI +
  MAGN TITN 0 → 17, MGOX 0 → 25; BAUX + BASE
  BAUX 543 → 79 with ALOX transient; SAND
  1090 → 608, SLCN 0 → 20 (both SAND branches).
  Frame 300, "done".
- **Micro2 scene** (`run-v15-micro2/`): BAUX + CAO
  at 1000 K CNCR 0 → 10 with calcination ALOX
  0 → 641 dominating; HEMA + CMON at 800 K
  IRON 0 → 38 (via MIRON), CO2 0 → 228; CHAL roast
  CUOX 0 → 787, SO2 0 → 108; MALA calcination at
  600 K MALA 683 → 4. Frame 300, "done".
- **Efficiency:** 8 neighbour-scan updates plus one
  in SAND, calcination spawn tries at most 4 cells
  on an event, thermal rows read once at cache
  build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.
