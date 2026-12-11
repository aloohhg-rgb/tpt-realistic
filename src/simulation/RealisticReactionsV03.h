#pragma once
// RealisticReactionsV03.h — documented reaction table for the
// realistic fork, v0.3 (new elements + reactions).
//
// Companion to RealisticChemistry.h (v0.1/v0.2, reactions 1-20).
// This header contains no code, only documentation, so including
// it cannot change behaviour. It is NOT included by the element
// files (they include RealisticChemistry.h); it is the
// consolidated v0.3 table, and each reaction is also documented
// inline at its implementation site with a //@ annotation.
//
// Conventions (same as RealisticChemistry.h):
//   * One particle is NOT one molecule. A particle is a fixed,
//     arbitrary amount of material (a "parcel"). Ratios are stated
//     per particle, not per mole.
//   * "Particle-conserving" means a reaction consumes as many
//     particles as it produces at the reaction site (or the loss is
//     explicitly counted), so one reagent particle cannot convert
//     an unbounded amount of material. Where the real stoichiometry
//     is not 1:1 it is compressed to 1:1 per particle, as in v0.2.
//   * A catalyst is never consumed by the reaction it catalyses.
//
// ---------------------------------------------------------------------------
// 21. Sulfur combustion (SULF.cpp; new element SULF, new gas SO2)
//     Real world:
//         S + O2 -> SO2
//     (sulfur burns in air with a blue flame, auto-ignition
//     ~232 C / 505 K; CRC Handbook). In game: a SULF particle
//     hotter than 505 K next to an O2 particle converts with
//     chance 1/10 per tick, and BOTH particles become SO2
//     (1:1 per particle, which happens to match the real 1:1
//     molar ratio). SULF is also Flammable 60, so an adjacent
//     flame ignites it through the generic FIRE.cpp path.
//     Ratio used: 1 SULF + 1 O2 -> 2 SO2.
//
// 22. Iron + sulfur -> iron sulfide (SULF.cpp)
//     Real world:
//         Fe + S -> FeS
//     (iron(II) sulfide; finely divided Fe + S mixtures ignite
//     at ~150-200 C; standard textbooks). In game: a SULF
//     particle hotter than 505 K next to IRON converts the IRON
//     to BMTL with chance 1/50 per tick and the SULF particle is
//     consumed. BMTL (breakable metal) is a PROXY for the brittle
//     iron-sulfide crust — there is no FeS element. 2 particles
//     -> 1 (documented loss).
//     Ratio used: 1 SULF + 1 IRON -> 1 BMTL (FeS proxy).
//
// 23. Hydrogen peroxide catalytic decomposition (HPOX.cpp;
//     new element HPOX; catalyst family MIRON / RUST / CAO)
//     Real world:
//         2 H2O2 -> 2 H2O + O2
//     (textbook decomposition; manganese dioxide is the classic
//     school catalyst, but iron(III) oxide / rust catalyses it
//     too — Fenton-type chemistry — and alkali accelerates it;
//     CRC Handbook / standard textbooks). v0.2 deliberately did
//     NOT add H2O2 because no catalyst family existed yet; v0.3
//     adds the catalyst family (molten iron / rust as iron
//     oxides, quicklime as the alkali) and the element together.
//     In game: an HPOX particle next to MIRON, RUST or CAO
//     decomposes with chance 1/50 per tick. The HPOX particle
//     becomes WATR; the O2 is spawned into a random empty
//     neighbouring cell when one is free, else it is lost (same
//     documented simplification as LIME calcination). The
//     catalyst particle is unchanged.
//     Ratio used: 1 HPOX -> 1 WATR + (0-1) O2.
//
// 24. Hydrogen peroxide slow uncatalysed decomposition (HPOX.cpp)
//     Real world: same equation as 23; uncatalysed H2O2 keeps for
//     months in a dark bottle (the slow rate is the reason it can
//     be sold at all). In game: chance 1/5000 per tick, HPOX ->
//     WATR, and the O2 is NOT spawned on this path (1 particle in,
//     1 out — the gas is treated as lost to the air field).
//     Ratio used: 1 HPOX -> 1 WATR.
//
// 25. Hydrogen peroxide bleaching of wood (HPOX.cpp)
//     Real world: H2O2 oxidises lignin in wood (the basis of
//     peroxide wood bleaching; CRC Handbook / wood-chemistry
//     literature). In game: HPOX next to WOOD converts with
//     chance 1/1000 per tick; the HPOX becomes WATR (spent
//     peroxide) and the WOOD becomes SAWD (broken-down fibres).
//     Ratio used: 1 HPOX + 1 WOOD -> 1 WATR + 1 SAWD.
//
// 26. Hydrogen peroxide bleaching / killing plants (HPOX.cpp)
//     Real world: concentrated H2O2 oxidises plant tissue
//     (it is a disinfectant / herbicide at high strength; the
//     same oxidative damage as reaction 25, on living tissue).
//     In game: HPOX next to PLNT converts with chance 1/500 per
//     tick; the HPOX becomes WATR and the PLNT particle is
//     destroyed. 2 particles -> 1 (documented loss).
//     Ratio used: 1 HPOX + 1 PLNT -> 1 WATR.
//
// 27. Sodium bicarbonate + acid neutralisation (SODA.cpp;
//     new element SODA)
//     Real world:
//         NaHCO3 + HCl -> NaCl + CO2 + H2O
//     (baking soda + acid fizzing; textbook chemistry). In game:
//     a SODA particle next to ACID converts with chance 1/20 per
//     tick; the SODA becomes CO2 and the ACID becomes SALT
//     (proxy for NaCl — no NaCl-specific element is needed since
//     SALT already is NaCl). The water product is not modelled.
//     Ratio used: 1 SODA + 1 ACID -> 1 CO2 + 1 SALT.
//
// 28. Sodium bicarbonate thermal decomposition (SODA.cpp)
//     Real world:
//         2 NaHCO3 -> Na2CO3 + CO2 + H2O   (above ~80 C / 353 K)
//     (sodium carbonate, washing soda; CRC Handbook). In game: a
//     SODA particle hotter than 353 K converts with chance 1/200
//     per tick; it becomes SALT (proxy for sodium carbonate —
//     there is no Na2CO3 element) and the CO2 is spawned into a
//     neighbouring empty cell when one is free, else lost.
//     Ratio used: 1 SODA -> 1 SALT + (0-1) CO2.
//
// 29. Sulfur dioxide dissolving in water (SO2.cpp; new gas SO2)
//     Real world:
//         SO2 + H2O <=> H2SO3
//     (sulfurous acid; SO2 is very soluble in water; CRC
//     Handbook). In game: an SO2 particle next to WATR/DSTW
//     converts with chance 1/100 per tick; the SO2 becomes ACID
//     and the water is the solvent and is unchanged (same
//     convention as CHLO hydrolysis, RealisticChemistry.h 15).
//     Ratio used: 1 SO2 -> 1 ACID (water unchanged).
//
// 30. Sulfur dioxide smothering fire (SO2.cpp)
//     Real world: SO2 is a non-flammable gas heavier than air; it
//     displaces oxygen and blankets a flame, as CO2 does (CO2.cpp
//     already smothers FIRE this way). In game: an SO2 particle
//     next to FIRE kills the FIRE particle with chance 1/30 per
//     tick; the SO2 is unchanged.
//     Ratio used: 1 FIRE destroyed per event; SO2 unchanged.
//
// 31. Sulfur dioxide damaging plants (SO2.cpp)
//     Real world: SO2 is a phytotoxic air pollutant; dissolved
//     SO2 / sulfurous acid injures leaves (acid-gas injury;
//     air-pollution literature). In game: an SO2 particle next to
//     PLNT destroys the PLNT particle with chance 1/500 per tick;
//     the SO2 is not consumed (one gas parcel can damage many
//     leaves — documented simplification, as with AMMO
//     fertiliser in RealisticChemistry.h 14).
//     Ratio used: 1 PLNT destroyed per event; SO2 unchanged.
//
// 32. Zinc + acid -> hydrogen (ZINC.cpp; new element ZINC)
//     Real world:
//         Zn + 2 HCl -> ZnCl2 + H2
//     (zinc is above hydrogen in the reactivity series; textbook
//     single-displacement reaction). In game: a ZINC particle
//     next to ACID converts with chance 1/20 per tick; the ZINC
//     becomes H2 and the ACID becomes SALT (proxy for zinc
//     chloride — no ZnCl2 element exists). The real 1:2
//     stoichiometry is compressed to 1:1 per particle.
//     Ratio used: 1 ZINC + 1 ACID -> 1 H2 + 1 SALT.
//
// 33. Zinc sacrificial protection of iron (ZINC.cpp)
//     Real world: zinc is more reactive than iron, so when zinc
//     and iron are in electrical contact in water, the zinc
//     corrodes instead of the iron — galvanising (ASM / corrosion
//     literature; the reactivity series Zn > Fe). In game, two
//     halves, both using ASH as a proxy for the white zinc
//     corrosion product ("white rust", ZnO / Zn(OH)2 — no ZnO
//     element exists, and ASH is the closest pale powder):
//       (a) ZINC next to RUST restores the rust to IRON with
//           chance 1/100 per tick, and the ZINC itself becomes
//           ASH (the zinc is consumed protecting the iron).
//           Mirrors the GOLD + BMTL -> IRON pattern in GOLD.cpp.
//       (b) ZINC next to BRIN corrodes preferentially with chance
//           1/500 per tick, becoming ASH; neighbouring IRON is
//           not touched by this step — that is the point of a
//           sacrificial anode (the iron would otherwise rust via
//           the IRON + BRIN -> RUST route).
//     Ratio used: 1 ZINC + 1 RUST -> 1 ASH + 1 IRON;
//     1 ZINC (+ BRIN) -> 1 ASH.
//
// 34. Ethanol combustion (ETOH.cpp; new element ETOH)
//     Real world:
//         C2H5OH + 3 O2 -> 2 CO2 + 3 H2O
//     (auto-ignition 363 C / 636 K; CRC Handbook / NIST). In
//     game: an ETOH particle hotter than 636 K next to O2
//     converts with chance 1/20 per tick; the ETOH becomes CO2
//     and the O2 becomes WTRV. The real 1:3 stoichiometry is
//     compressed to 1:1 per particle. Below 636 K the generic
//     Flammable path (Flammable 60) still ignites ETOH from an
//     adjacent flame.
//     Ratio used: 1 ETOH + 1 O2 -> 1 CO2 + 1 WTRV.
//
// 35. Ethanol dilution in water (ETOH.cpp)
//     Real world: ethanol is fully miscible with water in all
//     proportions (CRC Handbook). In game: an ETOH particle next
//     to WATR converts with chance 1/200 per tick, becoming WATR
//     itself — a concentrated ethanol parcel diluting away into
//     the surrounding water. No ethanol/water mixture element
//     exists, so the mixture is modelled as water.
//     Ratio used: 1 ETOH + 1 WATR -> 2 WATR.
//
// 36. Soap emulsification of oil, ethanol as co-solvent (ETOH.cpp)
//     Real world: soap stabilises oil droplets in water (an
//     emulsion); ethanol is a co-solvent that helps disperse the
//     oil (surfactant / colloid literature; upstream SOAP.cpp
//     already equalises SOAP/OIL velocities). In game: an ETOH
//     particle next to an OIL particle, with a SOAP particle also
//     adjacent, gives the OIL particle the ethanol's velocity
//     with chance 1/10 per tick — the oil droplet is dispersed
//     and carried along. NO particle changes type: this is a
//     physical dispersion, not a chemical reaction, and the oil
//     is not destroyed. SOAP is required (without soap there is
//     no emulsion, only two immiscible liquids).
//     Ratio used: 0 particles consumed; 1 OIL velocity changed.
//
// 37. Glycerol slow combustion (GLYC.cpp; new element GLYC)
//     Real world:
//         2 C3H8O3 + 7 O2 -> 6 CO2 + 8 H2O
//     (flash point 160 C, auto-ignition 370 C / 643 K; CRC
//     Handbook). In game: a GLYC particle hotter than 643 K next
//     to O2 converts with chance 1/200 per tick (vs 1/20 for
//     ETOH — the "burns slowly" part); the GLYC becomes CO2 and
//     the O2 becomes WTRV. Real 2:7 stoichiometry compressed
//     to 1:1 per particle.
//     Ratio used: 1 GLYC + 1 O2 -> 1 CO2 + 1 WTRV.
//
// 38. Glycerol dilution in water (GLYC.cpp)
//     Real world: glycerol is fully miscible with water (CRC
//     Handbook). In game: as reaction 35 — a GLYC particle next
//     to WATR becomes WATR with chance 1/100 per tick (faster
//     than ethanol's 1/200, matching glycerol's stronger
//     water affinity). No mixture element exists.
//     Ratio used: 1 GLYC + 1 WATR -> 2 WATR.
//
// 39. Glycerol absorbing water vapour (GLYC.cpp)
//     Real world: glycerol is hygroscopic — it absorbs water
//     vapour from the air (it is used as a desiccant / humectant;
//     CRC Handbook). In game: a GLYC particle next to WTRV
//     destroys the WTRV particle with chance 1/100 per tick; the
//     glycerol is unchanged (documented simplification: one
//     glycerol parcel can absorb many steam parcels, as a
//     desiccant does).
//     Ratio used: 1 WTRV destroyed per event; GLYC unchanged.
//
// ---------------------------------------------------------------------------
// Deliberately NOT added in v0.3 (with reasons):
//   * GYPS (gypsum, CaSO4.2H2O) and its setting reaction
//         CaSO4.1/2H2O + 3/2 H2O -> CaSO4.2H2O   (plaster sets)
//     GYPS was in the candidate list, but the v0.3 brief allows
//     only 7 new elements (IDs 207-213) and requires at least one
//     gas. Sulfur combustion needs a real SO2 gas product, so SO2
//     took GYPS's slot. GYPS is deferred to a later round (it
//     would be ID 214), not rejected: the equation above is
//     recorded here so the next round can implement it directly.
//   * Glycerol nitration (GLYC + ACID -> nitroglycerin). This is
//     an explosive synthesis and is explicitly out of scope for
//     this fork. ACID next to GLYC does nothing; GLYC is modelled
//     only as a viscous sweet liquid that burns slowly. No
//     explosive is added by this round.
//   * SO2 -> SO3 oxidation (the Contact process). Real, but it
//     needs a vanadium-pentoxide catalyst and a separate SO3
//     element; neither exists in the game, so it is deferred.
//   * Zn + O2 -> ZnO (zinc burning in air). Real (bright white
//     flame), but it needs FIRE.cpp ignition handling owned by
//     another worker; deferred, not modelled.
//   * H2O2 + ACID / H2O2 as a rocket monopropellant. Real, but
//     out of scope; HPOX is modelled only as an oxidiser /
//     bleach / slow decomposer.
//   * A dedicated ethanol-vapour or glycerol-vapour element.
//     ETOH and GLYC boil to PT_GAS (the generic flammable
//     vapour, as OIL does) instead; a dedicated vapour would cost
//     an element slot each.
//   * A dedicated Na2CO3 (washing soda) or ZnCl2 / ZnO element.
//     SALT is used as the proxy solid salt in reactions 27, 28
//     and 32, and ASH as the proxy white-rust powder in 33;
//     each proxy is documented at the reaction site.
//
// ---------------------------------------------------------------------------
// What is still simplified (applies to all of the above; do NOT
// claim full chemistry):
//   * No pH, no acid/base strength scale, no molar masses per
//     particle (same as RealisticChemistry.h).
//   * No real gas law; gas particles do not carry mole counts.
//   * No reaction kinetics beyond per-tick chances; temperature
//     is the only rate variable, in Kelvin per particle.
//   * Proxies are used where the real product has no element:
//     BMTL for FeS (22), SALT for NaCl/Na2CO3/ZnCl2 (27, 28,
//     32), ASH for ZnO/Zn(OH)2 white rust (33), PT_GAS for
//     ethanol/glycerol vapour, WATR for dilute ethanol/glycerol
//     mixtures (35, 38). Each proxy is documented at its site.
