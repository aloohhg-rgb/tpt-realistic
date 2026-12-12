#include "simulation/ElementCommon.h"
// MALT - maltose powder, malt sugar (C12H22O11), two glucose
// units. Density ~1.54 g/cm3, cp ~1.2 J/g/K, decomposes ~160 C,
// caramelises ~180 C (CRC Handbook; brewing references).
// Reducing, fermentable sugar of brewing. Formed by malting:
// STAR + SEED amylase hydrolysis (STAR.cpp). ITH so hot gates
// are reachable.
// Reactions:
//     MALT -> SOOT + WTRV (caramelisation); 1/100 above 453 K
//     MALT + WATR -> BRIN + BRIN (dissolution, malt syrup); 1/50
//     MALT + YEST -> ETOH or CO2 + YEST (brewing fermentation via yeast maltase); 1/200
//     MALT + ACID -> GLUC + GLUC (hydrolysis to two glucose); 1/50
//     MALT + CASE -> SOOT + SOOT (Maillard browning, malt crust); 1/100 [parts[i].temp > 420.15f]
//     MALT + O2 -> CO2 + WTRV (burning); 1/50 [parts[i].temp > 500.15f]
//     MALT + HSO4 -> SOOT + SO2 (concentrated-acid charring); 1/50
//     MALT + BASE -> GLUC + SALT (alkaline degradation); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MALT()
{
	Identifier = "DEFAULT_PT_MALT";
	Name = "MALT";
	Colour = 0xEDE0C8_rgb;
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

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 22;

	HeatConduct = 1;
	Description = "Maltose (malt sugar). From malting starch; yeast ferments it for brewing, hydrolyses to two glucose, browns with protein.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable (v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 453.15f && sim->rng.chance(1, 100))
	{
		//@ MALT -> SOOT + WTRV (caramelisation)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_WTRV);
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
				// MALT + WATR -> BRIN + BRIN (dissolution, malt syrup)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ MALT + WATR -> BRIN + BRIN (dissolution, malt syrup)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// MALT + YEST -> ETOH or CO2 + YEST (brewing fermentation via yeast maltase)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ MALT + YEST -> ETOH or CO2 + YEST (brewing fermentation via yeast maltase)
					sim->part_change_type(i,x,y,sim->rng.chance(1, 2) ? PT_ETOH : PT_CO2);
					return 0;
				}
				// MALT + ACID -> GLUC + GLUC (hydrolysis to two glucose)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ MALT + ACID -> GLUC + GLUC (hydrolysis to two glucose)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLUC);
					return 0;
				}
				// MALT + CASE -> SOOT + SOOT (Maillard browning, malt crust)
				else if (rt==PT_CASE && parts[i].temp > 420.15f && sim->rng.chance(1, 100))
				{
					//@ MALT + CASE -> SOOT + SOOT (Maillard browning, malt crust)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// MALT + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ MALT + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// MALT + HSO4 -> SOOT + SO2 (concentrated-acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ MALT + HSO4 -> SOOT + SO2 (concentrated-acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// MALT + BASE -> GLUC + SALT (alkaline degradation)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ MALT + BASE -> GLUC + SALT (alkaline degradation)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
