#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// COPR — copper metal (Cu).
//
// Real properties: copper density ~8.96 g/cm3, melting point
// 1084.62 C (1357.77 K), boiling point 2562 C (2835 K), specific
// heat ~0.385 J/g/K, thermal conductivity ~401 W/m/K — the second
// best of any pure metal after silver (CRC Handbook). Copper is
// below hydrogen in the reactivity series, so it does NOT dissolve
// in dilute hydrochloric acid — that non-reaction is deliberate
// here (no ACID -> H2 branch, unlike ZINC/MAGN/NICK). It does
// dissolve in hot concentrated sulfuric acid:
//     Cu + 2 H2SO4 -> CuSO4 + SO2 + 2 H2O
// (textbook reaction; the game ACID is concentrated H2SO4, so the
// 1/200 rate is slow on purpose; since v0.6 the product is the
// CUSO element itself, not the SALT proxy used before). It also reacts directly with
// chlorine gas:
//     Cu + Cl2 -> CuCl2
// and oxidises in hot air:
//     2 Cu + O2 -> 2 CuO
// (black copper(II) oxide; ASH is used as a pale-powder proxy
// since no CuO element exists — the same proxy convention as
// LEAD/MAGN/TITN). Copper sulfate and copper chloride have no
// Copper sulfate now has an element of its own (CUSO, v0.6),
// so the acid reaction produces CUSO; copper chloride still
// has none, so SALT is used as the soluble-salt proxy for it,
// as in the LEAD/MAGN acid reactions. Copper is
// also an excellent conductor, which is why HeatConduct here is
// 255 — the unsigned-char field maximum, clamped from the real
// 401 W/m/K — joint-highest in the game with SILV.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_COPR()
{
	Identifier = "DEFAULT_PT_COPR";
	Name = "COPR";
	Colour = 0xB87333_rgb;
	MenuVisible = 1;
	MenuSection = SC_SOLIDS;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.90f;
	Loss = 0.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 1;
	Hardness = 1;

	// Copper ~8960 kg/m3.
	Weight = 125;

	// Real 401 W/m/K, clamped to 255: HeatConduct is unsigned
	// char (max 255). Still the joint-highest in the game, with
	// SILV, above IRON/GOLD at 251.
	HeatConduct = 255;
	Description = "Copper metal. Excellent conductor; ignores dilute acid (below hydrogen in the reactivity series) but dissolves slowly in concentrated acid, reacts with chlorine, and oxidises in hot air.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1357.77f;
	HighTemperatureTransition = PT_LAVA; //@ COPR -> LAVA(COPR)

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				// Cu + 2 H2SO4 -> CuSO4 + SO2 + 2 H2O. Slow
				// (1/200): copper is below hydrogen in the
				// reactivity series and only concentrated acid
				// attacks it. The COPR particle becomes CUSO
				// (copper sulfate, added v0.6) and the ACID
				// particle becomes SO2; the real 1:2
				// stoichiometry is compressed to 1:1 per
				// particle and the water is not tracked.
				// Alloying (v0.16): molten tin dissolves into
				// hot solid copper -> bronze. Gate 1100 K is
				// below COPR melt 1357.77 K (reachable); TIN
				// neighbour is molten LAVA(TIN) at this heat.
				if (TYP(r)==PT_LAVA && parts[ID(r)].ctype==PT_TIN && parts[i].temp > 1100.15f && sim->rng.chance(1, 20))
				{
					//@ COPR + LAVA(TIN) -> 2xBRON (bronze alloying)
					sim->part_change_type(i,x,y,PT_BRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRON);
					return 0;
				}
				else if (TYP(r)==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ COPR + ACID -> CUSO + SO2 (CuSO4)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// Cu + Cl2 -> CuCl2. Both particles become
				// SALT (copper(II) chloride proxy).
				else if (TYP(r)==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ COPR + CHLO -> 2xSALT (CuCl2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Patina: copper in moist CO2 air grows basic
			// copper carbonate (azurite/malachite crust);
			// oxygen and moisture compressed into the CO2
			// parcel, which becomes WATR. Very slow.
			else if (TYP(r)==PT_CO2 && sim->rng.chance(1, 500))
			{
				//@ COPR + CO2 -> AZUR + WATR (patina growth)
				sim->part_change_type(i,x,y,PT_AZUR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
			// High-temperature oxidation in air:
				// 2 Cu + O2 -> 2 CuO. Both particles become
				// ASH as a powder proxy for the oxide.
				else if (TYP(r)==PT_O2 && parts[i].temp > 1200.15f && sim->rng.chance(1, 20))
				{
					//@ COPR + O2 -> 2xASH (CuO)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
