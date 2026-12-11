# REALISM — v0.20 new elements

v0.20 adds 8 new elements, appended after FATT in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.19 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Six
existing elements gain formation branches: HEMA,
KAOL, COPR, SULF, ETOH, SODC (1 each); TITN's
oxidation product is upgraded ASH -> TIOX (not
counted as a new reaction, ZIRC precedent).

## ID table

v0.19 ended at FATT = 339. v0.20: OCHR = **340**,
ULTR = 341, AZUR = 342, VERM = 343, TIOX = 344,
MADR = 345, LITM = 346, LITR = **347** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 340 | OCHR | powder | Yellow ochre, goethite FeO(OH) earth. Density ~3.0 g/cm³ (earth), cp ~0.65 J/g/K, k ~1 W/m/K, calcines to red hematite ~250–350 °C. | Mineral/pigment references; CRC Handbook |
| 341 | ULTR | powder | Ultramarine, Na₈₋₁₀Al₆Si₆O₂₄S₂₋₄. Density ~2.35 g/cm³, cp ~0.9 J/g/K, alkali-fast, acid releases H₂S. | Pigment references; CRC |
| 342 | AZUR | powder | Azurite, Cu₃(CO₃)₂(OH)₂. Density ~3.77 g/cm³, cp ~0.8 J/g/K, fizzes in acid, alters to malachite in damp. | Mineral references; CRC |
| 343 | VERM | powder | Vermilion/cinnabar, HgS. Density ~8.1 g/cm³, cp ~0.21 J/g/K, decomposes/sublimes ~580 °C, insoluble in cold HCl. | Mineral references; CRC |
| 344 | TIOX | powder | Titanium white, TiO₂ (anatase). Density ~4.0 g/cm³, cp ~0.69 J/g/K, melts ~1843 °C, anatase→rutile ~600–800 °C. | Pigment references; CRC |
| 345 | MADR | powder | Madder dye, alizarin. Density ~1.5 g/cm³, cp ~1.2 J/g/K, mordant dye, bleach/ozone-fugitive. | Dye references; CRC |
| 346 | LITM | powder | Blue litmus, lichen indicator (alkaline form), transition pH ~4.5–8.3. Density ~1.3 g/cm³, cp ~1.3 J/g/K. | Indicator references |
| 347 | LITR | powder | Red litmus (acid form), same carrier/properties as LITM. | Indicator references |

All eight are ITH powders (pigments/dyes decompose
or sublime rather than melting cleanly), so every
hot gate below is reachable. Deliberate limit, as
v0.18/v0.19.

## Reactions (68 new: 62 in the new elements + 6 integration)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | OCHR (self) >600K | HEMA+WTRV spawn (calcination to red ochre) | OCHR.cpp | 1/50 |
| 2 | OCHR+ACID | SALT+WATR (slow dissolution) | OCHR.cpp | 1/200 |
| 3 | OCHR+HSO4 | SALT+WATR (dissolution) | OCHR.cpp | 1/100 |
| 4 | OCHR+CMON >700K | MIRON+CO2 (furnace reduction) | OCHR.cpp | 1/50 |
| 5 | OCHR+ALUM >900K | MIRON+ASH (aluminothermic, molten accepted) | OCHR.cpp | 1/100 |
| 6 | OCHR+H2S | FESU+WTRV (sulfide darkening) | OCHR.cpp | 1/200 |
| 7 | OCHR+SO2 | SALT+WATR (acid-rain attack) | OCHR.cpp | 1/500 |
| 8 | ULTR+ACID | ASH+H2S (acid destruction) | ULTR.cpp | 1/20 |
| 9 | ULTR+HSO4 | SALT+SO2 (oxidising acid) | ULTR.cpp | 1/20 |
| 10 | ULTR+ACOH | ASH+H2S (vinegar attack) | ULTR.cpp | 1/200 |
| 11 | ULTR (self) >1100K | ASH+SO2 spawn (thermal breakdown) | ULTR.cpp | 1/100 |
| 12 | ULTR+O2 >900K | ASH+SO2 (roasting) | ULTR.cpp | 1/100 |
| 13 | ULTR+BLEA | ASH+SALT (oxidative fading) | ULTR.cpp | 1/200 |
| 14 | ULTR+PERM | ASH+SALT (permanganate oxidation) | ULTR.cpp | 1/100 |
| 15 | AZUR (self) >600K | CUOX+CO2 spawn (decomposition) | AZUR.cpp | 1/50 |
| 16 | AZUR+ACID | SALT+CO2 (acid fizz) | AZUR.cpp | 1/20 |
| 17 | AZUR+HSO4 | CUSO+CO2 (copper sulfate) | AZUR.cpp | 1/20 |
| 18 | AZUR+ACOH | SALT+CO2 (vinegar attack) | AZUR.cpp | 1/100 |
| 19 | AZUR+WATR | MALA+WATR (damp alteration, water kept) | AZUR.cpp | 1/500 |
| 20 | AZUR+BASE | CUOX+SALT (alkali conversion) | AZUR.cpp | 1/200 |
| 21 | AZUR+AMMO | SALT+WATR (tetraammine dissolution proxy) | AZUR.cpp | 1/50 |
| 22 | AZUR+FATT | MALA+FATT (oil greening, binder kept) | AZUR.cpp | 1/500 |
| 23 | VERM (self) >850K | MERC+SO2 spawn (decomposition) | VERM.cpp | 1/50 |
| 24 | VERM+O2 >700K | MERC+SO2 (roasting to mercury) | VERM.cpp | 1/50 |
| 25 | VERM+IRON >600K | MERC+FESU (iron retort) | VERM.cpp | 1/100 |
| 26 | VERM+CAO >700K | MERC+SALT (lime retort) | VERM.cpp | 1/100 |
| 27 | VERM+H2 >600K | MERC+H2S (hydrogen reduction) | VERM.cpp | 1/100 |
| 28 | VERM+HNO3 >400K | SALT+SO2 (hot oxidising acid) | VERM.cpp | 1/500 |
| 29 | VERM+BLEA | 2xSALT (bleach oxidation) | VERM.cpp | 1/200 |
| 30 | VERM+CHLO | SALT+ACID (chlorination) | VERM.cpp | 1/200 |
| 31 | TIOX (self) >900K | RUTI (anatase→rutile) | TIOX.cpp | 1/200 |
| 32 | TIOX+HFAC | SALT+WATR (HF dissolution) | TIOX.cpp | 1/50 |
| 33 | TIOX+HSO4 >450K | SALT+WATR (sulfate process) | TIOX.cpp | 1/200 |
| 34 | TIOX+BASE >600K | SALT+WATR (alkali fusion) | TIOX.cpp | 1/200 |
| 35 | TIOX+ALUM >1000K | TITN+ASH (aluminothermic, molten accepted) | TIOX.cpp | 1/100 |
| 36 | TIOX+MAGN >1000K | TITN+MGOX (magnesiothermic, molten accepted) | TIOX.cpp | 1/50 |
| 37 | TIOX+CHLO >900K | SALT+O2 (chloride process proxy) | TIOX.cpp | 1/100 |
| 38 | TIOX+OZON | TIOX+O2 (photocatalytic, pigment kept) | TIOX.cpp | 1/100 |
| 39 | MADR (self) >550K | SOOT+CO2 spawn (pyrolysis) | MADR.cpp | 1/50 |
| 40 | MADR+O2 >500K | CO2+WTRV (burning) | MADR.cpp | 1/50 |
| 41 | MADR+BLEA | ASH+SALT (bleach fading) | MADR.cpp | 1/20 |
| 42 | MADR+OZON | ASH+O2 (ozone fading) | MADR.cpp | 1/50 |
| 43 | MADR+BASE | SALT+WATR (alkaline dissolution) | MADR.cpp | 1/100 |
| 44 | MADR+WOOL | 2xWOOL (mordant dyeing, fibre kept) | MADR.cpp | 1/100 |
| 45 | MADR+COTT | 2xCOTT (poor cellulose uptake) | MADR.cpp | 1/500 |
| 46 | MADR+ALUM | OCHR+SALT (red lake, OCHR proxy) | MADR.cpp | 1/100 |
| 47 | LITM+ACID | LITR+SALT (turns red) | LITM.cpp | 1/10 |
| 48 | LITM+HSO4 | LITR+SALT (turns red) | LITM.cpp | 1/10 |
| 49 | LITM+HNO3 | LITR+SALT (turns red) | LITM.cpp | 1/20 |
| 50 | LITM+ACOH | LITR+WATR (weak acid turns red) | LITM.cpp | 1/50 |
| 51 | LITM+CITR | LITR+WATR (citric turns red) | LITM.cpp | 1/100 |
| 52 | LITM+BLEA | ASH+SALT (destroyed, not flipped) | LITM.cpp | 1/20 |
| 53 | LITM+OZON | ASH+O2 (fading) | LITM.cpp | 1/100 |
| 54 | LITM+O2 >500K | CO2+WTRV (burning) | LITM.cpp | 1/50 |
| 55 | LITR+BASE | LITM+SALT (turns blue) | LITR.cpp | 1/10 |
| 56 | LITR+KOH | LITM+SALT (turns blue) | LITR.cpp | 1/10 |
| 57 | LITR+CALH | LITM+SALT (limewater turns blue) | LITR.cpp | 1/20 |
| 58 | LITR+SODC | LITM+CO2 (washing soda turns blue) | LITR.cpp | 1/50 |
| 59 | LITR+AMMO | LITM+WATR (ammonia vapour test) | LITR.cpp | 1/50 |
| 60 | LITR+BLEA | ASH+SALT (destroyed, not flipped) | LITR.cpp | 1/20 |
| 61 | LITR+OZON | ASH+O2 (fading) | LITR.cpp | 1/100 |
| 62 | LITR+O2 >500K | CO2+WTRV (burning) | LITR.cpp | 1/50 |
| 63 | HEMA+WATR | OCHR+WATR (weathering to ochre) | HEMA.cpp | 1/500 |
| 64 | KAOL+SODC >900K | ULTR+SALT (ultramarine furnace) | KAOL.cpp | 1/100 |
| 65 | COPR+CO2 | AZUR+WATR (patina growth) | COPR.cpp | 1/500 |
| 66 | SULF+MERC >505K | 2xVERM (vermilion dry process) | SULF.cpp | 1/50 |
| 67 | ETOH+PLNT | MADR+PLNT (madder extraction, plant kept) | ETOH.cpp | 1/200 |
| 68 | SODC+PLNT | LITM+PLNT (litmus fermentation, plant kept) | SODC.cpp | 1/500 |

OCHR/ULTR have 7 interactions, the other six 8
each. Formation: OCHR from HEMA weathering, ULTR
from KAOL+SODC furnace, AZUR from COPR patina,
VERM from SULF+MERC, TIOX from TITN oxidation
(product upgrade), MADR from ETOH extraction of
PLNT, LITM from SODC+PLNT fermentation, LITR from
LITM+acid; no orphans, none purely seeded.

## System deepened: colour chemistry — pigment permanence and pH indication

The materials chain reaches colour. Pigment
permanence is a structural ladder exactly as
polymer ageing (v0.18) and fibre identity (v0.19)
were: OCHR and TIOX ignore alkali, bleach, ozone
and water (fresco/oil-fast mineral pigments) and
yield only to acid slowly (OCHR) or to HF/hot
fusion/furnace reduction (TIOX); ULTR is alkali-
fast but acid collapses its sulfide cage venting
H2S, even vinegar at 1/200; AZUR is a carbonate,
so every acid fizzes CO2 out of it and damp alone
alters it to green MALA (greened azurite skies);
VERM ignores cold acid/alkali but roasts back to
MERC — pigment and ore in one — and oxidising
BLEA/CHLO solubilise it; MADR, the organic dye,
fades in BLEA at 1/20 and OZON at 1/50 where the
mineral reds persist, dyes WOOL five times faster
than COTT (mordant/protein-fibre identity), and
precipitates with ALUM as a red lake. Calcination
closes the oldest pigment loop: yellow OCHR fires
to red HEMA, HEMA weathers back at 1/500. TIOX
anneals to RUTI, tying the pigment back to the
v0.15 ore, and its photocatalytic surface
decomposes OZON without being consumed. The pH
system (v0.9–v0.14 parcels) becomes visible:
LITM/LITR are a reversible indicator pair whose
rate table is the transition — strong acids flip
LITM red at 1/10, weak ACOH/CITR slower, strong
alkali flips LITR blue at 1/10, weak CALH/SODC/
AMMO slower — while the wrong side, water and
brine do nothing, and BLEA/OZON destroy the
chromophore instead of flipping it. Neutral
parcels, so no `DefaultPH` change; thermal table
gained the 8 v0.20 rows. Reaction-site arithmetic
only, no per-frame cost beyond neighbour scans
(six existing scans gain one branch each).

## Dead-gate check

- All 8 new elements ITH powders: every hot gate
  (400–1100 K) reachable ✓.
- Partner-side gates: ALUM (melt 933 K) and MAGN
  (melt 923 K) accepted as LAVA(ctype) at the
  900/1000 K gates ✓; IRON (melt 1811 K) at 600 K
  ✓; BASE/CHLO/CAO/CMON/H2/O2/HNO3 partners ITH
  ✓; SULF+MERC inherits SULF's >505 K scan gate,
  MERC is ITH ✓; KAOL+SODC 900 K, both ITH ✓.
- Ungated where the partner boils/melts low:
  HFAC (385 K), BLEA (373 K), FATT (620 K), WATR,
  ACOH, PLNT (burns 573 K), ETOH (351 K) branches
  carry no hot gate ✓.
- MERC products at 600–850 K are liquid parcels
  (MERC is ITH in-game; real Hg would vapourise —
  documented limit in VERM.cpp).

Deliberate non-reactions: OCHR/TIOX in BASE/BLEA/
OZON/WATR/BRIN; ULTR in alkali (fresco-fast);
VERM in cold ACID/BASE; MADR in cold WATR/ACID
(yellow shift not modelled); LITM in alkali,
LITR in acid (stays its colour — the point);
AZUR in BRIN/OZON/BLEA. Vermilion light-darkening
to metacinnabar not modelled (no photon-dose
state). Proxies: ASH for ultramarine silicate
residue, SALT for soluble mercury/copper salts and
TiCl4, OCHR for madder red lake, dyed-fibre
particles for MADR uptake, SALT/WATR for spent
acid/alkali parcels in indication (a real indicator
drop consumes negligible acid — parcel limit).

Loop note: OCHR<->HEMA spends heat then 1/500
weathering; VERM<->MERC+SULF spends furnace heat
either way; LITM<->LITR spends an acid then an
alkali parcel per flip; TIOX->RUTI is one-way
annealing. Nothing cycles free.

## Build + headless tests (v0.20)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2
  -Dstatic=prebuilt` (v0.17 workaround reused:
  `PATH`/`PYTHONPATH` to the user site-packages for
  meson/ninja, `PKG_CONFIG_PATH=/tmp/luapc` pointing
  at the tpt-libs prebuilt bundle; the VM still
  lacks system lua5.2/libcurl dev packages),
  `ninja -C build -j1 powder`: **580/580, exit 0,
  13m09s, binary 54 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: OCHR 340, ULTR 341,
  AZUR 342, VERM 343, TIOX 344, MADR 345, LITM 346,
  LITR 347.
- **New-elements scene** (`run-v20-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28489 ->
  23939 (300) -> 23372 (600) -> 22668 (1200); all 8
  present at frame 1 (2724-2730 each). Permanence
  ordering is the result: VERM 2730 -> 2566 and
  TIOX 2729 -> 2433 persist (cold-acid/alkali
  non-reactions; RUTI 0 -> 75 from anatase
  annealing, MERC only 7, contact-limited
  roasting), AZUR -> 2141 with CO2 519 (carbonate
  fizz), ULTR -> 1520 with H2S 210 already at
  frame 1 (acid cage collapse is fast), OCHR ->
  1695 with HEMA 0 -> 275 (calcination; MIRON 0,
  CMON gas escapes the hot block), MADR -> 1042
  (bleach/ozone fading + dyeing), LITM 2724 ->
  1667 and LITR 2726 -> 1790 (flipping both ways
  plus bleach destruction), SALT 2544. Screenshot
  `screenshot-v20-600.png`. Caveat: powders fall
  and rows mix, so WOOL/COTT counts fall through
  contact with acid/base rows below, not dyeing
  alone.
- **Micro scene** (`run-v20-micro/`, Xvfb, frame
  300, "done"): formation all visible — OCHR
  0 -> 29 (HEMA weathering, HEMA 683 -> 651),
  AZUR 0 -> 3 (COPR patina, 1/500 as designed),
  VERM 0 -> 37 (SULF+MERC dry process), TIOX
  0 -> 36 (TITN oxidation upgrade), LITM 5 -> 120
  (LITR+BASE flip plus SODC fermentation; LITR
  673 -> 155), ETOH 682 -> 17 (extraction plus
  dilution), ULTR net 1359 -> 857 (acid-block
  destruction outpaces KAOL+SODC formation),
  MADR net 1367 -> 196 (dyeing/fading/mixing),
  SALT 0 -> 564. Caveat: total falls 10583 ->
  8278 as gases escape and powders mix between
  rows.
- **Efficiency:** 8 neighbour-scan updates, one
  new branch each in HEMA/KAOL/COPR/SULF/ETOH/SODC
  scans, thermal rows read once at cache build.
  No frame-time measurement (Xvfb render-bound);
  no speedup or slowdown claimed. See
  EFFICIENCY.md.
