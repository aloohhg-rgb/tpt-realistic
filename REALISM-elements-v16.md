# REALISM — v0.16 new elements

v0.16 adds 8 new elements, appended after RUTI in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.15 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Six existing
elements change: COPR, TIN, IRON, NICK, ALUM and ANTM
gain alloying branches that form the new alloys from
their parent metals.

## ID table

v0.15 ended at RUTI = 307. v0.16: BRON = **308**,
SOLD = 309, STEL = 310, NICH = 311, INVR = 312,
DURL = 313, MONL = 314, PEWT = **315** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 308 | BRON | solid alloy | Bronze Cu-Sn ~88/12. Density ~8.8 g/cm³, cp ~0.38 J/g/K, k ~60 W/m/K, melts ~950 °C. | CRC Handbook; MatWeb |
| 309 | SOLD | solid alloy | Solder Sn-Pb 63/37 eutectic. Density ~8.5 g/cm³, cp ~0.18 J/g/K, k ~50 W/m/K, melts 183 °C. | CRC Handbook |
| 310 | STEL | solid alloy | Steel Fe-C. Density ~7.85 g/cm³, cp ~0.49 J/g/K, k ~50 W/m/K, melts ~1500 °C. | CRC Handbook; MatWeb |
| 311 | NICH | solid alloy | Nichrome Ni-Cr 80/20. Density ~8.4 g/cm³, cp ~0.45 J/g/K, k ~15 W/m/K, melts ~1400 °C. | CRC Handbook; MatWeb |
| 312 | INVR | solid alloy | Invar Fe-Ni 64/36. Density ~8.1 g/cm³, cp ~0.50 J/g/K, k ~13 W/m/K, melts ~1430 °C, expansion ~1.2e-6/K (recorded, not simulated). | CRC Handbook; MatWeb |
| 313 | DURL | solid alloy | Duralumin Al-Cu. Density ~2.78 g/cm³, cp ~0.88 J/g/K, k ~130 W/m/K, melting range 500–640 °C. | CRC Handbook; MatWeb |
| 314 | MONL | solid alloy | Monel Ni-Cu. Density ~8.8 g/cm³, cp ~0.43 J/g/K, k ~22 W/m/K, melts ~1350 °C. | CRC Handbook; MatWeb |
| 315 | PEWT | solid alloy | Pewter Sn-Sb. Density ~7.3 g/cm³, cp ~0.21 J/g/K, k ~60 W/m/K, melts ~230 °C. | CRC Handbook; MatWeb |

## Reactions (64 new: 56 in the new elements + 8 alloying)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | BRON+HNO3 | SALT+NO2 (dissolution) | BRON.cpp | 1/20 |
| 2 | BRON+HSO4 >450K | CUSO+SO2 (hot conc. acid) | BRON.cpp | 1/100 |
| 3 | BRON+CHLO | 2xSALT (bronze disease) | BRON.cpp | 1/100 |
| 4 | BRON+H2S | SOOT+WATR (sulfide tarnish) | BRON.cpp | 1/100 |
| 5 | BRON+O2 >900K | CUOX+ASH (hot scale) | BRON.cpp | 1/50 |
| 6 | BRON+BRIN | MALA (green patina) | BRON.cpp | 1/500 |
| 7 | BRON+AMMO | SALT+WATR (ammine complex) | BRON.cpp | 1/100 |
| 8 | SOLD+ACID | SALT+H2 | SOLD.cpp | 1/20 |
| 9 | SOLD+HNO3 | SALT+NO2 | SOLD.cpp | 1/20 |
| 10 | SOLD+BASE | SALT+H2 (tin amphoteric) | SOLD.cpp | 1/50 |
| 11 | SOLD+O2 >400K | PBOX+ASH (oxide dross) | SOLD.cpp | 1/50 |
| 12 | SOLD+CHLO | 2xSALT | SOLD.cpp | 1/50 |
| 13 | SOLD+H2S | SOOT+WATR (PbS blackening) | SOLD.cpp | 1/100 |
| 14 | SOLD+FLUO | 2xSALT | SOLD.cpp | 1/20 |
| 15 | STEL+BRIN | RUST (chloride rusting) | STEL.cpp | 1/100 |
| 16 | STEL+WATR | RUST (slow rusting) | STEL.cpp | 1/500 |
| 17 | STEL+ACID | SALT+H2 | STEL.cpp | 1/20 |
| 18 | STEL+CHLO >800K | 2xSALT (hot chlorination) | STEL.cpp | 1/50 |
| 19 | STEL+O2 >1000K | FERO+ASH (mill scale) | STEL.cpp | 1/50 |
| 20 | STEL+SULF >900K | FESU+ASH (sulfidation) | STEL.cpp | 1/100 |
| 21 | STEL+CO2 >1000K | IRON+CMON (decarburisation) | STEL.cpp | 1/50 |
| 22 | NICH+O2 >1200K | 2xASH (slow protective scale) | NICH.cpp | 1/500 |
| 23 | NICH+ACID | SALT+H2 (very slow) | NICH.cpp | 1/200 |
| 24 | NICH+CHLO >900K | 2xSALT (hot chlorination) | NICH.cpp | 1/100 |
| 25 | NICH+SULF >900K | 2xSOOT (sulfidation weakness) | NICH.cpp | 1/50 |
| 26 | NICH+H2S >900K | SOOT+H2 (hot sulfidation) | NICH.cpp | 1/100 |
| 27 | NICH+FLUO | 2xSALT | NICH.cpp | 1/50 |
| 28 | NICH+HSO4 >450K | SALT+SO2 (hot acid, slow) | NICH.cpp | 1/200 |
| 29 | INVR+BRIN | RUST (slow, 5x under STEL) | INVR.cpp | 1/500 |
| 30 | INVR+WATR | RUST (very slow) | INVR.cpp | 1/1000 |
| 31 | INVR+ACID | SALT+H2 | INVR.cpp | 1/50 |
| 32 | INVR+HNO3 | SALT+NO2 | INVR.cpp | 1/50 |
| 33 | INVR+O2 >1000K | FERO+ASH (hot scale) | INVR.cpp | 1/100 |
| 34 | INVR+CHLO >800K | 2xSALT (hot chlorination) | INVR.cpp | 1/100 |
| 35 | INVR+SULF >900K | FESU+ASH (sulfidation) | INVR.cpp | 1/100 |
| 36 | DURL+ACID | SALT+H2 | DURL.cpp | 1/20 |
| 37 | DURL+BASE | SALT+H2 (aluminium amphoteric) | DURL.cpp | 1/20 |
| 38 | DURL+BRIN | ASH (chloride pitting) | DURL.cpp | 1/100 |
| 39 | DURL+O2 >700K | ALOX+ASH (protective alumina) | DURL.cpp | 1/200 |
| 40 | DURL+CHLO | 2xSALT | DURL.cpp | 1/50 |
| 41 | DURL+H2S | SOOT+WATR (copper-phase tarnish) | DURL.cpp | 1/200 |
| 42 | DURL+FLUO | 2xSALT | DURL.cpp | 1/50 |
| 43 | MONL+ACID | SALT+H2 (very slow) | MONL.cpp | 1/200 |
| 44 | MONL+HNO3 | SALT+NO2 | MONL.cpp | 1/50 |
| 45 | MONL+AMMO | SALT+WATR (ammine complex) | MONL.cpp | 1/100 |
| 46 | MONL+CHLO >900K | 2xSALT (hot chlorination) | MONL.cpp | 1/100 |
| 47 | MONL+O2 >1100K | CUOX+ASH (hot scale) | MONL.cpp | 1/100 |
| 48 | MONL+SULF >900K | 2xSOOT (sulfidation) | MONL.cpp | 1/100 |
| 49 | MONL+HSO4 >450K | CUSO+SO2 (hot acid, slow) | MONL.cpp | 1/200 |
| 50 | PEWT+ACID | SALT+H2 | PEWT.cpp | 1/20 |
| 51 | PEWT+BASE | SALT+H2 (tin amphoteric) | PEWT.cpp | 1/50 |
| 52 | PEWT+HNO3 | SALT+NO2 (metastannic proxy) | PEWT.cpp | 1/20 |
| 53 | PEWT+CHLO | 2xSALT | PEWT.cpp | 1/50 |
| 54 | PEWT+H2S | SOOT+WATR (slow tarnish) | PEWT.cpp | 1/200 |
| 55 | PEWT+O2 >400K | 2xASH (oxide dross) | PEWT.cpp | 1/100 |
| 56 | PEWT+BRIN | ASH (slow corrosion crust) | PEWT.cpp | 1/500 |
| 57 | COPR+LAVA(TIN) >1100K | 2xBRON (bronze alloying) | COPR.cpp | 1/20 |
| 58 | TIN+LEAD/LAVA(LEAD) >450K | 2xSOLD (solder alloying) | TIN.cpp | 1/20 |
| 59 | IRON+CMON/COAL >900K | STEL+CO2/ASH (carburising) | IRON.cpp | 1/20 |
| 60 | NICK+CHRM >1400K | 2xNICH (nichrome alloying) | NICK.cpp | 1/50 |
| 61 | IRON+NICK >1400K | 2xINVR (invar alloying) | IRON.cpp | 1/50 |
| 62 | ALUM+COPR >800K | 2xDURL (duralumin alloying) | ALUM.cpp | 1/50 |
| 63 | NICK+COPR/LAVA(COPR) >1300K | 2xMONL (monel alloying) | NICK.cpp | 1/50 |
| 64 | ANTM+LAVA(TIN) >550K | 2xPEWT (pewter alloying) | ANTM.cpp | 1/20 |

Every new element has 7 interactions plus a formation
route; no orphans. All 8 are TYPE_SOLID conductors
with real melt points to LAVA(ctype).

## System deepened: alloying + selective corrosion

v0.15 ended at ore -> oxide -> metal; v0.16 adds the
next industrial step, metal + metal -> alloy, and makes
alloy identity matter through selective corrosion.
Formation is physical, not seeded: each alloy forms
only where its parent metals meet hot (molten partner
accepted as LAVA(ctype) where the gate is above that
partner's melt — tin into copper for bronze, copper
into nickel for monel, tin onto antimony for pewter),
except steel, which forms by carburising (IRON + CMON
-> STEL + CO2, the Boudouard reaction) and can lose
its carbon again (STEL + CO2 -> IRON + CMON above
1000 K, decarburisation). Corrosion then separates
the alloys in the same environment: in BRIN, STEL
rusts at 1/100, INVR at 1/500 (nickel slows it),
DURL pits at 1/100, PEWT crusts at 1/500, BRON grows
green MALA patina at 1/500, and MONL does nothing at
all (the seawater alloy). Passivation is modelled as
deliberate non-reactions: STEL and DURL ignore
concentrated HNO3, NICH ignores HNO3/BRIN and hot O2
below 1200 K (Cr2O3 film — why heating elements
survive), while sulfidation is NICH/MONL/STEL's shared
hot weakness. BRON patina closes a materials loop
(bronze -> malachite -> copper) that only runs
downhill through corrosion and smelting, never free.
Alloys are neutral parcels, so no `DefaultPH` change;
thermal table gained the 8 v0.16 rows. Reaction-site
arithmetic only, no per-frame cost beyond neighbour
scans (IRON gains one extra scan loop; the other five
parents gain branches in their existing scans).

## Dead-gate check

- Alloy hot gates sit below each alloy's own melt:
  SOLD 400 < 456 K, PEWT 400 < 503 K, DURL 700 <
  913 K, BRON 900 < 1223 K, STEL 800–1000 < 1773 K,
  NICH 900–1200 < 1673 K, INVR 1000 < 1703 K,
  MONL 900–1100 < 1623 K ✓.
- Formation gates sit below the scanning parent's
  melt: COPR 1100 < 1358 K, TIN 450 < 505 K,
  IRON 900/1400 < 1811 K, NICK 1300/1400 < 1728 K,
  ALUM 800 < 933 K, ANTM 550 < 904 K ✓. Partners
  above their own melt are accepted as LAVA(ctype):
  TIN (505 K) at 1100/550 K, COPR (1358 K) at
  1300 K+, LEAD (600 K) at 450 K+ ✓.
- SOLD product melts at 456 K, so solder formed at
  450 K+ partly flows as LAVA(SOLD) — intended
  molten solder, not a dead gate ✓. PEWT formed at
  550 K freezes below 503 K on cooling ✓.

Deliberate non-reactions: BRON + dilute ACID/BASE
(below hydrogen); SOLD + WATR; STEL/DURL + conc.
HNO3 (passivation); NICH + HNO3/BRIN and O2 below
1200 K; INVR + BASE; MONL + BRIN/WATR (seawater
alloy); PEWT in the cold (antimony suppresses tin
pest, so no low-temperature crumbling). Proxies:
SALT for soluble chlorides/nitrates/ammine complexes,
ASH for oxide scale/pitting crust, SOOT for black
sulfides, MALA for bronze patina (real basic copper
carbonate).

Loop note: BRON -> MALA patina and STEL -> IRON
decarburisation run downhill; re-forming either alloy
needs hot parent metals again. Nothing regenerates
SOLD, NICH, INVR, DURL, MONL or PEWT except their
formation branches.

## Build + headless tests (v0.16)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **547/547, exit 0,
  12m20s, binary 15 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: BRON 308, SOLD 309,
  STEL 310, NICH 311, INVR 312, DURL 313, MONL 314,
  PEWT 315. (One incremental rebuild after widening
  carburising to COAL pack: 4/4, exit 0.)
- **New-elements scene** (`run-v16-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28502 →
  26615 (300) → 26423 (600) → 26221 (1200); all 8
  present at frame 1 (2718–2732 each); by 1200
  SALT 927, ASH 307, CUOX 86, FERO 79, PBOX 57,
  IRON 22 + CMON 13 (decarburisation), MALA 2
  (patina, slow as designed), ALOX 16. Screenshot
  `screenshot-v16-600.png`. Caveats: RUST only 1
  (rust scale breaks away / contact-limited in this
  layout; BRIN contrast verified in micro2), CUSO 0
  (no HSO4 partner in this scene).
- **Micro scenes** (`run-v16-micro/`,
  `run-v16-micro2/`, `run-v16-micro3/`): formation —
  BRON net +37, NICH 0 → 50, INVR 0 → 58, MONL net
  +50, DURL formed then pitted (net −12), SOLD
  0 → 40 solid at 453 K (micro2; at 470 K it is
  LAVA(SOLD) as designed), PEWT 0 → 60 after quench
  (micro3; molten LAVA(PEWT) at formation heat),
  STEL carburising net +6 with decarburisation
  CMON 0 → 23 in the same scene (micro3). BRIN
  contrast (micro2): DURL 846 → 793 pitting,
  MONL exactly 847 (seawater non-reaction), BRON
  847 → 846 with MALA 0 → 1 patina. Frames
  300/400/200, "done".
- **Efficiency:** 8 neighbour-scan updates, alloying
  branches in 6 existing scans plus one extra scan
  loop in IRON, thermal rows read once at cache
  build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.
