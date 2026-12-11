# REALISM — v0.5 new elements

v0.5 adds 7 new elements, appended after ETHN in
`src/simulation/elements/meson.build` (list order = ID order, so all
existing IDs are unchanged and old saves still load). Each element
follows the v0.3/v0.4 pattern exactly: one `Element_<NAME>.cpp` file,
registration only in the meson.build list (ElementNumbers.template.h
and ElementClasses.cpp are generated from that list by Meson — no
manual edit needed or made), `//@ ...` comments on every reaction
line, real approximate properties with sources in the file header
comment.

## ID table

Base game: 195 entries (indices 0–194, `NONE` … `SEED`).
v0.2 (11): RUST = 195 … CNCR = 205. v0.3 (8): SULF = 206 …
GYPS = 213. v0.4 (6): TITN = 214 … ETHN = 219.
v0.5 (7): COPR = **220**, NICK = 221, CHRM = 222, SILV = 223,
CALC = 224, ALUM = 225, SODM = **226**. Verified by counting the
meson.build list: 227 entries, all unique, last seven in the order
above (list index = ID).

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 220 | COPR | solid metal | Copper, Cu. Density ~8.96 g/cm³, mp 1084.62 °C (1357.77 K), bp 2562 °C (2835 K), cp ~0.385 J/g/K, k ~401 W/m/K. Below hydrogen in the reactivity series (ignores dilute acid). | CRC Handbook |
| 221 | NICK | solid metal | Nickel, Ni. Density ~8.91 g/cm³, mp 1455 °C (1728 K), bp 2913 °C (3186 K), cp ~0.44 J/g/K, k ~91 W/m/K. Ferromagnetic in reality (no magnetism model in the engine). | CRC Handbook |
| 222 | CHRM | solid metal | Chromium, Cr. Density ~7.19 g/cm³, mp 1907 °C (2180 K), bp 2671 °C (2944 K), cp ~0.45 J/g/K, k ~94 W/m/K. Passivated by a Cr₂O₃ film (like TITN). | CRC Handbook |
| 223 | SILV | solid metal | Silver, Ag. Density ~10.49 g/cm³, mp 961.78 °C (1234.93 K), bp 2162 °C (2435 K), cp ~0.235 J/g/K, k ~429 W/m/K — best conductor of any pure metal. Noble metal. | CRC Handbook |
| 224 | CALC | solid | Calcite / limestone, CaCO₃. Density ~2.71 g/cm³, cp ~0.84 J/g/K, k ~1.3–2 W/m/K. Decomposes at ~825 °C (1098 K) instead of melting. | CRC Handbook; Deer, Howie & Zussman |
| 225 | ALUM | solid metal | Aluminium, Al. Density ~2.70 g/cm³, mp 660.32 °C (933.47 K), bp 2470 °C (2743 K), cp ~0.897 J/g/K, k ~237 W/m/K. Near the top of the reactivity series but oxide-filmed. | CRC Handbook |
| 226 | SODM | solid metal | Sodium, Na. Density ~0.97 g/cm³ (floats on water), mp 97.8 °C (370.95 K), bp 883 °C (1156 K), cp ~1.23 J/g/K, k ~142 W/m/K. Most reactive metal in the game. | CRC Handbook |

## Reactions (18 new — requirement was ≥ 10)

| # | Equation | In-game mapping | File | Rate |
|---|----------|-----------------|------|------|
| 1 | Cu + 2 H₂SO₄ → CuSO₄ + SO₂ + 2 H₂O | COPR + ACID → SALT (CuSO₄ proxy) + SO₂ | COPR.cpp | 1/200 per tick |
| 2 | Cu + Cl₂ → CuCl₂ | COPR + CHLO → 2×SALT (CuCl₂ proxy) | COPR.cpp | 1/100 |
| 3 | 2 Cu + O₂ → 2 CuO | COPR + O₂ → 2×ASH (CuO proxy), only above 1200 K | COPR.cpp | 1/20 |
| 4 | Ni + 2 HCl → NiCl₂ + H₂ | NICK + ACID → H₂ + SALT (NiCl₂ proxy) | NICK.cpp | 1/50 |
| 5 | 2 Ni + O₂ → 2 NiO | NICK + O₂ → 2×ASH (NiO proxy), only above 1073 K | NICK.cpp | 1/20 |
| 6 | 4 Cr + 3 O₂ → 2 Cr₂O₃ | CHRM + O₂ → 2×ASH (Cr₂O₃ proxy), only above 1500 K | CHRM.cpp | 1/20 |
| 7 | Cr + 2 HCl → CrCl₂ + H₂ | CHRM + ACID → H₂ + SALT (CrCl₂ proxy) | CHRM.cpp | 1/200 (passive film) |
| 8 | 2 Ag + S → Ag₂S | SILV + SULF → 2×SOOT (black Ag₂S tarnish proxy) | SILV.cpp | 1/200 |
| 9 | 2 Ag + 2 H₂SO₄ → Ag₂SO₄ + SO₂ + 2 H₂O | SILV + ACID → SALT (Ag₂SO₄ proxy) + SO₂, only above 373 K | SILV.cpp | 1/300 |
| 10 | CaCO₃ → CaO + CO₂ | CALC → CAO + spawned CO₂, only above 1098 K, needs an empty neighbour cell | CALC.cpp | 1/20 |
| 11 | CaCO₃ + 2 HCl → CaCl₂ + CO₂ + H₂O | CALC + ACID → SALT (CaCl₂ proxy) + CO₂ | CALC.cpp | 1/20 |
| 12 | CaCO₃ + SO₂ → CaSO₃ + CO₂ | CALC + SO₂ → SALT (CaSO₃ proxy) + CO₂ (flue-gas scrubbing) | CALC.cpp | 1/100 |
| 13 | 2 Al + 6 HCl → 2 AlCl₃ + 3 H₂ | ALUM + ACID → H₂ + SALT (AlCl₃ proxy) | ALUM.cpp | 1/20 |
| 14 | 2 Al + Fe₂O₃ → 2 Fe + Al₂O₃ | ALUM + RUST → ASH (Al₂O₃ proxy) + IRON, only above 1473 K, both left at 2000 K (thermite) | ALUM.cpp | 1/10 |
| 15 | 4 Al + 3 O₂ → 2 Al₂O₃ | ALUM + O₂ → 2×ASH (Al₂O₃ proxy), only above 1500 K | ALUM.cpp | 1/10 |
| 16 | 2 Na + 2 H₂O → 2 NaOH + H₂ | SODM + WATR/DSTW/SLTW → BASE (NaOH) + H₂, both left at 1200 K | SODM.cpp | 1/5 |
| 17 | 2 Na + Cl₂ → 2 NaCl | SODM + CHLO → 2×SALT | SODM.cpp | 1/10 |
| 18 | 4 Na + O₂ → 2 Na₂O | SODM + O₂ → 2×ASH (Na₂O proxy) | SODM.cpp | 1/50 |

## Cross-checks and deliberate non-reactions

Acid → H₂ rates follow the textbook reactivity series:
MAGN 1/10 > ALUM 1/20 = ZINC 1/20 > NICK 1/50 = LEAD 1/50 >
CHRM 1/200 (passive film) > COPR (no dilute-acid reaction at all;
only hot concentrated H₂SO₄, 1/200, giving SO₂ instead of H₂) >
SILV 1/300, hot concentrated acid only. Full discussion in
`RealisticChemistry.h` section 25.

Deliberate non-reactions (documented in the file headers, not
missing): COPR in dilute acid, SILV in water/dilute acid, CHRM in
brine, ALUM in water, NICK in brine, CALC in pure water.

No loop risk: no product of any v0.5 reaction is a reactant of
another v0.5 reaction that regenerates its own input (BASE never
turns back into SODM, SALT is inert to SODM, ASH is inert to the
metals that make it, H₂ does not regenerate SODM or ALUM).
CALC's decomposition is the only 1 → 2 reaction and it requires a
verified empty neighbour cell for the CO₂ (create_part return
checked >= 0); a full neighbourhood means the particle waits.

## Verification (worker-level, v0.5)

- `g++ -std=c++20 -fsyntax-only -Wall` on all 7 new files plus
  TITN/LEAD/MAGN/ZINC (which include the edited
  RealisticChemistry.h): all clean, no warnings, no errors. The
  check used a /tmp stub of the Meson-generated ElementNumbers.h
  (227 entries, generated from the meson.build list by script —
  the stub is scratch, not in the tree).
- One real bug caught by the check: HeatConduct is `unsigned
  char`, so the literal real values COPR 401 and SILV 429
  overflowed (-Woverflow: 401 → 145, 429 → 173). Both are now
  clamped to 255, the field maximum — still joint-highest in the
  game, above IRON/GOLD at 251 — and the clamp is documented in
  both files and in RealisticChemistry.h §25.
- Registration verified: meson.build list has 227 entries, all
  unique; the 7 new names are the last seven, so IDs are 220–226.
- Not tested (coordinator): full Meson build, in-game scene run.
  No commit, no GitHub repo (per work order).
