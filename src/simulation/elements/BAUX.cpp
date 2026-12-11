#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// BAUX — bauxite powder (hydrated alumina ore,
// AlO(OH)/Al2O3.xH2O with iron-oxide impurities).
//
// Real properties: density ~2.5 g/cm3, specific heat
// ~1.0 J/g/K approx., calcines to alumina above
// ~700 K (CRC Handbook; NIST Chemistry WebBook;
// USGS mineral summaries). The ore of aluminium:
// v0.15 system deepening (extractive metallurgy) —
// ores feed the oxide -> metal chains built in
// earlier rounds (ALOX + COAL -> ALUM, FERO/CUOX/
// ZNOX reductions), so each ore must first be
// refined, roasted or leached:
//     Calcination: BAUX -> ALOX + WTRV above 800 K
//     (spawn pattern; 1/100)
//     Bayer process compressed: hot alkali dissolves
//     bauxite as aluminate and reprecipitates alumina
//     (BAUX + BASE/KOH -> ALOX + WATR; 1/50)
//     Acid leaching: ACID 1/50, HSO4 1/20 and HFAC
//     1/20 (fluoroaluminate, cryolite chemistry) all
//     give SALT + WATR
//     Lime sintering: BAUX + CAO -> 2xCNCR above
//     900 K (calcium aluminate cement phases; 1/100;
//     CAO is ITH so the neighbour survives the gate)
// Deliberate non-reactions: WATR (insoluble ore) and
// COAL (no direct carbothermal route — refine to
// ALOX first, the real reason aluminium was once
// precious). No loop risk: ALOX, SALT, CNCR and WATR
// never become BAUX.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BAUX()
{
	Identifier = "DEFAULT_PT_BAUX";
	Name = "BAUX";
	Colour = 0xB06A3B_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.08f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.2f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 25;

	HeatConduct = 1;
	Description = "Bauxite. Aluminium ore; alkali refining (Bayer process) and calcination give alumina, acids dissolve it slowly.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition (spawn pattern: the second
	// product spawns in a free neighbour cell when one
	// exists, else is lost).
	if (parts[i].temp > 800.15f && sim->rng.chance(1, 100))
	{
		//@ BAUX -> ALOX + WTRV (calcination)
		sim->part_change_type(i,x,y,PT_ALOX);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_WTRV);
				break;
			}
		}
		return 0;
	}
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				auto rt = TYP(r);
				// BAUX + BASE -> ALOX + WATR (Bayer refining)
				if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ BAUX + BASE -> ALOX + WATR (Bayer refining)
					sim->part_change_type(i,x,y,PT_ALOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// BAUX + KOH -> ALOX + WATR (alkali refining)
				else if (rt==PT_KOH && sim->rng.chance(1, 50))
				{
					//@ BAUX + KOH -> ALOX + WATR (alkali refining)
					sim->part_change_type(i,x,y,PT_ALOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// BAUX + ACID -> SALT + WATR (acid leaching)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ BAUX + ACID -> SALT + WATR (acid leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// BAUX + HSO4 -> SALT + WATR (acid leaching)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ BAUX + HSO4 -> SALT + WATR (acid leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// BAUX + HFAC -> SALT + WATR (fluoroaluminate)
				else if (rt==PT_HFAC && sim->rng.chance(1, 20))
				{
					//@ BAUX + HFAC -> SALT + WATR (fluoroaluminate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// BAUX + CAO -> 2xCNCR (lime sintering)
				else if (rt==PT_CAO && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ BAUX + CAO -> 2xCNCR (lime sintering)
					sim->part_change_type(i,x,y,PT_CNCR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CNCR);
					return 0;
				}
			}
		}
	}
	return 0;
}
