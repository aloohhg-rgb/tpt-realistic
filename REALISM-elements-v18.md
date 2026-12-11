# REALISM — v0.18 new elements

v0.18 adds 8 new elements, appended after ZEOL in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.17 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Five
existing elements gain formation branches: ETHN (3),
PRPE, BENZ, AMMO, TOLU (1 each).

## ID table

v0.17 ended at ZEOL = 323. v0.18: POLY = **324**,
PPRO = 325, PVCL = 326, PLST = 327, NYLN = 328,
RUBR = 329, TEFL = 330, PETE = **331** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below). Note: PLST, not PSTE —
PSTE is the original paste element.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 324 | POLY | solid polymer | Polyethylene (CH2CH2)n. Density ~0.94 g/cm³, cp ~2.3 J/g/K, k ~0.4 W/m/K, melts ~130 °C, decomposes ~400 °C. | Polymer references; CRC Handbook |
| 325 | PPRO | solid polymer | Polypropylene. Density ~0.90 g/cm³, cp ~1.9 J/g/K, k ~0.22 W/m/K, melts ~160 °C, decomposes ~350–400 °C. | Polymer references |
| 326 | PVCL | solid polymer | PVC (CH2CHCl)n. Density ~1.38 g/cm³, cp ~0.9 J/g/K, k ~0.19 W/m/K, dehydrochlorinates from ~200 °C releasing HCl. Self-extinguishing. | Polymer references |
| 327 | PLST | solid polymer | Polystyrene. Density ~1.05 g/cm³, cp ~1.3 J/g/K, k ~0.13 W/m/K, softens ~100 °C, depolymerises >~350 °C. | Polymer references |
| 328 | NYLN | solid polyamide | Nylon-6,6 class. Density ~1.14 g/cm³, cp ~1.7 J/g/K, k ~0.25 W/m/K, melts ~260 °C, decomposes ~350 °C. | Polymer references |
| 329 | RUBR | solid elastomer | Natural rubber, cis-1,4-polyisoprene. Density ~0.92 g/cm³, cp ~1.9 J/g/K, k ~0.15 W/m/K, decomposes ~300 °C. | Polymer references |
| 330 | TEFL | solid fluoropolymer | PTFE (CF2CF2)n. Density ~2.2 g/cm³, cp ~1.0 J/g/K, k ~0.25 W/m/K, melts ~327 °C, decomposes >~500 °C to toxic vapour. | Polymer references |
| 331 | PETE | solid polyester | PET. Density ~1.38 g/cm³, cp ~1.2 J/g/K, k ~0.24 W/m/K, melts ~260 °C, decomposes ~350 °C. | Polymer references |

All eight are ITH solids: softening/melting is not
modelled (a LAVA(ctype) melt would freeze back as a
rock-like solid, wrong for a thermoplastic), so the
decomposition gates in `update()` are reachable
instead. This is a deliberate, documented limit.

## Reactions (63 new: 56 in the new elements + 7 integration)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | POLY (self) >650K | OIL (pyrolysis) | POLY.cpp | 1/50 |
| 2 | POLY+O2 >600K | CO2+WTRV (burning) | POLY.cpp | 1/50 |
| 3 | POLY+CHLO >400K | PVCL+ACID (chlorination) | POLY.cpp | 1/100 |
| 4 | POLY+FLUO | ASH+ACID (fluorination) | POLY.cpp | 1/20 |
| 5 | POLY+HSO4 >450K | SOOT+SO2 (hot acid charring) | POLY.cpp | 1/200 |
| 6 | POLY+HNO3 >400K | OIL+NO2 (oxidising acid) | POLY.cpp | 1/200 |
| 7 | POLY+OZON | ASH+O2 (ozone ageing, very slow) | POLY.cpp | 1/500 |
| 8 | PPRO (self) >620K | OIL (pyrolysis) | PPRO.cpp | 1/50 |
| 9 | PPRO+O2 >580K | CO2+WTRV (burning) | PPRO.cpp | 1/50 |
| 10 | PPRO+OZON | ASH+O2 (ozone ageing, tertiary C) | PPRO.cpp | 1/200 |
| 11 | PPRO+PERM >350K | OIL+ASH (oxidative ageing) | PPRO.cpp | 1/100 |
| 12 | PPRO+TOLU >350K | 2xOIL (hot-solvent dissolution) | PPRO.cpp | 1/100 |
| 13 | PPRO+FLUO | ASH+ACID | PPRO.cpp | 1/20 |
| 14 | PPRO+HSO4 >450K | SOOT+SO2 | PPRO.cpp | 1/200 |
| 15 | PVCL (self) >500K | SOOT+ACID spawn (dehydrochlorination) | PVCL.cpp | 1/50 |
| 16 | PVCL+O2 >700K | CO2+ACID (burning PVC) | PVCL.cpp | 1/50 |
| 17 | PVCL+BASE | SOOT+SALT (alkali strips HCl) | PVCL.cpp | 1/100 |
| 18 | PVCL+CAO >500K | SALT+ASH (lime scrubber) | PVCL.cpp | 1/50 |
| 19 | PVCL+ACET | 2xOIL (solvent attack) | PVCL.cpp | 1/50 |
| 20 | PVCL+FLUO | SALT+ACID | PVCL.cpp | 1/20 |
| 21 | PVCL+HSO4 >450K | SOOT+SO2 | PVCL.cpp | 1/200 |
| 22 | PLST (self) >650K | GAS (depolymerisation, styrene vapour proxy) | PLST.cpp | 1/50 |
| 23 | PLST+ACET | 2xOIL (acetone collapses foam) | PLST.cpp | 1/20 |
| 24 | PLST+TOLU | 2xOIL (aromatic solvent) | PLST.cpp | 1/50 |
| 25 | PLST+BENZ | 2xOIL (aromatic solvent) | PLST.cpp | 1/50 |
| 26 | PLST+O2 >600K | SOOT+CO2 (sooty burning) | PLST.cpp | 1/50 |
| 27 | PLST+FLUO | SOOT+ACID | PLST.cpp | 1/20 |
| 28 | PLST+HSO4 >450K | SOOT+SO2 | PLST.cpp | 1/200 |
| 29 | NYLN (self) >600K | OIL+AMMO spawn (decomposition) | NYLN.cpp | 1/50 |
| 30 | NYLN+ACID | SALT+WATR (acid hydrolysis) | NYLN.cpp | 1/100 |
| 31 | NYLN+WTRV >450K | OIL+WTRV (steam hydrolysis) | NYLN.cpp | 1/200 |
| 32 | NYLN+BASE >400K | SALT+WATR (alkaline hydrolysis, slowest) | NYLN.cpp | 1/500 |
| 33 | NYLN+O2 >600K | CO2+NO2 (burning, N leaves as NO2) | NYLN.cpp | 1/50 |
| 34 | NYLN+HSO4 | OIL+SO2 (acid dissolution) | NYLN.cpp | 1/50 |
| 35 | NYLN+FLUO | ASH+ACID | NYLN.cpp | 1/20 |
| 36 | RUBR+SULF >400K | RUBR+ASH (vulcanisation; SULF consumed) | RUBR.cpp | 1/50 |
| 37 | RUBR+OZON | ASH+O2 (ozonolysis cracking, fastest) | RUBR.cpp | 1/20 |
| 38 | RUBR+TOLU | 2xOIL (solvent swelling) | RUBR.cpp | 1/50 |
| 39 | RUBR+CHLO | PVCL+ACID (chlorinated rubber proxy) | RUBR.cpp | 1/100 |
| 40 | RUBR+PERM >350K | OIL+ASH (oxidative ageing) | RUBR.cpp | 1/50 |
| 41 | RUBR+O2 >550K | CO2+SOOT (burning) | RUBR.cpp | 1/50 |
| 42 | RUBR+HSO4 >400K | SOOT+SO2 | RUBR.cpp | 1/200 |
| 43 | TEFL (self) >800K | GAS+ACID spawn (decomposition, toxic vapour proxy) | TEFL.cpp | 1/100 |
| 44 | TEFL+SODM | SALT+ASH (sodium etching) | TEFL.cpp | 1/20 |
| 45 | TEFL+POTA | SALT+ASH (potassium etching) | TEFL.cpp | 1/20 |
| 46 | TEFL+MAGN >700K | SALT+ASH (Mg reduction) | TEFL.cpp | 1/50 |
| 47 | TEFL+ALUM/LAVA(ALUM) >900K | SALT+ALOX (Al reduction) | TEFL.cpp | 1/50 |
| 48 | TEFL+BASE >700K | SALT+ASH (molten alkali, very slow) | TEFL.cpp | 1/500 |
| 49 | TEFL+H2 >800K | ASH+ACID (hydrodefluorination, very slow) | TEFL.cpp | 1/500 |
| 50 | PETE (self) >650K | OIL+CO2 spawn (pyrolysis) | PETE.cpp | 1/50 |
| 51 | PETE+BASE >350K | SALT+GLYC (alkaline hydrolysis) | PETE.cpp | 1/50 |
| 52 | PETE+MTOH | OIL+GLYC (methanolysis recycling) | PETE.cpp | 1/200 |
| 53 | PETE+WTRV >500K | OIL+GLYC (steam hydrolysis) | PETE.cpp | 1/200 |
| 54 | PETE+ACID >400K | OIL+WATR (acid hydrolysis, slow) | PETE.cpp | 1/500 |
| 55 | PETE+AMMO >400K | NYLN+GLYC (aminolysis proxy) | PETE.cpp | 1/200 |
| 56 | PETE+O2 >600K | CO2+WTRV (burning, low soot) | PETE.cpp | 1/50 |
| 57 | ETHN+TITN | POLY+TITN (Ziegler–Natta, catalyst kept) | ETHN.cpp | 1/100 |
| 58 | ETHN+CHLO | PVCL+ACID (EDC/VCM/PVC chain, compressed) | ETHN.cpp | 1/100 |
| 59 | ETHN+FLUO | TEFL+ACID (fluorination/polymerisation, compressed) | ETHN.cpp | 1/50 |
| 60 | PRPE+TITN | PPRO+TITN (Ziegler–Natta, catalyst kept) | PRPE.cpp | 1/100 |
| 61 | BENZ+ETHN | PLST+H2 (ethylbenzene/styrene chain, compressed) | BENZ.cpp | 1/200 |
| 62 | AMMO+ACOH | NYLN+WATR (amide condensation, compressed) | AMMO.cpp | 1/100 |
| 63 | TOLU+O2 >350K | PETE+WATR (oxidation/polycondensation, compressed) | TOLU.cpp | 1/200 |

Every new element has 7 interactions plus a formation
route (POLY/PVCL/TEFL from ETHN, PPRO from PRPE, PLST
from BENZ+ETHN, NYLN from AMMO+ACOH, PETE from
TOLU+O2; RUBR is seeded — latex tapping/coagulation
compressed out, FELS precedent); no orphans.

## System deepened: polymers, ageing ladder, hydrolysis

The materials chain now extends past ceramics to the
organic polymers, and polymer identity separates in
shared environments exactly as alloy/ceramic identity
did in v0.16/v0.17. Ozone ageing is a rate ladder set
by chain structure: RUBR (double bond every unit)
cracks at 1/20, PPRO (tertiary C–H) at 1/200, POLY
(saturated) at 1/500, TEFL not at all. Hydrolysis
separates the condensation polymers from the
polyolefins: NYLN's amide link hydrolyses acid-fast
(1/100) and alkali-slow (1/500), PETE's ester link
the reverse (alkali 1/50, acid 1/500), and PETE
returns its glycol half as GLYC — methanolysis
(PETE+MTOH) is the chemical-recycling route. Fire
identity differs too: PVCL vents ACID (HCl) on
heating and burning and is scrubbed by CAO, PLST and
RUBR burn sooty, POLY/PPRO/PETE burn cleaner, NYLN
vents NO2, TEFL does not burn and only decomposes
above 800 K to a toxic GAS+ACID proxy. Solvent
identity: PLST collapses in ACET at 1/20, RUBR swells
in TOLU, PPRO needs hot TOLU (>350 K, the xylene
test), POLY/TEFL ignore solvents. Formation closes
the feedstock loop from earlier rounds' monomers:
ETHN/PRPE polymerise over a TITN catalyst particle
(Ziegler–Natta, catalyst unconsumed, PTNM precedent),
and RUBR vulcanises with hot SULF (partner consumed
into the network). Polymers are neutral parcels, so
no `DefaultPH` change; thermal table gained the 8
v0.18 rows. Reaction-site arithmetic only, no
per-frame cost beyond neighbour scans.

## Dead-gate check

- All 8 polymers are ITH solids (softening not
  modelled), so every hot gate (350–900 K) is
  reachable ✓.
- Partner-side gates checked against partner
  transitions: PPRO+TOLU 350 K < TOLU boil 384 K ✓;
  TOLU+O2 formation 350 K < 384 K ✓; steam
  hydrolysis uses WTRV, not WATR, above 450/500 K ✓;
  PETE+MTOH has no hot gate (MTOH boils at 338 K —
  a hot gate would be dead; catalyst compressed
  out) ✓; TEFL+ALUM at 900 K accepts molten
  LAVA(ctype) (ALUM melts 933 K, near gate) ✓;
  MAGN solid at 700 K (melts 923 K) ✓.
- Formation gates: ETHN/PRPE/AMMO are ITH gases,
  BENZ+ETHN ungated (BENZ boils 353 K) ✓.

Deliberate non-reactions: POLY/PPRO + cold
ACID/BASE/BRIN/WATR (why PE/PP bottles store
chemicals); PVCL + cold ACID/BRIN/WATR (PVC pipe);
PLST + WATR/BRIN/cold ACID/BASE; NYLN + cold
WATR/BRIN/TOLU; RUBR + WATR/BRIN/cold ACID/BASE;
TEFL + ACID/HSO4/HNO3/cold BASE/TOLU/ACET/OZON/
FLUO/O2 below 800 K (the point of PTFE); PETE +
cold WATR/BRIN/ACID (bottles hold drinks).
Proxies: ACID for HCl/HF, GAS for styrene and
fluorocarbon vapour, GLYC for ethylene glycol,
PVCL for chlorinated rubber, NYLN for PET
aminolysis amide, ASH for vulcanisation filler/
etched residue, SALT for fluoride/chloride salts.

Loop note: POLY/RUBR -> PVCL chlorination is
downhill; PETE -> NYLN aminolysis spends AMMO and
vents GLYC; NYLN decomposition AMMO can re-form
NYLN only by spending ACOH. Nothing cycles free.

## Build + headless tests (v0.18)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt` (with `PYTHONPATH` pointing at
  the user site-packages for meson and
  `PKG_CONFIG_PATH=/tmp/luapc` for the locally built
  Lua 5.2 pkg-config entry, reusing the v0.17
  workaround — the VM still lacks system
  lua5.2/libcurl dev packages), `ninja -C build -j1
  powder`: **564/564, exit 0, 12m55s, binary
  54 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: POLY 324, PPRO 325,
  PVCL 326, PLST 327, NYLN 328, RUBR 329, TEFL 330,
  PETE 331.
- **New-elements scene** (`run-v18-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28500 ->
  17481 (300) -> 9119 (600) -> 6999 (1200); all 8
  present at frame 1 (2722-2732 each). Caveat: the
  hot O2 rows ignite through the generic Flammable
  path and fire spreads across rows, so POLY/PPRO/
  PLST/RUBR burn out entirely by frame 300 (FIRE
  5342 at 300) and PVCL/NYLN nearly so by 1200 —
  the survival ordering is itself the result: TEFL
  2722 -> 2355 (only alkali-metal etching and hot
  BASE touch it), PETE 2729 -> 125, PVCL persists
  to 839 at frame 300 (self-extinguishing, ACID
  venting) while the polyolefins are gone. SALT
  227, SOOT 89, GLYC 5 (hydrolysis/methanolysis
  product, partly reacted onward), GAS 20
  (depolymerisation/decomposition vapour).
  Screenshot `screenshot-v18-600.png`.
- **Micro scene** (`run-v18-micro/`, Xvfb, frame
  300, "done"): formation — POLY 682 -> 713
  (ETHN+TITN, net of ozone loss), PPRO 2 -> 27
  (PRPE+TITN; gas contact-limited), PVCL 686 -> 327
  (formation plus CAO scrubbing consumption), PLST
  680 -> 591 with BENZ 683 -> 30 (styrene chain +
  acetone collapse), NYLN 683 -> 601 (formation vs
  acid hydrolysis), TEFL 683 -> 739 (ETHN+FLUO net
  of sodium etching), PETE 680 -> 646 with TOLU
  683 -> 1 (oxidation chain + alkaline hydrolysis,
  GLYC 0 -> 8), RUBR 1363 -> 626 (ozonolysis
  contrast vs POLY 682 -> 713 in the same ozone
  layout), H2 0 -> 13.
- **Efficiency:** 8 neighbour-scan updates, branches
  inside existing ETHN/PRPE/BENZ/AMMO/TOLU scans,
  thermal rows read once at cache build. No
  frame-time measurement (Xvfb render-bound); no
  speedup or slowdown claimed. See EFFICIENCY.md.
