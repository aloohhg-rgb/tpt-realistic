#include "simulation/ElementCommon.h"
// CAFF - caffeine powder (C8H10N4O2), coffee/tea alkaloid.
// Density 1.23 g/cm3, cp ~1.2 J/g/K, sublimes ~178 C, melts 238
// C, solubility much higher in hot than cold water (CRC
// Handbook). Formed by ETOH + PLNT solvent extraction (ETOH.cpp,
// leaf/bean proxy). ITH so hot gates are reachable.
// Reactions:
//     CAFF -> GAS (sublimation to vapour proxy); 1/100 above 451 K
//     CAFF + WATR -> BRIN + BRIN (dissolution, hot-water extraction compressed); 1/200
//     CAFF + ETOH -> BRIN + BRIN (ethanol dissolution / extraction); 1/100
//     CAFF + ACID -> SALT + WATR (caffeine salt with strong acid); 1/500
//     CAFF + BASE -> BRIN + SALT (slow alkaline hydrolysis); 1/1000
//     CAFF + BLEA -> CO2 + SALT (oxidative destruction); 1/200
//     CAFF + HSO4 -> SOOT + SO2 (concentrated-acid charring); 1/100
//     CAFF + O2 -> CO2 + ASH (burning); 1/100 [parts[i].temp > 550.15f]

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CAFF()
{
	Identifier = "DEFAULT_PT_CAFF";
	Name = "CAFF";
	Colour = 0xF5F2EA_rgb;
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

	Flammable = 5;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 18;

	HeatConduct = 1;
	Description = "Caffeine. Coffee/tea alkaloid: sublimes at 178 C, dissolves in water and ethanol, destroyed by bleach and strong acid.";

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
	if (parts[i].temp > 451.15f && sim->rng.chance(1, 100))
	{
		//@ CAFF -> GAS (sublimation to vapour proxy)
		sim->part_change_type(i,x,y,PT_GAS);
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
				// CAFF + WATR -> BRIN + BRIN (dissolution, hot-water extraction compressed)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ CAFF + WATR -> BRIN + BRIN (dissolution, hot-water extraction compressed)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CAFF + ETOH -> BRIN + BRIN (ethanol dissolution / extraction)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ CAFF + ETOH -> BRIN + BRIN (ethanol dissolution / extraction)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CAFF + ACID -> SALT + WATR (caffeine salt with strong acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ CAFF + ACID -> SALT + WATR (caffeine salt with strong acid)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CAFF + BASE -> BRIN + SALT (slow alkaline hydrolysis)
				else if (rt==PT_BASE && sim->rng.chance(1, 1000))
				{
					//@ CAFF + BASE -> BRIN + SALT (slow alkaline hydrolysis)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CAFF + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ CAFF + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CAFF + HSO4 -> SOOT + SO2 (concentrated-acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 100))
				{
					//@ CAFF + HSO4 -> SOOT + SO2 (concentrated-acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// CAFF + O2 -> CO2 + ASH (burning)
				else if (rt==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 100))
				{
					//@ CAFF + O2 -> CO2 + ASH (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
