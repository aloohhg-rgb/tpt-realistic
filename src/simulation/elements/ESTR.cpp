#include "simulation/ElementCommon.h"
// estradiol powder (C18H24O2), estrogen steroid with phenoli
// c A ring. Density ~1.2 g/cm3, mp ~178 C, cp ~1.4 J/g/K, al
// most insoluble in water, soluble in alkali as phenolate an
// d in ethanol (biochemistry references). Formed by TEST + O
// 2 aromatase proxy (TEST.cpp).
// ITH powder, gates reachable.
// Reactions:
//     ESTR -> SOOT + CO2 (thermal decomposition); 1/100 above 540 K
//     ESTR + WATR -> BRIN + WATR (sparingly soluble, water kept); 1/1000
//     ESTR + BASE -> BRIN + WATR (sodium estradiol phenolate, alkali-soluble); 1/100
//     ESTR + ACID -> BRIN + WATR (slow in acid, phenol not protonated); 1/1000
//     ESTR + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     ESTR + O2 -> SOOT + WATR (slow phenol oxidation); 1/500
//     ESTR + HPOX -> BRIN + WATR (peroxide oxidation of phenol); 1/100
//     ESTR + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ESTR()
{
	Identifier = "DEFAULT_PT_ESTR";
	Name = "ESTR";
	Colour = 0xF0C8D8_rgb;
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

	Weight = 36;

	HeatConduct = 1;
	Description = "Estradiol, estrogen steroid. Phenolate in alkali, ethanol-soluble, from testosterone aromatisation.";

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
		//@ ESTR -> SOOT + CO2 (thermal decomposition)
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
				// ESTR + WATR -> BRIN + WATR (sparingly soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ ESTR + WATR -> BRIN + WATR (sparingly soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ESTR + BASE -> BRIN + WATR (sodium estradiol phenolate, alkali-soluble)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ ESTR + BASE -> BRIN + WATR (sodium estradiol phenolate, alkali-soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ESTR + ACID -> BRIN + WATR (slow in acid, phenol not protonated)
				else if (rt==PT_ACID && sim->rng.chance(1, 1000))
				{
					//@ ESTR + ACID -> BRIN + WATR (slow in acid, phenol not protonated)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ESTR + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ ESTR + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ESTR + O2 -> SOOT + WATR (slow phenol oxidation)
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ ESTR + O2 -> SOOT + WATR (slow phenol oxidation)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ESTR + HPOX -> BRIN + WATR (peroxide oxidation of phenol)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ ESTR + HPOX -> BRIN + WATR (peroxide oxidation of phenol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ESTR + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ ESTR + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
