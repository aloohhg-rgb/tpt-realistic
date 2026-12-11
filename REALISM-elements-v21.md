# REALISM — v0.21 new elements

v0.21 adds 8 new elements, appended after LITR in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.20 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Seven
existing elements gain formation branches: SILV, BROM,
IODN, CHRM, BENZ and LETH (2); AGNO's chloride
precipitate product is upgraded ASH -> AGCL (2
branches, not counted as new reactions, TITN
precedent).

## ID table

v0.20 ended at LITR = 347. v0.21: AGCL = **348**,
AGBR = 349, AGIO = 350, PRUS = 351, PDIC = 352,
HQON = 353, GELT = 354, FILM = **355** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 348 | AGCL | powder | Silver chloride AgCl. Density ~5.56 g/cm³, cp ~0.35 J/g/K, melts 455 °C, Ksp ~1.8e-10, photolyses to Ag. | CRC Handbook |
| 349 | AGBR | powder | Silver bromide AgBr, film emulsion salt. Density ~6.47 g/cm³, cp ~0.27 J/g/K, melts 432 °C, Ksp ~5e-13, most light-sensitive here. | CRC Handbook |
| 350 | AGIO | powder | Silver iodide AgI. Density ~5.68 g/cm³, cp ~0.24 J/g/K, melts 558 °C, Ksp ~8e-17, least soluble/sensitive. | CRC Handbook |
| 351 | PRUS | powder | Prussian blue Fe₄[Fe(CN)₆]₃, cyanotype pigment. Density ~1.8 g/cm³, cp ~0.9 J/g/K, acid/light-fast, alkali destroys it. | Pigment references; CRC |
| 352 | PDIC | powder | Potassium dichromate K₂Cr₂O₇. Density ~2.68 g/cm³, cp ~0.77 J/g/K, melts 398 °C, Cr(VI) oxidiser. | CRC Handbook |
| 353 | HQON | powder | Hydroquinone, photographic developer. Density ~1.33 g/cm³, cp ~1.2 J/g/K, melts 172 °C, reducing agent. | CRC Handbook |
| 354 | GELT | powder | Gelatin, hydrolysed collagen. Density ~1.3 g/cm³, cp ~1.5 J/g/K, swells in water, emulsion binder. | Food/materials references |
| 355 | FILM | solid | Photographic film, AgBr/gelatin emulsion on PET base. Density ~1.35 g/cm³, cp ~1.3 J/g/K. | Materials references |

Seven ITH powders and one ITH solid (salts/proteins
decompose or are modelled by reaction gates rather
than clean melts), so every hot gate below is
reachable. Deliberate limit, as v0.18–v0.20.

## Reactions (69 new: 62 in the new elements + 7 integration)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | AGCL (daylight) | SILV (photolysis, halogen escapes) | AGCL.cpp | 1/200 daylight |
| 2 | AGCL+THIO | SALT+SALT (fixer complex) | AGCL.cpp | 1/20 |
| 3 | AGCL+AMMO | SALT+WATR (ammine dissolution) | AGCL.cpp | 1/20 |
| 4 | AGCL+BASE | ASH+SALT (Ag2O proxy) | AGCL.cpp | 1/100 |
| 5 | AGCL+H2S | SOOT+ACID (Ag2S tarnish) | AGCL.cpp | 1/50 |
| 6 | AGCL+ZINC | SILV+SALT (cementation, molten accepted) | AGCL.cpp | 1/50 |
| 7 | AGCL+COPR | SILV+CUSO (cementation, molten accepted) | AGCL.cpp | 1/200 |
| 8 | AGCL+HQON | SILV+ASH (developer reduction) | AGCL.cpp | 1/100 |
| 9 | AGBR (daylight) | SILV (photolysis, fastest; halogen escapes) | AGBR.cpp | 1/100 daylight |
| 10 | AGBR+THIO | SALT+SALT (fixer) | AGBR.cpp | 1/50 |
| 11 | AGBR+AMMO | SALT+WATR (ammine barely works) | AGBR.cpp | 1/500 |
| 12 | AGBR+BASE | ASH+SALT (Ag2O proxy) | AGBR.cpp | 1/200 |
| 13 | AGBR+H2S | SOOT+ACID (tarnish) | AGBR.cpp | 1/50 |
| 14 | AGBR+ZINC | SILV+SALT (cementation, molten accepted) | AGBR.cpp | 1/50 |
| 15 | AGBR+HQON | SILV+ASH (developer, film step) | AGBR.cpp | 1/50 |
| 16 | AGBR+SULF >400K | SOOT+SO2 (sulfur tarnish) | AGBR.cpp | 1/200 |
| 17 | AGIO (daylight) | SILV (photolysis, slowest; halogen escapes) | AGIO.cpp | 1/500 daylight |
| 18 | AGIO+THIO | SALT+SALT (fixer barely works) | AGIO.cpp | 1/500 |
| 19 | AGIO+H2S | SOOT+ACID (tarnish) | AGIO.cpp | 1/50 |
| 20 | AGIO+ZINC | SILV+SALT (cementation, molten accepted) | AGIO.cpp | 1/100 |
| 21 | AGIO+HQON | SILV+ASH (developer, slow) | AGIO.cpp | 1/200 |
| 22 | AGIO+BLEA | SALT+SALT (bleach solubilises) | AGIO.cpp | 1/200 |
| 23 | AGIO (self) >1100K | SILV (decomposition, iodine escapes) | AGIO.cpp | 1/100 |
| 24 | PRUS+BASE | OCHR+SALT (alkali destruction) | PRUS.cpp | 1/20 |
| 25 | PRUS+KOH | OCHR+SALT (alkali destruction) | PRUS.cpp | 1/20 |
| 26 | PRUS+SODC | OCHR+CO2 (weak alkali, slow) | PRUS.cpp | 1/200 |
| 27 | PRUS+BLEA | ASH+SALT (bleach fading) | PRUS.cpp | 1/50 |
| 28 | PRUS+OZON | ASH+O2 (ozone fading) | PRUS.cpp | 1/200 |
| 29 | PRUS+PERM | ASH+ASH (oxidation) | PRUS.cpp | 1/100 |
| 30 | PRUS+HQON | ASH+ASH (Prussian white proxy) | PRUS.cpp | 1/200 |
| 31 | PRUS (self) >600K | HEMA+CO2 spawn (decomposition) | PRUS.cpp | 1/50 |
| 32 | PDIC (self) >700K | ASH+O2 spawn (decomposition) | PDIC.cpp | 1/100 |
| 33 | PDIC+ETOH | ASH+ACOH (breathalyser oxidation) | PDIC.cpp | 1/20 |
| 34 | PDIC+GLUC | ASH+CO2 (sugar oxidation) | PDIC.cpp | 1/50 |
| 35 | PDIC+H2S | ASH+SULF (reduction) | PDIC.cpp | 1/50 |
| 36 | PDIC+SO2 | ASH+SALT (reduction) | PDIC.cpp | 1/50 |
| 37 | PDIC+THIO | ASH+SALT (reduction) | PDIC.cpp | 1/50 |
| 38 | PDIC+BASE | SALT+WATR (chromate conversion) | PDIC.cpp | 1/20 |
| 39 | PDIC+GELT | FILM+ASH (gum-dichromate hardening) | PDIC.cpp | 1/100 |
| 40 | HQON (self) >550K | SOOT+CO2 spawn (pyrolysis) | HQON.cpp | 1/50 |
| 41 | HQON+BASE | ASH+WATR (alkaline air oxidation) | HQON.cpp | 1/50 |
| 42 | HQON+BLEA | ASH+SALT (bleach oxidation) | HQON.cpp | 1/20 |
| 43 | HQON+OZON | ASH+O2 (ozone oxidation) | HQON.cpp | 1/50 |
| 44 | HQON+AGNO | ASH+SILV (silver mirror reduction) | HQON.cpp | 1/50 |
| 45 | HQON+PERM | ASH+ASH (oxidation) | HQON.cpp | 1/50 |
| 46 | HQON+PDIC | ASH+ASH (dichromate redox) | HQON.cpp | 1/50 |
| 47 | GELT+WATR | GEL+WATR (swelling, water kept) | GELT.cpp | 1/50 |
| 48 | GELT+AGBR | FILM+FILM (emulsion coating) | GELT.cpp | 1/100 |
| 49 | GELT+AGCL | FILM+FILM (chloride emulsion) | GELT.cpp | 1/200 |
| 50 | GELT+BASE >350K | SALT+WATR (alkaline hydrolysis) | GELT.cpp | 1/100 |
| 51 | GELT+ACID | SALT+WATR (acid hydrolysis) | GELT.cpp | 1/100 |
| 52 | GELT+BLEA | ASH+SALT (bleach damage) | GELT.cpp | 1/50 |
| 53 | GELT+OZON | ASH+O2 (ozone damage) | GELT.cpp | 1/200 |
| 54 | GELT (self) >550K | SOOT+AMMO spawn (protein pyrolysis) | GELT.cpp | 1/50 |
| 55 | FILM (daylight) | SOOT (fogging/exposure) | FILM.cpp | 1/100 daylight |
| 56 | FILM+HQON | SOOT+ASH (development) | FILM.cpp | 1/50 |
| 57 | FILM+THIO | PETE+SALT (fixing clears to base) | FILM.cpp | 1/50 |
| 58 | FILM+BLEA | PETE+SALT (bleach strips image) | FILM.cpp | 1/100 |
| 59 | FILM+BASE | ASH+SALT (alkali strips emulsion) | FILM.cpp | 1/200 |
| 60 | FILM+WATR | GELT+WATR (soaking strips, water kept) | FILM.cpp | 1/500 |
| 61 | FILM+OZON | ASH+O2 (ozone ageing) | FILM.cpp | 1/500 |
| 62 | FILM (self) >600K | SOOT+CO2 spawn (burning base) | FILM.cpp | 1/50 |
| 63 | SILV+CHLO | AGCL+AGCL (chlorine tarnish) | SILV.cpp | 1/100 |
| 64 | BROM+SILV | AGBR+AGBR (molten SILV accepted) | BROM.cpp | 1/100 |
| 65 | IODN+SILV | AGIO+AGIO (iodine tarnish, slowest) | IODN.cpp | 1/200 |
| 66 | LETH+POTA >500K | PRUS+SALT (blood-and-potash route) | LETH.cpp | 1/100 |
| 67 | CHRM+KOH >600K | PDIC+SALT (alkaline oxidative roast) | CHRM.cpp | 1/50 |
| 68 | BENZ+HPOX | HQON+WATR (hydroxylation) | BENZ.cpp | 1/200 |
| 69 | LETH+WATR >340K | GELT+WATR (gelatin extraction, water kept) | LETH.cpp | 1/100 |

AGIO/HQON have 7 interactions, the other six 8
each. Formation: AGCL from AGNO+chloride (product
upgrade) and SILV+CHLO, AGBR from BROM+SILV, AGIO
from IODN+SILV, PRUS from LETH+POTA calcination,
PDIC from CHRM+KOH roast, HQON from BENZ+HPOX,
GELT from hot LETH+WATR extraction, FILM from
GELT+halide coating and PDIC+GELT hardening; no
orphans, none purely seeded.

## System deepened: photochemistry — daylight as a reagent

The colour chain (v0.20) reaches light itself. The
existing `HasDaylight` proxy (RealisticChemistry.h
§22, previously only CHLO+H2 and PLNT growth) becomes
the photographic reagent: silver halides and FILM
photolyse/fog only with open sky above or an adjacent
PHOT, so a sealed dark box preserves them and open
air ruins them — darkroom storage as a game mechanic,
with the sensitivity ladder AGBR 1/100 > AGCL 1/200 >
AGIO 1/500 (FILM 1/100). The solubility ladder runs
the other way through fixer and ammonia: THIO clears
AGCL 1/20 > AGBR 1/50 > AGIO 1/500, AMMO dissolves
AGCL, barely touches AGBR and does nothing to AGIO
(the textbook distinction), while water/brine/acid do
nothing to any of them (Ksp ladder). The full
photographic workflow closes: GELT (extracted from
LETH in hot water) coats AGBR/AGCL into FILM, HQON
develops halides/FILM to silver (SOOT image proxy on
film), THIO fixes FILM back to its PETE base, BLEA
strips the image to base, PDIC hardens GELT
(gum-dichromate, light step compressed) and oxidises
ETOH (breathalyser) orange-to-green. PRUS inverts
ULTR: acid- and light-fast, alkali-destroyed — the
cyanotype washing rule. Neutral parcels, no pH
change; thermal table gained the 8 v0.21 rows.
Daylight scans run only after a chance roll passes
(CHLO pattern), so cost is bounded per event.

## Dead-gate check

- All 8 new elements ITH: every hot gate
  (350–1100 K) reachable ✓.
- Partner-side gates: ZINC (melt 693 K) and COPR
  (melt 1358 K) accepted as LAVA(ctype) in
  cementation; SILV (melt 1235 K) accepted as
  LAVA(ctype) in BROM/IODN formation; SULF/BASE/
  KOH/POTA (melt 1164 K at the 800 K gate)/CHRM
  (melt 2180 K at the 700 K gate) partners ITH or
  solid at their gates ✓.
- Ungated where the partner boils/melts low:
  ETOH (351 K), BENZ (353 K), WATR branches carry
  no hot gate except LETH+WATR extraction at
  340 K, below the 373 K boil ✓.
- Daylight branches have no temperature gate;
  chance is rolled before the HasDaylight scan ✓.
- Photolysis/decomposition halogen escapes untracked
  (no spawn): spawning it would let SILV + halogen
  re-form 2x halide and double mass in daylight —
  caught in the first v0.21 scene run (AGBR regrew
  1052 -> 1405) and fixed before commit.

Deliberate non-reactions: silver halides in
WATR/BRIN/ACID; AGIO in AMMO/BASE; PRUS in acid and
daylight; PDIC/HQON in WATR (dissolution parcel
kept); GELT in THIO/BRIN; FILM in ACID/BRIN (stop
bath). Proxies: ASH for Ag2O/Cr(III)/benzoquinone/
Prussian white, SOOT for Ag2S and developed silver
image, SALT for soluble silver complexes/chromate,
OCHR for iron(III) hydroxide, GEL for swollen
gelatin. Compressions: ferrocyanide intermediate in
PRUS formation, phenol intermediate in HQON
formation, air O2 in PDIC roast, light exposure in
gum-dichromate hardening, film base in emulsion
coating.

Loop note: FILM -> PETE (fixer/bleach) re-coats only
by spending GELT + halide; SILV -> halide -> SILV
spends halogen then fixer/developer/light; GELT ->
FILM -> GELT (soaking) spends halide. Nothing cycles
free.

## Build + headless tests (v0.21)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt` (v0.17 workaround reused:
  `PATH`/`PYTHONPATH` user site-packages,
  `PKG_CONFIG_PATH=/tmp/luapc` recreated pointing at
  the tpt-libs prebuilt bundle), `ninja -C build -j1
  powder`: **588/588, exit 0, 13m27s, binary 55 MB**
  (two later incremental rebuilds for the fixes below,
  exit 0). Runtime IDs from
  `build/src/ElementNumbers.h`: AGCL 348, AGBR 349,
  AGIO 350, PRUS 351, PDIC 352, HQON 353, GELT 354,
  FILM 355.
- **New-elements scene** (`run-v21-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28497 ->
  21425 (300) -> 20587 (600) -> 20453 (1200); all 8
  present at frame 1. Daylight photolysis plus
  fixer/developer attack: SILV 38 -> 3453, AGCL
  2722 -> 767, AGBR 2910 -> 733, AGIO 2726 -> 1455
  (sensitivity/solubility ladders in that order),
  PRUS 2724 -> 1511 with OCHR 219 (alkali
  destruction; acid block survives), PDIC 2724 ->
  471, HQON 3338 -> 1 (developer/alkali/bleach
  spent), GELT 2722 -> 962 with GEL 152 (swelling)
  and FILM 2725 -> 2614 (coating offsets fogging/
  fixing; PETE 20, SOOT 773 image/fogging).
  Screenshot `screenshot-v21-600.png`. Caveat:
  powders fall and rows mix; HQON/AGBR frame-1
  counts exceed seeding through GELT coating and
  block overlap. First run caught a mass-doubling
  loop (photolysis-spawned BROM re-formed 2xAGBR
  with SILV, AGBR regrew 1052 -> 1405); fixed by
  letting photolysis halogen escape untracked, and
  the rerun shows AGBR 773 -> 733 with BROM/IODN 0.
- **Micro scene** (`run-v21-micro/`, Xvfb, frame
  300, "done"): AGCL 12 -> 130 (SILV+CHLO and
  AGNO+SALT upgrade), AGIO 0 -> 37 (IODN+SILV),
  LETH 1366 -> 955, BENZ 682 -> 103 with HQON
  formation, GELT 889 -> 37 (coating/hardening),
  FILM 686 -> 552, SOOT 0 -> 177 (development/
  fogging). Caveat: AGBR/PRUS/PDIC net counts fall
  in this layout (photolysis, mixing, hardening
  consumption outpace formation).
- **Formation micro scene** (`run-v21-micro2/`,
  checkerboard-mixed, frame 300, "done"): PRUS
  0 -> 83 (LETH+POTA at 550 K), PDIC 0 -> 12
  (CHRM+KOH at 650 K), GELT 0 -> 47 (hot LETH+WATR
  extraction), SALT 0 -> 98. This scene caught the
  original 800/700 K formation gates sitting above
  the products' own decomposition gates (PRUS 0,
  PDIC 1); gates lowered to 500/600 K windows and
  rerun as above.
- **Efficiency:** 8 neighbour-scan updates, one new
  branch each in SILV/BROM/IODN/CHRM/BENZ scans and
  two in LETH, product-type change only in AGNO;
  daylight scans run only after a chance roll passes
  (bounded column scan per event, CHLO pattern);
  8 new `PropsForType` rows read once at cache
  build. No frame-time measurement (Xvfb
  render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.
