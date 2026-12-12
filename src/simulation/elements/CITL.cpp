#include "simulation/ElementCommon.h"
// citrulline powder (C6H13N3O3), urea-cycle
// intermediate. Density ~1.3 g/cm3, decomposes
// ~222 C, cp ~1.3 J/g/K, soluble (biochemistry
// references). Formed by ORNI + ATPS. ITH powder,
// gates reachable.
// Reactions:
//     CITL -> GAS + CO2 (thermal decarboxylation, amine proxy); 1/100 above 540 K
//     CITL + WATR -> BRIN + WATR (dissolves, water kept); 1/100
//     CITL + ACID -> BRIN + WATR (amino-acid salt formation); 1/100
//     CITL + BASE -> BRIN + WATR (ureido group, slow in alkali); 1/500
//     CITL + ASPA -> ARGS + WATR (argininosuccinate synthetase proxy, ATP cost compressed); 1/100
//     CITL + YEST -> ORNI + DYST (microbial citrulline catabolism back to ornithine); 1/200
//     CITL + HPOX -> BRIN + WATR (slow peroxide oxidation); 1/500
//     CITL + BLEA -> CO2 + SALT (chloramine oxidation); 1/50
static int update(UPDATE_FUNC_ARGS);

void Element::Element_CITL()
{
	Identifier = "DEFAULT_PT_CITL";
	Name = "CITL";
	Colour = 0xEAF0E2_rgb;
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

	Weight = 34;

	HeatConduct = 1;
	Description = "Citrulline, urea-cycle intermediate. With aspartate gives argininosuccinate.";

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
	if (parts[i].temp > 540.15f && sim->rng.chance(1, 100))
	{
		//@ CITL -> GAS + CO2 (thermal decarboxylation, amine proxy)
		sim->part_change_type(i,x,y,PT_GAS);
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
				// CITL + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ CITL + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CITL + ACID -> BRIN + WATR (amino-acid salt formation)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ CITL + ACID -> BRIN + WATR (amino-acid salt formation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CITL + BASE -> BRIN + WATR (ureido group, slow in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 500))
				{
					//@ CITL + BASE -> BRIN + WATR (ureido group, slow in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CITL + ASPA -> ARGS + WATR (argininosuccinate synthetase proxy, ATP cost compressed)
				else if (rt==PT_ASPA && sim->rng.chance(1, 100))
				{
					//@ CITL + ASPA -> ARGS + WATR (argininosuccinate synthetase proxy, ATP cost compressed)
					sim->part_change_type(i,x,y,PT_ARGS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CITL + YEST -> ORNI + DYST (microbial citrulline catabolism back to ornithine)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ CITL + YEST -> ORNI + DYST (microbial citrulline catabolism back to ornithine)
					sim->part_change_type(i,x,y,PT_ORNI);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// CITL + HPOX -> BRIN + WATR (slow peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 500))
				{
					//@ CITL + HPOX -> BRIN + WATR (slow peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CITL + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ CITL + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
