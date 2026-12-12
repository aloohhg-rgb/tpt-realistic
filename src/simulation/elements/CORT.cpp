#include "simulation/ElementCommon.h"
// cortisol powder (C21H30O5), glucocorticoid stress hormone.
//  Density ~1.3 g/cm3, mp ~220 C, cp ~1.4 J/g/K, slightly so
// luble in water, soluble in ethanol (biochemistry reference
// s). Formed by CHOL + YEST steroidogenesis proxy, second YE
// ST branch (CHOL.cpp).
// ITH powder, gates reachable.
// Reactions:
//     CORT -> SOOT + CO2 (thermal decomposition); 1/100 above 560 K
//     CORT + WATR -> BRIN + WATR (slightly soluble, water kept); 1/500
//     CORT + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     CORT + ACID -> BRIN + WATR (slow acid degradation); 1/200
//     CORT + BASE -> BRIN + WATR (alkaline degradation of side chain); 1/200
//     CORT + YEST -> BRIN + DYST (11beta-HSD inactivation to cortisone proxy); 1/200
//     CORT + HPOX -> BRIN + WATR (peroxide oxidation); 1/200
//     CORT + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CORT()
{
	Identifier = "DEFAULT_PT_CORT";
	Name = "CORT";
	Colour = 0xF2EFE4_rgb;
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

	Weight = 40;

	HeatConduct = 1;
	Description = "Cortisol, glucocorticoid stress hormone. Enzyme-inactivated to cortisone proxy, ethanol-soluble.";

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
	if (parts[i].temp > 560.15f && sim->rng.chance(1, 100))
	{
		//@ CORT -> SOOT + CO2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_CO2);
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
				// CORT + WATR -> BRIN + WATR (slightly soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ CORT + WATR -> BRIN + WATR (slightly soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CORT + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ CORT + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CORT + ACID -> BRIN + WATR (slow acid degradation)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ CORT + ACID -> BRIN + WATR (slow acid degradation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CORT + BASE -> BRIN + WATR (alkaline degradation of side chain)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ CORT + BASE -> BRIN + WATR (alkaline degradation of side chain)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CORT + YEST -> BRIN + DYST (11beta-HSD inactivation to cortisone proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ CORT + YEST -> BRIN + DYST (11beta-HSD inactivation to cortisone proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// CORT + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ CORT + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CORT + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ CORT + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
