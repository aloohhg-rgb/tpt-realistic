# REALISM — v0.7 new elements (worker B)

v0.7 (worker B) adds 6 new elements, appended after worker A's
ETOV in `src/simulation/elements/meson.build` (list order = ID
order, so all existing IDs are unchanged and old saves still
load). Each element follows the v0.3–v0.6 pattern exactly: one
`Element_<NAME>.cpp` file, registration only in the meson.build
list (ElementNumbers.template.h and ElementClasses.cpp are
generated from that list by Meson — no manual edit needed or
made), `//@ ...` comments on every reaction line, real
approximate properties with sources in the file header comment.
One cross-file step: the gallium-embrittlement reaction lives in
`ALUM.cpp` (see GALL.cpp header for why — the v0.6 lesson about
unreachable gates on the molten side).

## ID table

Base game: 195 entries (indices 0–194, `NONE` … `SEED`).
v0.2 (11): RUST = 195 … CNCR = 205. v0.3 (8): SULF = 206 …
GYPS = 213. v0.4 (6): TITN = 214 … ETHN = 219. v0.5 (7):
COPR = 220 … SODM = 226. v0.6 (9): TIN = 227 … KNO3 = 236
(list index + 1 throughout, because the `disabler()` entry
occupies ID 146 — see the note in REALISM-elements-v04.md).
v0.7 worker A (1): ETOV = **237**. v0.7 worker B (6):
GALL = **238**, BROM = 239, UREA = 240, STRN = 241,
BISM = 242, KOH = **243**. Verified by counting the
meson.build list: 243 entries, all unique, last seven in the
order ETOV, GALL, BROM, UREA, STRN, BISM, KOH (list index + 1
= ID). Note: no REALISM-elements-v06.md exists in the tree
(v0.6's elements are covered in REALISM.md instead); this file
follows the REALISM-elements-v05.md pattern.

## Element table

| ID | Name | Type | Real properties (approx. values marked ~) | Sources |
|----|------|------|-------------------------------------------|---------|
| 238 | GALL | solid metal | Gallium, Ga. Density ~5.91 g/cm³, mp 29.76 °C (302.91 K — melts in the hand), bp 2204 °C (2477 K), cp ~0.371 J/g/K, k ~40.6 W/m/K. Solid at room temperature, liquid after ~8 K of warming. | CRC Handbook; NIST Chemistry WebBook |
| 239 | BROM | liquid | Bromine, Br₂. Density ~3.12 g/cm³ (liquid at 25 °C), mp −7.2 °C (265.8 K), bp 58.8 °C (332.0 K), cp ~0.474 J/g/K (liquid), k ~0.12 W/m/K. Only liquid halogen at room temperature; dense red-brown, toxic, volatile oxidiser. | CRC Handbook; NIST Chemistry WebBook |
| 240 | UREA | powder | Urea / carbamide, (NH₂)₂CO. Density ~1.32 g/cm³, decomposes as it melts ~133 °C (406 K, no melt transition), cp ~1.55 J/g/K, k ~0.25 W/m/K. World's most-used nitrogen fertiliser; first organic compound synthesised from inorganic starting materials (Wöhler, 1828). | CRC Handbook; NIST Chemistry WebBook |
| 241 | STRN | solid metal | Strontium, Sr. Density ~2.63 g/cm³, mp 777 °C (1050 K), bp 1382 °C (1655 K), cp ~0.30 J/g/K, k ~35.4 W/m/K. Alkaline-earth metal; its salts colour flames crimson (flame colour not modelled by the engine). | CRC Handbook; NIST Chemistry WebBook |
| 242 | BISM | solid metal | Bismuth, Bi. Density ~9.78 g/cm³, mp 271.4 °C (544.59 K), bp 1564 °C (1837 K), cp ~0.122 J/g/K, k ~7.97 W/m/K. Dense, brittle, pink-tinged heavy metal; unusually non-toxic for its neighbours; expands on freezing (not modelled — no per-element freezing-expansion model). | CRC Handbook; NIST Chemistry WebBook |
| 243 | KOH | powder | Potassium hydroxide / caustic potash, KOH. Density ~2.04 g/cm³, mp 360 °C (633.15 K), bp 1327 °C (1600 K), cp ~1.16 J/g/K, k ~0.5 W/m/K. Deliquescent white solid, one of the strongest common bases; electrolyte of alkaline batteries. | CRC Handbook; NIST Chemistry WebBook |

## Substitutions (why the suggested list changed)

| Suggested | Status | Reason |
|-----------|--------|--------|
| MERC (mercury) | NOT added — already upstream | `MERC.cpp` exists upstream (liquid mercury with its thermal-expansion/absorb model); adding another would duplicate the element. |
| LITH (lithium) | NOT added — already upstream | `LITH.cpp` exists upstream (lithium with water explosion, CO₂ absorption and battery behaviour); the suggested water reaction is already implemented there. |
| SILI (silicon) | NOT added — already upstream | `SLCN.cpp` is upstream "Powdered Silicon"; a second elemental-silicon element would duplicate it. |
| KCL (potassium chloride) | Replaced by KOH | KCL's only in-engine behaviours would be dissolving in water and melting — a repeat of the KNO3/SALT patterns with no distinct reaction (its signature, the lilac flame colour, is not modellable, like STRN's crimson flame). KOH instead adds acid neutralisation, air carbonation and SO₂ scrubbing — chemistry the fork did not have. |
| GALL, BROM, UREA | Added as suggested | — |
| STRN, BISM | Added as justified substitutes | STRN: group-2 water/acid/chlorine chemistry between MAGN and SODM, plus the crimson-flame identity. BISM: the below-hydrogen counterpoint to the reactive metals (inert to water and dilute acid, like COPR) with chlorine/sulfur/hot-air chemistry. |

## Reactions (21 new — requirement was 8–10)

| # | Equation | In-game mapping | File | Rate |
|---|----------|-----------------|------|------|
| 1 | 2 Ga + 6 HCl → 2 GaCl₃ + 3 H₂ | GALL + ACID → H₂ + SALT (GaCl₃ proxy) | GALL.cpp | 1/20 per tick |
| 2 | 4 Ga + 3 O₂ → 2 Ga₂O₃ | GALL + O₂ → 2×ASH (Ga₂O₃ proxy), no temp gate (room-temp tarnish, protective skin) | GALL.cpp | 1/200 |
| 3 | Ga(l) + Al → Al crumbles (liquid-metal embrittlement) | ALUM + LAVA(GALL) → DUST, gallium unchanged (catalytic), no temp gate | ALUM.cpp | 1/20 |
| 4 | H₂ + Br₂ → 2 HBr | BROM + H₂ → 2×ACID (HBr proxy; no HBr-gas element) | BROM.cpp | 1/20 |
| 5 | 2 Na + Br₂ → 2 NaBr | BROM + SODM → 2×SALT (NaBr proxy) | BROM.cpp | 1/10 |
| 6 | 2 Fe + 3 Br₂ → 2 FeBr₃ | BROM + IRON → 2×SALT (FeBr₃ proxy) | BROM.cpp | 1/50 |
| 7 | Br₂ + flame → quenched (halogen radical scavenging) | BROM + FIRE → BROM + SMKE, BROM unchanged (catalytic) | BROM.cpp | 1/10 |
| 8 | (NH₂)₂CO + H₂O → 2 NH₃ + CO₂ | UREA + WATR → AMMO + CO₂ | UREA.cpp | 1/500 (1/100 above 350 K) |
| 9 | (NH₂)₂CO → NH₃ + residue | UREA → AMMO, only above 400 K (biuret/cyanuric residue not tracked) | UREA.cpp | 1/100 |
| 10 | (NH₂)₂CO(s) → (NH₂)₂CO(aq) | UREA + WATR → WATR (dissolved urea; WATR, not SLTW — the solution is not salty) | UREA.cpp | 1/1000 |
| 11 | Sr + 2 H₂O → Sr(OH)₂ + H₂ | STRN + WATR/DSTW/SLTW → BASE (Sr(OH)₂ proxy, SODM convention) + H₂, both left at 400 K | STRN.cpp | 1/20 |
| 12 | Sr + 2 HCl → SrCl₂ + H₂ | STRN + ACID → H₂ + SALT (SrCl₂ proxy) | STRN.cpp | 1/10 |
| 13 | 2 Sr + O₂ → 2 SrO | STRN + O₂ → 2×ASH (SrO proxy), no temp gate (tarnishes at room temp) | STRN.cpp | 1/50 |
| 14 | Sr + Cl₂ → SrCl₂ | STRN + CHLO → 2×SALT (SrCl₂ proxy) | STRN.cpp | 1/20 |
| 15 | 2 Bi + 3 Cl₂ → 2 BiCl₃ | BISM + CHLO → 2×SALT (BiCl₃ proxy) | BISM.cpp | 1/50 |
| 16 | 2 Bi + 3 S → Bi₂S₃ | BISM + SULF → 2×SOOT (Bi₂S₃ proxy; SILV tarnish precedent) | BISM.cpp | 1/100 |
| 17 | 4 Bi + 3 O₂ → 2 Bi₂O₃ | BISM + O₂ → 2×ASH (Bi₂O₃ proxy), only above 500 K (just below the 544.59 K melt) | BISM.cpp | 1/50 |
| 18 | KOH(s) → KOH(aq) | KOH + WATR/DSTW → BASE + WATR, BASE life 25–74 (POTA lye-leach pattern) | KOH.cpp | 1/50 |
| 19 | KOH + HCl → KCl + H₂O | KOH + ACID → SALT (KCl proxy) + WATR | KOH.cpp | 1/20 |
| 20 | 2 KOH + CO₂ → K₂CO₃ + H₂O | KOH + CO₂ → SALT (K₂CO₃ proxy) + WATR | KOH.cpp | 1/100 |
| 21 | 2 KOH + SO₂ → K₂SO₃ + H₂O | KOH + SO₂ → SALT (K₂SO₃ proxy) + WATR (flue-gas scrubbing, CALC precedent) | KOH.cpp | 1/100 |

## Cross-checks and deliberate non-reactions

Acid → H₂ rates follow the textbook reactivity series (see
RealisticChemistry.h section 25 for the v0.5 ordering):
STRN 1/10 = MAGN 1/10 (group-2 metals; strontium is more
reactive than magnesium in reality, but both sit in the same
in-game band) > GALL 1/20 = ALUM 1/20 = ZINC 1/20 > BISM
(no dilute-acid reaction at all — below hydrogen, like COPR).
Water rates: STRN 1/20 sits between MAGN's cold-water 1/100
and SODM's 1/5, matching the group trend Mg < Ca < Sr << Na;
GALL and BISM have no water reaction, as in reality.

Hot gates are all reachable (the v0.6 lesson): BISM's 500 K
gate sits just below its 544.59 K melt; UREA's 400 K
decomposition gate sits just below its ~406 K decomposition
point and there is no melt to hide behind (ITH, the CALC
pattern); GALL's and STRN's tarnish reactions have no gate
because both metals oxidise at room temperature, and a gate
above GALL's 302.91 K melt would be unreachable for solid
GALL. The embrittlement step deliberately has no temperature
gate either — liquid-metal embrittlement works at room
temperature, and ~310 K gallium cannot melt aluminium.

Deliberate non-reactions (documented in the file headers, not
missing): GALL in water; BISM in water and in dilute acid
(needs oxidising nitric acid, for which no element exists);
BROM boiling — bromine vapour is not tracked because no
bromine-vapour element exists and PT_GAS would be wrong (it is
flammable; bromine vapour is a toxic oxidiser), so
HighTemperature is ITH; UREA melting — it decomposes as it
melts, so there is no melt transition; BISM's freezing
expansion and STRN's / GALL's flame colours are not modelled
by the engine and are stated, not faked.

Proxies, stated honestly in every file header: SALT for
soluble chlorides (GaCl₃, SrCl₂, BiCl₃, NaBr, FeBr₃, KCl) and
for potassium carbonate/sulfite (K₂CO₃, K₂SO₃); ASH for metal
oxides (Ga₂O₃, SrO, Bi₂O₃); SOOT for dark Bi₂S₃ (SILV
precedent); ACID for HBr (strong-acid analogue, no HBr-gas
element); BASE for aqueous hydroxides (Sr(OH)₂, KOH(aq) — the
SODM/POTA convention); WATR for dissolved urea (not SLTW —
the solution is not salty); DUST for crumbled embrittled
aluminium.

No loop risk: no product of any v0.7 reaction is a reactant of
another v0.7 reaction that regenerates its own input (BASE
never turns back into STRN or KOH — BASE + ACID neutralisation
consumes BASE to SALT; SALT is inert to the metals that make
it; ASH and SOOT are inert to the metals that make them; H₂
does not regenerate GALL, STRN or BROM; DUST never becomes
ALUM; AMMO and CO₂ never turn back into UREA). The
embrittlement step consumes no gallium, so it cannot run away
any further than the LAVA(GALL) supply allows.

## Test scene

`run-v7-new/autorun.lua` (with `run-v7-new/powder.pref`,
copied from `run-v6-new/`): places the six new elements in
separated rows with reactant patches adjacent or below them
(gases are placed below so they rise into the row), prints
per-type counts for the six new elements plus LAVA, H₂, SALT,
ACID, AMMO, CO₂, SLTW, ASH, DUST, BASE and WATR to stdout at
frames 1, 300 and 600, and prints `done` at frame 600. The
GALL row is preheated to 310 K (guarded `pcall` around the
`sim.partProperty` temperature set, so a missing setter only
skips the preheat) so the gallium melts to LAVA(GALL) and the
ALUM.cpp embrittlement step can fire in-scene; without the
preheat the row still demonstrates the GALL + ACID reaction at
ambient temperature.

## Verification (worker-level, v0.7)

No build or test was run by this worker (per the task: the
coordinator builds once after integration, and the tree is
shared — no meson/ninja, no git). Worker-level checks done:
meson.build list counted (243 entries, all unique; ETOV = 237,
GALL = 238, BROM = 239, UREA = 240, STRN = 241, BISM = 242,
KOH = 243, list index + 1); every `PT_*` identifier referenced
in the six new files (plus the ALUM.cpp branch) exists in the
meson.build list; every new file follows the TIN.cpp /
SODM.cpp / KNO3.cpp conventions (header with real properties
and sources, `//@` comments on every reaction, `rng.chance`
probabilities, `part_change_type`); the two ALUM.cpp edits
(header note + embrittlement branch) match the LEAD.cpp
solder pattern they copy.
