#include "simulation/ElementCommon.h"
// LACO - calcium lactate powder (C6H10CaO6), fermentation product.
// Density ~1.5 g/cm3, decomposes on heating, cp ~1.2 J/g/K,
// soluble; lactic acid itself is a liquid, the salt is the
// powder form (biochemistry references). Formed by PYRU + YEST
// lactate dehydrogenase proxy. ITH powder, gates reachable.
// Reactions:
//     LACO -> SOOT + CO2 (thermal decomposition); 1/100 above 520 K
//     LACO + WATR -> BRIN + WATR (dissolves, water kept); 1/100
//     LACO + ACID -> BRIN + WATR (lactic acid formation); 1/100
//     LACO + BASE -> BRIN + WATR (alkaline lactate solution); 1/200
//     LACO + YEST -> PYRU + DYST (lactate oxidation back to pyruvate proxy); 1/200
//     LACO + O2 -> BRIN + WATR (very slow air oxidation); 1/1000
//     LACO + HPOX -> BRIN + WATR (peroxide oxidation); 1/200
//     LACO + BLEA -> CO2 + SALT (oxidative destruction); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_LACO()
{
	Identifier = "DEFAULT_PT_LACO";
	Name = "LACO";
	Colour = 0xF0ECE2_rgb;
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
	Description = "Calcium lactate, fermentation product. Oxidised back to pyruvate by enzyme proxy, acid gives lactic acid.";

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
	if (parts[i].temp > 520.15f && sim->rng.chance(1, 100))
	{
		//@ LACO -> SOOT + CO2 (thermal decomposition)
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
				// LACO + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ LACO + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LACO + ACID -> BRIN + WATR (lactic acid formation)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ LACO + ACID -> BRIN + WATR (lactic acid formation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LACO + BASE -> BRIN + WATR (alkaline lactate solution)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ LACO + BASE -> BRIN + WATR (alkaline lactate solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LACO + YEST -> PYRU + DYST (lactate oxidation back to pyruvate proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ LACO + YEST -> PYRU + DYST (lactate oxidation back to pyruvate proxy)
					sim->part_change_type(i,x,y,PT_PYRU);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// LACO + O2 -> BRIN + WATR (very slow air oxidation)
				else if (rt==PT_O2 && sim->rng.chance(1, 1000))
				{
					//@ LACO + O2 -> BRIN + WATR (very slow air oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LACO + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ LACO + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LACO + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ LACO + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
