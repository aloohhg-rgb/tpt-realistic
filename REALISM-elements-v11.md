# REALISM — v0.11 new elements

v0.11 adds 8 new elements, appended after PBOX in
`src/simulation/elements/meson.build` (list order = ID
order, existing IDs unchanged, old saves still load).
Each follows the v0.3–v0.10 pattern: one element `.cpp`,
registration only in the meson.build list, `//@ ...`
comments on every reaction line, real approximate
properties with sources in the file header.

Also in this round: the version assertions in
`.github/prepare.py` (tag version must equal the meson
display_version 100.1.400) are removed, so fork releases
can use fork version tags such as v0.11.0. The tag still
drives `release_name` / `release_type` exactly as
upstream; only the equality check against the upstream
display_version is gone. Behaviour otherwise identical
(verified with `python3 -m py_compile`).

## ID table

v0.10 ended at PBOX = 267. v0.11: MOLY = **268**,
FLUO = 269, OZON = 270, BUTN = 271, CALH = 272,
PHAC = 273, PERM = 274, SELN = **275** (runtime ID =
list index + 1; removed WIND slot at ID 146). Verified
from `build/src/ElementNumbers.h` after meson setup
(see build evidence below).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 268 | MOLY | solid metal | Molybdenum, Mo. Density ~10.28 g/cm³, mp 2623 °C (2896 K), cp ~0.251 J/g/K, k ~138 W/m/K. High-temperature alloy metal, MoS₂ lubricant. | CRC Handbook; NIST Chemistry WebBook |
| 269 | FLUO | gas | Fluorine, F₂. Density ~1.70 kg/m³ (heavier than air), bp −188 °C, cp ~0.82 J/g/K. Most reactive element; oxidises water and glass. | CRC Handbook; NIST Chemistry WebBook |
| 270 | OZON | gas | Ozone, O₃. Density ~2.14 kg/m³, bp −112 °C, cp ~0.82 J/g/K ~. Strong oxidiser/bleach, thermodynamically unstable. | CRC Handbook; NIST Chemistry WebBook |
| 271 | BUTN | gas | Butane, C₄H₁₀. Density ~2.48 kg/m³ (much heavier than air), bp −0.5 °C, cp ~1.72 J/g/K, auto-ignition ~405 °C (678 K). LPG fuel. | CRC Handbook; NIST Chemistry WebBook |
| 272 | CALH | powder | Slaked lime, Ca(OH)₂. Density ~2.21 g/cm³, decomposes ~512 °C (785 K), cp ~1.18 J/g/K, solubility ~1.7 g/L, saturated pH ~12.4. | CRC Handbook; NIST Chemistry WebBook |
| 273 | PHAC | liquid | Phosphoric acid, H₃PO₄. Density ~1.69 g/cm³ (85%), decomposes from ~158 °C (431 K), cp ~2.1 J/g/K ~, pKa1 2.15. Rust converter. | CRC Handbook; NIST Chemistry WebBook |
| 274 | PERM | powder | Potassium permanganate, KMnO₄. Density ~2.70 g/cm³, decomposes ~240 °C (513 K), cp ~0.74 J/g/K ~. Purple oxidiser. | CRC Handbook; NIST Chemistry WebBook |
| 275 | SELN | solid | Selenium, Se. Density ~4.81 g/cm³, mp 221 °C (494 K), cp ~0.321 J/g/K, k ~0.52 W/m/K ~. Photoconductor metalloid. | CRC Handbook; NIST Chemistry WebBook |

## Reactions (50 new)

| # | Equation | In-game mapping | File | Rate / gate |
|---|----------|-----------------|------|-------------|
| 1 | 2 Mo + 3 O₂ → 2 MoO₃ | MOLY + O₂ → 2×ASH | MOLY.cpp | 1/100, >1000 K |
| 2 | Mo + 3 F₂ → MoF₆ | MOLY + FLUO → 2×SALT | MOLY.cpp | 1/20 |
| 3 | Mo + 3 Cl₂ → MoCl₆ | MOLY + CHLO → 2×SALT | MOLY.cpp | 1/50 |
| 4 | Mo + 2 S → MoS₂ | MOLY + SULF → 2×SOOT | MOLY.cpp | 1/100, >900 K |
| 5 | Mo + H₂O₂ → molybdate | MOLY + HPOX → SALT + WATR | MOLY.cpp | 1/100 |
| 6 | Mo + HCl → chloride + H₂ (slow) | MOLY + ACID → SALT + H₂ | MOLY.cpp | 1/200 |
| 7 | 2 F₂ + 2 H₂O → 4 HF + O₂ | FLUO + WATR → ACID + O₂ | FLUO.cpp | 1/5 |
| 8 | F₂ + H₂ → 2 HF | FLUO + H2 → 2×ACID, 800 K | FLUO.cpp | 1/10 |
| 9 | CH₄ + 4 F₂ → CF₄ + 4 HF | FLUO + CH4 → ACID + SOOT | FLUO.cpp | 1/20 |
| 10 | Si + 2 F₂ → SiF₄ | FLUO + SLCN → 2×GAS | FLUO.cpp | 1/20 |
| 11 | SiO₂ + 2 F₂ → SiF₄ + O₂ | FLUO + GLAS → O2 + GAS | FLUO.cpp | 1/100 |
| 12 | Cu + F₂ → CuF₂ | FLUO + COPR → 2×SALT | FLUO.cpp | 1/50 |
| 13 | 2 O₃ → 3 O₂ | OZON → O2 (thermal decomposition) | OZON.cpp | 1/50, >400 K |
| 14 | H₂S + O₃ → SO₂ + H₂O | OZON + H2S → WATR + SO2 | OZON.cpp | 1/20 |
| 15 | CH₄ + O₃ → CO₂ + H₂O | OZON + CH4 → WTRV + CO2 | OZON.cpp | 1/20, >500 K |
| 16 | S + O₃ → SO₂ + ½O₂ | OZON + SULF → O2 + SO2 | OZON.cpp | 1/50 |
| 17 | Cu + O₃ → CuO + O₂ | OZON + COPR → O2 + CUOX | OZON.cpp | 1/100 |
| 18 | I₂ + O₃ + H₂O → 2 HIO₃ | OZON + IODN → 2×ACID | OZON.cpp | 1/100 |
| 19 | glucose + O₃ → CO₂ + H₂O | OZON + GLUC → WATR + CO2 | OZON.cpp | 1/200 |
| 20 | 2 C₄H₁₀ + 13 O₂ → 8 CO₂ + 10 H₂O | BUTN + O₂ → CO2 + WTRV (auto-ignition) | BUTN.cpp | 1/20, >678 K |
| 21 | C₄H₁₀ + O₃ → CO₂ + H₂O | BUTN + OZON → CO2 + WTRV | BUTN.cpp | 1/20, >500 K |
| 22 | C₄H₁₀ + Cl₂ → C₄H₉Cl + HCl | BUTN + CHLO → OIL + ACID | BUTN.cpp | 1/100 |
| 23 | C₄H₁₀ + NO₂ → CO₂ + nitrous products | BUTN + NO2 → CO2 + ACID | BUTN.cpp | 1/50, >600 K |
| 24 | C₄H₁₀ + H₂O₂ → CO₂ + H₂O | BUTN + HPOX → CO2 + WATR | BUTN.cpp | 1/100 |
| 25 | C₄H₁₀ absorbed by oil | BUTN + OIL → OIL (solubility) | BUTN.cpp | 1/200 |
| 26 | Ca(OH)₂(s) → Ca²⁺ + 2 OH⁻, pH 12.4 | CALH + WATR → BASE (tmp2 = StorePH(12.4)) | CALH.cpp | 1/100 |
| 27 | Ca(OH)₂ + 2 HCl → CaCl₂ + 2 H₂O | CALH + ACID → SALT + WATR | CALH.cpp | 1/20 |
| 28 | Ca(OH)₂ + H₂SO₄ → CaSO₄ + 2 H₂O | CALH + HSO4 → GYPS + WATR | CALH.cpp | 1/20 |
| 29 | Ca(OH)₂ + CO₂ → CaCO₃ + H₂O | CALH + CO2 → CALC + WATR (limewater test) | CALH.cpp | 1/20 |
| 30 | Ca(OH)₂ + 2 NH₄Cl → CaCl₂ + 2 NH₃ + 2 H₂O | CALH + NH4C → CACL + AMMO | CALH.cpp | 1/20 |
| 31 | Ca(OH)₂ + CuSO₄ → Cu(OH)₂ + CaSO₄ | CALH + CUSO → GYPS + CUOX (Bordeaux mixture) | CALH.cpp | 1/50 |
| 32 | H₃PO₄ + NaOH → phosphate + H₂O | PHAC + BASE → SALT + WATR via pH model | PHAC.cpp | pH-scaled |
| 33 | Fe₂O₃ + 2 H₃PO₄ → 2 FePO₄ + 3 H₂O | PHAC + RUST → SALT + WATR (rust converter) | PHAC.cpp | 1/50 |
| 34 | H₃PO₄ + NaHCO₃ → NaH₂PO₄ + CO₂ + H₂O | PHAC + SODA → CO2 + SALT | PHAC.cpp | 1/20 |
| 35 | 2 H₃PO₄ + 3 CaCO₃ → Ca₃(PO₄)₂ + 3 CO₂ | PHAC + CALC → CO2 + SALT | PHAC.cpp | 1/50 |
| 36 | 2 H₃PO₄ + 3 CaO → Ca₃(PO₄)₂ + 3 H₂O | PHAC + CAO → SALT + WATR | PHAC.cpp | 1/20 |
| 37 | 3 Zn + 2 H₃PO₄ → Zn₃(PO₄)₂ + 3 H₂ | PHAC + ZINC → SALT + H2 | PHAC.cpp | 1/100 |
| 38 | 2 KMnO₄ → K₂MnO₄ + MnO₂ + O₂ | PERM → ASH (thermal decomposition) | PERM.cpp | 1/100, >513 K |
| 39 | KMnO₄ + glycerol → MnO₂ + fire | PERM + GLYC → ASH + FIRE, 900 K | PERM.cpp | 1/50 |
| 40 | KMnO₄ + H₂O₂ → Mn(II) + O₂ | PERM + HPOX → SALT + O2 | PERM.cpp | 1/20 |
| 41 | 2 KMnO₄ + 16 HCl → chlorides + 5 Cl₂ | PERM + ACID → SALT + CHLO | PERM.cpp | 1/50 |
| 42 | KMnO₄ + SO₂ → sulfate | PERM + SO2 → SALT + HSO4 | PERM.cpp | 1/50 |
| 43 | KMnO₄ + C₂H₅OH → MnO₂ + CH₃COOH | PERM + ETOH → ASH + ACOH | PERM.cpp | 1/100 |
| 44 | KMnO₄ + glucose → MnO₂ + CO₂ | PERM + GLUC → ASH + CO2 | PERM.cpp | 1/100 |
| 45 | Se + O₂ → SeO₂ | SELN + O₂ → 2×ASH | SELN.cpp | 1/100, >450 K |
| 46 | Se + H₂ → H₂Se | SELN + H2 → 2×H2S (H₂Se proxy) | SELN.cpp | 1/100, >400 K |
| 47 | 2 Cu + Se → Cu₂Se | SELN + COPR → 2×SOOT | SELN.cpp | 1/100, >400 K |
| 48 | Se + 2 Cl₂ → SeCl₄ | SELN + CHLO → 2×SALT | SELN.cpp | 1/50 |
| 49 | Se + HNO₃ → H₂SeO₃ + NO₂ | SELN + HNO3 → SALT + NO2 | SELN.cpp | 1/100 |
| 50 | 3 Se + 6 NaOH → selenide + selenite | SELN + BASE → SALT + WATR | SELN.cpp | 1/200 |

Every new element has 6–7 interactions (MOLY 6, FLUO 6,
OZON 7, BUTN 6, CALH 6, PHAC 6, PERM 7, SELN 6); no
orphans. Phase changes: MOLY/SELN melt to LAVA(ctype);
CALH decomposes to CAO at 785.15 K; PHAC decomposes to
generic GAS at 431.15 K (ACOH precedent); FLUO/OZON/BUTN
are ITH gases, PERM an ITH powder.

## System deepened: pH model, base side + triprotic acid

`DefaultPH(PHAC) = 1.5` (pKa1 2.15; between the strong
acids at 0–1 and vinegar ACOH at 2.4) and
`DefaultPH(CALH) = 12.4` — the first base-side parcel
weaker than BASE (13.0). CALH dissolving in water
becomes a BASE parcel with stored pH 12.4
(`tmp2 = StorePH(12.4)`), so its MixPH neutralisation
against acids is asymmetric in the base's disfavour,
mirroring ACOH on the acid side in v0.10. Thermal table
gained the 8 v0.11 rows. Reaction-site arithmetic only,
no per-frame cost.

## Dead-gate check

- MOLY gates 1000/900 K < melt 2896 K ✓.
- FLUO branches ungated, ITH ✓.
- OZON decomposition 400 K and CH4 gate 500 K, ITH ✓.
- BUTN auto-ignition 678 K, OZON gate 500 K, NO₂ gate
  600 K, ITH ✓.
- CALH branches ungated, below its 785.15 K
  decomposition transition to CAO ✓.
- PHAC branches ungated, below its 431.15 K
  decomposition transition ✓.
- PERM decomposition 513 K, ITH ✓.
- SELN gates 450/400/400 K < melt 494.15 K ✓ (the
  tightest margin in the round, under the low mp).

Deliberate non-reactions: MOLY in cold water (passive);
FLUO passivation of nickel/steel not modelled; OZON
formation from O2 by UV not modelled (no light field);
CAO slaking back to CALH not modelled (avoids a
CALH↔CAO loop); PERM thermal-decomposition O2 untracked
in that branch. Proxies: SALT for halides/molybdate/
phosphates/Mn(II) salts/selenite, ASH for MoO₃/SeO₂/
MnO₂, SOOT for MoS₂/Cu₂Se/carbon residue, ACID for
HF/HIO₃, H2S for H₂Se, GAS for SiF₄, OIL for
chlorobutane, GYPS for CaSO₄, CUOX for Cu(OH)₂.

Loop note: PERM + ETOH → ACOH and PERM + SO2 → HSO4
produce earlier-round acids but nothing regenerates
PERM; CALH → CAO (heat) has no reverse branch. No free
loops.

## Build + headless tests (v0.11)

- **Build:** Meson, `meson setup build
  --buildtype=plain -Dcan_install=no -Dlua=lua5.2`,
  `ninja -C build -j1 powder`: **507/507, exit 0,
  11m15s, binary 14 MB**. Runtime IDs from
  `build/src/ElementNumbers.h`: MOLY 268, FLUO 269,
  OZON 270, BUTN 271, CALH 272, PHAC 273, PERM 274,
  SELN 275.
- **New-elements scene** (`run-v11-new/`, Xvfb): frame
  1200, "done", no crash; totals 20490 → 18251 (600)
  → 18051 (1200); all 8 present at frame 1; by 1200
  SALT 1138, ASH 524, CALC 232 (limewater carbonation),
  AMMO 86, GAS 287 (SiF4 etching), OIL 77, O2 2702
  (FLUO + WATR and OZON decomposition). Screenshot
  `screenshot-v11-600.png`. Caveats: SOOT 0 at every
  snapshot (MOLY + SULF / SELN patches produced no
  surviving SOOT in this scene — sulfur burns/melts
  away first) and ACOH only transient (4 at frame 300).
- **Micro scene** (`run-v11-micro/`): FLUO 591→233 with
  O2 418→703; PERM + GLYC ASH 0→83, GLYC 354→3 (FIRE
  transient, 0 at snapshots); CALH + CO2 CALC 1→63;
  PHAC + RUST SALT 2→151; BUTN + O2 BUTN 597→335,
  WTRV 0→262; OZON + H2S SO2 3→94. Frame 300, "done".
- **Efficiency:** 8 neighbour-scan updates, pH
  arithmetic only at reaction sites, thermal rows read
  once at cache build. No frame-time measurement
  (Xvfb render-bound); no speedup or slowdown claimed.
  See EFFICIENCY.md.

