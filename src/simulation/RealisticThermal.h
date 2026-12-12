// RealisticThermal.h — data-driven thermal properties for the realistic fork.
//
// Purpose: give heat conduction in Simulation::TransitionPhase real,
// sourced material values instead of the vanilla 0-250 HeatConduct
// probability. Values below are APPROXIMATE textbook / reference-table
// values at around room temperature and 1 atm, not exact lab values for a
// specific sample: real conductivity and specific heat vary with
// temperature, composition, moisture and porosity (wood varies by species
// and grain direction by a factor of ~2-3; rock varies by mineral content;
// oil varies by grade). They are good enough to order materials correctly
// (metal >> stone > glass > water ~ wood > oil) and to size the game
// exchange rates, which is what the simulation needs.
//
// Temperature mapping (game units):
//   TPT stores particle temperature in Kelvin: temp_K = temp_C + 273.15.
//   Examples: water freezes 0 C = 273.15 K, boils 100 C = 373.15 K;
//   room temperature R_TEMP = 22 C = 295.15 K; iron melts 1538 C = 1811 K.
//   Ambient air temperature hv is also stored in Kelvin
//   (Air::Air initialises ambientAirTemp = R_TEMP + 273.15).
//   All melt/boil points in this file are Celsius; convert with +273.15
//   before comparing with particle temp.
//
// Sources (values rounded to 2-3 significant figures):
//   Water cp 4186 J/kg/K, k 0.6 W/m/K, rho 1000 kg/m^3:
//     NIST / standard tables (cp 4186 at 15 C, k 0.598 at 20 C).
//   Ice cp ~2100, k 2.2, rho 917: CRC Handbook / standard tables.
//   Steam at 100 C, 1 atm: rho ~0.6, cp ~2000, k 0.025: steam tables.
//   Air at 20 C: rho 1.2, cp 1005, k 0.026: standard tables.
//   Granite/stone: rho ~2700, cp ~790, k ~2.5: engineering tables
//     (granite k 1.7-3.5, cp 790); basalt solidus ~1000-1200 C.
//   Quartz sand: rho ~1600 (loose), cp ~800, k ~0.3 (dry sand 0.15-0.3);
//     quartz melts 1713 C.
//   Glass (soda-lime): rho 2500, cp 840, k ~1.0; softens ~600 C,
//     melts ~1400 C.
//   Iron: rho 7870, cp 449, k 80, melts 1538 C: standard tables.
//   Steel: rho 7850, cp ~490, k ~50, melts ~1370-1510 C.
//   Brass: rho ~8500, cp ~380, k ~110, melts ~900-940 C.
//   Wood (dry, across grain): rho ~700, cp ~1700, k ~0.15; chars ~300 C.
//   Oil (mineral): rho ~900, cp ~1900, k ~0.15; boils/decomposes ~300 C.
//   Basalt lava (melt): rho ~2800, cp ~1200, k ~1.5; solidus 700-1200 C
//     (game value: solidifies at 700 C, see Simulation.cpp — the low end
//     of the range, chosen so it stays below stone's 1273 K melt point).
//   Salt water (3.5% NaCl): rho 1025, cp ~3990, k 0.6, freezes ~-2 C.
//
// Game-time compression:
//   Real thermal diffusivities span ~180x (iron ~2.3e-5 m^2/s vs wood
//   ~1.3e-7 m^2/s). Used linearly, wood next to lava would take minutes
//   of game time to respond and the difference would be unmeasurable in
//   play. The per-pair exchange fraction therefore scales with
//   sqrt(a_pair / a_iron): the ordering is preserved and the iron:wood
//   ratio is ~13:1 in game instead of ~180:1 in SI units. This is a
//   deliberate game-time compression, not a physics claim — see
//   REALISM-heat-air.md.

#pragma once
// NOTE (merge/build fix): the PT_* element constants are NOT defined by
// "ElementNumbers.h" — that generated header only defines the
// ELEMENT_NUMBERS(X) macro. The PT_* constants are enumerated in
// "ElementClasses.h" (via the same macro), so include that instead.
// Simulation.cpp already includes it as well; #pragma once keeps the
// two inclusions from colliding.
#include "ElementClasses.h"
#include <array>
#include <cmath>

namespace RealisticThermal
{

// Sentinel for "no phase change in the range the game models"
// (e.g. wood chars instead of melting, glass has no sharp melt point).
constexpr float kNoTransitionC = -10000.0f;

struct ThermalProps
{
	float density;      // kg/m^3
	float specificHeat; // J/kg/K
	float conductivity; // W/m/K
	float meltC;        // melting point, Celsius (kNoTransitionC if none)
	float boilC;        // boiling point, Celsius (kNoTransitionC if none)
};

// Volumetric heat capacity, J/m^3/K — the quantity that sizes how much a
// particle's temperature moves for a given heat inflow.
constexpr float VolumetricHeatCapacity(const ThermalProps &p)
{
	return p.density * p.specificHeat;
}

// Thermal diffusivity a = k / (rho * cp), m^2/s. This is the quantity
// that sets how fast a temperature disturbance spreads through a material.
constexpr float ThermalDiffusivity(const ThermalProps &p)
{
	return p.conductivity / (p.density * p.specificHeat);
}

// Interface conductivity of two materials in contact: harmonic mean, so
// the poorer conductor limits the pair (as in series thermal resistance).
constexpr float InterfaceConductivity(float k1, float k2)
{
	if (k1 <= 0.0f || k2 <= 0.0f)
		return 0.0f;
	return 2.0f * k1 * k2 / (k1 + k2);
}

// ---------------------------------------------------------------------------
// Game exchange rate
// ---------------------------------------------------------------------------
// Reference diffusivity: iron, the fastest common conductor in the table.
constexpr float kIronDiffusivity = 80.0f / (7870.0f * 449.0f); // ~2.26e-5 m^2/s
// Largest fraction of the pair temperature gap closed by one pair exchange
// in one frame (iron-iron). 0.25 keeps the explicit pairwise update stable
// and bounded: each step moves both particles towards their pair
// equilibrium, never past it, so temperatures stay inside the initial range.
constexpr float kExchangeBase = 0.25f;

// Per-pair exchange fraction for a pair with harmonic-mean diffusivity
// aPair. sqrt() compresses the real ~180:1 iron:wood diffusivity ratio to
// ~13:1 in game time (see note above); ordering is preserved.
inline float ExchangeFraction(float aPair)
{
	if (!(aPair > 0.0f))
		return 0.0f;
	float f = kExchangeBase * std::sqrt(aPair / kIronDiffusivity);
	if (f > kExchangeBase)
		f = kExchangeBase;
	return f;
}

// ---------------------------------------------------------------------------
// Material table
// ---------------------------------------------------------------------------
// Air is not a particle type; it is here for reference (ambient-heat
// exchange) and so other areas can reuse one set of numbers.
constexpr ThermalProps kAirProps{ 1.2f, 1005.0f, 0.026f, kNoTransitionC, kNoTransitionC };

inline const ThermalProps *PropsForType(int type)
{
	// Linear search over a small table; called at most twice per neighbour
	// pair in the heat-conduction block.
	static constexpr struct Entry { int type; ThermalProps props; } table[] = {
		{ PT_WATR, { 1000.0f, 4186.0f, 0.6f,    0.0f,    100.0f } }, // water
		{ PT_DSTW, { 1000.0f, 4186.0f, 0.6f,    0.0f,    100.0f } }, // distilled water
		{ PT_SLTW, { 1025.0f, 3990.0f, 0.6f,   -2.0f,    100.0f } }, // salt water
		{ PT_ICEI, {  917.0f, 2100.0f, 2.2f,    0.0f,    100.0f } }, // ice
		{ PT_SNOW, {  300.0f, 2100.0f, 0.2f,    0.0f,    100.0f } }, // snow (porous ice)
		{ PT_WTRV, {    0.6f, 2000.0f, 0.025f,  0.0f,    100.0f } }, // steam (condenses 100 C)
		{ PT_STNE, { 2700.0f,  790.0f, 2.5f,  1200.0f, kNoTransitionC } }, // stone / granite
		{ PT_SAND, { 1600.0f,  800.0f, 0.3f,  1713.0f, kNoTransitionC } }, // quartz sand
		{ PT_GLAS, { 2500.0f,  840.0f, 1.0f,  1400.0f, kNoTransitionC } }, // soda-lime glass
		{ PT_IRON, { 7870.0f,  449.0f, 80.0f, 1538.0f, kNoTransitionC } }, // iron
		{ PT_METL, { 7850.0f,  490.0f, 50.0f, 1400.0f, kNoTransitionC } }, // steel
		{ PT_BMTL, { 8500.0f,  380.0f, 110.0f,  900.0f, kNoTransitionC } }, // brass
		{ PT_WOOD, {  700.0f, 1700.0f, 0.15f, kNoTransitionC, kNoTransitionC } }, // wood (chars ~300 C)
		{ PT_OIL,  {  900.0f, 1900.0f, 0.15f, kNoTransitionC, 300.0f } }, // mineral oil (approx.)
		{ PT_LAVA, { 2800.0f, 1200.0f, 1.5f,   800.0f, kNoTransitionC } }, // basalt melt (game solidus)
		// v0.6: the v0.2-v0.5 elements and the real gases. Before this
		// round every one of these fell through to FallbackProps()
		// (iron-like rho/cp, k = 80 * HeatConduct/251), which made
		// silver and copper conduct like iron, lead conduct like
		// iron, and CO2 conduct like a metal (fallback k ~28 vs the
		// real 0.017). Values are the same class of approximate
		// textbook / reference-table values as the rows above
		// (NIST / CRC Handbook / Incropera & DeWitt, 2-3 s.f.):
		// gases at ~300 K, 1 atm; metals at 300 K; salts/oxides as
		// bulk solids; ASH/SOOT as loose powder (low bulk density).
		// Melt/boil points are the game-relevant ones (limestone
		// and baking soda decompose instead of melting, so they
		// keep kNoTransitionC). LatentHeatFusion/Vaporisation do
		// NOT cover these types, so their meltC/boilC only feed the
		// LatentHeatEntry table (multiplier 1.0) — no behaviour
		// change there.
		{ PT_O2,   {    1.43f,   920.0f, 0.026f, kNoTransitionC, kNoTransitionC } }, // oxygen gas
		{ PT_H2,   {    0.09f, 14300.0f, 0.18f,  kNoTransitionC, kNoTransitionC } }, // hydrogen gas
		{ PT_CO2,  {    1.98f,   840.0f, 0.017f, kNoTransitionC, kNoTransitionC } }, // carbon dioxide gas
		{ PT_NBLE, {    1.78f,   520.0f, 0.016f, kNoTransitionC, kNoTransitionC } }, // noble gas (argon values)
		{ PT_GAS,  {    0.72f,  2200.0f, 0.034f, kNoTransitionC, kNoTransitionC } }, // flammable gas (methane values)
		{ PT_CHLO, {    3.20f,   480.0f, 0.009f, kNoTransitionC, kNoTransitionC } }, // chlorine gas
		{ PT_AMMO, {    0.73f,  2090.0f, 0.022f, kNoTransitionC, kNoTransitionC } }, // ammonia gas
		{ PT_SO2,  {    2.60f,   640.0f, 0.009f, kNoTransitionC, kNoTransitionC } }, // sulfur dioxide gas
		{ PT_ETHN, {    1.18f,  1520.0f, 0.020f, kNoTransitionC, kNoTransitionC } }, // ethene gas
		{ PT_RUST, { 5240.0f,   650.0f, 6.0f,   1565.0f, kNoTransitionC } }, // rust (hematite Fe2O3)
		{ PT_BRIN, { 1200.0f,  3600.0f, 0.6f,     -5.0f,   105.0f } }, // brine (concentrated salt water)
		{ PT_MGLS, { 2200.0f,  1200.0f, 1.2f,   1200.0f, kNoTransitionC } }, // molten glass
		{ PT_MIRON,{ 7000.0f,   750.0f, 35.0f,  1538.0f, kNoTransitionC } }, // molten iron
		{ PT_ASH,  {  600.0f,   800.0f, 0.15f, kNoTransitionC, kNoTransitionC } }, // wood ash (loose)
		{ PT_SOOT, {  300.0f,   710.0f, 0.10f, kNoTransitionC, kNoTransitionC } }, // soot (fine carbon)
		{ PT_LIME, { 2710.0f,   820.0f, 2.5f,  kNoTransitionC, kNoTransitionC } }, // limestone (CaCO3)
		{ PT_CAO,  { 3340.0f,   750.0f, 1.5f,  kNoTransitionC, kNoTransitionC } }, // quicklime (CaO)
		{ PT_CNCR, { 2400.0f,   880.0f, 1.0f,  kNoTransitionC, kNoTransitionC } }, // wet concrete
		{ PT_SULF, { 2070.0f,   710.0f, 0.27f,   115.0f, kNoTransitionC } }, // sulfur
		{ PT_HPOX, { 1450.0f,  2600.0f, 0.5f,     -0.4f,   150.0f } }, // hydrogen peroxide
		{ PT_SODA, { 2200.0f,  1100.0f, 0.4f,  kNoTransitionC, kNoTransitionC } }, // baking soda (decomposes ~80 C)
		{ PT_ZINC, { 7140.0f,   388.0f, 116.0f,   420.0f, kNoTransitionC } }, // zinc
		{ PT_ETOH, {  789.0f,  2440.0f, 0.17f,  -114.0f,    78.0f } }, // ethanol
		{ PT_GLYC, { 1260.0f,  2400.0f, 0.29f,    18.0f,   290.0f } }, // glycerol
		{ PT_GYPS, { 2700.0f,  1000.0f, 0.5f,  kNoTransitionC, kNoTransitionC } }, // plaster of Paris
		{ PT_TITN, { 4500.0f,   520.0f, 22.0f,  1668.0f, kNoTransitionC } }, // titanium
		{ PT_LEAD, {11340.0f,   129.0f, 35.0f,   327.0f, kNoTransitionC } }, // lead
		{ PT_BRAS, { 8500.0f,   380.0f, 110.0f,   920.0f, kNoTransitionC } }, // brass
		{ PT_MAGN, { 1740.0f,  1020.0f, 156.0f,   650.0f, kNoTransitionC } }, // magnesium
		{ PT_PHOS, { 1820.0f,   770.0f, 0.24f,    44.0f, kNoTransitionC } }, // white phosphorus
		{ PT_COPR, { 8960.0f,   385.0f, 401.0f,  1085.0f, kNoTransitionC } }, // copper
		{ PT_NICK, { 8900.0f,   440.0f, 90.0f,  1455.0f, kNoTransitionC } }, // nickel
		{ PT_CHRM, { 7190.0f,   450.0f, 94.0f,  1907.0f, kNoTransitionC } }, // chromium
		{ PT_SILV, {10490.0f,   235.0f, 429.0f,   962.0f, kNoTransitionC } }, // silver
		{ PT_CALC, { 2710.0f,   820.0f, 2.5f,  kNoTransitionC, kNoTransitionC } }, // calcite (CaCO3)
		{ PT_ALUM, { 2700.0f,   900.0f, 237.0f,   660.0f, kNoTransitionC } }, // aluminium
		{ PT_SODM, {  970.0f,  1230.0f, 140.0f,    98.0f, kNoTransitionC } }, // sodium
		// v0.8: the v0.6, v0.7 and v0.8 elements. The v0.6/v0.7
		// rounds added 16 elements but never extended this table,
		// so TIN conducted like fallback iron (k ~0.3 from
		// HeatConduct 1, vs the real 67), CH4/ETOV/H2S-class
		// gases carried iron-like rho*cp, and GALL/BISM/STRN
		// metals all shared one fallback. Same value class as
		// above (CRC Handbook / NIST, 2-3 s.f.; gases at
		// ~300 K, 1 atm; salts/oxides as bulk solids; hydrates
		// and decomposing solids keep kNoTransitionC). The
		// per-pair cache is built once from this table, so the
		// extra rows cost nothing per frame (EFFICIENCY.md).
		{ PT_TIN,  { 7310.0f,  228.0f, 67.0f,   232.0f, kNoTransitionC } }, // tin
		{ PT_POTA, { 2430.0f,  820.0f,  0.5f,   891.0f, kNoTransitionC } }, // potash K2CO3
		{ PT_BORX, { 1730.0f, 1000.0f,  0.5f, kNoTransitionC, kNoTransitionC } }, // borax (dehydrates)
		{ PT_CH4,  {    0.66f, 2220.0f, 0.034f, kNoTransitionC, kNoTransitionC } }, // methane gas
		{ PT_ACET, {  784.0f, 2150.0f,  0.16f,   -95.0f,    56.0f } }, // acetone
		{ PT_CACL, { 2150.0f,  760.0f,  0.5f,   772.0f, kNoTransitionC } }, // calcium chloride
		{ PT_MGOX, { 3580.0f,  940.0f, 45.0f,  2852.0f, kNoTransitionC } }, // magnesia MgO
		{ PT_CUSO, { 2290.0f, 1000.0f,  0.5f, kNoTransitionC, kNoTransitionC } }, // copper sulfate hydrate
		{ PT_KNO3, { 2110.0f,  950.0f,  0.5f,   334.0f, kNoTransitionC } }, // potassium nitrate
		{ PT_ETOV, {    1.59f, 1420.0f, 0.015f, kNoTransitionC,    78.0f } }, // ethanol vapour
		{ PT_GALL, { 5910.0f,  371.0f, 40.6f,    30.0f, kNoTransitionC } }, // gallium
		{ PT_BROM, { 3120.0f,  474.0f,  0.12f,    -7.0f,    59.0f } }, // bromine liquid
		{ PT_UREA, { 1320.0f, 1550.0f,  0.25f, kNoTransitionC, kNoTransitionC } }, // urea (decomposes)
		{ PT_STRN, { 2630.0f,  300.0f, 35.4f,   777.0f, kNoTransitionC } }, // strontium
		{ PT_BISM, { 9780.0f,  122.0f,  7.97f,  271.0f, kNoTransitionC } }, // bismuth
		{ PT_KOH,  { 2040.0f, 1160.0f,  0.5f,   360.0f, kNoTransitionC } }, // potassium hydroxide
		{ PT_IODN, { 4930.0f,  214.0f,  0.449f, 114.0f,   184.0f } }, // iodine
		{ PT_H2S,  {    1.36f, 1010.0f, 0.013f, kNoTransitionC, kNoTransitionC } }, // hydrogen sulfide gas
		{ PT_ANTM, { 6700.0f,  207.0f, 24.4f,   631.0f, kNoTransitionC } }, // antimony
		{ PT_BARI, { 3510.0f,  204.0f, 18.4f,   727.0f, kNoTransitionC } }, // barium
		{ PT_NH4C, { 1530.0f, 1570.0f,  0.5f, kNoTransitionC, kNoTransitionC } }, // ammonium chloride (dissociates)
		{ PT_FERO, { 5240.0f,  650.0f, 12.0f, kNoTransitionC, kNoTransitionC } }, // hematite Fe2O3 (crystalline; RUST is porous, k 6)
		{ PT_CMON, {    1.14f, 1040.0f, 0.025f, kNoTransitionC, kNoTransitionC } }, // carbon monoxide gas
		{ PT_GLUC, { 1540.0f, 1200.0f,  0.3f, kNoTransitionC, kNoTransitionC } }, // glucose (decomposes)
		{ PT_COBT, { 8900.0f,  420.0f, 100.0f, 1495.0f, kNoTransitionC } }, // cobalt
		{ PT_MANG, { 7210.0f,  479.0f,  7.8f, 1246.0f, kNoTransitionC } }, // manganese (poor conductor for a metal)
		{ PT_NO2,  {    1.88f,  850.0f, 0.015f, kNoTransitionC, kNoTransitionC } }, // nitrogen dioxide gas
		{ PT_HNO3, { 1510.0f, 1720.0f, 0.37f, kNoTransitionC,   83.0f } }, // nitric acid
		{ PT_CITR, { 1665.0f, 1200.0f,  0.3f, kNoTransitionC, kNoTransitionC } }, // citric acid (decomposes)
		{ PT_CUOX, { 6310.0f,  535.0f, 20.0f, kNoTransitionC, kNoTransitionC } }, // copper(II) oxide
		{ PT_ZNOX, { 5606.0f,  494.0f, 20.0f, kNoTransitionC, kNoTransitionC } }, // zinc oxide powder (crystal k ~50)
		{ PT_MTOH, {  792.0f, 2530.0f, 0.20f, kNoTransitionC,   65.0f } }, // methanol
		{ PT_VAND, { 6110.0f,  489.0f, 30.7f, 1910.0f, kNoTransitionC } }, // vanadium
		{ PT_CADM, { 8650.0f,  231.0f, 96.6f,  321.0f, kNoTransitionC } }, // cadmium
		{ PT_HSO4, { 1840.0f, 1420.0f, 0.43f, kNoTransitionC,  337.0f } }, // sulfuric acid (conc.)
		{ PT_ACOH, { 1049.0f, 2040.0f, 0.18f, kNoTransitionC,  118.0f } }, // acetic acid
		{ PT_PROP, {    1.83f, 1670.0f, 0.018f, kNoTransitionC, kNoTransitionC } }, // propane gas
		{ PT_ANIT, { 1725.0f, 1740.0f, 0.5f, kNoTransitionC, kNoTransitionC } }, // ammonium nitrate (decomposes)
		{ PT_ALOX, { 3950.0f,  880.0f, 30.0f, kNoTransitionC, kNoTransitionC } }, // alumina (polycrystalline)
		{ PT_PBOX, { 9530.0f,  200.0f, 2.0f, kNoTransitionC, kNoTransitionC } }, // lead(II) oxide litharge
		// v0.11 elements (same value class: CRC Handbook /
		// NIST, 2-3 s.f.; gases at ~300 K, 1 atm).
		{ PT_MOLY, {10280.0f,  251.0f, 138.0f, 2623.0f, kNoTransitionC } }, // molybdenum
		{ PT_FLUO, {    1.70f, 820.0f, 0.028f, kNoTransitionC, kNoTransitionC } }, // fluorine gas
		{ PT_OZON, {    2.14f, 820.0f, 0.020f, kNoTransitionC, kNoTransitionC } }, // ozone gas (approx.)
		{ PT_BUTN, {    2.48f, 1720.0f, 0.016f, kNoTransitionC, kNoTransitionC } }, // butane gas
		{ PT_CALH, { 2210.0f, 1180.0f, 0.5f, kNoTransitionC, kNoTransitionC } }, // slaked lime Ca(OH)2 (decomposes)
		{ PT_PHAC, { 1685.0f, 2100.0f, 0.4f, kNoTransitionC,  158.0f } }, // phosphoric acid 85% (approx.)
		{ PT_PERM, { 2700.0f,  740.0f, 0.5f, kNoTransitionC, kNoTransitionC } }, // potassium permanganate (decomposes)
		{ PT_SELN, { 4810.0f,  321.0f, 0.52f,  221.0f, kNoTransitionC } }, // selenium (grey)
		// v0.12 elements (same value class: CRC Handbook /
		// NIST, 2-3 s.f.; gases at ~300 K, 1 atm).
		{ PT_BORC, { 1440.0f, 1350.0f, 0.3f, kNoTransitionC, kNoTransitionC } }, // boric acid (decomposes)
		{ PT_HFAC, { 1150.0f, 3000.0f, 0.4f, kNoTransitionC,  112.0f } }, // hydrofluoric acid 48% (approx.)
		{ PT_THIO, { 1670.0f, 1000.0f, 0.4f, kNoTransitionC, kNoTransitionC } }, // sodium thiosulfate (decomposes)
		{ PT_MNDX, { 5030.0f,  660.0f, 1.0f, kNoTransitionC, kNoTransitionC } }, // manganese dioxide (decomposes)
		{ PT_CACA, { 2220.0f,  900.0f, 0.5f, kNoTransitionC, kNoTransitionC } }, // calcium carbide (approx.)
		{ PT_N2OX, {    1.83f,  880.0f, 0.017f, kNoTransitionC, kNoTransitionC } }, // nitrous oxide gas
		{ PT_INDI, { 7310.0f,  233.0f, 82.0f,  157.0f, kNoTransitionC } }, // indium
		{ PT_PENT, {  626.0f, 2320.0f, 0.11f, kNoTransitionC,   36.0f } }, // n-pentane
		// v0.13 elements (same value class: CRC Handbook /
		// NIST, 2-3 s.f.; gases at ~300 K, 1 atm).
		{ PT_SODC, { 2540.0f, 1040.0f, 0.5f, kNoTransitionC, kNoTransitionC } }, // sodium carbonate (mp 851 C, ITH)
		{ PT_BLEA, { 1080.0f, 3900.0f, 0.6f, kNoTransitionC,  100.0f } }, // bleach ~5% NaOCl (approx.)
		{ PT_FORA, { 1220.0f, 2150.0f, 0.2f, kNoTransitionC,  101.0f } }, // formic acid
		{ PT_KCLO, { 2320.0f,  800.0f, 0.5f, kNoTransitionC, kNoTransitionC } }, // potassium chlorate (decomposes)
		{ PT_PALL, {12020.0f,  244.0f, 72.0f, 1555.0f, kNoTransitionC } }, // palladium
		{ PT_BENZ, {  877.0f, 1740.0f, 0.14f, kNoTransitionC,   80.0f } }, // benzene
		{ PT_ZIRC, { 6520.0f,  278.0f, 23.0f, 1855.0f, kNoTransitionC } }, // zirconium
		{ PT_PRPE, {    1.74f, 1520.0f, 0.018f, kNoTransitionC, kNoTransitionC } }, // propene gas
		{ PT_SO3,  {    3.60f,  500.0f, 0.010f, kNoTransitionC, kNoTransitionC } }, // sulfur trioxide gas (approx.)
		{ PT_PYRT, { 5010.0f,  520.0f, 10.0f, kNoTransitionC, kNoTransitionC } }, // pyrite FeS2 (approx. k)
		{ PT_GALN, { 7600.0f,  200.0f,  2.5f, kNoTransitionC, kNoTransitionC } }, // galena PbS (approx. k)
		{ PT_FESU, { 4840.0f,  570.0f,  5.0f, kNoTransitionC, kNoTransitionC } }, // iron(II) sulfide (approx. k)
		{ PT_AGNO, { 4350.0f,  550.0f,  0.5f, kNoTransitionC, kNoTransitionC } }, // silver nitrate (approx. k)
		{ PT_BACL, { 3860.0f,  360.0f,  0.5f, kNoTransitionC, kNoTransitionC } }, // barium chloride (approx. k)
		{ PT_TOLU, {  867.0f, 1700.0f, 0.13f, kNoTransitionC,  111.0f } }, // toluene
		{ PT_CERI, { 6770.0f,  192.0f, 11.0f,  798.0f, kNoTransitionC } }, // cerium
		// v0.15 ore elements (same value class: CRC Handbook /
		// NIST, 2-3 s.f.; ITH powders, no transition recorded).
		{ PT_BAUX, { 2500.0f, 1000.0f, 0.5f, kNoTransitionC, kNoTransitionC } }, // bauxite (approx.)
		{ PT_HEMA, { 5260.0f,  650.0f, 12.0f, kNoTransitionC, kNoTransitionC } }, // hematite Fe2O3 (approx. k)
		{ PT_MAGT, { 5170.0f,  670.0f,  5.0f, kNoTransitionC, kNoTransitionC } }, // magnetite Fe3O4 (approx. k)
		{ PT_SPHA, { 4090.0f,  470.0f,  2.0f, kNoTransitionC, kNoTransitionC } }, // sphalerite ZnS (approx.)
		{ PT_CASS, { 6950.0f,  350.0f,  2.0f, kNoTransitionC, kNoTransitionC } }, // cassiterite SnO2 (approx.)
		{ PT_MALA, { 4000.0f,  800.0f,  1.0f, kNoTransitionC, kNoTransitionC } }, // malachite (approx.)
		{ PT_CHAL, { 4190.0f,  530.0f,  3.0f, kNoTransitionC, kNoTransitionC } }, // chalcopyrite CuFeS2 (approx.)
		{ PT_RUTI, { 4230.0f,  690.0f,  8.0f, kNoTransitionC, kNoTransitionC } }, // rutile TiO2 (approx. k)
		// v0.16 alloy elements (same value class: CRC Handbook /
		// MatWeb, 2-3 s.f.; meltC = liquidus approx.).
		{ PT_BRON, { 8800.0f,  380.0f, 60.0f,  950.0f, kNoTransitionC } }, // bronze Cu-Sn
		{ PT_SOLD, { 8500.0f,  180.0f, 50.0f,  183.0f, kNoTransitionC } }, // solder Sn-Pb eutectic
		{ PT_STEL, { 7850.0f,  490.0f, 50.0f, 1500.0f, kNoTransitionC } }, // steel Fe-C
		{ PT_NICH, { 8400.0f,  450.0f, 15.0f, 1400.0f, kNoTransitionC } }, // nichrome Ni-Cr
		{ PT_INVR, { 8100.0f,  500.0f, 13.0f, 1430.0f, kNoTransitionC } }, // invar Fe-Ni
		{ PT_DURL, { 2780.0f,  880.0f,130.0f,  640.0f, kNoTransitionC } }, // duralumin Al-Cu
		{ PT_MONL, { 8800.0f,  427.0f, 22.0f, 1350.0f, kNoTransitionC } }, // monel Ni-Cu
		{ PT_PEWT, { 7300.0f,  210.0f, 60.0f,  230.0f, kNoTransitionC } }, // pewter Sn-Sb
		// v0.17 ceramic/refractory elements (same value class:
		// CRC Handbook / ceramic references, 2-3 s.f.).
		{ PT_KAOL, { 2600.0f, 1000.0f,  0.3f, kNoTransitionC, kNoTransitionC } }, // kaolin clay (dry, approx. k)
		{ PT_FELS, { 2560.0f,  800.0f,  2.0f, 1150.0f, kNoTransitionC } }, // feldspar
		{ PT_PORC, { 2400.0f,  800.0f,  1.5f, 1600.0f, kNoTransitionC } }, // porcelain
		{ PT_ZROC, { 5680.0f,  460.0f,  2.0f, 2715.0f, kNoTransitionC } }, // zirconia
		{ PT_SICB, { 3210.0f,  690.0f,120.0f, kNoTransitionC, kNoTransitionC } }, // silicon carbide (decomposes)
		{ PT_BNIT, { 2100.0f,  800.0f, 30.0f, kNoTransitionC, kNoTransitionC } }, // boron nitride (anisotropic, approx.)
		{ PT_GRPH, { 2260.0f,  710.0f,100.0f, kNoTransitionC, kNoTransitionC } }, // graphite (in-plane approx.)
		{ PT_ZEOL, { 2000.0f,  900.0f,  0.3f, kNoTransitionC, kNoTransitionC } }, // zeolite (approx.)
		// v0.18 polymer/elastomer elements (same value class:
		// polymer references / CRC Handbook, 2-3 s.f.; softening
		// not modelled, decomposition gates instead).
		{ PT_POLY, {  940.0f, 2300.0f,  0.4f, kNoTransitionC, kNoTransitionC } }, // polyethylene
		{ PT_PPRO, {  900.0f, 1900.0f,  0.22f, kNoTransitionC, kNoTransitionC } }, // polypropylene
		{ PT_PVCL, { 1380.0f,  900.0f,  0.19f, kNoTransitionC, kNoTransitionC } }, // PVC
		{ PT_PLST, { 1050.0f, 1300.0f,  0.13f, kNoTransitionC, kNoTransitionC } }, // polystyrene
		{ PT_NYLN, { 1140.0f, 1700.0f,  0.25f, kNoTransitionC, kNoTransitionC } }, // nylon
		{ PT_RUBR, {  920.0f, 1900.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // natural rubber
		{ PT_TEFL, { 2200.0f, 1000.0f,  0.25f, kNoTransitionC, kNoTransitionC } }, // PTFE
		{ PT_PETE, { 1380.0f, 1200.0f,  0.24f, kNoTransitionC, kNoTransitionC } }, // PET polyester
		// v0.19 natural-material elements (same value class:
		// textile/food-science references, 2-3 s.f.; bulk
		// assembly densities where the material is a fibre mat).
		{ PT_CELL, { 1500.0f, 1300.0f,  0.10f, kNoTransitionC, kNoTransitionC } }, // cellulose pulp
		{ PT_PAPR, {  800.0f, 1400.0f,  0.05f, kNoTransitionC, kNoTransitionC } }, // paper
		{ PT_COTT, {  600.0f, 1300.0f,  0.04f, kNoTransitionC, kNoTransitionC } }, // cotton (bulk assembly)
		{ PT_WOOL, { 1300.0f, 1360.0f,  0.04f, kNoTransitionC, kNoTransitionC } }, // wool fibre
		{ PT_SILK, { 1340.0f, 1380.0f,  0.05f, kNoTransitionC, kNoTransitionC } }, // silk fibre
		{ PT_LETH, {  900.0f, 1500.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // leather
		{ PT_STAR, { 1500.0f, 1200.0f,  0.10f, kNoTransitionC, kNoTransitionC } }, // starch
		{ PT_FATT, {  910.0f, 2000.0f,  0.17f, kNoTransitionC, kNoTransitionC } }, // fat/oil
		// v0.20 pigment/dye elements (mineral/pigment/dye
		// references, 2-3 s.f.; powder-effective k).
		{ PT_OCHR, { 3000.0f,  650.0f,  1.0f,  kNoTransitionC, kNoTransitionC } }, // yellow ochre earth
		{ PT_ULTR, { 2350.0f,  900.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // ultramarine
		{ PT_AZUR, { 3770.0f,  800.0f,  0.8f,  kNoTransitionC, kNoTransitionC } }, // azurite
		{ PT_VERM, { 8100.0f,  210.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // vermilion HgS
		{ PT_TIOX, { 4000.0f,  690.0f,  3.0f,  kNoTransitionC, kNoTransitionC } }, // titanium white
		{ PT_MADR, { 1500.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // madder dye
		{ PT_LITM, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // blue litmus
		{ PT_LITR, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // red litmus
		// v0.21 photographic elements (CRC/pigment/materials
		// references, 2-3 s.f.; powder-effective k).
		{ PT_AGCL, { 5560.0f,  350.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // silver chloride
		{ PT_AGBR, { 6470.0f,  270.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // silver bromide
		{ PT_AGIO, { 5680.0f,  240.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // silver iodide
		{ PT_PRUS, { 1800.0f,  900.0f,  0.3f,  kNoTransitionC, kNoTransitionC } }, // Prussian blue
		{ PT_PDIC, { 2680.0f,  770.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // potassium dichromate
		{ PT_HQON, { 1330.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // hydroquinone
		{ PT_GELT, { 1300.0f, 1500.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // gelatin
		{ PT_FILM, { 1350.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // photographic film
		// v0.22 battery elements (battery-materials/CRC references,
		// 2-3 s.f.; powder-effective k, ELYT liquid, SEPR bulk).
		{ PT_LICO, { 5050.0f,  850.0f,  1.0f,  kNoTransitionC, kNoTransitionC } }, // lithium cobalt oxide
		{ PT_LIFP, { 3600.0f,  900.0f,  1.0f,  kNoTransitionC, kNoTransitionC } }, // lithium iron phosphate
		{ PT_LIPF, { 2840.0f, 1000.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // lithium hexafluorophosphate
		{ PT_ELYT, { 1200.0f, 1800.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // Li-ion electrolyte
		{ PT_PBSU, { 6290.0f,  360.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // lead sulfate
		{ PT_ZNCL, { 2910.0f,  730.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // zinc chloride
		{ PT_NIOH, { 4100.0f,  900.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // nickel hydroxide
		{ PT_SEPR, {  900.0f, 1900.0f,  0.1f,  kNoTransitionC, kNoTransitionC } }, // polyolefin separator (bulk)
		// v0.23 fertiliser/soil elements (CRC/fertiliser/soil
		// references, 2-3 s.f.; powder-effective k, HUMS/PEAT
		// bulk assembly densities).
		{ PT_AMSU, { 1770.0f, 1400.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // ammonium sulfate
		{ PT_MAPH, { 1800.0f, 1100.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // monoammonium phosphate
		{ PT_DAPH, { 1620.0f, 1200.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // diammonium phosphate
		{ PT_POTC, { 1980.0f,  690.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // potassium chloride potash
		{ PT_SSPH, { 2200.0f, 1000.0f,  0.5f,  kNoTransitionC, kNoTransitionC } }, // single superphosphate
		{ PT_APAT, { 3200.0f,  800.0f,  1.0f,  kNoTransitionC, kNoTransitionC } }, // apatite phosphate rock
		{ PT_HUMS, {  600.0f, 1500.0f,  0.1f,  kNoTransitionC, kNoTransitionC } }, // humus/compost (bulk)
		{ PT_PEAT, {  400.0f, 1900.0f,  0.1f,  kNoTransitionC, kNoTransitionC } }, // peat (bulk)
		// v0.24 sugar/food-biopolymer elements (CRC/food-science
		// references, 2-3 s.f.; powder-effective k).
		{ PT_SUCR, { 1590.0f, 1250.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // sucrose
		{ PT_FRUC, { 1690.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // fructose
		{ PT_LACT, { 1520.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // lactose
		{ PT_MALT, { 1540.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // maltose
		{ PT_PECT, { 1500.0f, 1300.0f,  0.1f,  kNoTransitionC, kNoTransitionC } }, // pectin
		{ PT_AGAR, { 1500.0f, 1400.0f,  0.1f,  kNoTransitionC, kNoTransitionC } }, // agar
		{ PT_CAFF, { 1230.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // caffeine
		{ PT_CASE, { 1300.0f, 1500.0f,  0.1f,  kNoTransitionC, kNoTransitionC } }, // casein
		// v0.25 lipid elements (CRC/lipid references, 2-3 s.f.;
		// powder-effective k for the solid fatty acids/waxes).
		{ PT_OLEA, {  895.0f, 2000.0f,  0.17f, kNoTransitionC, kNoTransitionC } }, // oleic acid
		{ PT_STEA, {  940.0f, 2100.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // stearic acid
		{ PT_LINO, {  900.0f, 2000.0f,  0.17f, kNoTransitionC, kNoTransitionC } }, // linoleic acid
		{ PT_PALA, {  850.0f, 2100.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // palmitic acid
		{ PT_LECI, { 1030.0f, 1900.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // lecithin
		{ PT_CHOL, { 1050.0f, 1800.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // cholesterol
		{ PT_BWAX, {  960.0f, 2400.0f,  0.1f,  kNoTransitionC, kNoTransitionC } }, // beeswax
		{ PT_LANO, {  940.0f, 2000.0f,  0.17f, kNoTransitionC, kNoTransitionC } }, // lanolin
		// v0.26 terpene elements (CRC/terpene references, 2-3 s.f.;
		// powder-effective k for the solid terpenoids/rosin).
		{ PT_LIMN, {  840.0f, 1800.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // limonene
		{ PT_PINN, {  860.0f, 1800.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // alpha-pinene
		{ PT_CAMP, {  990.0f, 1600.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // camphor
		{ PT_MENT, {  890.0f, 1900.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // menthol
		{ PT_THYM, {  970.0f, 1700.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // thymol
		{ PT_EUGN, { 1060.0f, 1800.0f,  0.17f, kNoTransitionC, kNoTransitionC } }, // eugenol
		{ PT_VANL, { 1060.0f, 1500.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // vanillin
		{ PT_RESN, { 1070.0f, 1700.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // rosin
		// v0.27 vitamin elements (CRC/vitamin references, 2-3 s.f.;
		// powder-effective k for the solid vitamins/sterols).
		{ PT_ASCO, { 1650.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // ascorbic acid
		{ PT_CARO, { 1000.0f, 1800.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // beta-carotene
		{ PT_RETI, {  950.0f, 1900.0f,  0.17f, kNoTransitionC, kNoTransitionC } }, // retinol
		{ PT_TOCP, {  950.0f, 1900.0f,  0.17f, kNoTransitionC, kNoTransitionC } }, // alpha-tocopherol
		{ PT_ERGO, { 1040.0f, 1700.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // ergosterol
		{ PT_VITD, {  970.0f, 1700.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // cholecalciferol
		{ PT_FOLA, { 1680.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // folic acid
		{ PT_THIA, { 1300.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // thiamine
		// v0.28 amino-acid elements (CRC/amino-acid references,
		// 2-3 s.f.; powder-effective k for solid amino acids).
		{ PT_GLYN, { 1610.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // glycine
		{ PT_ALAN, { 1420.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // alanine
		{ PT_LYSN, { 1100.0f, 1500.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // lysine
		{ PT_CYST, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // cysteine
		{ PT_TRYP, { 1340.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // tryptophan
		{ PT_GLUT, { 1460.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // glutamic acid
		{ PT_HIST, { 1500.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // histidine
		{ PT_TYRO, { 1460.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // tyrosine
		// v0.29 amino-acid elements (CRC/amino-acid references,
		// 2-3 s.f.; powder-effective k for solid amino acids).
		{ PT_PHEN, { 1290.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // phenylalanine
		{ PT_PROL, { 1350.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // proline
		{ PT_ARGN, { 1100.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // arginine
		{ PT_ASPA, { 1660.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // aspartic acid
		{ PT_SERI, { 1500.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // serine
		{ PT_THRN, { 1100.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // threonine
		{ PT_VALN, { 1320.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // valine
		{ PT_LEUC, { 1290.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // leucine
		// v0.30 nucleobase/pentose/ATP elements (CRC/biochemistry
		// references, 2-3 s.f.; powder-effective k).
		{ PT_ADEN, { 1450.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // adenine
		{ PT_GUAN, { 1600.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // guanine
		{ PT_CYTS, { 1550.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // cytosine
		{ PT_THYN, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // thymine
		{ PT_URAC, { 1320.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // uracil
		{ PT_RIBO, { 1680.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // ribose
		{ PT_DEOX, { 1500.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // deoxyribose
		{ PT_ATPS, { 1700.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // ATP
		// v0.31 hormone/neurotransmitter elements (biochemistry
		// references, 2-3 s.f.; powder-effective k).
		{ PT_DOPA, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // dopamine
		{ PT_ADRE, { 1400.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // adrenaline
		{ PT_SERO, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // serotonin
		{ PT_MELA, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // melatonin
		{ PT_THYR, { 1900.0f, 1000.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // thyroxine
		{ PT_TEST, { 1200.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // testosterone
		{ PT_ESTR, { 1200.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // estradiol
		{ PT_CORT, { 1300.0f, 1400.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // cortisol
		// v0.32 Krebs-cycle / organic-acid elements (CRC
		// Handbook, biochemistry references, 2-3 s.f.).
		{ PT_PYRU, { 1500.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // sodium pyruvate
		{ PT_LACO, { 1500.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // calcium lactate
		{ PT_ISOC, { 1600.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // isocitrate salt
		{ PT_AKET, { 1500.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // alpha-ketoglutarate salt
		{ PT_SUCC, { 1560.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // succinic acid
		{ PT_FUMA, { 1630.0f, 1100.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // fumaric acid
		{ PT_MALC, { 1600.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // malic acid
		{ PT_OXAL, { 1900.0f, 1100.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // oxalic acid dihydrate
		// v0.33 urea-cycle / nitrogen-metabolism elements
		// (biochemistry references, CRC Handbook, 2-3 s.f.).
		{ PT_ORNI, { 1200.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // ornithine
		{ PT_CITL, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // citrulline
		{ PT_ARGS, { 1400.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // argininosuccinate
		{ PT_CREA, { 1300.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // creatine
		{ PT_CARN, { 1200.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // L-carnitine
		{ PT_TAUR, { 1700.0f, 1200.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // taurine
		{ PT_PUTR, { 1200.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // putrescine dihydrochloride
		{ PT_GLTH, { 1400.0f, 1300.0f,  0.15f, kNoTransitionC, kNoTransitionC } }, // glutathione
		// NOT in the table (deliberate): FIRE / PLSM / SMKE / EXOT.
		// Their vanilla HeatConduct (88 / 5 / 88 / 250) makes the
		// fallback give them metal-like k, which is wrong for a gas
		// — but giving them gas-like k would change how fast fire
		// heats its neighbours, and that is fire behaviour, not
		// thermal-properties work. Left for a later round.
	};
	for (const auto &entry : table)
	{
		if (entry.type == type)
			return &entry.props;
	}
	return nullptr;
}

// Fallback for element types not in the table: keep the vanilla ordering
// (vanilla HeatConduct 0-250, iron/metal at 251) by scaling conductivity
// from iron's, with iron-like density and specific heat. Approximate by
// construction — only used for exotic materials with no table entry.
inline ThermalProps FallbackProps(int heatConduct)
{
	float scale = heatConduct / 251.0f;
	if (scale < 0.0f)
		scale = 0.0f;
	if (scale > 1.0f)
		scale = 1.0f;
	return ThermalProps{ 7870.0f, 449.0f, 80.0f * scale, kNoTransitionC, kNoTransitionC };
}

// ---------------------------------------------------------------------------
// Cached per-type / per-pair thermal data (efficiency)
// ---------------------------------------------------------------------------
// The conduction loop in Simulation::TransitionPhase used to call
// PropsForType() — a linear search over the 15-entry table above — once
// for the particle itself and once per conducting neighbour, and then
// recompute ThermalDiffusivity() (a division), the harmonic-mean
// interface diffusivity (another division) and ExchangeFraction() (a
// sqrt) for every neighbour pair, every frame. In a hot, dense scene
// that is up to ~9 linear searches and ~8 sqrt/divide pairs per particle
// per frame, for work whose inputs never change during a run: the
// 300 K pair table below depends only on the two element types (the
// temperature dependence lives in the separate bucketed mechanisms
// below — CachedPropsAtTemp, PairTempCorrection — not in this table,
// and the fallback depends only on the static per-type HeatConduct).
//
// So both quantities are precomputed once, on first use, into tables
// indexed by element type:
//
//   * CachedProps(type): diffusivity a = k/(rho*cp) and volumetric heat
//     capacity c = rho*cp for one type. One array index per particle;
//     one per conducting neighbour.
//   * PairExchangeFraction(t1, t2): the ExchangeFraction() value for a
//     pair of types, i.e. kExchangeBase * sqrt(a_pair/a_iron) clamped
//     to kExchangeBase, with a_pair the harmonic mean of the two
//     diffusivities. One array index per conducting neighbour pair.
//
// Values are BIT-IDENTICAL to computing them on the fly: the tables are
// built from exactly the same expressions (ThermalDiffusivity,
// VolumetricHeatCapacity, the harmonic mean, ExchangeFraction) applied
// to exactly the same props, so conduction results, temperatures and
// phase transitions are unchanged. Only the per-frame cost changes.
//
// Costs, paid once on first use (first frame that conducts heat):
//   * Pair table: PT_NUM^2 floats = 512^2 * 4 B = 1 MiB of static
//     storage, built by ~262k ExchangeFraction() evaluations (~1-3 ms).
//     The per-type table is 512 * 8 B and negligible.
//   * The tables are function-local statics: initialisation is
//     thread-safe, they are read-only after construction, and they are
//     deterministic (built from compile-time constants plus the static
//     element definitions, which never change at runtime).
// The GEL insulation factor (gel_scale) is NOT baked in: it varies per
// particle (tmp 0-100), so Simulation.cpp still multiplies the cached
// pair fraction by gel_factor per particle, as before.
//
// Temperature-dependent properties (v0.3, extended v0.6) do NOT
// invalidate this pair table: the table keeps the room-temperature
// (300 K) values, and temperature dependence enters through two
// separate, bucketed mechanisms below — CachedPropsAtTemp()
// (per-type, 300 K buckets) for the volumetric heat capacity used in
// the equilibrium weighting, and PairTempCorrection() (a quantised
// table lookup, no sqrt/divide) for the exchange fraction. Since
// v0.6, rho(T) flows through CachedPropsAtTemp() as well (density
// changes both rho*cp and k/(rho*cp)), and the rho-level table
// inside PairTempCorrection() is built from those same bucketed
// diffusivities, so it picks the density effect up automatically.
// One caveat, documented in PairTempCorrection(): a very hot gas
// particle's diffusivity ratio can exceed the quantisation range
// (rho ~ 1/T makes steam's diffusivity rise ~36x by 3450 K) and
// saturates at the top level; the correction then clamps at 2.5x,
// which keeps the sign and order right. See "Temperature-dependent
// k / rho / cp" and "Latent heat" below; EFFICIENCY.md §2.1 stays
// valid.
struct CachedThermal
{
	float diffusivity;      // m^2/s
	float volHeatCapacity;  // J/m^3/K
};

inline const CachedThermal *CachedPropsTable()
{
	static const std::array<CachedThermal, PT_NUM> table = [] {
		std::array<CachedThermal, PT_NUM> t{};
		auto &elements = GetElements();
		for (int type = 0; type < PT_NUM; ++type)
		{
			const ThermalProps *props = PropsForType(type);
			ThermalProps fallback;
			if (!props)
			{
				fallback = FallbackProps(elements[type].HeatConduct);
				props = &fallback;
			}
			t[type] = CachedThermal{ ThermalDiffusivity(*props), VolumetricHeatCapacity(*props) };
		}
		return t;
	}();
	return table.data();
}

inline const CachedThermal &CachedProps(int type)
{
	return CachedPropsTable()[type];
}

inline float PairExchangeFraction(int t1, int t2)
{
	static const std::array<std::array<float, PT_NUM>, PT_NUM> table = [] {
		std::array<std::array<float, PT_NUM>, PT_NUM> t{};
		const CachedThermal *cached = CachedPropsTable();
		for (int a = 0; a < PT_NUM; ++a)
		{
			for (int b = 0; b < PT_NUM; ++b)
			{
				// Same expression as Simulation::TransitionPhase used to
				// evaluate per pair per frame; see the note above.
				float aPair = 2.0f * cached[a].diffusivity * cached[b].diffusivity / (cached[a].diffusivity + cached[b].diffusivity);
				t[a][b] = ExchangeFraction(aPair);
			}
		}
		return t;
	}();
	return table[t1][t2];
}

// ---------------------------------------------------------------------------
// Temperature-dependent k / rho / cp (v0.3; rho(T) and two-anchor
// cp/k added in v0.6)
// ---------------------------------------------------------------------------
// Real conductivity and specific heat vary with temperature; the
// room-temperature table above is only the 300 K anchor. The
// temperature dependence is a LINEAR approximation in T around 300 K:
//     cp(T) = cp300 * clamp(1 + a_cp * (T - 300), 0.5, 2.0)
//     k(T)  = k300  * clamp(1 + a_k  * (T - 300), 0.3, 4.0)
// with a two-anchor linear interpolation (TempAnchorsForType) for
// the best-documented materials — see below. Density varies with
// temperature too since v0.6 (RhoAtTemp): thermal expansion for
// condensed matter, rho ~ 1/T for gases. (v0.3 kept rho constant on
// the grounds that solid/liquid expansion ~1e-4/K is not resolved
// at game scale; that was true for the equilibrium weighting, but
// it also left every gas particle at its 300 K density and every
// new element on the iron-like fallback — both fixed in v0.6.)
//
// Slopes a_cp / a_k (relative change per K), from standard-table
// trends (NIST / CRC Handbook), rounded to 1-2 significant figures:
//   Iron cp 449 J/kg/K at 300 K -> ~700 at 1000 K (a_cp = +0.0008/K;
//     the real curve peaks near the Curie point ~1043 K and then
//     falls; the linear fit is a coarse average over 300-1000 K).
//   Iron k 80 W/m/K at 300 K -> ~55 at 1000 K (a_k = -0.0004/K).
//   Water cp ~4186, almost flat 300-373 K (a_cp = +0.0002/K); water
//     k 0.61 -> 0.68 over 300-373 K (a_k = +0.0015/K).
//   Air k 0.026 at 300 K -> 0.068 at 1000 K, roughly T^0.8
//     (a_k = +0.0023/K); air cp 1005 -> 1150 over the same range
//     (a_cp = +0.0002/K).
//   Ice k falls with T (2.2 at 273 K, ~2.4 at 250 K; a_k = -0.003/K);
//     ice cp rises slowly (a_cp = +0.001/K).
//   Stone/glass/sand cp rises ~0.0006-0.0008/K; stone k falls
//     slightly with T (a_k = -0.0005/K). Wood cp rises ~0.001/K
//     before charring. These are trend fits, not lab values for a
//     specific sample — good enough to get the sign and order of the
//     temperature effect right.
//
// Density (v0.6 — v0.3 kept rho constant; see RhoAtTemp below):
//   Condensed matter expands with temperature, so rho falls:
//     rho(T) = rho300 / (1 + beta * (T - 300)),
//   with beta the VOLUMETRIC expansion coefficient (~3x the linear
//   coefficient for isotropic solids). Orders of magnitude (CRC /
//   engineering tables): metals beta ~2-9e-5/K (linear 0.7-3e-5/K),
//   stone/glass ~2.5e-5/K, water ~3e-4/K (2.1e-4/K at 20 C, rising
//   toward boiling), oil/ethanol ~7e-4-1.1e-3/K, ice 1.5e-4/K.
//   Gases do NOT use beta: at (approximately) constant pressure a
//   gas obeys rho(T) = rho300 * 300 / T (ideal gas, Charles's law),
//   so a gas particle at 900 K is a third as dense as at 300 K.
//   isGas selects that branch; beta is ignored for gases.
//   The rho factor is clamped to [0.7, 1.3] for condensed matter
//   and [0.05, 3.0] for gases, so no temperature in the game range
//   can produce a zero or negative density (stability).
//
// Two-anchor interpolation (v0.6): for the materials with the best
// reference data, cp(T) and k(T) are NOT the slope fit above but a
// linear interpolation between two anchor points taken from
// standard tables (TempAnchorsForType), flat outside the anchor
// range, then clamped to the same [0.5x, 2x] (cp) / [0.3x, 4x] (k)
// bands as the slope fit. Anchors (value @ T1 -> value @ T2):
//   Air:    cp 1005 @300 -> 1151 @1000;  k 0.026 @300 -> 0.068 @1000
//     (air is not a particle type, so it has no anchor entry in
//     code — its slope fit reproduces these anchors: k(1000 K) =
//     0.026*(1+0.0023*700) = 0.068, cp(1000 K) = 1146 ~= 1151)
//   Water:  cp 4186 @300 -> 4210 @373;   k 0.60 @300 -> 0.68 @373
//   Steam:  cp 2000 @373 -> 2300 @1000;  k 0.025 @373 -> 0.09 @1000
//   Iron:   cp 449 @300 -> 700 @1000;    k 80 @300 -> 55 @1000
//   Stone:  cp 790 @300 -> 1050 @1000;   k 2.5 @300 -> 1.8 @1000
//   Glass:  cp 840 @300 -> 1250 @1000;   k 1.0 @300 -> 1.5 @1000
//   Copper: cp 385 @300 -> 450 @1000;    k 401 @300 -> 350 @1000
//   Silver: cp 235 @300 -> 280 @1000;    k 429 @300 -> 380 @1000
//   Alum.:  cp 900 @300 -> 1100 @1000;   k 237 @300 -> 240 @1000
//   Nickel: cp 440 @300 -> 620 @1000;    k 90 @300 -> 70 @1000
//   Titan.: cp 520 @300 -> 700 @1000;    k 22 @300 -> 20 @1000
//   Lead:   cp 129 @300 -> 140 @600;     k 35 @300 -> 30 @600
// Sources: NIST / CRC Handbook / Incropera & DeWitt, rounded to
// 2-3 significant figures; the anchor values at T1 = 300 K match
// the 300 K table above by construction, so the 300 K bucket is
// identical under either model. Every other material keeps the
// slope fit (its TempAnchorsForType entry is null).
//
// Bucketing (why the EFFICIENCY.md §2.1 caches survive): temperatures
// are quantised to 300 K buckets (bucket = clamp(int(T/300), 0, 11),
// covering 0-3600 K; hotter particles use the top bucket, i.e. the
// 3450 K values, rather than extrapolating). A particle's bucket
// changes only every 300 K, so the per-type cache below is built ONCE
// for all (type, bucket) pairs — 512 * 12 entries — and a lookup is
// one array index, exactly like CachedProps(). Nothing is recomputed
// per degree and nothing is invalidated as temperatures drift. The
// pair fraction itself keeps the 300 K table (PairExchangeFraction)
// and is corrected by PairTempCorrection(), a quantised table lookup
// (no sqrt/divide in the hot path); see below.

constexpr float kTempBucketK = 300.0f;
constexpr int kNumTempBuckets = 12; // buckets 0..11 cover 0..3600 K

inline int TempBucket(float tempK)
{
	int b = int(tempK / kTempBucketK);
	if (b < 0)
		b = 0;
	if (b >= kNumTempBuckets)
		b = kNumTempBuckets - 1;
	return b;
}

struct TempCoeffs
{
	float cpRelPerK; // relative cp change per K, around 300 K
	float kRelPerK;  // relative k change per K, around 300 K
	float betaVolPerK; // (v0.6) volumetric thermal-expansion coefficient, 1/K; ignored for gases
	bool isGas;      // (v0.6) gas: rho(T) = rho300 * 300/T instead of the beta law
};

inline TempCoeffs TempCoeffsForType(int type)
{
	switch (type)
	{
	// Gases: cp/k slopes from standard-table trends; isGas selects
	// the rho ~ 1/T branch in RhoAtTemp (beta unused, 0).
	case PT_O2:  return { 0.0002f, 0.0023f, 0.0f, true };
	case PT_H2:  return { 0.0001f, 0.0030f, 0.0f, true };
	case PT_CO2: return { 0.0005f, 0.0015f, 0.0f, true };
	case PT_NBLE: return { 0.0001f, 0.0020f, 0.0f, true };
	case PT_GAS: return { 0.0008f, 0.0020f, 0.0f, true };
	case PT_CHLO: return { 0.0004f, 0.0015f, 0.0f, true };
	case PT_AMMO: return { 0.0005f, 0.0020f, 0.0f, true };
	case PT_SO2: return { 0.0004f, 0.0015f, 0.0f, true };
	case PT_ETHN: return { 0.0008f, 0.0020f, 0.0f, true };
	case PT_WTRV: return { 0.0004f, 0.0030f, 0.0f, true }; // steam k 0.025 at 373 K -> ~0.09 at 1000 K
	// Liquids / condensed matter: beta is the volumetric expansion
	// coefficient (see the section note above).
	case PT_WATR:
	case PT_DSTW: return { 0.0002f, 0.0015f, 0.0003f, false };
	case PT_SLTW: return { 0.0002f, 0.0015f, 0.0003f, false };
	case PT_BRIN: return { 0.0002f, 0.0015f, 0.0003f, false };
	case PT_ICEI:
	case PT_SNOW: return { 0.0010f, -0.0030f, 0.00015f, false };
	case PT_STNE: return { 0.0006f, -0.0005f, 0.000025f, false };
	case PT_SAND: return { 0.0006f, 0.0f, 0.000025f, false };
	case PT_GLAS: return { 0.0008f, 0.0005f, 0.000027f, false };
	case PT_MGLS: return { 0.0008f, 0.0005f, 0.0001f, false };
	case PT_IRON: return { 0.0008f, -0.0004f, 0.00005f, false };
	case PT_METL: return { 0.0007f, -0.0003f, 0.00005f, false };
	case PT_BMTL: return { 0.0007f, -0.0002f, 0.00006f, false };
	case PT_MIRON: return { 0.0002f, -0.0001f, 0.0001f, false };
	case PT_WOOD: return { 0.0010f, 0.0010f, 0.0001f, false };
	case PT_OIL:  return { 0.0008f, 0.0005f, 0.0007f, false };
	case PT_LAVA: return { 0.0003f, 0.0f, 0.0001f, false };
	case PT_RUST: return { 0.0006f, -0.0002f, 0.00003f, false };
	case PT_ASH:  return { 0.0010f, 0.0010f, 0.0001f, false };
	case PT_SOOT: return { 0.0010f, 0.0010f, 0.0001f, false };
	case PT_LIME: return { 0.0006f, -0.0003f, 0.000025f, false };
	case PT_CAO:  return { 0.0006f, -0.0002f, 0.00003f, false };
	case PT_CNCR: return { 0.0008f, 0.0f, 0.00003f, false };
	case PT_SULF: return { 0.0008f, 0.0005f, 0.0002f, false };
	case PT_HPOX: return { 0.0002f, 0.0010f, 0.0003f, false };
	case PT_SODA: return { 0.0008f, 0.0005f, 0.0001f, false };
	case PT_ZINC: return { 0.0004f, -0.0002f, 0.00009f, false };
	case PT_ETOH: return { 0.0008f, 0.0005f, 0.0011f, false };
	case PT_GLYC: return { 0.0008f, 0.0005f, 0.0005f, false };
	case PT_GYPS: return { 0.0008f, 0.0005f, 0.000075f, false };
	case PT_TITN: return { 0.0005f, -0.0001f, 0.000026f, false };
	case PT_LEAD: return { 0.0003f, -0.0002f, 0.000087f, false };
	case PT_BRAS: return { 0.0007f, -0.0002f, 0.00006f, false };
	case PT_MAGN: return { 0.0005f, -0.0001f, 0.00008f, false };
	case PT_PHOS: return { 0.0008f, 0.0005f, 0.0003f, false };
	case PT_COPR: return { 0.0003f, -0.0002f, 0.00005f, false };
	case PT_NICK: return { 0.0005f, -0.0003f, 0.00004f, false };
	case PT_CHRM: return { 0.0004f, -0.0002f, 0.00002f, false };
	case PT_SILV: return { 0.0003f, -0.0002f, 0.00006f, false };
	case PT_CALC: return { 0.0006f, -0.0003f, 0.000025f, false };
	case PT_ALUM: return { 0.0004f, 0.0f, 0.00007f, false };
	case PT_SODM: return { 0.0005f, -0.0001f, 0.0002f, false };
	default: return { 0.0008f, -0.0002f, 0.00005f, false }; // iron-like fallback
	}
}

inline float CpAtTemp(float cp300, const TempCoeffs &c, float tempK)
{
	float f = 1.0f + c.cpRelPerK * (tempK - 300.0f);
	if (f < 0.5f)
		f = 0.5f;
	if (f > 2.0f)
		f = 2.0f;
	return cp300 * f;
}

inline float KAtTemp(float k300, const TempCoeffs &c, float tempK)
{
	float f = 1.0f + c.kRelPerK * (tempK - 300.0f);
	if (f < 0.3f)
		f = 0.3f;
	if (f > 4.0f)
		f = 4.0f;
	return k300 * f;
}

// Density at temperature (v0.6). Gases follow the ideal-gas law at
// (approximately) constant pressure, rho ~ 1/T; condensed matter
// follows volumetric thermal expansion, rho = rho300/(1+beta*dT).
// Both branches are clamped so the density stays positive and
// finite over the whole game temperature range (0-9999 K): gases
// to [0.05x, 3x] rho300 (a gas at 100 K is 3x as dense as at 300 K,
// at 6000 K 0.05x), condensed matter to [0.7x, 1.3x] (beta*dT at
// 3500 K is at most ~0.35 for ethanol, ~0.16 for iron). The clamp
// also bounds the diffusivity a = k/(rho*cp): without it a very hot
// gas's diffusivity would grow without bound as rho -> 0.
inline float RhoAtTemp(float rho300, const TempCoeffs &c, float tempK)
{
	if (c.isGas)
	{
		float t = tempK;
		if (t < 100.0f)
			t = 100.0f;
		float f = 300.0f / t;
		if (f < 0.05f)
			f = 0.05f;
		if (f > 3.0f)
			f = 3.0f;
		return rho300 * f;
	}
	float f = 1.0f / (1.0f + c.betaVolPerK * (tempK - 300.0f));
	if (f < 0.7f)
		f = 0.7f;
	if (f > 1.3f)
		f = 1.3f;
	return rho300 * f;
}

// Two-anchor interpolation for cp(T) / k(T) (v0.6): linear between
// (T1, value1) and (T2, value2), flat outside the anchor range.
// Anchor values are in the section note above; the T1 = 300 K
// values match the 300 K table by construction.
struct TempAnchors
{
	float cpT1, cp1, cpT2, cp2;
	float kT1, k1, kT2, k2;
};

inline const TempAnchors *TempAnchorsForType(int type)
{
	static constexpr TempAnchors water{ 300.0f, 4186.0f, 373.0f, 4210.0f, 300.0f, 0.60f, 373.0f, 0.68f };
	static constexpr TempAnchors steam{ 373.0f, 2000.0f, 1000.0f, 2300.0f, 373.0f, 0.025f, 1000.0f, 0.09f };
	static constexpr TempAnchors iron{ 300.0f, 449.0f, 1000.0f, 700.0f, 300.0f, 80.0f, 1000.0f, 55.0f };
	static constexpr TempAnchors stone{ 300.0f, 790.0f, 1000.0f, 1050.0f, 300.0f, 2.5f, 1000.0f, 1.8f };
	static constexpr TempAnchors glass{ 300.0f, 840.0f, 1000.0f, 1250.0f, 300.0f, 1.0f, 1000.0f, 1.5f };
	static constexpr TempAnchors copper{ 300.0f, 385.0f, 1000.0f, 450.0f, 300.0f, 401.0f, 1000.0f, 350.0f };
	static constexpr TempAnchors silver{ 300.0f, 235.0f, 1000.0f, 280.0f, 300.0f, 429.0f, 1000.0f, 380.0f };
	static constexpr TempAnchors aluminium{ 300.0f, 900.0f, 1000.0f, 1100.0f, 300.0f, 237.0f, 1000.0f, 240.0f };
	static constexpr TempAnchors nickel{ 300.0f, 440.0f, 1000.0f, 620.0f, 300.0f, 90.0f, 1000.0f, 70.0f };
	static constexpr TempAnchors titanium{ 300.0f, 520.0f, 1000.0f, 700.0f, 300.0f, 22.0f, 1000.0f, 20.0f };
	static constexpr TempAnchors lead{ 300.0f, 129.0f, 600.0f, 140.0f, 300.0f, 35.0f, 600.0f, 30.0f };
	switch (type)
	{
	case PT_WATR:
	case PT_DSTW:
	case PT_SLTW: return &water;
	case PT_WTRV: return &steam;
	case PT_STNE: return &stone;
	case PT_GLAS: return &glass;
	case PT_IRON: return &iron;
	case PT_COPR: return &copper;
	case PT_SILV: return &silver;
	case PT_ALUM: return &aluminium;
	case PT_NICK: return &nickel;
	case PT_TITN: return &titanium;
	case PT_LEAD: return &lead;
	default: return nullptr;
	}
}

inline float LerpAnchor(float t1, float v1, float t2, float v2, float tempK)
{
	if (tempK <= t1)
		return v1;
	if (tempK >= t2)
		return v2;
	return v1 + (v2 - v1) * (tempK - t1) / (t2 - t1);
}

// Anchor-aware cp/k: use the two-anchor interpolation when the type
// has anchors, else the v0.3 slope fit. The anchor result is clamped
// to the same bands as the slope fit ([0.5x, 2x] for cp, [0.3x, 4x]
// for k, relative to the 300 K value), so a hot iron particle's cp
// can never exceed 2x its room-temperature value by either path.
inline float CpAtTempFor(int type, float cp300, float tempK)
{
	if (const TempAnchors *a = TempAnchorsForType(type))
	{
		float cp = LerpAnchor(a->cpT1, a->cp1, a->cpT2, a->cp2, tempK);
		if (cp < 0.5f * cp300)
			cp = 0.5f * cp300;
		if (cp > 2.0f * cp300)
			cp = 2.0f * cp300;
		return cp;
	}
	return CpAtTemp(cp300, TempCoeffsForType(type), tempK);
}

inline float KAtTempFor(int type, float k300, float tempK)
{
	if (const TempAnchors *a = TempAnchorsForType(type))
	{
		float k = LerpAnchor(a->kT1, a->k1, a->kT2, a->k2, tempK);
		if (k < 0.3f * k300)
			k = 0.3f * k300;
		if (k > 4.0f * k300)
			k = 4.0f * k300;
		return k;
	}
	return KAtTemp(k300, TempCoeffsForType(type), tempK);
}

// Per-type thermal data at a temperature: same struct as CachedProps(),
// but evaluated at the midpoint of the particle's 300 K bucket.
// One array index per particle; values are built once for all
// (type, bucket) pairs (512 * 12 * 8 B = 48 KiB).
inline const CachedThermal &CachedPropsAtTemp(int type, float tempK)
{
	static const std::array<std::array<CachedThermal, kNumTempBuckets>, PT_NUM> table = [] {
		std::array<std::array<CachedThermal, kNumTempBuckets>, PT_NUM> t{};
		auto &elements = GetElements();
		for (int ty = 0; ty < PT_NUM; ++ty)
		{
			const ThermalProps *props = PropsForType(ty);
			ThermalProps fallback;
			if (!props)
			{
				fallback = FallbackProps(elements[ty].HeatConduct);
				props = &fallback;
			}
			TempCoeffs coeffs = TempCoeffsForType(ty);
			for (int b = 0; b < kNumTempBuckets; ++b)
			{
				float midT = b * kTempBucketK + 0.5f * kTempBucketK;
				float cp = CpAtTempFor(ty, props->specificHeat, midT);
				float k = KAtTempFor(ty, props->conductivity, midT);
				float rho = RhoAtTemp(props->density, coeffs, midT);
				t[ty][b] = CachedThermal{ k / (rho * cp), rho * cp };
			}
		}
		return t;
	}();
	return table[type][TempBucket(tempK)];
}

// Exact temperature-aware pair exchange fraction, computed on the fly
// from the bucketed diffusivities (one sqrt + one division per pair).
// This is the reference the quantised PairTempCorrection() below is
// checked against in the /tmp unit test; it is NOT used in the hot
// path, so the conduction loop stays table-driven.
inline float PairExchangeFractionT(int t1, int t2, float temp1, float temp2)
{
	float a1 = CachedPropsAtTemp(t1, temp1).diffusivity;
	float a2 = CachedPropsAtTemp(t2, temp2).diffusivity;
	if (!(a1 > 0.0f) || !(a2 > 0.0f))
		return 0.0f;
	float aPair = 2.0f * a1 * a2 / (a1 + a2);
	return ExchangeFraction(aPair);
}

// Quantised correction factor for the 300 K pair table:
//     frac(T1, T2) ~= PairExchangeFraction(t1, t2) * PairTempCorrection(...)
// Derivation: frac scales as sqrt(aPair), and
//     aPair(T1,T2) / aPair(300,300) = rho1*rho2 / (rho1*w + rho2*(1-w)),
// where rho_i = a_i(T_i)/a_i(300) is the per-type diffusivity ratio
// and w = a1(300)/(a1(300)+a2(300)) is the diffusivity mix of the
// pair. rho is quantised to 12 log-spaced levels spanning 0.10-3.20
// (iron's diffusivity falls ~7x from 300 K to 3500 K as cp doubles
// and k drops to its 0.3x clamp, while water's rises ~2.5x — the
// range must cover both ends or the correction saturates) and w to
// 13 levels, so the correction is a 12x12x13 table lookup — no
// sqrt/divide in the hot path. The w levels are log-spaced toward
// the ends ({0, .02, .05, .1, .2, .35, .5, ...}) rather than linear:
// the harmonic mean flips which material dominates it when
// w*rho1 ~= (1-w)*rho2, so a linear w grid (e.g. steps of 0.25)
// misplaces that flip by far — a water(1200 K)/stone(2400 K) pair
// was off by 66% with 5 linear levels, and is within ~6% with the
// log-spaced grid. See the /tmp unit test for the measured errors.
// Error vs the exact PairExchangeFractionT, measured in the /tmp
// unit test over 8 table types x 4 temperatures: worst 10.5%,
// 9.2% same-bucket. The sign and order are always right, and the
// factor is clamped to [0.4, 2.5]. Verified against
// the exact evaluation over all type pairs and buckets in the /tmp
// unit test.
//
// NOTE: this returns the UNCLAMPED ratio. ExchangeFraction() clamps
// the pair fraction itself to kExchangeBase (0.25), so callers must
// cap the product — PairExchangeFraction(t1,t2) * correction — at
// kExchangeBase as well, or a high-diffusivity pair (steam-steam,
// iron-iron) whose base fraction already sits at the clamp would get
// a corrected fraction above it. Simulation::TransitionPhase does
// this with one comparison; the cap is kept out of this function so
// the hot path needs no division (0.25 / base) per pair.
inline float PairTempCorrection(int t1, int t2, float temp1, float temp2)
{
	// Representative rho values for the 12 quantisation levels.
	static constexpr float rhoLevels[12] = { 0.10f, 0.14f, 0.20f, 0.28f, 0.40f, 0.55f, 0.75f, 1.00f, 1.35f, 1.80f, 2.40f, 3.20f };
	// Diffusivity-mix levels: log-spaced toward the ends, see above.
	static constexpr float wLevels[13] = { 0.0f, 0.02f, 0.05f, 0.10f, 0.20f, 0.35f, 0.50f, 0.65f, 0.80f, 0.90f, 0.95f, 0.98f, 1.0f };
	// Correction table: sqrt(rho1*rho2 / (rho1*w + rho2*(1-w))).
	static const std::array<std::array<std::array<float, 13>, 12>, 12> corrTable = [] {
		std::array<std::array<std::array<float, 13>, 12>, 12> t{};
		for (int i = 0; i < 12; ++i)
			for (int j = 0; j < 12; ++j)
				for (int w = 0; w < 13; ++w)
				{
					float r1 = rhoLevels[i], r2 = rhoLevels[j], wv = wLevels[w];
					float ratio = r1 * r2 / (r1 * wv + r2 * (1.0f - wv));
					float f = std::sqrt(ratio);
					if (f < 0.4f)
						f = 0.4f;
					if (f > 2.5f)
						f = 2.5f;
					t[i][j][w] = f;
				}
		return t;
	}();
	// Per-(type, bucket) rho level, built once from the bucketed table.
	static const std::array<std::array<unsigned char, kNumTempBuckets>, PT_NUM> rhoLevelTable = [] {
		std::array<std::array<unsigned char, kNumTempBuckets>, PT_NUM> t{};
		const CachedThermal *base = CachedPropsTable();
		for (int ty = 0; ty < PT_NUM; ++ty)
		{
			for (int b = 0; b < kNumTempBuckets; ++b)
			{
				float midT = b * kTempBucketK + 0.5f * kTempBucketK;
				float rho = CachedPropsAtTemp(ty, midT).diffusivity / base[ty].diffusivity;
				// Nearest level in log space.
				int best = 0;
				float bestDist = 1e30f;
				for (int l = 0; l < 12; ++l)
				{
					float d = std::abs(std::log(rho) - std::log(rhoLevels[l]));
					if (d < bestDist)
					{
						bestDist = d;
						best = l;
					}
				}
				t[ty][b] = (unsigned char)best;
			}
		}
		return t;
	}();
	// Per-(type, type) diffusivity-mix level, built once (512^2 bytes).
	static const std::array<std::array<unsigned char, PT_NUM>, PT_NUM> mixLevelTable = [] {
		std::array<std::array<unsigned char, PT_NUM>, PT_NUM> t{};
		const CachedThermal *base = CachedPropsTable();
		for (int a = 0; a < PT_NUM; ++a)
		{
			for (int b = 0; b < PT_NUM; ++b)
			{
				float w = 0.5f;
				float sum = base[a].diffusivity + base[b].diffusivity;
				if (sum > 0.0f)
					w = base[a].diffusivity / sum;
				// Nearest of the 13 log-spaced w levels.
				int best = 0;
				float bestDist = 1e30f;
				for (int l = 0; l < 13; ++l)
				{
					float d = std::abs(w - wLevels[l]);
					if (d < bestDist)
					{
						bestDist = d;
						best = l;
					}
				}
				t[a][b] = (unsigned char)best;
			}
		}
		return t;
	}();
	int l1 = rhoLevelTable[t1][TempBucket(temp1)];
	int l2 = rhoLevelTable[t2][TempBucket(temp2)];
	int wl = mixLevelTable[t1][t2];
	return corrTable[l1][l2][wl];
}

// ---------------------------------------------------------------------------
// Latent heat on phase change (v0.3)
// ---------------------------------------------------------------------------
// Melting / boiling absorbs latent heat; freezing / condensing releases
// it. Real values (kJ/kg, rounded; NIST / CRC Handbook):
//   Water: fusion 334, vaporisation 2257 at 100 C (2260 used).
//   Iron: fusion 247 (13.8 kJ/mol), vaporisation ~6260 (349.6 kJ/mol).
//   Basalt/lava solidification ~400 (commonly cited 400 kJ/kg).
// The game has no per-particle energy accounting, so latent heat is
// applied two ways, both cheap:
//   (a) APPARENT HEAT CAPACITY (live in TransitionPhase): while a
//       particle is within +/-25 K of its melt/boil point, its
//       volumetric heat capacity is multiplied by
//       1 + L / (cp * 50 K) — the energy needed to cross the 50 K
//       band plus the latent heat, spread over the band. Water
//       boiling: 1 + 2.26e6/(4186*50) ~= 11.8x; water freezing:
//       1 + 334e3/(4186*50) ~= 2.6x; iron melting:
//       1 + 247e3/(449*50) ~= 12.0x. The multiplier is a table
//       lookup plus two comparisons per particle (LatentHeatMultiplier),
//       so the conduction loop stays fast.
//   (b) ISOTHERMAL CLAMP (helper + one-line hook, see
//       AbsorbLatentHeat): when a phase change actually happens, the
//       particle's temperature is pulled back to the transition
//       temperature — the excess heat that crossed the threshold in
//       that frame is treated as spent on (or released by) latent
//       heat, which is the correct zeroth-order model of a phase
//       change at constant temperature. Only pairs with a tabulated
//       latent heat are clamped; every other transition is untouched.
//
// Full per-particle latent-heat bookkeeping (a "melt progress"
// variable per particle) is NOT implemented: it would need a new
// per-particle field and a change to every transition site. The two
// mechanisms above capture the main observable effect — material
// lingers at its transition temperature while it melts/boils —
// without new state.

// Latent heat (J/kg) absorbed when `fromType` turns into `toType`.
// Positive = endothermic (melting, boiling); the same value is
// released when the change runs the other way. 0 = no tabulated
// latent heat for this pair (transition is not a thermal phase change,
// or no reliable value — e.g. oil "boiling" is decomposition).
inline float LatentHeatFor(int fromType, int toType)
{
	// Water <-> steam (vaporisation / condensation).
	if ((fromType == PT_WATR || fromType == PT_DSTW || fromType == PT_SLTW) && toType == PT_WTRV)
		return 2260000.0f;
	if (fromType == PT_WTRV && (toType == PT_WATR || toType == PT_DSTW))
		return 2260000.0f;
	// Water <-> ice (fusion / freezing). SLTW freezes to ICEI as well.
	if ((fromType == PT_WATR || fromType == PT_DSTW || fromType == PT_SLTW) && (toType == PT_ICEI || toType == PT_SNOW))
		return 334000.0f;
	if ((fromType == PT_ICEI || fromType == PT_SNOW) && (toType == PT_WATR || toType == PT_DSTW))
		return 334000.0f;
	// Iron <-> molten iron (fusion / solidification).
	if (fromType == PT_IRON && toType == PT_MIRON)
		return 247000.0f;
	if (fromType == PT_MIRON && toType == PT_IRON)
		return 247000.0f;
	// Lava <-> stone (solidification / melting).
	if (fromType == PT_LAVA && toType == PT_STNE)
		return 400000.0f;
	if (fromType == PT_STNE && toType == PT_LAVA)
		return 400000.0f;
	return 0.0f;
}

// Latent heat of fusion (melting) for one material, J/kg. 0 = none.
inline float LatentHeatFusion(int type)
{
	switch (type)
	{
	case PT_WATR:
	case PT_DSTW:
	case PT_SLTW:
	case PT_ICEI:
	case PT_SNOW: return 334000.0f;
	case PT_IRON:
	case PT_MIRON: return 247000.0f;
	case PT_LAVA:
	case PT_STNE: return 400000.0f;
	default: return 0.0f;
	}
}

// Latent heat of vaporisation (boiling) for one material, J/kg. 0 = none.
inline float LatentHeatVaporisation(int type)
{
	switch (type)
	{
	case PT_WATR:
	case PT_DSTW:
	case PT_SLTW:
	case PT_WTRV: return 2260000.0f;
	case PT_IRON:
	case PT_MIRON: return 6260000.0f;
	default: return 0.0f;
	}
}

struct LatentHeatEntry
{
	float meltK;       // melting point, K (-1 if none)
	float boilK;       // boiling point, K (-1 if none)
	float latentFusion; // J/kg, 0 if none
	float latentVap;    // J/kg, 0 if none
	float cpRef;        // specific heat at 300 K, J/kg/K
};

inline const LatentHeatEntry &LatentHeatEntryFor(int type)
{
	static const std::array<LatentHeatEntry, PT_NUM> table = [] {
		std::array<LatentHeatEntry, PT_NUM> t{};
		for (int ty = 0; ty < PT_NUM; ++ty)
		{
			const ThermalProps *props = PropsForType(ty);
			if (!props)
			{
				t[ty] = LatentHeatEntry{ -1.0f, -1.0f, 0.0f, 0.0f, 0.0f };
				continue;
			}
			float meltK = (props->meltC == kNoTransitionC) ? -1.0f : props->meltC + 273.15f;
			float boilK = (props->boilC == kNoTransitionC) ? -1.0f : props->boilC + 273.15f;
			// v0.4: the apparent-heat-capacity band (LatentHeatMultiplier,
			// +/-25 K around meltK/boilK) must centre on the temperature
			// where the game transition actually fires, or the mechanism
			// never engages for that material. The table keeps the REAL
			// values (granite solidus ~1200 C, basalt mid-range 800 C),
			// but the game fires STNE->LAVA at 1273 K (v0.5; was 983 K)
			// and LAVA->STNE at 973 K, so a band centred on the table
			// value would be dead code: stone is gone by 1273 K and
			// lava by 973 K, and stone melting / lava solidifying
			// would get no latent-heat slowdown at all. Centring on
			// the game thresholds makes the designed linger-at-the-
			// transition effect actually happen (lava cooling through
			// 948-998 K now exchanges ~7.7x slower, stone heating
			// through 1248-1298 K ~11x slower); the lava-pool test
			// must still solidify, just with a linger at the solidus.
			// Water/iron keep the table values: their game thresholds
			// (373.0 / 1811.0 K) are within 0.15 K of the table's
			// 373.15 / 1811.15 K, far inside the +/-25 K band.
			if (ty == PT_STNE)
				meltK = 1273.0f;
			if (ty == PT_LAVA)
				meltK = 973.0f;
			t[ty] = LatentHeatEntry{ meltK, boilK, LatentHeatFusion(ty), LatentHeatVaporisation(ty), props->specificHeat };
		}
		return t;
	}();
	return table[type];
}

// Apparent-heat-capacity multiplier for a particle of `type` at
// `tempK`: >= 1, up to 15. 1.0 almost everywhere; large only within
// +/-25 K of the material's melt or boil point. Multiply the
// particle's volumetric heat capacity by this in the conduction loop.
inline float LatentHeatMultiplier(int type, float tempK)
{
	const LatentHeatEntry &e = LatentHeatEntryFor(type);
	if (!(e.cpRef > 0.0f))
		return 1.0f;
	constexpr float kBandK = 25.0f; // half-width of the transition band
	float mult = 1.0f;
	if (e.meltK > 0.0f && e.latentFusion > 0.0f)
	{
		float d = tempK - e.meltK;
		if (d < kBandK && d > -kBandK)
			mult = 1.0f + e.latentFusion / (e.cpRef * 2.0f * kBandK);
	}
	if (e.boilK > 0.0f && e.latentVap > 0.0f)
	{
		float d = tempK - e.boilK;
		if (d < kBandK && d > -kBandK)
		{
			float m = 1.0f + e.latentVap / (e.cpRef * 2.0f * kBandK);
			if (m > mult)
				mult = m;
		}
	}
	if (mult > 15.0f)
		mult = 15.0f;
	return mult;
}

// Transition temperature (K) for a latent-heat pair, or -1 if the pair
// has no tabulated latent heat.
//
// v0.4: these are the GAME transition temperatures — the temperatures at
// which the transitions actually fire — NOT the textbook values. That
// distinction matters because the clamp pins the new phase at this
// temperature, and pinning it anywhere else breaks the transition:
//
//   * Water/steam 373.0 K: WATR/DSTW boil at HighTemperature 373.0 K
//     and WTRV condenses at LowTemperature 373.0 K (WTRV.cpp, v0.4).
//     The v0.3 value 373.15 K put the clamp target 0.15 K ABOVE the
//     boil point, so a condensed particle was reheated past the point
//     at which it re-boils: it flickered WTRV<->DSTW and pumped +0.5
//     pressure into its cell on every re-boil (Simulation.cpp adds
//     +0.5 pv whenever a particle becomes a gas). At 373.0 K the
//     boundary is a clean fixed point: the low-temperature check is
//     strict (ctempl < 373.0) while boiling is >= 373.0, so steam at
//     exactly 373.0 K is stable and any cooling at all drops freshly
//     condensed water below the boil point. The true value is 373.15
//     K; the 0.15 K shortfall is inherited from WATR/DSTW's existing
//     373.0 K boil points (their files are outside this worker's
//     scope) and is far below the +/-25 K latent-heat band.
//   * MIRON->IRON 1687.0 K, IRON->MIRON 1811.0 K: the two directions
//     fire at DIFFERENT temperatures, and the clamp must use each
//     direction's own firing point. v0.5: MIRON solidifies at its
//     LowTemperature 1811 K (MIRON.cpp), the same value IRON melts
//     at, so both directions pin at 1811 K on a clean shared
//     boundary (melt >= 1811 K, solidify < 1811 K, strict), with
//     no hysteresis and no oscillation. The v0.3 code returned
//     1811.15 K for every MIRON pair, so a MIRON particle
//     solidifying at ~1686 K was reheated to 1811 K and melted
//     straight back to LAVA(IRON) the next frame: direct
//     MIRON->IRON solidification could never stick. v0.4 kept a
//     124 K undercooling hysteresis (solidify 1687 K) to avoid
//     that bug; v0.5 removes it now that both sides agree.
//   * LAVA->STNE 973.0 K / STNE->LAVA 1273.0 K: the game thresholds
//     (Simulation.cpp hardcodes the 973 K lava solidus; STNE melts at
//     1273 K, STNE.cpp, v0.5). The v0.3 STNE->LAVA value 1473.15 K was
//     the table's real granite solidus, but stone can never reach it
//     in-game — it melts at 1273 K — so the clamp never engaged for
//     stone melting at all. The 300 K gap (solidify 973 < melt 1273)
//     is preserved, so there is no LAVA<->STNE oscillation.
//   * Ice/water 273.15 K: unchanged (the ICEI branch melts at
//     pt >= 273.15 K).
inline float TransitionTempK(int fromType, int toType)
{
	if (LatentHeatFor(fromType, toType) <= 0.0f)
		return -1.0f;
	if (toType == PT_WTRV || fromType == PT_WTRV)
		return 373.15f;
	if (toType == PT_ICEI || toType == PT_SNOW || fromType == PT_ICEI || fromType == PT_SNOW)
		return 273.15f;
	if (fromType == PT_IRON && toType == PT_MIRON)
		return 1811.0f;
	if (fromType == PT_MIRON && toType == PT_IRON)
		return 1811.0f;
	if (fromType == PT_LAVA && toType == PT_STNE)
		return 973.0f;
	if (fromType == PT_STNE && toType == PT_LAVA)
		return 1273.0f;
	return -1.0f;
}

// Temperature after a phase change, with the latent-heat clamp applied:
// an endothermic change (to WTRV / MIRON / LAVA) cannot leave the
// particle hotter than the transition temperature, and an exothermic
// change (to WATR / DSTW / ICEI / SNOW / IRON / STNE) cannot leave it
// colder — the difference is the latent heat absorbed or released.
// Returns tempK unchanged for pairs with no tabulated latent heat.
inline float ClampTempToTransition(int fromType, int toType, float tempK)
{
	float tTrans = TransitionTempK(fromType, toType);
	if (tTrans < 0.0f)
		return tempK;
	if (toType == PT_WTRV || toType == PT_MIRON || toType == PT_LAVA)
	{
		if (tempK > tTrans)
			return tTrans;
	}
	else
	{
		if (tempK < tTrans)
			return tTrans;
	}
	return tempK;
}

// Apply the latent-heat clamp to a particle's temperature in place
// after its type changed from `fromType` to `toType`. Returns true if
// the temperature was adjusted. Integration point: call once in
// Simulation::TransitionPhase right after part_change_type() succeeds
// in the temperature-transition block (NOT in the pressure-transition
// block — pressure changes are not thermal phase changes).
inline bool AbsorbLatentHeat(float &tempK, int fromType, int toType)
{
	float clamped = ClampTempToTransition(fromType, toType, tempK);
	if (clamped != tempK)
	{
		tempK = clamped;
		return true;
	}
	return false;
}

} // namespace RealisticThermal
