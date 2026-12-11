# REALISM — v0.12 new elements

v0.12 adds 8 new elements, appended after SELN in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.11 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header.

## ID table

v0.11 ended at SELN = 275. v0.12: BORC = **276**,
HFAC = 277, THIO = 278, MNDX = 279, CACA = 280,
N2OX = 281, INDI = 282, PENT = **283** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 276 | BORC | powder | Boric acid, H₃BO₃. Density ~1.44 g/cm³, decomposes from ~171 °C (444 K), cp ~1.35 J/g/K ~, pKa 9.24, saturated pH ~5.1. Antiseptic, flame retardant. | CRC Handbook; NIST Chemistry WebBook |
| 277 | HFAC | liquid | Hydrofluoric acid, HF(aq). Density ~1.15 g/cm³ (48%), azeotrope bp ~112 °C (385 K), cp ~3.0 J/g/K ~, pKa 3.17. Etches glass. | CRC Handbook; NIST Chemistry WebBook |
| 278 | THIO | powder | Sodium thiosulfate, Na₂S₂O₃. Density ~1.67 g/cm³ (pentahydrate), anhydrous decomposes from ~300 °C (573 K), cp ~1.0 J/g/K ~. Fixer, dechlorinator. | CRC Handbook; NIST Chemistry WebBook |
| 279 | MNDX | powder | Manganese dioxide, MnO₂. Density ~5.03 g/cm³, decomposes from ~535 °C (808 K), cp ~0.66 J/g/K. Peroxide catalyst, battery cathode. | CRC Handbook; NIST Chemistry WebBook |
| 280 | CACA | powder | Calcium carbide, CaC₂. Density ~2.22 g/cm³, mp ~2160 °C, cp ~0.9 J/g/K ~. Acetylene feedstock. | CRC Handbook; NIST Chemistry WebBook |
| 281 | N2OX | gas | Nitrous oxide, N₂O. Density ~1.83 kg/m³, bp −88.5 °C, cp ~0.88 J/g/K, decomposes above ~600 °C (873 K). Anaesthetic, rocket oxidiser. | CRC Handbook; NIST Chemistry WebBook |
| 282 | INDI | solid metal | Indium, In. Density ~7.31 g/cm³, mp 156.6 °C (430 K), cp ~0.233 J/g/K, k ~82 W/m/K. ITO coatings. | CRC Handbook; NIST Chemistry WebBook |
| 283 | PENT | liquid | n-Pentane, C₅H₁₂. Density ~0.626 g/cm³, bp 36.1 °C (309 K), cp ~2.32 J/g/K, flash point −49 °C, auto-ignition ~260 °C. Solvent, blowing agent. | CRC Handbook; NIST Chemistry WebBook |

## Reactions (53 new)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | BORC+WATR | ACID pH 5.1 | BORC.cpp | 1/50 |
| 2 | BORC+BASE | SALT+WATR borate | BORC.cpp | 1/50 |
| 3 | BORC+CALH | SALT+WATR Ca borate | BORC.cpp | 1/50 |
| 4 | BORC+AMMO | SALT+WATR | BORC.cpp | 1/100 |
| 5 | BORC+MTOH | GAS+WATR methyl borate | BORC.cpp | 1/50 |
| 6 | BORC+GLYC | SALT+WATR borate ester | BORC.cpp | 1/50 |
| 7 | HFAC+BASE | pH model SALT/WATR | HFAC.cpp | pH-scaled |
| 8 | HFAC+GLAS | GAS+WATR SiF4 etch | HFAC.cpp | 1/20 |
| 9 | HFAC+SAND | GAS+WATR SiF4 etch | HFAC.cpp | 1/50 |
| 10 | HFAC+CALC | SALT+CO2 CaF2 | HFAC.cpp | 1/20 |
| 11 | HFAC+SODA | CO2+SALT | HFAC.cpp | 1/20 |
| 12 | HFAC+ZINC | SALT+H2 | HFAC.cpp | 1/50 |
| 13 | HFAC+ALOX | SALT+WATR AlF3 | HFAC.cpp | 1/50 |
| 14 | THIO thermal >573K | SALT | THIO.cpp | 1/100 |
| 15 | THIO+IODN | 2xSALT | THIO.cpp | 1/10 |
| 16 | THIO+ACID | SULF+SO2 | THIO.cpp | 1/20 |
| 17 | THIO+CHLO | SALT+HSO4 | THIO.cpp | 1/20 |
| 18 | THIO+SILV | 2xSALT fixer | THIO.cpp | 1/50 |
| 19 | THIO+HPOX | SALT+WATR | THIO.cpp | 1/50 |
| 20 | THIO+PERM | SALT+ASH | THIO.cpp | 1/50 |
| 21 | MNDX thermal >808K | ASH | MNDX.cpp | 1/100 |
| 22 | MNDX+HPOX | MNDX+O2 catalyst | MNDX.cpp | 1/5 |
| 23 | MNDX+ACID >350K | SALT+CHLO | MNDX.cpp | 1/50 |
| 24 | MNDX+HSO4 >400K | SALT+O2 | MNDX.cpp | 1/50 |
| 25 | MNDX+ALUM/LAVA(ALUM) >900K | ASH+MANG thermite | MNDX.cpp | 1/20 |
| 26 | MNDX+GLUC | ASH+CO2 | MNDX.cpp | 1/100 |
| 27 | MNDX+H2S | 2xSOOT | MNDX.cpp | 1/50 |
| 28 | CACA+WATR | CALH+GAS acetylene, +40K | CACA.cpp | 1/5 |
| 29 | CACA+ACID | SALT+GAS | CACA.cpp | 1/10 |
| 30 | CACA+HSO4 | GYPS+GAS | CACA.cpp | 1/10 |
| 31 | CACA+ETOH | CALH+GAS | CACA.cpp | 1/100 |
| 32 | CACA+O2 >800K | CALC+CO2 | CACA.cpp | 1/20 |
| 33 | CACA+CHLO | SALT+SOOT, +100K | CACA.cpp | 1/20 |
| 34 | N2OX thermal >873K | O2 | N2OX.cpp | 1/50 |
| 35 | N2OX+H2 >700K | GAS+WTRV | N2OX.cpp | 1/20 |
| 36 | N2OX+CH4 >800K | WTRV+CO2 | N2OX.cpp | 1/20 |
| 37 | N2OX+CMON >800K | GAS+CO2 | N2OX.cpp | 1/20 |
| 38 | N2OX+MAGN >600K | GAS+ASH MgO | N2OX.cpp | 1/20 |
| 39 | N2OX+PHOS >600K | GAS+ASH | N2OX.cpp | 1/20 |
| 40 | N2OX+SULF >700K | GAS+SO2 | N2OX.cpp | 1/50 |
| 41 | INDI+O2 >380K | 2xASH In2O3 | INDI.cpp | 1/100 |
| 42 | INDI+ACID | SALT+H2 | INDI.cpp | 1/50 |
| 43 | INDI+HNO3 | SALT+NO2 | INDI.cpp | 1/50 |
| 44 | INDI+CHLO | 2xSALT InCl3 | INDI.cpp | 1/50 |
| 45 | INDI+FLUO | 2xSALT InF3 | INDI.cpp | 1/20 |
| 46 | INDI+SULF >380K | 2xSOOT In2S3 | INDI.cpp | 1/100 |
| 47 | INDI+BASE >350K | SALT+H2 | INDI.cpp | 1/200 |
| 48 | PENT+CHLO | OIL+ACID | PENT.cpp | 1/100 |
| 49 | PENT+FLUO | SOOT+ACID, +80K | PENT.cpp | 1/20 |
| 50 | PENT+OZON | CO2+WATR | PENT.cpp | 1/50 |
| 51 | PENT+PERM | CO2+ASH | PENT.cpp | 1/200 |
| 52 | PENT+WAX | 2xOIL dissolving | PENT.cpp | 1/50 |
| 53 | PENT+OIL | 2xOIL miscible | PENT.cpp | 1/100 |

Every new element has 6–7 interactions (BORC 6, HFAC 7,
THIO 7, MNDX 7, CACA 6, N2OX 7, INDI 7, PENT 6); no
orphans. Phase changes: BORC decomposes to ASH at
444.15 K; HFAC boils (azeotrope proxy) to GAS at
385.15 K; PENT boils to GAS at 309.25 K; INDI melts to
LAVA(ctype) at 429.75 K; THIO/MNDX/CACA/N2OX are ITH
with thermal-decomposition branches in update()
(THIO/MNDX/N2OX) or a hot gate (CACA).

## System deepened: pH model, weak-acid end

`DefaultPH(HFAC) = 3.2` (pKa 3.17) and
`DefaultPH(BORC) = 5.1` (pKa 9.24; saturated-solution
pH) extend the acid side past vinegar ACOH (2.4):
BORC is now the weakest acid parcel in the model.
BORC dissolving in water becomes an ACID parcel with
stored pH 5.1 (`tmp2 = StorePH(5.1)`), so the
pH-scaled dissolve rate/cost in ACID.cpp runs at
~1e-4 of a strong acid's — feeble, as in reality —
while HFAC shows the opposite lesson: weak by pH,
yet its glass-etching branches ignore pH entirely.
Thermal table gained the 8 v0.12 rows. Reaction-site
arithmetic only, no per-frame cost.

## Dead-gate check

- BORC branches ungated, below its 444.15 K
  decomposition transition to ASH ✓.
- HFAC branches ungated, below its 385.15 K boiling
  transition ✓.
- THIO decomposition 573 K, ITH ✓.
- MNDX decomposition 808 K; acid gates 350/400 K;
  thermite gate 900 K on the ITH side, accepting
  solid or molten LAVA(ALUM) aluminium ✓.
- CACA O₂ gate 800 K, ITH ✓.
- N2OX decomposition 873 K; fuel/metal gates
  600–800 K, ITH ✓.
- INDI gates 380/380/350 K < melt 429.75 K ✓ (the
  tightest margins in the round, under the low mp).
- PENT branches ungated, below its 309.25 K boil;
  no auto-ignition branch (533 K is unreachable for
  the liquid — the ACET/GLYC precedent) ✓.

Deliberate non-reactions: BORC + SODA (boric acid is
weaker than carbonic acid, so no fizz in reality);
cold N2OX with anything (kinetically inert, hence a
safe propellant); PENT + WATR (immiscible, floats —
modelled by Weight). Proxies: SALT for borates/
fluorides/tetrathionate/fixer complex/Mn(II) salts/
In halides, ASH for B₂O₃/Mn₂O₃/MgO/P₄O₁₀/In₂O₃,
GAS for SiF₄/methyl borate/acetylene/N₂, SOOT for
MnS+S/carbon/In₂S₃, OIL for chloropentane/dissolved
wax, CALH for calcium ethoxide. MNDX catalysis leaves
the catalyst unconsumed (YEST pattern), bounded by
contact; CACA hydrolysis and chlorination and PENT +
FLUO carry capped exotherms (+40/+100/+80 K).

Loop note: CACA + WATR → CALH and BORC + CALH → SALT
consume both; nothing regenerates CACA, BORC, THIO,
MNDX, N2OX, INDI or PENT. No free loops.

## Build + headless tests (v0.12)

- **Build:** Meson 1.3.2, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **515/515, exit 0,
  11m39s, binary 14 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: BORC 276, HFAC 277,
  THIO 278, MNDX 279, CACA 280, N2OX 281, INDI 282,
  PENT 283.
- **New-elements scene** (`run-v12-new/`, Xvfb): frame
  1200, "done", no crash; totals 22805 → 14271 (600)
  → 14024 (1200); all 8 present at frame 1; by 1200
  SALT 2210, ASH 1250, CO2 412, CALH 185 (carbide
  hydrolysis), GYPS 175, SULF 74, NO2 54. Screenshot
  `screenshot-v12-600.png`. Caveats: PENT 0 by frame
  300 (boiled to GAS / reacted — bp 309 K) and MANG 0
  at every snapshot (thermite patch: aluminium melts
  and flows away, contact lost; ASH still rose).
- **Micro scene** (`run-v12-micro/`): CACA 592→259
  with CALH 5→212 (frame 60) and GAS 8→419 (frame
  150); MNDX catalyst exactly constant at 597 while
  HPOX 351→24 and O2 3→239; THIO + IODN SALT 8→126
  by frame 60; HFAC 594→69 with GLAS 351→247
  (etching); BORC 595→0 with ACID only transient
  (weak pH 5.1 parcel); PENT + WAX both →0 via OIL.
  Frame 300, "done". Caveat: N2OX thermostatted at
  900 K barely decomposed (597→588) — the gas cools
  below the 873 K gate between the step callback and
  update(); a second micro run thermostatted at
  2000 K (`run-v12-micro2/`) verified decomposition:
  N2OX 597→1, O2 4→806 by frame 300.
- **Efficiency:** 8 neighbour-scan updates, pH
  arithmetic only at reaction sites, thermal rows read
  once at cache build. No frame-time measurement
  (Xvfb render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.
