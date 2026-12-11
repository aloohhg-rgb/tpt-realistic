# REALISM — v0.14 new elements

v0.14 adds 8 new elements, appended after PRPE in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.13 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. One
existing element changes: SO2 can now be oxidised to
SO3 (Contact process), closing the sulfur cycle.

## ID table

v0.13 ended at PRPE = 291. v0.14: SO3 = **292**,
PYRT = 293, GALN = 294, FESU = 295, AGNO = 296,
BACL = 297, TOLU = 298, CERI = **299** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 292 | SO3 | gas | Sulfur trioxide. Gas density ~3.6 kg/m³ at STP, bp 44.8 °C, cp ~0.50 J/g/K ~, decomposes >~1100 K. Contact-process intermediate. | CRC Handbook; NIST Chemistry WebBook |
| 293 | PYRT | powder | Pyrite, FeS₂. Density ~5.01 g/cm³, cp ~0.52 J/g/K ~, decomposes from ~600 °C. Fool's gold; acid mine drainage. | CRC Handbook; NIST Chemistry WebBook |
| 294 | GALN | powder | Galena, PbS. Density ~7.60 g/cm³, cp ~0.20 J/g/K ~, mp 1114 °C. Principal lead ore, toxic. | CRC Handbook; NIST Chemistry WebBook |
| 295 | FESU | powder | Iron(II) sulfide, FeS. Density ~4.84 g/cm³, cp ~0.57 J/g/K ~, mp 1194 °C. Laboratory H₂S preparation. | CRC Handbook; NIST Chemistry WebBook |
| 296 | AGNO | powder | Silver nitrate, AgNO₃. Density ~4.35 g/cm³, mp 209.7 °C, decomposes >~440 °C, cp ~0.55 J/g/K ~. Chloride test, Tollens' test. | CRC Handbook; NIST Chemistry WebBook |
| 297 | BACL | powder | Barium chloride, BaCl₂. Density ~3.86 g/cm³, mp 962 °C, cp ~0.36 J/g/K ~. Sulfate test; soluble barium is toxic. | CRC Handbook; NIST Chemistry WebBook |
| 298 | TOLU | liquid | Toluene, C₆H₅CH₃. Density ~0.867 g/cm³, bp 110.6 °C (384 K), cp ~1.70 J/g/K, flash point 4 °C, auto-ignition ~480 °C. | CRC Handbook; NIST Chemistry WebBook |
| 299 | CERI | solid metal | Cerium, Ce. Density ~6.77 g/cm³, mp 798 °C (1068 K), cp ~0.192 J/g/K, k ~11 W/m/K. Pyrophoric lighter-flint lanthanide. | CRC Handbook; NIST Chemistry WebBook |

## Reactions (58 new: 56 in the new elements + 2 SO2 integration)

| # | Reaction | Products | File | Rate / gate |
|---|----------|----------|------|-------------|
| 1 | SO3 thermal >1100K | SO2+O2 spawned | SO3.cpp | 1/100 |
| 2 | SO3+WATR | HSO4+WATR hydration, +40K | SO3.cpp | 1/5 |
| 3 | SO3+BASE | SALT+WATR sulfate | SO3.cpp | 1/10 |
| 4 | SO3+CALC | GYPS+CO2 desulfurisation | SO3.cpp | 1/20 |
| 5 | SO3+CAO | 2xGYPS calcium sulfate | SO3.cpp | 1/20 |
| 6 | SO3+AMMO | SALT+WATR ammonium sulfate | SO3.cpp | 1/10 |
| 7 | SO3+GLUC | SOOT+WATR charring, +30K | SO3.cpp | 1/50 |
| 8 | PYRT+O2 >700K | FERO+SO2 roasting | PYRT.cpp | 1/20 |
| 9 | PYRT+HNO3 | SALT+SO2 | PYRT.cpp | 1/50 |
| 10 | PYRT+FLUO | SALT+SO2, +60K | PYRT.cpp | 1/20 |
| 11 | PYRT+HSO4 >450K | SALT+SO2 hot acid | PYRT.cpp | 1/100 |
| 12 | PYRT+PERM | RUST+SALT weathering | PYRT.cpp | 1/50 |
| 13 | PYRT+HPOX | RUST+ACID acid mine drainage | PYRT.cpp | 1/50 |
| 14 | PYRT+BLEA | RUST+SALT | PYRT.cpp | 1/50 |
| 15 | GALN+O2 >700K | PBOX+SO2 roasting | GALN.cpp | 1/20 |
| 16 | GALN+IRON/LAVA(IRON) >900K | LEAD+BMTL iron precipitation | GALN.cpp | 1/50 |
| 17 | GALN+ACID | SALT+H2S slow, passivating | GALN.cpp | 1/100 |
| 18 | GALN+HNO3 | SALT+SULF | GALN.cpp | 1/50 |
| 19 | GALN+HPOX | SALT+WATR lead sulfate | GALN.cpp | 1/50 |
| 20 | GALN+BLEA | 2xSALT lead sulfate | GALN.cpp | 1/50 |
| 21 | GALN+FLUO | SALT+SO2 | GALN.cpp | 1/20 |
| 22 | FESU+ACID | SALT+H2S lab preparation | FESU.cpp | 1/10 |
| 23 | FESU+HSO4 | SALT+H2S | FESU.cpp | 1/20 |
| 24 | FESU+O2 >600K | FERO+SO2 roasting | FESU.cpp | 1/20 |
| 25 | FESU+HNO3 | SALT+SULF | FESU.cpp | 1/50 |
| 26 | FESU+CHLO >400K | SALT+SULF chlorination | FESU.cpp | 1/50 |
| 27 | FESU+FLUO | SALT+SO2 | FESU.cpp | 1/20 |
| 28 | FESU+HPOX | RUST+ACID weathering | FESU.cpp | 1/50 |
| 29 | AGNO+SALT | ASH+SALT AgCl precipitate (chloride test) | AGNO.cpp | 1/10 |
| 30 | AGNO+CACL | ASH+SALT AgCl precipitate | AGNO.cpp | 1/10 |
| 31 | AGNO+COPR/LAVA(COPR) | SILV+CUSO displacement | AGNO.cpp | 1/20 |
| 32 | AGNO+ZINC/LAVA(ZINC) | SILV+SALT displacement | AGNO.cpp | 1/20 |
| 33 | AGNO+BASE | ASH+SALT silver oxide precipitate | AGNO.cpp | 1/20 |
| 34 | AGNO+GLUC | SILV+CO2 Tollens mirror | AGNO.cpp | 1/50 |
| 35 | AGNO+H2S | SOOT+ACID black Ag2S | AGNO.cpp | 1/20 |
| 36 | BACL+HSO4 | ASH+ACID BaSO4 precipitate (sulfate test) | BACL.cpp | 1/10 |
| 37 | BACL+CUSO | ASH+SALT BaSO4 precipitate | BACL.cpp | 1/10 |
| 38 | BACL+SODC | ASH+SALT BaCO3 precipitate | BACL.cpp | 1/20 |
| 39 | BACL+PHAC | ASH+ACID barium phosphate precipitate | BACL.cpp | 1/20 |
| 40 | BACL+AGNO | ASH+SALT AgCl precipitate | BACL.cpp | 1/10 |
| 41 | BACL+GYPS | ASH+CACL sulfate stripped from gypsum | BACL.cpp | 1/100 |
| 42 | BACL+FLUO | SALT+CHLO halogen displacement | BACL.cpp | 1/20 |
| 43 | TOLU+PERM >330K | OIL+ASH side-chain oxidation (unlike BENZ) | TOLU.cpp | 1/50 |
| 44 | TOLU+HNO3 | OIL+WATR nitration | TOLU.cpp | 1/100 |
| 45 | TOLU+BROM | OIL+ACID benzyl bromide | TOLU.cpp | 1/100 |
| 46 | TOLU+CHLO | OIL+ACID benzyl chloride | TOLU.cpp | 1/100 |
| 47 | TOLU+HSO4 >340K | OIL+WATR sulfonation | TOLU.cpp | 1/200 |
| 48 | TOLU+FLUO | SOOT+ACID, +80K | TOLU.cpp | 1/20 |
| 49 | TOLU+WAX | 2xOIL dissolving | TOLU.cpp | 1/50 |
| 50 | CERI+O2 >500K | 2xASH CeO2, +60K pyrophoric | CERI.cpp | 1/20 |
| 51 | CERI+WATR | ASH+H2 slow hydrolysis | CERI.cpp | 1/100 |
| 52 | CERI+ACID | SALT+H2 | CERI.cpp | 1/20 |
| 53 | CERI+WTRV >600K | ASH+H2 steam oxidation | CERI.cpp | 1/50 |
| 54 | CERI+CHLO >400K | 2xSALT CeCl3 | CERI.cpp | 1/50 |
| 55 | CERI+FLUO | 2xSALT CeF3 | CERI.cpp | 1/20 |
| 56 | CERI+SULF >600K | 2xSOOT Ce2S3 | CERI.cpp | 1/100 |
| 57 | SO2+PTNM >723K | SO3+PTNM Contact process catalyst | SO2.cpp | 1/50 |
| 58 | SO2+OZON | SO3+O2 | SO2.cpp | 1/50 |

Every new element has 7 interactions; no orphans.
Phase changes: TOLU boils to GAS at 383.75 K; CERI
melts to LAVA(ctype) at 1068.15 K; SO3/PYRT/GALN/
FESU/AGNO/BACL are ITH with hot gates in update().

## System deepened: precipitation tests + sulfur cycle closes

Precipitation / qualitative analysis is the new
system: insoluble products become ASH (the white/pale
precipitate proxy) while soluble salts stay SALT, so
the two classic test-tube tests read directly off a
scene — AGNO + chloride (SALT/CACL/BACL) gives an
ASH AgCl precipitate, BACL + sulfate (HSO4/CUSO/
GYPS) gives an ASH BaSO4 precipitate, and BACL even
strips sulfate from sparingly soluble GYPS at 1/100
(Ksp ordering). AGNO/BACL powder parcels stand for
their solutions (dissolving to SALT would erase the
identity the tests need). Displacement (AGNO + COPR/
ZINC -> SILV) and Tollens' mirror (AGNO + GLUC) sit
alongside. The sulfur cycle also closes: sulfide
ores roast to SO2 (PYRT/GALN/FESU), SO2 oxidises to
SO3 over a PTNM catalyst when either side is above
723 K (Contact process, catalyst unconsumed, oxygen
compressed from
ambient air as in PALL + CMON) or directly with OZON,
and SO3 hydrates to HSO4 — SULF -> SO2 -> SO3 ->
HSO4 is now a complete industrial chain, with SO3
decomposing back above 1100 K (the equilibrium that
forces the real process to run near 450 °C).
`DefaultPH(SO3) = 0.0` is recorded (no MixPH call
site; SO3 hydrates first; AGNO/BACL are neutral
salts). Thermal table gained the 8 v0.14 rows.
Reaction-site arithmetic only, no per-frame cost.

## Dead-gate check

- SO3 decomposition 1100 K, ITH gas ✓; other branches
  ungated.
- PYRT/GALN/FESU roasting gates 600–900 K, ITH
  powders; GALN + IRON accepts solid or molten
  LAVA(IRON), gate below IRON's 1811 K melt ✓.
- AGNO displacement accepts solid or molten
  COPR/ZINC; other branches ungated, ITH ✓.
- BACL branches ungated, ITH ✓.
- TOLU PERM gate 330 K and sulfonation 340 K, both
  below its 383.75 K boil; no auto-ignition branch
  (753 K unreachable for the liquid — BENZ precedent)
  ✓.
- CERI gates 400–600 K, below melt 1068 K; SULF is
  ITH so the sulfide neighbour survives the 600 K
  gate ✓.
- SO2 + PTNM gate 723 K on the ITH gas side; PTNM
  is a high-melting solid ✓.

Deliberate non-reactions: PYRT + cold dilute ACID
(pyrite resists it, unlike FESU); BACL + CALC (two
insoluble solids); TOLU + WATR (immiscible);
AGNO/BACL + WATR (solution identity compressed into
the powder parcel). Proxies: ASH for AgCl/Ag2O/BaSO4/
BaCO3/barium phosphate precipitates and CeO2, SALT
for soluble nitrates/sulfates/chlorides, SOOT for
Ag2S/Ce2S3/char, OIL for benzoic acid/nitrotoluene/
benzyl halides, BMTL for FeS, GYPS for anhydrite.
Exotherms capped (+30…+80 K). PTNM catalysis leaves
the catalyst unconsumed (YEST pattern), bounded by
contact and the 723 K gate.

Loop note: SO2 -> SO3 (catalyst/ozone) and SO3 ->
SO2 + O2 (>1100 K) form a real equilibrium pair, not
a free loop: one direction needs a catalyst at
~723 K, the other needs >1100 K, and hydration to
HSO4 drains SO3 out of the pair. Nothing regenerates
PYRT, GALN, FESU, AGNO, BACL, TOLU or CERI.

## Build + headless tests (v0.14)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **exit 0, binary
  15 MB**. The first attempt stopped after 7m21s on a
  comment-format error in the new element files
  (header lines not commented); after the fix the
  resumed build completed 165/165 remaining steps in
  4m39s. Runtime IDs from
  `build/src/ElementNumbers.h`: SO3 292, PYRT 293,
  GALN 294, FESU 295, AGNO 296, BACL 297, TOLU 298,
  CERI 299.
- **New-elements scene** (`run-v14-new/`, Xvfb):
  frame 1200, "done", no crash; totals 24121 →
  20172 (300) → 19080 (600) → 18741 (1200); all 8
  present at frame 1 (2279–2430 each); by 1200
  SALT 3511, ASH 1622, SO2 891, FERO 669, H2S 311,
  GYPS 75, SILV 53. Screenshot
  `screenshot-v14-600.png`. Caveats: AGNO nearly
  exhausted (2430 → 12 — precipitation and
  displacement consume it fast), OIL 89 at frame 300
  but 0 by 1200, CERI only fell 2313 → 2010 (solid,
  slow branches).
- **Micro scene** (`run-v14-micro/`): precipitation
  ASH 5 → 571; FESU + ACID H2S 2 → 110; PYRT roast
  FERO 0 → 69; PTNM exactly constant at 354; GALN +
  IRON BMTL 0 → 16 (the LEAD product is molten
  LAVA(LEAD) at the 1000 K thermostat and is not
  counted as LEAD); SO3 hydration HSO4 already 357
  at frame 1 (1/5 rate). Frame 300, "done".
- **Micro2 scene** (`run-v14-micro2/`): SO3
  decomposition at 1300 K: SO3 597 → 31, SO2
  597 → 1163, O2 0 → 490; TOLU + PERM ASH 0 → 29
  with OIL transient 3 at frame 10 (contact
  exhaustion, OIL then disperses); PTNM constant
  354. Contact process verified separately
  (`run-v14-micro3/`, enclosed STNE box, SO2 + PTNM
  both thermostatted at 800 K): SO3 0 → 219 by frame
  300 with PTNM unconsumed. Note the gate accepts
  either particle above 723 K: with only the gas
  heated, the cold PTNM block quenches adjacent SO2
  below the gate and no SO3 formed in two earlier
  scenes — the catalyst bed is the hot part in the
  real process, so the gate now reads either side. Frame 300, "done".
- **Efficiency:** 8 neighbour-scan updates, SO3
  decomposition spawn tries at most 4 cells on an
  event, thermal rows read once at cache build. No
  frame-time measurement (Xvfb render-bound); no
  speedup or slowdown claimed. See EFFICIENCY.md.
