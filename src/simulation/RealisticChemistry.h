#pragma once
// RealisticChemistry.h — documented reaction table for the realistic fork.
//
// Purpose: record, for each chemistry-relevant reaction touched by Area 4
// (Chemistry), the real-world equation, the in-game simplification actually
// implemented, and the stoichiometric ratio the code uses. This header
// contains no code, only documentation, so including it cannot change
// behaviour; element files include it so the table travels with the code.
//
// Conventions used throughout:
//   * One particle is NOT one molecule. A particle is a fixed, arbitrary
//     amount of material (a "parcel"). Ratios below are therefore stated
//     per particle, not per mole, and are gameplay-scale simplifications.
//   * "Mass-conserving" below means particle-count conserving at the
//     reaction site: a reaction consumes as many particles as it produces
//     (or the consumption is explicitly counted, e.g. via a life budget),
//     so one reagent particle cannot dissolve / burn / oxidise an
//     unbounded amount of material.
//
// ---------------------------------------------------------------------------
// 1. Acid dissolution (ACID.cpp)
//    Real world (example, hydrochloric acid on limestone):
//        2 HCl + CaCO3 -> CaCl2 + CO2 + H2O
//    i.e. a fixed amount of acid neutralises a fixed amount of base; spent
//    acid is gone (it becomes salt + water + gas), it does not keep eating.
//    In game: each ACID particle carries a life budget (default 75, it only
//    dissolves while life > 50). Every dissolved target particle costs
//    ACID_DISSOLVE_COST (2) life, so one ACID particle dissolves at most
//    13 target particles and is then spent (killed). Neighbouring ACID
//    particles share life by diffusion, which conserves the total budget
//    of a pool. Dissolution is exothermic: the acid heats up by an amount
//    that falls as the target's Hardness rises.
//    Ratio used: 1 ACID : <= 13 dissolved targets (was: <= 25, cost 1).
//    Special cases kept from upstream: ACID + LITH -> H2 (hydrogen is
//    released when acid attacks lithium); ACID + PLEX/NITR/GUNP/RBDM/LRBD
//    ignites both particles (acid attack on a reactive/explosive solid);
//    ACID + WTRV -> CAUS (neutralisation to caustic) is unchanged.
//    Still simplified: no acid strength per target beyond Hardness,
//    no salt/water products (target just vanishes, except LITH -> H2).
//    pH is now stored per particle (tmp2, see section 21); v0.5:
//    the dissolve chance AND cost scale with pH in ACID.cpp.
//
// 2. Combustion, oxygen depletion (O2.cpp, CO2.cpp; FIRE.cpp is Area 1)
//    Real world (example, octane):
//        2 C8H18 + 25 O2 -> 16 CO2 + 18 H2O + heat
//    i.e. fuel + oxygen -> carbon dioxide + water + heat, and the oxygen
//    is consumed: no oxygen, no sustained flame.
//    In game: FIRE already tracks oxidiser/fuel contact in its tmp bits
//    (bit 1 = H2 seen, bit 2 = O2 seen; both set -> FIRE becomes WTRV,
//    i.e. H2 + O2 -> water). O2 next to FIRE is consumed ONLY when it
//    is actually oxidising fuel (v0.4; before v0.4 an O2 particle next
//    to FIRE became FIRE with probability 2/3 and CO2 with 1/3, so a
//    flame front advanced through pure oxygen with no fuel at all —
//    oxygen was treated as a fuel). Now (O2.cpp): when an O2 particle
//    has a FIRE neighbour, it scans its own neighbours for a flammable
//    fuel particle; if one is present (and no H2 — hydrogen + oxygen
//    is handled by the FIRE tmp-bit path, H2 + O2 -> WTRV, not by
//    turning O2 into CO2), the O2 is spent with chance 1/3 per tick
//    and becomes CO2, the combustion product (the carbon comes from
//    the fuel parcel; 1 O2 + fuel -> 1 CO2). With no fuel nearby the
//    O2 is only heated by the flame, not consumed, and the flame does
//    not advance through pure oxygen. The FIRE particle still gets
//    its temperature boost from O2 contact, and FIRE.cpp still feeds
//    a flame's life when O2 is near (1/30 per tick) and starves it in
//    near-vacuum without O2, so a fire in plain air (implicit ambient
//    air) still burns normally.
//    CO2.cpp is unchanged in behaviour: CO2 smothers adjacent FIRE
//    (kills it) and is itself only rarely consumed (1/30), which matches
//    CO2 acting as an inert blanket gas, not a reagent. CO2 + water ->
//    carbonated water (CBNW) is already 1:1 particle-conserving.
//    Ratio used: 1 O2 consumed (1/3 per tick, fuel present) -> 1 CO2.
//    Still simplified: the H2O product of hydrocarbon combustion is
//    not spawned (the O2 particle becomes CO2 alone). v0.5: there
//    IS now a continuous O2 field — Air::o2[YCELLS][XCELLS], mole
//    fraction 0..1, ambient 0.21, diffused 0.05/frame, depleted
//    0.001/frame per burning FIRE particle and per O2 particle
//    spent to CO2 (O2.cpp hook), replenished 0.0005/frame toward
//    ambient and +0.002 per PLNT O2 release (PLNT.cpp hook).
//    FIRE starves (life -= 2) when no O2 particle is adjacent and
//    the field is < 0.05, so a sealed room can suffocate while
//    open air burns normally. Particle O2 remains the primary
//    reagent; the field is the continuous background.
//
// 3. Lava + water -> steam + stone (FIRE.cpp updateLegacy, Area 1's file)
//    Real world: molten rock at ~1200-1500 C quenched by water. Cooling
//    1 kg of lava by ~500 K (cp ~ 1 kJ/kg/K) plus solidification (latent
//    heat ~ 400 kJ/kg) releases ~ 900 kJ, enough to boil ~ 0.35 kg of
//    water (heating + latent heat of vaporisation ~ 2600 kJ/kg). Real
//    mass ratio is therefore roughly 1 lava : 0.2-0.35 water.
//    In game (unchanged by this area, FIRE.cpp is read-only for us): the
//    reaction is already 1:1 per particle — one LAVA particle touched by
//    water becomes one STNE particle and the water particle is destroyed.
//    That 1:1 ratio is KEPT as a gameplay simplification (particles are
//    equal parcels; a 1:0.3 ratio would need fractional particles), but
//    one real effect is MISSING: no steam (WTRV) is produced, the water
//    just vanishes. Suggested patch for Area 1 (one line in updateLegacy,
//    where the water particle is killed): create a WTRV particle at the
//    water's position before killing it, so the reaction reads
//    1 LAVA + 1 WATR -> 1 STNE + 1 WTRV.
//    Ratio documented: 1 LAVA + 1 WATR -> 1 STNE (+ 1 WTRV once Area 1
//    adds the steam); real mass ratio ~1 : 0.2-0.35, game uses 1:1.
//
// 4. Thermite (THRM.cpp; ignition spread in FIRE.cpp, Area 1's file)
//    Real world: Fe2O3 + 2 Al -> 2 Fe + Al2O3, delta-H strongly negative.
//    Ignites only above ~1200 C (1473 K), then self-sustaining, burns at
//    ~2500 C, and leaves molten iron. It carries its own oxidiser (the
//    iron oxide), so it needs no air and cannot be smothered; water on
//    thermite is ineffective and dangerous.
//    In game: THRM.cpp now self-ignites when its own temperature reaches
//    1473 K (e.g. heated by conduction from hot metal, with no flame in
//    contact), converting to LAVA(THRM) at 3500 K with tmp = 20 — the
//    same values FIRE.cpp already uses when a flame/lava/plasma particle
//    touches THRM, so both ignition routes converge on one burn state.
//    Simulation.cpp then holds LAVA(THRM) at 3500 K while tmp > 0 and
//    solidifies it to BMTL (molten iron -> iron) on cooling, which is the
//    correct product. The 1/500-per-tick ignition chance in FIRE.cpp
//    makes a thermite pile ignite as a progressive front, not all at once.
//    Ratio used: 1 THRM -> 1 LAVA(THRM, 3500 K) -> 1 BMTL.
//    Still simplified: no separate Al2O3 slag product (the whole particle
//    becomes iron), no ignition-temperature check on the FIRE.cpp
//    adjacency path (any adjacent flame ignites it — Area 1's code).
//
// 5. Gunpowder deflagration (GUNP.cpp; spread in FIRE.cpp, Area 1's file)
//    Real world (black powder, idealised):
//        2 KNO3 + S + 3 C -> K2S + N2 + 3 CO2 + heat
//    The nitrate is an internal oxidiser, so gunpowder burns without air.
//    It DEFLAGRATES (subsonic burn front, ~cm/s to m/s in loose powder),
//    it does not detonate; confinement and quantity turn deflagration
//    into an explosion, not a supersonic shock.
//    In game: GUNP burns via the generic flammable path in FIRE.cpp
//    (ignition chance per tick per adjacent flame = Flammable / 1000)
//    plus auto-ignition at 673 K (400 C, matching real black-powder
//    auto-ignition ~300-450 C). Flammable was lowered 600 -> 400 so the
//    burn crosses a pile as a visible front over several ticks instead of
//    flashing the whole pile in 1-2 ticks, while staying 20x more
//    ignitable than OIL/WOOD (Flammable 20). Explosive = 1 is kept, so
//    burning still raises pressure (the in-game "explosion"). No air is
//    needed, which is correct for powder.
//    Ratio used: ignition chance 40% per adjacent flame per tick;
//    1 GUNP -> 1 FIRE (then SMKE/pressure as upstream).
//    Still simplified: no K2S/N2/CO2 product split (products are FIRE +
//    pressure), and a large confined pile still "explodes" via pressure
//    rather than modelling confinement.
//
// 6. Explosions (BOMB.cpp, BANG.cpp, DEST.cpp) — falloff added in v0.3
//    (physics core, RealisticPhysics.h — this section's earlier note
//    that falloff was "left to Area 1" is superseded).
//    BOMB now destroys with probability exp(-r/lambda_eff) (1.0 inside
//    r <= 1, ~0.07 for soft material at r = 8, ~0.33 for iron) and adds
//    pressure 0.5 * exp(-r/3) per pixel, total impulse ~21 units — the
//    same total as the old flat 0.1 * ~201 px, concentrated near the
//    centre. Hard materials (DMND/iron/steel/stone) survive further
//    out; DMND/CLNE/PCLN/BCLN/VIBR are still never destroyed. BANG
//    (TNT) now spreads 0.3 * exp(-r/2) over r <= 4 (total ~4.5 units,
//    peak 0.3/cell vs the old flat 0.5 at one cell) and destroys
//    within r <= 4 with the same falloff — vanilla BANG destroyed
//    nothing directly, so that is a deliberate behaviour change.
//    Real blast overpressure falls off roughly as 1/r^3 (far field);
//    the game uses exp(-r/lambda), finite at r = 0 and tabulation-
//    cheap, as a game-scale compression — see RealisticPhysics.h for
//    the TNT-equivalent scaling note. DEST already consumes its own
//    life as it destroys (life -= 4 per kill, 12 for solids), which
//    is a built-in falloff; it is unchanged.
//
// 7. Rusting — iron corrosion (IRON.cpp, BMTL.cpp, MIRON.cpp,
//    CHLO.cpp; new element RUST)
//    Real world:
//        4 Fe + 3 O2 + 6 H2O -> 4 Fe(OH)3
//    i.e. rust needs BOTH water and oxygen; dry air or oxygen-free
//    water alone does not rust iron. Chloride (salt, seawater,
//    brine) accelerates rusting strongly by breaking down the
//    protective oxide film (ASM / corrosion literature; CRC
//    Handbook values: Fe2O3 density 5.26 g/cm3, rust ~3.9-4.3).
//    In game (v0.4; before v0.4 the O2/H2O in the equation was
//    ambient air, never a consumed particle): every route to RUST
//    now requires a neighbouring oxidant particle (O2 gas or liquid
//    water, found by FindOxidantNeighbour below) and CONSUMES it —
//    the oxidant particle also becomes RUST, because its oxygen /
//    hydrogen ends up in the rust scale. Per-particle bookkeeping:
//    1 iron particle + 1 oxidant particle -> 2 RUST (the real 4:3
//    Fe:O2 molar ratio is compressed to 1:1 at parcel scale, as
//    elsewhere). Routes:
//      * IRON + BRIN -> RUST (1/100 per tick with a brine
//        neighbour, plus an oxidant neighbour; the fastest route,
//        chloride-driven). The brine itself is not consumed (it is
//        the electrolyte, not a reagent).
//      * BMTL + BRIN -> RUST (1/300, plus oxidant), BMTL + WATR/
//        DSTW -> RUST (1/3000; the water neighbour IS the oxidant
//        and is consumed: 1 BMTL + 1 WATR -> 2 RUST), only when
//        BMTL is fully solid (tmp == 0).
//      * MIRON + O2 -> RUST (1/200, only above 1273 K; hot
//        oxidation / mill scale). The O2 particle is consumed:
//        1 MIRON + 1 O2 -> 2 RUST.
//      * CHLO + IRON/METL -> RUST (1/500; chloride corrosion).
//        Chloride is a catalyst here and is NOT consumed; the
//        oxidant (O2/H2O neighbour) is consumed instead.
//    The upstream IRON -> BMTL path (salt/water/O2 break iron down
//    to breakable metal) is unchanged: there the O2/SALT/WATR act
//    as catalysts that embrittle the iron, they are not consumed,
//    and no RUST is produced — that is embrittlement, not rusting.
//    Reverse reaction — reduction:
//      * RUST + H2 -> IRON + WTRV (1/100, only above 773 K / 500 C),
//        i.e. Fe2O3 + 3 H2 -> 2 Fe + 3 H2O, 1:1 per particle.
//    Ratio used: 1 iron particle + 1 oxidant particle : 2 rust.
//    Still simplified: no rust layer thickness, no pitting, no
//    passivation by dry air.
//
// 8. Electrolysis of water (WATR.cpp; new route to H2)
//    Real world:
//        2 H2O -> 2 H2 + O2
//    (electric current splits water; the gas volume ratio is 2:1
//    H2:O2. Standard textbook electrochemistry.)
//    In game: a WATR particle next to SPRK converts to H2 with
//    chance 1/200 per tick, and one neighbouring WATR particle
//    becomes O2, giving the 2 H2O -> 2 H2 + O2 bookkeeping at
//    particle level. If no second WATR neighbour is free, the
//    single particle still becomes H2 (documented simplification).
//    This matches the existing IRON description ("can be used for
//    electrolysis of WATR"): spark on iron in water splits it.
//    Ratio used: 2 WATR -> 1 H2 + 1 O2 (plus the H2 from the first
//    particle; the second H2 is the first particle itself).
//    Still simplified: no electrode consumption, no voltage or
//    current threshold, no gas-volume ratio (particles are parcels).
//
// 9. Brine dilution and evaporation (BRIN.cpp)
//    Real world: saturated NaCl brine (~26 % salt, ~1200 kg/m3)
//    diluted with fresh water becomes ordinary salt water; boiling
//    brine dry leaves solid NaCl (CRC Handbook; UNESCO tables).
//    In game:
//      * BRIN + WATR -> 2xSLTW (1/100 per tick per pair).
//      * BRIN -> SALT when hot (> 373.15 K, 1/500 per tick; the
//        steam is not spawned, matching the SLTW boiling
//        simplification). BRIN also freezes to ICEI at 252.15 K
//        (eutectic -21.1 C) and boils (ST transition) at 382 K.
//    Ratio used: 1:1 per particle throughout.
//
// 10. Limestone + acid -> carbon dioxide (ACID.cpp, LIME.cpp)
//     Real world (example, hydrochloric acid):
//         CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O
//     (the familiar fizzing of limestone in acid; textbook
//     chemistry). Calcination in a lime kiln:
//         CaCO3 -> CaO + CO2   (above ~825 C / 1098 K)
//     In game: ACID dissolving LIME is a special case — the LIME
//     particle becomes CO2 instead of vanishing, and the acid
//     still pays its normal dissolve cost (life -= 2), so the
//     stoichiometry stays budgeted. LIME above 1098 K becomes CAO
//     (quicklime, new element) with chance 1/200 per tick and
//     spawns a CO2 particle in a neighbouring empty cell when one
//     is free (else the CO2 is lost — documented simplification).
//     The CaCl2 + H2O products of the acid reaction are not
//     modelled.
//     Ratio used: 1 LIME + 1 ACID(budget 2 life) -> 1 CO2;
//     1 LIME -> 1 CAO + (0-1) CO2.
//
// 11. Quicklime slaking (CAO.cpp; new element CAO)
//     Real world:
//         CaO + H2O -> Ca(OH)2, delta-H ~ -63.7 kJ/mol
//     (strongly exothermic; slaked lime solution is pH ~12.4.
//     CRC Handbook.) In game: CAO + WATR/DSTW -> BASE with chance
//     1/30 per tick; the water particle is consumed (its oxygen
//     ends up in the hydroxide — unlike the ASH leaching case,
//     where water is only a solvent), the CAO particle becomes
//     BASE (life 25-74, as for other alkaline products) and heats
//     by +150 K. 2 particles -> 1, plus heat.
//     Ratio used: 1 CAO + 1 WATR -> 1 BASE.
//
// 12. Ash lye leaching (ASH.cpp; new element ASH)
//     Real world: wood ash is ~25-45 % CaCO3 and ~10 % K2CO3
//     ("potash"); leaching it with water dissolves the potash and
//     gives an alkaline lye (pH ~11-13), the historical route to
//     soap (USDA ash-composition data). Simplified:
//         K2CO3 + H2O -> KHCO3 + KOH
//     In game: ASH + WATR/DSTW -> BASE (1/200 per tick); the water
//     is the solvent and is not consumed. The ash particle becomes
//     BASE with life 25-74.
//     Ratio used: 1 ASH -> 1 BASE (water unchanged).
//
// 13. Ammonia + acid -> ammonium chloride (AMMO.cpp; new element AMMO)
//     Real world:
//         NH3 + HCl -> NH4Cl
//     (ammonium chloride, a solid salt; textbook acid-base
//     neutralisation). In game: AMMO + ACID -> SALT with chance
//     1/20 per tick; the ammonia particle becomes SALT and the
//     acid particle is consumed. 2 particles -> 1 (the gas volume
//     is lost, as the product is a solid).
//     Ratio used: 1 AMMO + 1 ACID -> 1 SALT.
//     Still simplified: no NH4Cl solution phase, no pH.
//
// 14. Ammonia as fertiliser (AMMO.cpp; PLNT growth)
//     Real world: plants take up NH3/NH4+ as a nitrogen source;
//     ammonia is the main synthetic nitrogen fertiliser
//     (Haber-Bosch; agricultural literature). In game: AMMO next
//     to PLNT has a 1/100 chance per tick to grow a new PLNT
//     sprout into an empty neighbouring cell (inheriting the
//     parent's colour). The AMMO particle is not consumed
//     (documented simplification: one fertiliser particle can feed
//     many sprouts, like a slow-release source).
//
// 15. Chlorine hydrolysis and hydrogen chloride (CHLO.cpp; new
//     element CHLO)
//     Real world:
//         Cl2 + H2O <=> HCl + HOCl   (hydrolysis / disinfection)
//         H2 + Cl2 -> 2 HCl          (explosive in sunlight)
//     (CRC Handbook; the H2 + Cl2 reaction is famously
//     light-initiated and explosive.) In game:
//       * CHLO + WATR/DSTW -> ACID (1/100 per tick; the water is
//         the solvent and is unchanged; the equilibrium lying far
//         left at low pH is not modelled).
//       * CHLO + H2 -> 2xACID (1/50 per tick, only in light —
//         see section 22 for the daylight proxy; the dark
//         reaction is negligibly slow in reality).
//       * CHLO + IRON/METL -> RUST (1/500; chloride corrosion,
//         see reaction 7).
//     Ratio used: 1:1 per particle throughout.
//
// 16. Photosynthesis growth (PLNT.cpp; extends the existing
//     PLNT + CO2 -> O2 path)
//     Real world:
//         6 CO2 + 6 H2O + light -> C6H12O6 + 6 O2
//     (textbook photosynthesis). In game the CO2 uptake and the
//     O2 release were already present (PLNT absorbs CO2/SMKE with
//     chance 1/50 and releases O2 when its life counter hits 2).
//     Added: when the absorbed particle is CO2 (not SMKE), the
//     plant has a 1/20 chance to also grow a new PLNT sprout into
//     an empty neighbouring cell — but only in light (v0.4; see
//     section 22 for the daylight proxy). The CO2 uptake and the
//     O2 release themselves are still light-independent (documented
//     simplification: the plant still "breathes" in the dark; only
//     new growth needs light). Water is not consumed by this step —
//     the existing PLNT + WATR -> 2xPLNT growth path already covers
//     the water half.
//     Ratio used: 1 CO2 absorbed -> (1/20) 1 new PLNT.
//
// 17. Soot oxidation (SOOT.cpp; new element SOOT)
//     Real world:
//         C + O2 -> CO2
//     (soot is mostly elemental carbon; oxidation is significant
//     above ~600-800 C in flames. Combustion literature.)
//     In game: SOOT next to O2 at > 800 K becomes CO2 with chance
//     1/50 per tick, and the O2 particle also becomes CO2
//     (1 SOOT + 1 O2 -> 2 CO2, particle-conserving). SOOT is also
//     Flammable 20, so FIRE ignites it through the generic path.
//     Ratio used: 1:1 per particle.
//
// 18. Molten iron quenching and oxidation (MIRON.cpp; new element
//     MIRON)
//     Real world: quenching molten iron in water freezes it and
//     flashes the water to steam; molten iron oxidises fast in
//     air (mill scale, FeO/Fe3O4/Fe2O3). In game:
//       * MIRON + WATR/DSTW -> IRON + WTRV (1/10 per tick; real
//         mass ratio ~1 iron : 0.3 water is compressed to 1:1, as
//         with lava + water).
//       * MIRON + O2 -> RUST (1/200 per tick, only above 1273 K).
//     MIRON solidifies to IRON below 1687 K (matching IRON.cpp;
//     the real melting point is 1811 K — see REALISM.md gap list).
//
// 19. Molten glass quenching (MGLS.cpp; new element MGLS)
//     Real world: molten soda-lime glass sets over ~1400-1600 C;
//     quenching it in water freezes it fast and the thermal shock
//     often fractures it (glass-technology references). In game:
//     MGLS + WATR/DSTW -> GLAS (3/4) or BGLA (1/4, thermal shock),
//     with the water flashing to WTRV half the time (1/20 per
//     tick per pair). MGLS sets to GLAS below 1473 K (1200 C, a
//     single game value for the real softening range).
//     Ratio used: 1 MGLS + (0-1) WATR -> 1 GLAS/BGLA + (0-1) WTRV.
//
// 20. Concrete curing / hydration (CNCR.cpp; new element CNCR)
//     Real world (simplified cement chemistry):
//         2 C3S + 6 H2O -> C3S2H3 + 3 Ca(OH)2
//     (tricalcium silicate + water -> calcium silicate hydrate
//     gel + calcium hydroxide; exothermic, full curing ~28 days.
//     Cement-chemistry literature, e.g. Taylor, "Cement
//     Chemistry".) In game: CNCR + WATR/DSTW -> STNE (1/100 per
//     tick; the water is consumed as a reagent and the new STNE
//     warms by +20 K), plus slow self-cure CNCR -> STNE
//     (1/10000 per tick, using the mix's own water). STNE is the
//     closest existing solid; real cured concrete is not basalt
//     (documented simplification). Curing is one-way.
//     Ratio used: 1 CNCR + 1 WATR -> 1 STNE (+20 K).
//
// Pre-existing reactions documented here (not changed by this
// area, for completeness):
//   * BASE + OIL -> SOAP (saponification; BASE.cpp, upstream):
//     fat/oil + alkali -> soap. Already in the game.
//   * SOAP + OIL foam / emulsification (SOAP.cpp, upstream):
//     soap stabilises oil droplets; the game equalises the
//     velocities of adjacent SOAP and OIL particles.
//   * WATR + SALT -> SLTW (salt dissolving; WATR.cpp, upstream),
//     and SLTW + SALT -> 2xSLTW.
//   * PLNT + WATR -> 2xPLNT (plant drinking/growth; PLNT.cpp,
//     upstream) and PLNT + CO2/SMKE -> O2 (upstream).
//   * CO2 + WATR/DSTW -> CBNW (carbonated water; CO2.cpp,
//     upstream).
//   * H2 + O2 -> WTRV (FIRE.cpp tmp bits; upstream): burning
//     hydrogen makes water.
//
// ---------------------------------------------------------------------------
// What is still simplified (applies to all of the above; do NOT claim full
// chemistry):
//   * pH is modelled by the helpers in section 21 below (stored in
//     parts[].tmp2, ACID ~1, BASE ~13, neutralisation to SALT+WATR);
//     the ACID.cpp call site is wired in (v0.4) and BASE.cpp no
//     longer has its own acid branch, so the rate is counted once.
//     v0.5: the dissolve chance AND cost now scale with pH in
//     ACID.cpp (AcidStrengthFactor = 10^(1-pH); cost 2 + int(pH-1),
//     clamped 2..10) — see §21.
//   * No molar masses per particle.
//   * No real gas law for gas particles (see RealisticPhysics.h — the
//     AIR grid now relaxes pv toward nRT/V, but gas particles still
//     do not carry mole counts).
//   * No reaction kinetics beyond per-tick chances; temperature is the
//     only rate variable, and it is in Kelvin per particle.
//   * No multi-step mechanisms: most reactions are one-step particle
//     swaps (A + B -> C) with at most one by-product.
//   * Element IDs and names are unchanged so old saves still load.

// ---------------------------------------------------------------------------
// 21. pH model for acids and bases (v0.3 helpers, wired in v0.4 —
//     see below)
// ---------------------------------------------------------------------------
// Real chemistry: pH = -log10[H+]; strong acid (HCl) pH ~0-1,
// strong base (NaOH/KOH) pH ~13-14, slaked lime Ca(OH)2 pH ~12.4
// (CRC Handbook), neutral water pH 7. Neutralisation:
//     HCl + NaOH -> NaCl + H2O
// i.e. one acid parcel + one base parcel -> one salt parcel + one
// water parcel, and the mixture pH moves toward 7 at a rate that
// grows with the pH difference (a pH 1 acid meeting a pH 13 base
// reacts fast; pH 6 meeting pH 8 barely reacts).
//
// STORAGE — verified free before use (grep, 2026-12-11): neither
// ACID.cpp nor BASE.cpp reads or writes parts[].tmp2, and none of
// the elements that can turn into ACID or BASE in place (RIME, CHLO
// -> ACID; CAO, ASH, AMMO -> BASE / SALT) uses tmp2 either. Newly
// created particles get tmp2 = 0 from DefaultProperties, and
// part_change_type() preserves tmp2 — which is safe here because
// every source element leaves it at 0. Encoding: tmp2 stores
// pH * 10 + 1, so tmp2 = 0 means "unset, use the type default" and
// pH 0.0 (tmp2 = 1) stays distinguishable from unset. Range:
// tmp2 1..141 = pH 0.0..14.0; anything outside is treated as unset
// (defensive: a stale tmp2 from an unrelated transition can never
// produce a wild pH). SALT and WATR do not store pH (they are the
// neutral products, pH 7 by definition).
//
// INTEGRATION (wired in v0.4, ACID.cpp — this side owns the
// reaction so the rate is not double-counted; BASE.cpp no longer
// has its own acid branch):
//   * ACID.cpp neighbour loop, where rt == PT_BASE: with
//     probability NeutralisationChancePerTick(phAcid, phBase) per
//     tick, the pair reacts. The mixture pH from MixPH decides the
//     outcome, so the reaction is proportional, not all-or-nothing:
//       - MixPH near 7 (6.5..7.5, e.g. default pH 1 acid vs pH 13
//         base): both spent, 1 ACID + 1 BASE -> 1 SALT + 1 WATR.
//       - MixPH < 6.5 (acid dominates): the BASE is spent (becomes
//         SALT) and the ACID survives, weakened toward the mixture
//         pH (its tmp2 is set with StorePH).
//       - MixPH > 7.5 (base dominates): the ACID is spent (becomes
//         SALT) and the BASE survives, weakened toward the mixture
//         pH (its tmp2 is set with StorePH).
//     Particle count is conserved in every case (2 -> 2: one
//     particle changes type, the other stays with a new stored pH,
//     or both change type). Neutral products carry no pH (tmp2 = 0).
//     The old BASE.cpp neutralisation (life decrement, 2xSLTW) was
//     removed: it double-counted the rate and its products
//     (salt water) do not match HCl + NaOH -> NaCl + H2O.
//   * The existing AMMO + ACID -> SALT code in AMMO.cpp (reaction
//     13) is unchanged and is a separate reaction (ammonia, not
//     hydroxide).
//   * v0.5 WIRED: the ACID dissolve chance in ACID.cpp is now
//     scaled by AcidStrengthFactor(GetPH(...)) — pH 1 acid
//     dissolves at full rate, pH 2 at ~1/10, pH 3 at ~1/100 —
//     and the dissolve cost is 2 + int(pH-1), clamped 2..10 life.
//     The life budget still bounds total dissolution.
//   * Optional refinement (still not wired): BASE pH from
//     concentration — BASE life is already a 1..100 concentration
//     scale (BASE.cpp), so a concentrated base (life 100) could
//     report pH ~14 and a dilute one (life 1) ~pH 11. Not wired in:
//     DefaultPH(BASE) = 13.0 is used for all BASE particles until a
//     worker tunes it.
//
// COST: GetPH / StorePH are integer arithmetic; MixPH uses powf /
// log10f but is only called on a neutralisation event (a few per
// frame at most, never in a hot loop). No per-frame cost is added by
// this header alone — the cost only appears at the call sites above,
// gated on an ACID/BASE neighbour pair already being found.

#include "ElementClasses.h"
#include <cmath>

namespace RealisticChemistry
{

// pH stored in tmp2 as (pH * 10 + 1); 0 = unset (use type default).
constexpr int kPHUnset = 0;
constexpr int kPHMaxTmp2 = 141; // pH 14.0

// Default pH for a freshly created particle of `type`.
// ACID 1.0 (strong acid, e.g. concentrated HCl pH ~0-1); BASE 13.0
// (strong alkali, e.g. NaOH/KOH pH ~13-14; slaked lime is 12.4, so
// 13.0 is the strong-base end — see the life-based refinement note
// above). Anything else is neutral, pH 7.0.
inline float DefaultPH(int type)
{
	if (type == PT_ACID)
		return 1.0f;
	// v0.9: concentrated nitric acid is stronger still
	// (pH ~0 or below; the model clamps at 0).
	if (type == PT_HNO3)
		return 0.0f;
	// v0.10: concentrated sulfuric acid likewise (pH below
	// 0; the model clamps at 0).
	if (type == PT_HSO4)
		return 0.0f;
	// v0.10: acetic acid parcel is vinegar-strength
	// (pKa 4.76; household vinegar pH ~2.4) — the first
	// weak acid carried as its own liquid, so MixPH
	// against strong base is asymmetric.
	if (type == PT_ACOH)
		return 2.4f;
	// v0.11: phosphoric acid parcel (pKa1 2.15, triprotic)
	// sits between the strong acids (0-1) and vinegar
	// ACOH (2.4): concentrated parcel pH ~1.5.
	if (type == PT_PHAC)
		return 1.5f;
	// v0.11: slaked lime is the first base-side parcel
	// weaker than BASE: saturated limewater pH ~12.4
	// (sparingly soluble). CALH dissolving stamps this
	// pH into the BASE parcel it becomes (CALH.cpp);
	// DefaultPH(CALH) records the same value here.
	if (type == PT_CALH)
		return 12.4f;
	// v0.12: hydrofluoric acid parcel (pKa 3.17) — weak
	// by pH yet etches glass; between ACOH (2.4) and
	// boric acid. MixPH against BASE is asymmetric.
	if (type == PT_HFAC)
		return 3.2f;
	// v0.12: boric acid (pKa 9.24) is the weakest acid
	// parcel in the model: a saturated solution has
	// pH ~5.1. BORC dissolving stamps this into the ACID
	// parcel it becomes (BORC.cpp), so pH-scaled
	// dissolving runs at ~1e-4 of strong-acid rate.
	if (type == PT_BORC)
		return 5.1f;
	// v0.13: formic acid parcel (pKa 3.75, concentrated
	// parcel pH ~2.2) sits between PHAC (1.5) and vinegar
	// ACOH (2.4); it is also a reducing agent (FORA.cpp).
	if (type == PT_FORA)
		return 2.2f;
	// v0.13: sodium carbonate is the weakest base parcel
	// in the model: a 1% washing-soda solution has
	// pH ~11.6, below CALH limewater (12.4) and BASE
	// (13.0). SODC dissolving stamps this into the BASE
	// parcel it becomes (SODC.cpp), so MixPH
	// neutralisation against a strong acid is asymmetric
	// in the base's disfavour, mirroring BORC (v0.12).
	if (type == PT_SODC)
		return 11.6f;
	// v0.13: household bleach parcel pH ~12.0 (3-8%
	// NaOCl, pH 11-13), between SODC (11.6) and CALH
	// (12.4). Recorded here; BLEA + ACID releases Cl2
	// rather than neutralising (BLEA.cpp), so no MixPH
	// call site uses it yet.
	if (type == PT_BLEA)
		return 12.0f;
	// v0.14: sulfur trioxide is the anhydride of
	// sulfuric acid; recorded at the strong-acid clamp.
	// No MixPH call site: SO3 hydrates to HSO4 first
	// (SO3.cpp), and the precipitation reagents AGNO /
	// BACL are neutral salts (pH 7.0 default).
	if (type == PT_SO3)
		return 0.0f;
	if (type == PT_BASE)
		return 13.0f;
	return 7.0f;
}

// Read a particle's pH from its type and tmp2. Out-of-range tmp2
// (including 0 = unset, and any stale value from an unrelated
// transition) falls back to the type default.
inline float GetPH(int type, int tmp2)
{
	if (tmp2 < 1 || tmp2 > kPHMaxTmp2)
		return DefaultPH(type);
	return float(tmp2 - 1) / 10.0f;
}

// Encode a pH 0..14 as a tmp2 value (1..141). pH is clamped; pH 0.0
// encodes as 1, never as 0 (unset).
inline int StorePH(float ph)
{
	if (!(ph > 0.0f))
		ph = 0.0f;
	if (ph > 14.0f)
		ph = 14.0f;
	return int(ph * 10.0f + 0.5f) + 1;
}

// pH of an equal-volume mixture of two solutions with pH phA and
// phB, from [H+] and [OH-] concentrations: net [H+] = ([H+]A +
// [H+]B - [OH-]A - [OH-]B) / 2, with [H+] = 10^-pH and
// [OH-] = 10^(pH-14). MixPH(1, 13) = 7.0 (equal strong acid and
// base cancel exactly); MixPH(1, 7) ~= 1.3 (the acid dominates).
// Only for reaction events, not hot loops (uses powf/log10f).
inline float MixPH(float phA, float phB)
{
	float h = (std::pow(10.0f, -phA) + std::pow(10.0f, -phB)
		- std::pow(10.0f, phA - 14.0f) - std::pow(10.0f, phB - 14.0f)) * 0.5f;
	if (h > 1e-14f)
		return -std::log10(h);
	if (h < -1e-14f)
		return 14.0f + std::log10(-h);
	return 7.0f;
}

// Neutralisation probability per tick for an ACID/BASE neighbour
// pair: 1/20 at full strength (|dpH| = 12, i.e. pH 1 vs pH 13),
// falling linearly with |dpH| to 0 for equal pH. Callers compare
// against sim->rng.chance() / uniform01() at the reaction site.
inline float NeutralisationChancePerTick(float phAcid, float phBase)
{
	float d = std::abs(phBase - phAcid);
	if (d > 12.0f)
		d = 12.0f;
	return (1.0f / 20.0f) * (d / 12.0f);
}

// Relative acid strength for scaling a dissolve rate: pH 1 -> 1,
// pH 2 -> 0.1, pH 3 -> 0.01 (each pH unit is a 10x change in [H+]).
// Clamped to [1e-6, 1] so a nearly-neutral acid still dissolves, just
// very slowly.
inline float AcidStrengthFactor(float ph)
{
	float f = std::pow(10.0f, 1.0f - ph);
	if (f > 1.0f)
		f = 1.0f;
	if (f < 1e-6f)
		f = 1e-6f;
	return f;
}

// ---------------------------------------------------------------------------
// 22. Daylight proxy for photochemical reactions (v0.4)
// ---------------------------------------------------------------------------
// Real chemistry: H2 + Cl2 -> 2 HCl is photochemical — it is
// famously explosive in sunlight (UV) and negligibly slow in the
// dark (CRC Handbook); photosynthesis likewise needs light:
//     6 CO2 + 6 H2O + light -> C6H12O6 + 6 O2.
// Problem: the engine has NO light field. There is no sim->light,
// no ambient-light value (only ambientHeat), and PHOT particles
// live in a separate photons map and move too fast to catch
// reliably in a neighbour scan. Adding a real per-cell light field
// (a new simulation grid with propagation) is out of scope for this
// round, so both reactions use the same honest PROXY, HasDaylight:
// a cell counts as lit when EITHER
//   (a) a PHOT particle is adjacent (in the photons map), OR
//   (b) the sky is open above it: no opaque (solid) particle and no
//       wall (other than WL_STREAM) in the column of cells directly
//       above, up to kDaylightScanHeight cells.
// That makes a plant or a H2/Cl2 mixture in open air react, and the
// same mixture sealed in a metal box (or buried under solid
// particles) not react. It is a proxy, not a light simulation:
// light does not propagate around corners, pass through glass, fall
// off with distance, or vary with time of day; a wall of liquid or
// gas does not block it; and a PHOT particle only counts while it
// happens to be adjacent. Do NOT describe this as a light field.
// Used by: CHLO.cpp (H2 + Cl2) and PLNT.cpp (CO2 sprout growth
// only — the CO2 uptake / O2 release itself is still
// light-independent, see reaction 16).
// Cost: the scan runs only when a reaction chance has already
// passed, so at most a few dozen pmap/bmap lookups per event.

// ---------------------------------------------------------------------------
// 23. Bounded BASE dilution (v0.4, BASE.cpp)
// ---------------------------------------------------------------------------
// Real chemistry: diluting a base with water makes a larger volume
// of more dilute base; it does NOT create more base. The total
// amount of alkali (moles of OH-) is unchanged by adding water.
// The old game rule (BASE + WATR -> 2xBASE, splitting the source's
// life budget between the two particles) conserved the life total
// per event, but it still turned water mass into base mass without
// limit: one BASE particle could convert a whole body of water into
// BASE particles, each of them fully reactive (v0.2 test: WATR 6312
// -> 38, BASE 1 -> 2771 — the base had spread through the whole
// ocean).
// Fix (BASE.cpp, v0.4): only CONCENTRATED base dilutes. A BASE
// particle shares its alkalinity with neighbouring water only while
// its life is >= BASE_DILUTE_MIN_LIFE (40, i.e. roughly >= 40% of
// full strength); the split still halves the source's life, so the
// children are too dilute to dilute again. Bound: one BASE seed
// (life <= 100) yields at most 4 BASE particles by dilution
// (100 -> 50 + 50 -> 25 x 4); a default seed (life 76) yields 2.
// Total alkalinity (sum of life) is still conserved by the split.
// The ash-lye (ASH + WATR -> BASE) and slaking (CAO + WATR ->
// BASE) routes are untouched — they create BASE from a solid
// alkali source, which is the real chemistry, and a fresh BASE
// particle from those routes can itself dilute at most once.
// Still simplified: boiling can re-concentrate dilute base (the
// evaporation branch raises life by 1 per boil tick, capped at
// 100), so a hot, dilute pool can slowly become concentrated enough
// to dilute again. That is a real physical cycle (evaporation
// concentrates a solution), not unbounded creation, and it needs
// sustained heat; it is left as is.

// ---------------------------------------------------------------------------
// 24. Fire residue: ash and soot (v0.4, FIRE.cpp)
// ---------------------------------------------------------------------------
// Real chemistry: burning wood or plant matter leaves ash (the
// mineral residue — mostly CaCO3 / K2CO3, ~1-5% of the dry mass of
// wood; USDA ash-composition data), and burning oil or gunpowder
// incompletely leaves soot (elemental carbon from fuel-rich
// flames). Most of the fuel mass becomes CO2 + H2O + smoke; only a
// small fraction stays behind as solid residue.
// In game (FIRE.cpp, v0.4): when a flammable particle is ignited
// by the generic flame path, the new FIRE particle records the fuel
// type in its ctype (which FIRE already carries in saves and which
// nothing reads — free storage). When that flame dies (life <= 1,
// and it is not the H2 + O2 -> WTRV case), the residue roll runs:
// WOOD / PLNT -> ASH with chance 1/20, OIL / GUNP -> SOOT with
// chance 1/30; otherwise the flame becomes SMKE exactly as before
// (including the hot-ember branch). The probabilities are low on
// purpose: most of the fuel still becomes smoke and gas, so a fire
// does not drown in its own ash, and the ash/soot that does form
// can itself react further (SOOT oxidises to CO2 in hot O2, ASH
// leaches to BASE in water — reactions 12 and 17). The dying FIRE
// particle itself becomes the residue (1:1, particle-conserving);
// its temperature is kept, so fresh ash is hot and cools naturally.
// Still simplified: the 1/20 and 1/30 rates are tuning choices, not
// measured yields (real ash yield is ~1-5% of wood mass, soot yield
// varies wildly with the fuel/air mix); COAL/BCOL leave no residue
// (coal burns through its own slow-life path in COAL.cpp, which
// creates FIRE with ctype 0, so its flames never carry the fuel
// type); and fuel ignited by SMKE embers, by a pressure explosion,
// or by auto-ignition (e.g. GUNP at 673 K) keeps ctype 0. v0.5:
// a third residue roll now covers those flames — a dying FIRE
// with ctype 0 and temp >= 625 K (the SMKE re-ignition threshold)
// leaves ASH or SOOT with chance 1/40 (1/80 each), so hot embers
// and auto-ignited flames can leave residue too; cold ctype-0
// flames (e.g. user-placed FIRE) still leave none. THRM
// self-ignition is excluded deliberately: it makes LAVA(THRM)
// -> BMTL, and the molten iron is itself the residue.

// ---------------------------------------------------------------------------
// 25. v0.5 new elements: copper, nickel, chromium, silver, calcite,
//     aluminium, sodium (COPR/NICK/CHRM/SILV/CALC/ALUM/SODM, IDs 220-226)
// ---------------------------------------------------------------------------
// Seven new elements, 18 new reactions. All reactions follow the same
// 1-particle + 1-particle -> products compression as v0.2-v0.4, with
// the real stoichiometry in the comment above each branch and the
// `//@ ...` marker on the reaction line. Every branch guards its
// neighbour access (`if (!r) continue`, `rx || ry` skip of the centre
// cell) exactly as in TITN/LEAD/MAGN, and every reaction is
// particle-conserving (2 -> 2, or 1 -> 1 plus a created gas that
// needs a verified empty cell), so none of them can run away or
// loop: no product of any v0.5 reaction is a reactant of another
// v0.5 reaction that regenerates its own input (BASE does not turn
// back into SODM, SALT is inert to SODM, ASH is inert to the metals
// that make it, H2 does not regenerate SODM or ALUM).
//
// Reactivity-series cross-check (acid -> H2 rates, per tick):
//   MAGN 1/10 > ALUM 1/20 = ZINC 1/20 > NICK 1/50 = LEAD 1/50 >
//   CHRM 1/200 (passive film) > COPR — no dilute-acid reaction at
//   all (below hydrogen; only hot concentrated H2SO4 attacks it,
//   1/200, giving SO2 instead of H2) > SILV 1/300, hot conc. acid
//   only (gated on temp > 373 K). This matches the textbook series
//   Mg > Al > Zn > Ni ~ Pb > (Cr, passive) > Cu > Ag, with the
//   passivation of CHRM and ALUM documented in their file headers.
//   The game ACID is treated as concentrated H2SO4 for the COPR /
//   SILV branches and as HCl for the metal -> H2 branches, exactly
//   as v0.2-v0.4 already did (LEAD/MAGN use HCl equations); the
//   dual reading is documented in each file header, not hidden.
//
// Reactions (equation — in-game mapping — file — rate):
//   1. Cu + 2 H2SO4 -> CuSO4 + SO2 + 2 H2O — COPR + ACID -> SALT
//      (CuSO4 proxy) + SO2 — COPR.cpp — 1/200 per tick.
//   2. Cu + Cl2 -> CuCl2 — COPR + CHLO -> 2xSALT (CuCl2 proxy) —
//      COPR.cpp — 1/100.
//   3. 2 Cu + O2 -> 2 CuO — COPR + O2 -> 2xASH (CuO proxy), only
//      above 1200 K — COPR.cpp — 1/20.
//   4. Ni + 2 HCl -> NiCl2 + H2 — NICK + ACID -> H2 + SALT
//      (NiCl2 proxy) — NICK.cpp — 1/50.
//   5. 2 Ni + O2 -> 2 NiO — NICK + O2 -> 2xASH (NiO proxy), only
//      above 1073 K — NICK.cpp — 1/20.
//   6. 4 Cr + 3 O2 -> 2 Cr2O3 — CHRM + O2 -> 2xASH (Cr2O3 proxy),
//      only above 1500 K — CHRM.cpp — 1/20.
//   7. Cr + 2 HCl -> CrCl2 + H2 — CHRM + ACID -> H2 + SALT
//      (CrCl2 proxy) — CHRM.cpp — 1/200 (passive film usually
//      holds; no BRIN reaction, as for TITN).
//   8. 2 Ag + S -> Ag2S — SILV + SULF -> 2xSOOT (black Ag2S
//      tarnish proxy; SULF stands in for the sulfur source, there
//      is no H2S element) — SILV.cpp — 1/200.
//   9. 2 Ag + 2 H2SO4 -> Ag2SO4 + SO2 + 2 H2O — SILV + ACID ->
//      SALT (Ag2SO4 proxy) + SO2, only above 373 K — SILV.cpp —
//      1/300 (slowest acid rate in the game).
//  10. CaCO3 -> CaO + CO2 — CALC -> CAO + spawned CO2, only above
//      1098 K (~825 C, calcination) — CALC.cpp — 1/20, and only
//      when an empty neighbouring cell exists for the CO2; if the
//      neighbourhood is full the particle waits, so no gas is
//      lost and no mass is created.
//  11. CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O — CALC + ACID -> SALT
//      (CaCl2 proxy) + CO2 — CALC.cpp — 1/20 (vigorous fizz).
//  12. CaCO3 + SO2 -> CaSO3 + CO2 — CALC + SO2 -> SALT (CaSO3
//      proxy) + CO2 (wet-limestone flue-gas desulfurisation) —
//      CALC.cpp — 1/100.
//  13. 2 Al + 6 HCl -> 2 AlCl3 + 3 H2 — ALUM + ACID -> H2 + SALT
//      (AlCl3 proxy) — ALUM.cpp — 1/20 (oxide film slows it to
//      the zinc rate; no WATR reaction, unlike MAGN).
//  14. 2 Al + Fe2O3 -> 2 Fe + Al2O3 — ALUM + RUST -> ASH (Al2O3
//      proxy) + IRON, only above 1473 K (thermite ignition), both
//      particles left at 2000 K — ALUM.cpp — 1/10.
//  15. 4 Al + 3 O2 -> 2 Al2O3 — ALUM + O2 -> 2xASH (Al2O3 proxy),
//      only above 1500 K — ALUM.cpp — 1/10.
//  16. 2 Na + 2 H2O -> 2 NaOH + H2 — SODM + WATR/DSTW/SLTW ->
//      BASE (NaOH) + H2, both left at 1200 K (exothermic; the hot
//      hydrogen can then ignite through the generic flammable
//      path) — SODM.cpp — 1/5 (fastest water reaction in the
//      game, as in reality).
//  17. 2 Na + Cl2 -> 2 NaCl — SODM + CHLO -> 2xSALT — SODM.cpp —
//      1/10.
//  18. 4 Na + O2 -> 2 Na2O — SODM + O2 -> 2xASH (Na2O proxy) —
//      SODM.cpp — 1/50 (tarnishes quickly in air).
//
// Proxies used (all documented in the element file headers, same
// convention as v0.2-v0.4): SALT for soluble metal chlorides and
// sulfates (CuSO4, CuCl2, NiCl2, CrCl2, Ag2SO4, AlCl3, CaCl2,
// CaSO3, NaCl), ASH for pale metal-oxide powders (CuO, NiO,
// Cr2O3, Al2O3, Na2O), SOOT for black silver sulfide (Ag2S).
// Deliberate non-reactions (documented, not missing): COPR in
// dilute acid (below hydrogen in the series), SILV in water or
// dilute acid (noble metal), CHRM in brine (passive film), ALUM
// in water (oxide film), NICK in brine (marine corrosion
// resistance), CALC in pure water (barely soluble).
// Thermal-conductivity values are the real CRC Handbook figures
// in W/m/K (NICK 91, CHRM 94, ALUM 237, SODM 142, CALC ~2), except
// COPR (real 401) and SILV (real 429), which are clamped to 255 —
// HeatConduct is an unsigned char, so 255 is the field maximum
// (caught by a -Woverflow warning in the v0.5 syntax check; the
// clamp keeps them joint-highest in the game, above IRON/GOLD at
// 251, preserving the real ordering). Weight follows the fork's
// CHRM 101, SILV 147, CALC/ALUM 38, SODM 14). Melting points are
// the real values in Kelvin (COPR 1357.77, NICK 1728, CHRM 2180,
// SILV 1234.93, ALUM 933.47, SODM 370.95); CALC has no melt
// transition because CaCO3 decomposes before melting at 1 atm.
// Sources: CRC Handbook of Chemistry and Physics (all properties
// and reaction equations); Deer, Howie & Zussman, Rock-Forming
// Minerals (calcite).

// Height of the open-sky column scanned by HasDaylight (cells).
// 40 cells is enough to tell "open air" from "inside a box" in a
// normal scene without scanning to the top of the screen.
constexpr int kDaylightScanHeight = 40;

// Find a neighbouring oxidant particle for a rusting reaction
// (section 7): an O2 gas particle or a liquid-water particle
// (WATR/DSTW) adjacent to (x, y). Returns the particle index, or
// -1 when there is no oxidant neighbour; the oxidant's cell is
// returned in outX/outY for the caller's part_change_type call.
// Callers convert the oxidant to RUST as well, so rusting consumes
// its oxidant instead of treating air as an infinite reagent.
template <typename Pmap>
inline int FindOxidantNeighbour(Pmap const &pmap, int x, int y, int &outX, int &outY)
{
	for (int rx = -1; rx <= 1; rx++)
	{
		for (int ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry)
				continue;
			int r = pmap[y + ry][x + rx];
			if (!r)
				continue;
			int rt = TYP(r);
			if (rt == PT_O2 || rt == PT_WATR || rt == PT_DSTW)
			{
				outX = x + rx;
				outY = y + ry;
				return ID(r);
			}
		}
	}
	return -1;
}

// Daylight proxy — see section 22 above. `isOpaque` reports whether
// an element type blocks light (callers pass "is a solid").
// The template parameters are the engine's pmap / photons / bmap
// grids, so this header stays free of Simulation (no new coupling).
template <typename Pmap, typename Photons, typename Bmap, typename IsOpaque>
inline bool HasDaylight(Pmap const &pmap, Photons const &photons, Bmap const &bmap, int x, int y, IsOpaque &&isOpaque)
{
	// (a) A photon next to the cell is direct light.
	for (int rx = -1; rx <= 1; rx++)
	{
		for (int ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry)
				continue;
			int ph = photons[y + ry][x + rx];
			if (ph && TYP(ph) == PT_PHOT)
				return true;
		}
	}
	// (b) Otherwise daylight means open sky: no opaque particle and
	// no wall (other than a stream, which is not a barrier) in the
	// column above, up to kDaylightScanHeight cells.
	for (int yy = y - 1; yy >= 0 && yy >= y - kDaylightScanHeight; yy--)
	{
		int r = pmap[yy][x];
		if (r && isOpaque(TYP(r)))
			return false;
		int wall = bmap[yy / CELL][x / CELL];
		if (wall != WL_ERASE && wall != WL_STREAM)
			return false;
	}
	return true;
}

} // namespace RealisticChemistry
