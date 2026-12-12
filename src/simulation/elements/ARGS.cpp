#include "simulation/ElementCommon.h"
// argininosuccinate salt powder (C10H18N4O6),
// urea-cycle intermediate. Density ~1.4 g/cm3,
// decomposes on heating, cp ~1.3 J/g/K, soluble
// as salt (biochemistry references). Formed by
// CITL + ASPA. ITH powder, gates reachable.
// Reactions:
//     ARGS -> GAS + CO2 (thermal decarboxylation, amine proxy); 1/100 above 500 K
//     ARGS + WATR -> BRIN + WATR (dissolves, water kept); 1/100
//     ARGS + ACID -> BRIN + WATR (salt in acid); 1/100
//     ARGS + BASE -> BRIN + WATR (salt in alkali); 1/200
//     ARGS + YEST -> ARGN + FUMA (argininosuccinate lyase proxy to arginine plus fumarate); 1/100
//     ARGS + COPR -> BRIN + BRIN (copper chelate solution proxy, slow); 1/500
//     ARGS + HPOX -> BRIN + WATR (slow peroxide oxidation); 1/500
//     ARGS + BLEA -> CO2 + SALT (chloramine oxidation); 1/50
static int update(UPDATE_FUNC_ARGS);

void Element::Element_ARGS()
{
	Identifier = "DEFAULT_PT_ARGS";
	Name = "ARGS";
	Colour = 0xE2EAF2_rgb;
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

	Weight = 38;

	HeatConduct = 1;
	Description = "Argininosuccinate, urea-cycle intermediate. Cleaved to arginine plus fumarate.";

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
	if (parts[i].temp > 500.15f && sim->rng.chance(1, 100))
	{
		//@ ARGS -> GAS + CO2 (thermal decarboxylation, amine proxy)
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
				// ARGS + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ ARGS + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ARGS + ACID -> BRIN + WATR (salt in acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ ARGS + ACID -> BRIN + WATR (salt in acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ARGS + BASE -> BRIN + WATR (salt in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ ARGS + BASE -> BRIN + WATR (salt in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ARGS + YEST -> ARGN + FUMA (argininosuccinate lyase proxy to arginine plus fumarate)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ ARGS + YEST -> ARGN + FUMA (argininosuccinate lyase proxy to arginine plus fumarate)
					sim->part_change_type(i,x,y,PT_ARGN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_FUMA);
					return 0;
				}
				// ARGS + COPR -> BRIN + BRIN (copper chelate solution proxy, slow)
				else if (rt==PT_COPR && sim->rng.chance(1, 500))
				{
					//@ ARGS + COPR -> BRIN + BRIN (copper chelate solution proxy, slow)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ARGS + HPOX -> BRIN + WATR (slow peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 500))
				{
					//@ ARGS + HPOX -> BRIN + WATR (slow peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ARGS + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ ARGS + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
