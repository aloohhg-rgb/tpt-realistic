#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// PAPR — paper solid, a pressed mat of cellulose
// fibres (CELL) with sizing/filler.
//
// Real properties: density ~0.8 g/cm3, cp ~1.4
// J/g/K, k ~0.05 W/m/K, ignites ~233 C (the
// Fahrenheit-451 figure), chars above ~300 C
// (paper references). ITH solid (POLY precedent).
// Formed from bleached CELL pulp (CELL.cpp).
// Soaking undoes the sheet back to pulp — paper
// recycling — while acid cuts it to glucose:
//     PAPR (self) -> SOOT + CO2 spawn (pyrolysis
//     char; 1/50 above 500 K)
//     PAPR + O2 -> CO2 + ASH (burning, filler ash
//     remains; 1/50 above 500 K)
//     PAPR + WATR -> CELL + WATR (soaking back to
//     pulp, water unchanged; 1/100)
//     PAPR + ACID -> GLUC + WATR (acid hydrolysis,
//     faster than raw pulp; 1/50)
//     PAPR + HSO4 -> SOOT + SO2 (acid charring; 1/50)
//     PAPR + BASE -> CELL + SALT (alkaline
//     repulping, slow; 1/200)
//     PAPR + OZON -> ASH + O2 (yellowing/oxidative
//     ageing, very slow; 1/500)
// Deliberate non-reactions: BRIN, cold TOLU/ACET
// (solvents do not dissolve paper). Loop: soaking
// returns CELL, but re-sheeting spends BLEA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PAPR()
{
	Identifier = "DEFAULT_PT_PAPR";
	Name = "PAPR";
	Colour = 0xF5F2E8_rgb;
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

	Flammable = 30;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 18;

	HeatConduct = 1;
	Description = "Paper. Pressed cellulose sheet: burns readily, soaks back to pulp, yellows in ozone.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition gates in update() are
	// reachable (no clean melt for natural polymers).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 500.15f && sim->rng.chance(1, 50))
	{
		//@ PAPR -> SOOT + CO2 (pyrolysis)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_CO2);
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
				// PAPR + O2 -> CO2 + ASH (burning)
				if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ PAPR + O2 -> CO2 + ASH (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// PAPR + WATR -> CELL + WATR (soaking to pulp)
				else if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ PAPR + WATR -> CELL + WATR (soaking to pulp)
					sim->part_change_type(i,x,y,PT_CELL);
					return 0;
				}
				// PAPR + ACID -> GLUC + WATR (acid hydrolysis)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ PAPR + ACID -> GLUC + WATR (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PAPR + HSO4 -> SOOT + SO2 (acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ PAPR + HSO4 -> SOOT + SO2 (acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// PAPR + BASE -> CELL + SALT (alkaline repulping)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ PAPR + BASE -> CELL + SALT (alkaline repulping)
					sim->part_change_type(i,x,y,PT_CELL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PAPR + OZON -> ASH + O2 (yellowing)
				else if (rt==PT_OZON && sim->rng.chance(1, 500))
				{
					//@ PAPR + OZON -> ASH + O2 (yellowing)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
