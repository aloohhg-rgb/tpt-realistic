#include "simulation/ElementCommon.h"
// PYRU - sodium pyruvate powder (C3H3NaO3), glycolysis end product.
// Density ~1.5 g/cm3, decomposes ~300 C, cp ~1.2 J/g/K, very
// soluble; pyruvic acid itself is a liquid, the salt is the
// powder form (biochemistry references). Formed by GLUC + YEST
// glycolysis proxy (GLUC.cpp). ITH powder, gates reachable.
// Reactions:
//     PYRU -> GAS + CO2 (thermal decomposition); 1/100 above 540 K
//     PYRU + WATR -> BRIN + WATR (dissolves, water kept); 1/100
//     PYRU + ACID -> BRIN + WATR (pyruvic acid formation); 1/200
//     PYRU + YEST -> LACO + DYST (lactate dehydrogenase proxy to lactate); 1/100
//     PYRU + ATPS -> CITR + BRIN (pyruvate dehydrogenase and citrate synthase compressed, Krebs entry); 1/200
//     PYRU + HPOX -> ACOH + CO2 (peroxide oxidative decarboxylation to acetate); 1/100
//     PYRU + FERO -> BRIN + BRIN (iron pyruvate chelate, slow); 1/500
//     PYRU + BLEA -> CO2 + SALT (oxidative destruction); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_PYRU()
{
	Identifier = "DEFAULT_PT_PYRU";
	Name = "PYRU";
	Colour = 0xF0E6C8_rgb;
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

	Weight = 35;

	HeatConduct = 1;
	Description = "Sodium pyruvate, glycolysis end product. Reduced to lactate, enters Krebs cycle as citrate, peroxide decarboxylates it.";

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
		//@ PYRU -> GAS + CO2 (thermal decomposition)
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
				// PYRU + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ PYRU + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PYRU + ACID -> BRIN + WATR (pyruvic acid formation)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ PYRU + ACID -> BRIN + WATR (pyruvic acid formation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PYRU + YEST -> LACO + DYST (lactate dehydrogenase proxy to lactate)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ PYRU + YEST -> LACO + DYST (lactate dehydrogenase proxy to lactate)
					sim->part_change_type(i,x,y,PT_LACO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// PYRU + ATPS -> CITR + BRIN (pyruvate dehydrogenase and citrate synthase compressed, Krebs entry)
				else if (rt==PT_ATPS && sim->rng.chance(1, 200))
				{
					//@ PYRU + ATPS -> CITR + BRIN (pyruvate dehydrogenase and citrate synthase compressed, Krebs entry)
					sim->part_change_type(i,x,y,PT_CITR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// PYRU + HPOX -> ACOH + CO2 (peroxide oxidative decarboxylation to acetate)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ PYRU + HPOX -> ACOH + CO2 (peroxide oxidative decarboxylation to acetate)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// PYRU + FERO -> BRIN + BRIN (iron pyruvate chelate, slow)
				else if (rt==PT_FERO && sim->rng.chance(1, 500))
				{
					//@ PYRU + FERO -> BRIN + BRIN (iron pyruvate chelate, slow)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// PYRU + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ PYRU + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
