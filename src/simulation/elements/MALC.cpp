#include "simulation/ElementCommon.h"
// MALC - malic acid powder (C4H6O5), apple acid, Krebs intermediate.
// Density 1.60 g/cm3, mp 130 C, decomposes ~180 C, cp ~1.2
// J/g/K, very soluble ~558 g/L (CRC Handbook). Formed by FUMA
// hydration. ITH powder, gates reachable.
// Reactions:
//     MALC -> FUMA + WTRV (thermal decomposition); 1/100 above 450 K
//     MALC + WATR -> BRIN + WATR (very soluble, water kept); 1/50
//     MALC + BASE -> BRIN + WATR (sodium malate, fast); 1/20
//     MALC + YEST -> CITR + DYST (malate dehydrogenase and citrate synthase compressed, cycle closure); 1/100
//     MALC + ACID -> BRIN + WATR (slow in acid); 1/500
//     MALC + FERO -> BRIN + BRIN (iron malate chelate, slow); 1/500
//     MALC + HPOX -> BRIN + WATR (peroxide oxidation); 1/200
//     MALC + BLEA -> CO2 + SALT (oxidative destruction); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_MALC()
{
	Identifier = "DEFAULT_PT_MALC";
	Name = "MALC";
	Colour = 0xF4F4EC_rgb;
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
	Description = "Malic acid, apple acid and Krebs intermediate. Dehydrates to fumarate, closes cycle to citrate.";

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
	if (parts[i].temp > 450.15f && sim->rng.chance(1, 100))
	{
		//@ MALC -> FUMA + WTRV (thermal decomposition)
		sim->part_change_type(i,x,y,PT_FUMA);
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
				// MALC + WATR -> BRIN + WATR (very soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ MALC + WATR -> BRIN + WATR (very soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MALC + BASE -> BRIN + WATR (sodium malate, fast)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ MALC + BASE -> BRIN + WATR (sodium malate, fast)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MALC + YEST -> CITR + DYST (malate dehydrogenase and citrate synthase compressed, cycle closure)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ MALC + YEST -> CITR + DYST (malate dehydrogenase and citrate synthase compressed, cycle closure)
					sim->part_change_type(i,x,y,PT_CITR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// MALC + ACID -> BRIN + WATR (slow in acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ MALC + ACID -> BRIN + WATR (slow in acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MALC + FERO -> BRIN + BRIN (iron malate chelate, slow)
				else if (rt==PT_FERO && sim->rng.chance(1, 500))
				{
					//@ MALC + FERO -> BRIN + BRIN (iron malate chelate, slow)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// MALC + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ MALC + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MALC + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ MALC + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
