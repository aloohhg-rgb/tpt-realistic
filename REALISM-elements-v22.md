# REALISM — v0.22 new elements

v0.22 adds 8 new elements, appended after FILM in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.21 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header. Seven
existing elements gain formation branches: COBT, FERO,
PHAC, LEAD, ZINC, NICK, PPRO; three precipitate
products are upgraded from the SALT proxy (PBOX+HSO4
-> PBSU, ZNOX+ACID -> ZNCL, ZINC+ACID neighbour ->
ZNCL; not counted as new reactions, TITN precedent).

## ID table

v0.21 ended at FILM = 355. v0.22: LICO = **356**,
LIFP = 357, LIPF = 358, ELYT = 359, PBSU = 360,
ZNCL = 361, NIOH = 362, SEPR = **363** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 356 | LICO | powder | Lithium cobalt oxide LiCoO2, Li-ion cathode. Density ~5.05 g/cm³, cp ~0.85 J/g/K, charged oxide releases O2 above ~200 °C. | Battery-materials references |
| 357 | LIFP | powder | Lithium iron phosphate LiFePO4, olivine cathode. Density ~3.6 g/cm³, cp ~0.9 J/g/K, phosphate-bound oxygen, far more thermally stable. | Battery-materials references |
| 358 | LIPF | powder | Lithium hexafluorophosphate LiPF6 electrolyte salt. Density ~2.84 g/cm³, cp ~1.0 J/g/K, decomposes ~200 °C, hydrolyses to HF. | CRC Handbook; battery references |
| 359 | ELYT | liquid | LiPF6 in carbonate solvent electrolyte. Density ~1.2 g/cm³, cp ~1.8 J/g/K, flammable, vents above ~150–200 °C. | Battery-materials references |
| 360 | PBSU | powder | Lead sulfate PbSO4, discharged lead-acid plate. Density ~6.29 g/cm³, cp ~0.36 J/g/K, acid-insoluble, decomposes ~1000 °C. | CRC Handbook |
| 361 | ZNCL | powder | Zinc chloride ZnCl2, Leclanché electrolyte/flux. Density ~2.91 g/cm³, cp ~0.73 J/g/K, melts 290 °C, deliquescent. | CRC Handbook |
| 362 | NIOH | powder | Nickel hydroxide Ni(OH)2, NiMH/NiCd cathode. Density ~4.1 g/cm³, cp ~0.9 J/g/K, dehydrates to NiO above ~230 °C. | CRC Handbook; battery references |
| 363 | SEPR | solid | Polyolefin PE/PP separator membrane. Bulk density ~0.9 g/cm³, cp ~1.9 J/g/K, PE pores melt shut ~135 °C (thermal shutdown). | Battery-materials references |

Seven ITH powders/solid and one liquid (ELYT, 450 K
transition to GAS so its 380–420 K gates are
reachable), so every hot gate below is reachable.
Deliberate limit, as v0.18–v0.21.

## Reactions (70 new: 63 in the new elements + 7 integration)

| # | Reaction | File |
|---|----------|------|
| 1 | LICO -> ASH + O2 (thermal runaway oxygen release) | LICO.cpp |
| 2 | LICO + ELYT -> ASH + CO2 (cathode oxidises electrolyte) | LICO.cpp |
| 3 | LICO + ACID -> SALT + WATR (acid leaching, recycling) | LICO.cpp |
| 4 | LICO + HSO4 -> SALT + WATR (sulfate leaching) | LICO.cpp |
| 5 | LICO + GRPH -> COBT + CO2 (carbothermal recycling) | LICO.cpp |
| 6 | LICO + H2 -> COBT + WTRV (hydrogen reduction) | LICO.cpp |
| 7 | LICO + WATR -> ASH + BASE (moisture degradation, LiOH leach) | LICO.cpp |
| 8 | LICO + COAL -> COBT + CO2 (smelter recycling) | LICO.cpp |
| 9 | LIFP -> ASH + O2 (phosphate oxygen release, far hotter than LICO) | LIFP.cpp |
| 10 | LIFP + ELYT -> ASH + CO2 (electrolyte oxidation, slow) | LIFP.cpp |
| 11 | LIFP + ACID -> SALT + PHAC (acid leaching) | LIFP.cpp |
| 12 | LIFP + HSO4 -> SALT + PHAC (sulfate leaching) | LIFP.cpp |
| 13 | LIFP + GRPH -> IRON + CO2 (carbothermal recycling) | LIFP.cpp |
| 14 | LIFP + BASE -> ASH + SALT (alkaline degradation, slow) | LIFP.cpp |
| 15 | LIFP + COAL -> IRON + CO2 (smelter recycling) | LIFP.cpp |
| 16 | LIFP + OZON -> ASH + O2 (surface oxidation) | LIFP.cpp |
| 17 | LIPF -> SALT + FLUO (decomposition LiF + PF5 proxy) | LIPF.cpp |
| 18 | LIPF + WATR -> HFAC + PHAC (hydrolysis to HF) | LIPF.cpp |
| 19 | LIPF + BASE -> SALT + WATR (alkali neutralises it) | LIPF.cpp |
| 20 | LIPF + ACET -> 2xELYT (dissolves in carbonate solvent proxy) | LIPF.cpp |
| 21 | LIPF + ETOH -> HFAC + ACOH (alcoholysis) | LIPF.cpp |
| 22 | LIPF + GRPH -> SALT + ASH (SEI film formation) | LIPF.cpp |
| 23 | LIPF + H2S -> SALT + ACID (sulfide attack) | LIPF.cpp |
| 24 | LIPF + AMMO -> SALT + WATR (ammonia neutralises HF) | LIPF.cpp |
| 25 | ELYT -> GAS + CO2 (hot venting/decomposition) | ELYT.cpp |
| 26 | ELYT + WATR -> HFAC + ACOH (moisture hydrolysis to HF) | ELYT.cpp |
| 27 | ELYT + LITH -> ASH + H2 (lithium metal attack, SEI/gas) | ELYT.cpp |
| 28 | ELYT + GRPH -> ASH (SEI coating consumes electrolyte, graphite kept) | ELYT.cpp |
| 29 | ELYT + O2 -> CO2 + WTRV (burning electrolyte) | ELYT.cpp |
| 30 | ELYT + BASE -> SALT + GLYC (carbonate saponification proxy) | ELYT.cpp |
| 31 | ELYT + ACID -> HFAC + CO2 (acid decomposition) | ELYT.cpp |
| 32 | PBSU -> PBOX + SO2 (thermal decomposition) | PBSU.cpp |
| 33 | PBSU + COAL -> LEAD + SO2 (smelting reduction) | PBSU.cpp |
| 34 | PBSU + BASE -> PBOX + SALT (alkali conversion) | PBSU.cpp |
| 35 | PBSU + SODC -> ASH + SALT (desulfurisation, PbCO3 proxy) | PBSU.cpp |
| 36 | PBSU + ZINC -> LEAD + SALT (cementation) | PBSU.cpp |
| 37 | PBSU + IRON -> LEAD + FERO (galvanic displacement) | PBSU.cpp |
| 38 | PBSU + H2 -> LEAD + WTRV (hydrogen reduction) | PBSU.cpp |
| 39 | PBSU + CMON -> LEAD + CO2 (CO reduction) | PBSU.cpp |
| 40 | ZNCL + WATR -> 2xBRIN (deliquescence/dissolution) | ZNCL.cpp |
| 41 | ZNCL + BASE -> ZNOX + SALT (hydroxide precipitation, oxide proxy) | ZNCL.cpp |
| 42 | ZNCL + KOH -> ZNOX + SALT (alkali precipitation) | ZNCL.cpp |
| 43 | ZNCL + AMMO -> SALT + WATR (ammine complex) | ZNCL.cpp |
| 44 | ZNCL + H2S -> ASH + ACID (ZnS precipitation proxy) | ZNCL.cpp |
| 45 | ZNCL + MAGN -> ZINC + SALT (displacement) | ZNCL.cpp |
| 46 | ZNCL + ALUM -> ZINC + SALT (displacement) | ZNCL.cpp |
| 47 | ZNCL + O2 -> ZNOX + CHLO (roasting) | ZNCL.cpp |
| 48 | NIOH -> ASH + WTRV (dehydration to NiO proxy) | NIOH.cpp |
| 49 | NIOH + ACID -> SALT + WATR (acid dissolution) | NIOH.cpp |
| 50 | NIOH + HSO4 -> SALT + WATR (sulfate dissolution) | NIOH.cpp |
| 51 | NIOH + BLEA -> ASH + SALT (oxidation to NiOOH proxy, charging) | NIOH.cpp |
| 52 | NIOH + HPOX -> ASH + WATR (peroxide oxidation to NiOOH proxy) | NIOH.cpp |
| 53 | NIOH + H2 -> NICK + WTRV (hydrogen reduction) | NIOH.cpp |
| 54 | NIOH + COAL -> NICK + CO2 (carbothermal reduction) | NIOH.cpp |
| 55 | NIOH + AMMO -> SALT + WATR (ammine complex, deep blue) | NIOH.cpp |
| 56 | SEPR -> POLY (thermal shutdown, pores melt shut) | SEPR.cpp |
| 57 | SEPR + O2 -> CO2 + WTRV (burning) | SEPR.cpp |
| 58 | SEPR + OZON -> ASH + O2 (ozone ageing) | SEPR.cpp |
| 59 | SEPR + TOLU -> 2xOIL (hot solvent swelling) | SEPR.cpp |
| 60 | SEPR + FLUO -> ASH + ACID (fluorination) | SEPR.cpp |
| 61 | SEPR + HSO4 -> SOOT + SO2 (hot acid charring) | SEPR.cpp |
| 62 | SEPR + PERM -> OIL + ASH (oxidative ageing) | SEPR.cpp |
| 63 | SEPR + ACET -> OIL (solvent swelling, acetone kept) | SEPR.cpp |
| 64 | COBT + LITH -> LICO + ASH (cathode calcination, 420 K, molten LITH accepted) | COBT.cpp |
| 65 | FERO + PHAC -> LIFP + WATR (cathode synthesis, 380 K) | FERO.cpp |
| 66 | PHAC + HFAC -> LIPF + WATR (electrolyte salt fluorination) | PHAC.cpp |
| 67 | LEAD + HSO4 -> PBSU + H2 (lead-acid discharge) | LEAD.cpp |
| 68 | ZINC + CHLO -> 2xZNCL (dry-cell salt) | ZINC.cpp |
| 69 | NICK + BASE -> NIOH + H2 (alkaline corrosion) | NICK.cpp |
| 70 | PPRO + POLY -> 2xSEPR (separator lamination) | PPRO.cpp |

ELYT has 7 interactions, the other seven 8 each.
Formation: LICO from COBT+LITH calcination, LIFP from
FERO+PHAC hydrothermal synthesis, LIPF from PHAC+HFAC
fluorination, ELYT from LIPF dissolving in ACET, PBSU
from both lead-acid plates (PBOX+HSO4 upgrade and
LEAD+HSO4 discharge), ZNCL from ZNOX/ZINC+ACID
(upgrades) and ZINC+CHLO, NIOH from NICK+BASE
corrosion, SEPR from PPRO+POLY lamination; no
orphans, none purely seeded.

## System deepened: batteries — thermal-runaway ladder

The chain reaches stored electrochemical energy.
Thermal stability is a structural ladder: charged
LICO releases O2 at 480 K (1/50) and oxidises ELYT
at 420 K (1/20), while LIFP's phosphate-bound oxygen
holds to 700 K (1/200) and barely attacks ELYT at
550 K (1/200) — the real LCO-vs-LFP safety contrast
as a rate table. SEPR melts shut at 430 K (thermal
shutdown) before either cathode runs away, LIPF
decomposes at 450 K venting a PF5 proxy, and ELYT
vents at 420 K and burns in O2 — the runaway
sequence separator -> electrolyte -> cathode in
temperature order. Moisture is the other enemy:
LIPF and ELYT hydrolyse to HFAC (HF), LICO leaches
alkaline, while PBSU ignores acid (why it stays on
the plate) and ZNCL deliquesces to BRIN. The older
chemistries close too: lead-acid discharge makes
PBSU at both plates and smelting returns LEAD,
ZNCL precipitates ZNOX with alkali (Leclanché), and
NIOH oxidises to the NiOOH proxy with BLEA/HPOX
(charging). Recycling leaches LICO/LIFP in acid and
carbothermally returns COBT/IRON. Neutral parcels,
no pH change; thermal table gained the 8 v0.22 rows.

## Dead-gate check

- Seven new elements ITH; ELYT liquid transition
  450 K above its 380/420 K gates ✓.
- Formation gates vs product decomposition gates
  (v0.21 lesson): COBT+LITH at 420 K below LICO's
  480 K runaway gate, molten LAVA(LITH) accepted
  (LITH melts 453.65 K); FERO+PHAC at 380 K below
  PHAC's 431 K transition and LIFP's 700 K gate;
  PPRO+POLY ungated so SEPR's 430 K shutdown gate
  is not fought; PHAC+HFAC, LEAD+HSO4, ZINC+CHLO,
  NICK+BASE ungated (HFAC/LEAD boil/melt low) ✓.
- Partner-side gates: GRPH/COAL/IRON/MAGN partners
  ITH or solid at their gates (MAGN melts 923 K,
  ungated displacement); ZINC/ALUM/LITH accepted
  molten as LAVA(ctype) where relevant; TOLU gate
  350 K below its 383.75 K boil; ETOH/BLEA/WATR
  branches ungated ✓.
- NIOH+COAL at 700 K races its own 550 K
  dehydration (1/100): some NIOH dehydrates first,
  the ASH proxy then being NiO — accepted, both
  paths are real furnace behaviour.

Deliberate non-reactions: PBSU in ACID/HSO4
(insoluble plate material), LIFP in WATR, SEPR in
WATR/BRIN/ELYT (hydrophobic, electrolyte-wetted),
ZNCL in ACID, NIOH in BASE/KOH (its working
electrolyte). Proxies: ASH for Co3O4/NiO/NiOOH/
PbCO3/ZnS/SEI, SALT for LiF/metal salts, FLUO for
PF5, BRIN for zinc chloride solution, POLY for
melted-shut separator, ACET for carbonate solvent.
Compressions: lithium source in LIFP/LIPF formation,
air O2 in LICO calcination, charge state (LICO is
modelled as the charged, unstable oxide).

Loop note: PBSU -> LEAD (smelting) -> PBSU
(discharge) spends HSO4/COAL; LICO -> COBT
(recycling) -> LICO spends LITH; ZNCL -> ZNOX ->
ZNCL spends alkali then acid. Nothing cycles free.

## Build + headless tests (v0.22)

- **Build:** Meson `-Dstatic=prebuilt` (v0.17
  workaround, `/tmp/luapc` present), `ninja -j1
  powder`: **596/596, exit 0, 13m33s, binary 55 MB**
  (two incremental rebuilds for formation-rate tuning,
  exit 0). Runtime IDs LICO 356 … SEPR 363.
- **New-elements scene** (`run-v22-new/`, Xvfb):
  frame 1200, "done", no crash; totals 28494 ->
  19241 (600) -> 18778 (1200); all 8 present at
  frame 1. Hot-block contrast: LICO 2728 -> 1574
  with O2 529 (runaway release) vs LIFP 2729 -> 2130
  (phosphate stability), ELYT 3144 -> 251 (venting/
  hydrolysis/SEI), LIPF -> 852 with HFAC formed,
  PBSU -> 2439 (acid-insoluble persistence), ZNCL
  -> 1322 with BRIN 419 (deliquescence), NIOH ->
  2127, SEPR -> 586 with POLY 40 (shutdown/ageing),
  SALT 2984, ZNOX 335, LEAD 31. Screenshot
  `screenshot-v22-600.png`. Caveat: powders fall and
  rows mix.
- **Micro scene** (`run-v22-micro/`, frame 300,
  "done"): hot LICO 683 -> 51 vs LIFP 683 -> 335 at
  500 K (runaway ladder), SEPR 683 -> 63 (shutdown),
  LIPF 685 -> 72 with FLUO 393 (decomposition),
  NIOH 683 -> 409 (dehydration), PBSU 685 -> 578,
  ZNCL 690 -> 502 with BRIN 321, ELYT -> 0.
- **Formation micro scene** (`run-v22-micro2/`,
  frame 300, "done"): all formations nonzero from
  zero/near-zero — LICO 0 -> 9, LIFP 0 -> 30, PBSU
  5 -> 120, ZNCL 7 -> 81, NIOH 1 -> 2, SEPR 2 -> 66,
  ELYT 4 -> 24 (LIPF net 681 -> 332 as dissolution
  and hydrolysis consume it). Caveat: LICO/NIOH
  formation is contact-limited in this layout
  (solid blocks, partners fall away) even after
  rate tuning 1/100 -> 1/20 and 1/500 -> 1/50.

- **Efficiency:** 8 neighbour-scan updates plus one
  branch each in seven existing scans and product-type
  changes in PBOX/ZNOX/ZINC; 8 new `PropsForType` rows
  read once at cache build. No frame-time measurement
  (Xvfb render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.
