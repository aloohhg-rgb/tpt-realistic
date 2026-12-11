# REALISM — v0.8 new elements

v0.8 adds 8 new elements, appended after KOH in
`src/simulation/elements/meson.build` (list order = ID order,
so all existing IDs are unchanged and old saves still load).
Each element follows the v0.3–v0.7 pattern exactly: one
element `.cpp` file, registration only in the meson.build
list (ElementNumbers and ElementClasses are generated from
that list by Meson — no manual edit needed or made), `//@ ...`
comments on every reaction line, real approximate properties
with sources in the file header comment.

## ID table

Base game: 195 entries. v0.2 (11): RUST = 195 … CNCR = 205.
v0.3 (8): SULF = 206 … GYPS = 213. v0.4 (6): TITN = 215 …
ETHN = 220 (runtime IDs; see the off-by-one note in
REALISM-elements-v07.md). v0.5 (7): COPR = 221 … SODM = 227.
v0.6 (9): TIN = 228 … KNO3 = 236. v0.7 (7): ETOV = 237 …
KOH = 243. v0.8 (8): IODN = **244**, H2S = 245, ANTM = 246,
BARI = 247, NH4C = 248, FERO = 249, CMON = 250, GLUC = **251**
(ID = list index + 1 throughout, because the `disabler()`
entry occupies ID 146). Verified by counting the meson.build
list: 251 quoted entries, all unique, last eight in the order
IODN, H2S, ANTM, BARI, NH4C, FERO, CMON, GLUC; runtime IDs
re-verified from `build/src/ElementNumbers.h` after the build
(see Verification).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 244 | IODN | solid | Iodine, I₂. Density ~4.93 g/cm³, mp 113.7 °C (386.85 K), bp 184.3 °C (457.4 K), cp ~0.214 J/g/K, k ~0.449 W/m/K. Solid halogen completing CHLO (gas) / BROM (liquid); weakest halogen oxidiser. | CRC Handbook; NIST Chemistry WebBook |
| 245 | H2S | gas | Hydrogen sulfide, H₂S. Density ~1.36 kg/m³ STP (heavier than air), bp −60.3 °C (212.8 K), cp ~1.01 J/g/K, k ~0.013 W/m/K, flammable 4.3–46 %, auto-ignition 260 °C (533 K), highly toxic. | CRC Handbook; NIST Chemistry WebBook |
| 246 | ANTM | solid metal | Antimony, Sb. Density ~6.70 g/cm³, mp 630.6 °C (903.78 K), bp 1587 °C (1860 K), cp ~0.207 J/g/K, k ~24.4 W/m/K. Brittle metalloid; ore is stibnite Sb₂S₃. | CRC Handbook; NIST Chemistry WebBook |
| 247 | BARI | solid metal | Barium, Ba. Density ~3.51 g/cm³, mp 727 °C (1000 K), bp 1897 °C (2170 K), cp ~0.204 J/g/K, k ~18.4 W/m/K. Heaviest stable group-2 metal in the fork (MAGN < STRN < BARI reactivity). | CRC Handbook; NIST Chemistry WebBook |
| 248 | NH4C | powder | Ammonium chloride / sal ammoniac, NH₄Cl. Density ~1.53 g/cm³, dissociates/sublimes 338 °C (611 K, no melt), cp ~1.57 J/g/K. Laboratory ammonia source. | CRC Handbook; NIST Chemistry WebBook |
| 249 | FERO | powder | Iron(III) oxide / hematite, Fe₂O₃. Density ~5.24 g/cm³, decomposes ~1565 °C (1838 K, no melt), cp ~0.65 J/g/K, k ~12 W/m/K. Iron ore and red pigment; distinct from hydrated RUST. | CRC Handbook; NIST Chemistry WebBook |
| 250 | CMON | gas | Carbon monoxide, CO. Density ~1.14 kg/m³ STP (≈ air), bp −191.5 °C (81.6 K), cp ~1.04 J/g/K, k ~0.025 W/m/K, flammable 12.5–74 %, auto-ignition 609 °C (882 K), highly toxic. | CRC Handbook; NIST Chemistry WebBook |
| 251 | GLUC | powder | Glucose, C₆H₁₂O₆. Density ~1.54 g/cm³, mp 146 °C (419 K) with decomposition (no melt transition), cp ~1.2 J/g/K. Cell fuel; fermented by yeast. | CRC Handbook; NIST Chemistry WebBook |

## Reactions (35 new)

| # | Equation | In-game mapping | File | Rate / gate |
|---|----------|-----------------|------|-------------|
| 1 | H₂ + I₂ → 2 HI | IODN + H₂ → 2×ACID (HI proxy) | IODN.cpp | 1/50, >380 K |
| 2 | 2 Na + I₂ → 2 NaI | IODN + SODM → 2×SALT | IODN.cpp | 1/20 |
| 3 | Fe + I₂ → FeI₂ | IODN + IRON → 2×SALT (Fe(II), iodine too weak for Fe(III)) | IODN.cpp | 1/100 |
| 4 | 2 Al + 3 I₂ → 2 AlI₃ | IODN + ALUM → 2×SALT | IODN.cpp | 1/50 |
| 5 | 2 H₂S + 3 O₂ → 2 SO₂ + 2 H₂O | H2S + O₂ → SO2 + WTRV | H2S.cpp | 1/20, >533 K |
| 6 | H₂S + Cl₂ → S + 2 HCl | H2S + CHLO → SULF + ACID | H2S.cpp | 1/20 |
| 7 | 2 Ag + H₂S → Ag₂S + H₂ | H2S + SILV → SOOT (Ag₂S) + H₂ (tarnish) | H2S.cpp | 1/100 |
| 8 | Fe + H₂S → FeS + H₂ | H2S + IRON → SOOT (FeS) + H₂ (sour corrosion) | H2S.cpp | 1/100 |
| 9 | H₂S + NaOH → NaHS + H₂O | H2S + BASE → SALT (NaHS) + WATR (gas sweetening) | H2S.cpp | 1/20 |
| 10 | 4 Sb + 3 O₂ → 2 Sb₂O₃ | ANTM + O₂ → 2×ASH | ANTM.cpp | 1/100, >800 K |
| 11 | 2 Sb + 3 Cl₂ → 2 SbCl₃ | ANTM + CHLO → 2×SALT | ANTM.cpp | 1/50 |
| 12 | 2 Sb + 3 Br₂ → 2 SbBr₃ | ANTM + BROM → 2×SALT | ANTM.cpp | 1/50 |
| 13 | 2 Sb + 3 S → Sb₂S₃ | ANTM + SULF → 2×SOOT (stibnite) | ANTM.cpp | 1/100, >700 K |
| 14 | Ba + 2 H₂O → Ba(OH)₂ + H₂ | BARI + WATR → BASE + H₂, both 450 K | BARI.cpp | 1/10 |
| 15 | Ba + 2 HCl → BaCl₂ + H₂ | BARI + ACID → H₂ + SALT | BARI.cpp | 1/5 |
| 16 | 2 Ba + O₂ → 2 BaO | BARI + O₂ → 2×ASH, no gate (rapid tarnish) | BARI.cpp | 1/20 |
| 17 | Ba + CO₂ → BaO + C | BARI + CO₂ → ASH + SOOT (burns in CO₂) | BARI.cpp | 1/50, >900 K |
| 18 | NH₄Cl → NH₃ + HCl | NH4C → AMMO or ACID (ensemble 1:1) | NH4C.cpp | 1/100, >600 K |
| 19 | NH₄Cl + NaOH → NH₃ + NaCl + H₂O | NH4C + BASE → AMMO + SALT | NH4C.cpp | 1/20 |
| 20 | NH₄Cl + KOH → NH₃ + KCl + H₂O | NH4C + KOH → AMMO + SALT | NH4C.cpp | 1/20 |
| 21 | 2 NH₄Cl + CaO → CaCl₂ + 2 NH₃ + H₂O | NH4C + CAO → AMMO + CACL | NH4C.cpp | 1/50 |
| 22 | NH₄Cl(s) → NH₄Cl(aq) | NH4C + WATR → 2×SLTW | NH4C.cpp | 1/100 |
| 23 | Fe₂O₃ + 2 Al → Al₂O₃ + 2 Fe | FERO + ALUM/LAVA(ALUM) → MIRON + ASH, both 2400 K (thermite) | FERO.cpp | 1/20, >1000 K |
| 24 | Fe₂O₃ + 3 H₂ → 2 Fe + 3 H₂O | FERO + H₂ → IRON + WTRV (green steel) | FERO.cpp | 1/100, >700 K |
| 25 | Fe₂O₃ + 3 C → 2 Fe + 3 CO | FERO + COAL → MIRON + CO2 (CO compressed) | FERO.cpp | 1/100, >1100 K |
| 26 | Fe₂O₃ + 6 HCl → 2 FeCl₃ + 3 H₂O | FERO + ACID → SALT + WATR | FERO.cpp | 1/200 |
| 27 | 2 CO + O₂ → 2 CO₂ | CMON + O₂ → 2×CO2 | CMON.cpp | 1/20, >882 K |
| 28 | Fe₂O₃ + 3 CO → 2 Fe + 3 CO₂ | CMON + FERO → CO2 + IRON (blast furnace) | CMON.cpp | 1/50, >700 K |
| 29 | CO + H₂O → CO₂ + H₂ | CMON + WTRV → CO2 + H2 (water-gas shift) | CMON.cpp | 1/200, >700 K |
| 30 | CO + H₂O₂ → CO₂ + H₂O | CMON + HPOX → CO2 + WATR | CMON.cpp | 1/50 |
| 31 | C₆H₁₂O₆ → char + volatiles | GLUC → SOOT (caramelisation/charring) | GLUC.cpp | 1/200, >450 K |
| 32 | C₆H₁₂O₆ → 2 C₂H₅OH + 2 CO₂ | GLUC + YEST → ETOH or CO2, YEST unchanged (fermentation) | GLUC.cpp | 1/200 |
| 33 | C₆H₁₂O₆(s) → C₆H₁₂O₆(aq) | GLUC + WATR → 2×WATR (sugar water, not SLTW) | GLUC.cpp | 1/100 |
| 34 | C₆H₁₂O₆ → 6 C + 6 H₂O | GLUC + ACID → SOOT + WATR (acid dehydration) | GLUC.cpp | 1/100 |
| 35 | C₆H₁₂O₆ + 12 H₂O₂ → 6 CO₂ + 18 H₂O | GLUC + HPOX → CO2 + WATR | GLUC.cpp | 1/100 |

Every new element has 4–5 interactions (IODN 4, H2S 5,
ANTM 4, BARI 4, NH4C 5, FERO 5 counting #28, CMON 4,
GLUC 5); no orphans. Phase changes: IODN/ANTM/BARI melt to
LAVA(ctype) at their real melting points; H2S/CMON are
flammable gases with auto-ignition gates; NH4C/FERO/GLUC
decompose instead of melting (ITH).

## Dead-gate check (every temperature gate reachable)

The engine runs `TransitionPhase()` before `update()`, so a
gate above the element's own melt/boil transition is dead
code (v0.7 audit). All v0.8 gates:

- IODN + H₂ gate 380 K < melt 386.85 K ✓ (compressed from
  the real heated-equilibrium temperature, documented).
- H2S combustion 533 K, HighTemperature = ITH ✓.
- ANTM + O₂ 800 K and + SULF 700 K < melt 903.78 K ✓.
- BARI + CO₂ 900 K < melt 1000.15 K ✓.
- NH4C dissociation 600 K, ITH (dissociates 611 K) ✓.
- FERO thermite 1000 K / H₂ 700 K / COAL 1100 K, ITH
  (decomposes 1838 K) ✓; the aluminium neighbour is accepted
  solid or as LAVA(ctype ALUM), so requiring solid ALUM
  above its 933.47 K melt is avoided.
- CMON combustion 882 K / FERO 700 K / shift 700 K, ITH ✓.
- GLUC charring 450 K, ITH (decomposes on melting, 419 K) ✓.

Deliberate non-reactions, documented in headers: ANTM in
water/dilute acid (below hydrogen, like COPR/BISM); iodine
sublimation vapour not tracked (no vapour element, PT_GAS
is flammable — BROM precedent); CMON + CHLO (phosgene) not
implemented; NH4C endothermic dissolving cooling not
modelled; photosynthesis does not make GLUC.

Proxies, stated in every header: SALT for soluble
iodides/chlorides/bromides/NaHS/FeCl₃; ASH for Sb₂O₃/BaO/
Al₂O₃; SOOT for Ag₂S/FeS/Sb₂S₃/carbon char; ACID for
HI/HCl; BASE for Ba(OH)₂(aq); SLTW for dissolved NH₄Cl;
WATR for sugar water; ensemble 1:1 splits for NH4C
dissociation and GLUC fermentation (one particle cannot
become two products).

No loop risk: no product regenerates its own reactant
(ACID/SALT/ASH/SOOT/BASE/H₂/CO₂/MIRON/IRON/AMMO/CACL/SLTW/
WATR/ETOH never turn back into the v0.8 element that made
them; YEST is a catalyst but GLUC is consumed; thermite
products do not regenerate FERO or ALUM).

## Realism system deepened: thermal table completed

`PropsForType` in `src/simulation/RealisticThermal.h` gained
24 rows: the 16 v0.6/v0.7 elements (TIN…KOH), which those
rounds never added and which therefore used the iron-like
`FallbackProps` (e.g. TIN k ≈ 0.3 instead of the real 67,
CH4/ETOV gases with iron-like ρ·cp), plus the 8 v0.8
elements. Values are the same CRC/NIST approximate class as
the existing rows. The per-pair exchange table is cached
once at first use, so extra rows cost nothing per frame;
conduction ordering for those 24 elements now follows real
diffusivities instead of the fallback. FIRE/PLSM/SMKE/EXOT
remain deliberately on the fallback (fire-behaviour change,
documented in the table comment since v0.6).

## Test scene

`run-v8-new/autorun.lua` (with `powder.pref` copied from
`run-v7-new/`): eight rows, reactant ellipses overlapping the
new-element ellipse (v0.7 smoke-scene lesson: `createParts`
draws an ellipse of radii, and a gap means no adjacency).
Hot gates are exercised by single-pass Lua thermostats
(ANTM 820 K, hot NH4C 620 K, thermite FERO 1050 K, CMON
900 K and 750 K, H2S 560 K). Counts for the 8 new elements
plus 17 product/watch types print at frames 1/300/600/1200,
screenshot at frame 600, `done` at frame 1200. Total parts
stay well under the 30000-slot snapshot loop.

## Verification

- Build: Meson 1.12.1 (`~/.local/bin`, `PYTHONPATH` to user
  site-packages), `meson setup build --buildtype=plain
  -Dcan_install=no -Dlua=lua5.2`, `ninja -C build -j1 powder`:
  **exit 0, binary 14 MB**. The first build was interrupted
  by a VM restart after 91 objects (apt-installed dev
  libraries were lost and reinstalled by the os-intent
  replay); the resumed build completed **383/383 targets in
  9m23s**. Runtime IDs verified from
  `build/src/ElementNumbers.h`: IODN 244, H2S 245, ANTM 246,
  BARI 247, NH4C 248, FERO 249, CMON 250, GLUC 251.
- New-elements scene (`run-v8-new/`, Xvfb, frames
  1/300/600/1200): reached frame 1200, "done", no crash.
  Frame 1 total 18525 (all 8 new elements present:
  IODN 1767, H2S 2448, ANTM 1770, BARI 1212, NH4C 2306,
  FERO 1771, CMON 1603, GLUC 2316); frame 600 total 16584,
  frame 1200 total 16480. Products by frame 1200: SALT 1002,
  ASH 214, SOOT 727, AMMO 524, SO2 167, SULF 199, H2 188,
  CO2 252 — oxidation, scrubbing, dissociation and
  combustion paths all firing. Screenshot at frame 600:
  `screenshot-v08-600.png` (repo root, not pushed).
  Scene caveats, documented honestly: powder rows fall and
  pile at the floor, so later frames mix rows; MIRON, ETOH
  and CACL read 0 in this scene (MIRON solidifies to IRON,
  ETOH/CACL are consumed downstream) — verified instead in
  the micro scene below. `createParts` does not overwrite
  occupied cells, so overlapping ellipses only create the
  second element in the non-overlap crescent.
- Micro scene (`run-v8-micro/`, frames 1/60/150/300):
  thermite FERO 683→657, ALUM 375→348, ASH 0→26, IRON
  0→26 (MIRON product solidifies to IRON before the frame-60
  snapshot); fermentation GLUC 683→619, ETOH 0→27, CO2
  0→37, YEST unchanged at 375 (catalyst); NH4C + CAO →
  CACL 3→32 and AMMO 3→32 (1:1); hot IODN + H2 both fell
  by 77 (ACID product flows away and is neutralised
  downstream, reading 0 at snapshots).
