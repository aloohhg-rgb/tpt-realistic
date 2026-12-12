#include "simulation/ElementCommon.h"
// ISOC - isocitrate salt powder (C6H5O7 salt), Krebs intermediate.
// Density ~1.6 g/cm3, decarboxylates on heating, cp ~1.2
// J/g/K, soluble as salt (biochemistry references). Formed by
// CITR + YEST aconitase proxy (CITR.cpp). ITH powder.
// Reactions:
//     ISOC -> AKET + CO2 (thermal decomposition); 1/100 above 500 K
//     ISOC + WATR -> BRIN + WATR (dissolves, water kept); 1/200
//     ISOC + BASE -> BRIN + WATR (isocitrate salt in alkali); 1/50
//     ISOC + ACID -> BRIN + WATR (slow in acid, isocitric acid); 1/500
//     ISOC + YEST -> AKET + DYST (isocitrate dehydrogenase proxy); 1/100
//     ISOC + FERO -> CITR + BRIN (aconitase iron-sulfur reverse to citrate proxy); 1/200
//     ISOC + HPOX -> BRIN + WATR (peroxide oxidation); 1/200
//     ISOC + BLEA -> CO2 + SALT (oxidative destruction); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_ISOC()
{
	Identifier = "DEFAULT_PT_ISOC";
	Name = "ISOC";
	Colour = 0xEFF2E8_rgb;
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

	Weight = 45;

	HeatConduct = 1;
	Description = "Isocitrate, Krebs intermediate. Decarboxylates to alpha-ketoglutarate, aconitase reverses it to citrate.";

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
		//@ ISOC -> AKET + CO2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_AKET);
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
				// ISOC + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ ISOC + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ISOC + BASE -> BRIN + WATR (isocitrate salt in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ ISOC + BASE -> BRIN + WATR (isocitrate salt in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ISOC + ACID -> BRIN + WATR (slow in acid, isocitric acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ ISOC + ACID -> BRIN + WATR (slow in acid, isocitric acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ISOC + YEST -> AKET + DYST (isocitrate dehydrogenase proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ ISOC + YEST -> AKET + DYST (isocitrate dehydrogenase proxy)
					sim->part_change_type(i,x,y,PT_AKET);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// ISOC + FERO -> CITR + BRIN (aconitase iron-sulfur reverse to citrate proxy)
				else if (rt==PT_FERO && sim->rng.chance(1, 200))
				{
					//@ ISOC + FERO -> CITR + BRIN (aconitase iron-sulfur reverse to citrate proxy)
					sim->part_change_type(i,x,y,PT_CITR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ISOC + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ ISOC + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ISOC + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ ISOC + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
