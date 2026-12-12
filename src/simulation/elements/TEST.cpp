#include "simulation/ElementCommon.h"
// testosterone powder (C19H28O2), androgen steroid. Density 
// ~1.2 g/cm3, mp ~155 C, cp ~1.4 J/g/K, almost insoluble in 
// water, soluble in ethanol, aromatised to estradiol (bioche
// mistry references). Formed by CHOL + YEST steroidogenesis 
// proxy (CHOL.cpp).
// ITH powder, gates reachable.
// Reactions:
//     TEST -> SOOT + CO2 (thermal decomposition); 1/100 above 520 K
//     TEST + WATR -> BRIN + WATR (almost insoluble steroid, water kept); 1/2000
//     TEST + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     TEST + O2 -> ESTR + WATR (aromatase proxy to estradiol, oxygen consumed); 1/500
//     TEST + BASE -> BRIN + WATR (slow, no acidic group); 1/1000
//     TEST + HSO4 -> SOOT + SO2 (concentrated-acid dehydration/charring); 1/50
//     TEST + HPOX -> BRIN + WATR (peroxide oxidation); 1/200
//     TEST + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_TEST()
{
	Identifier = "DEFAULT_PT_TEST";
	Name = "TEST";
	Colour = 0xF2EEE2_rgb;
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
	Description = "Testosterone, androgen steroid. Aromatised to estradiol, ethanol-soluble, water-insoluble.";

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
		//@ TEST -> SOOT + CO2 (thermal decomposition)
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
				// TEST + WATR -> BRIN + WATR (almost insoluble steroid, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 2000))
				{
					//@ TEST + WATR -> BRIN + WATR (almost insoluble steroid, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TEST + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ TEST + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// TEST + O2 -> ESTR + WATR (aromatase proxy to estradiol, oxygen consumed)
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ TEST + O2 -> ESTR + WATR (aromatase proxy to estradiol, oxygen consumed)
					sim->part_change_type(i,x,y,PT_ESTR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TEST + BASE -> BRIN + WATR (slow, no acidic group)
				else if (rt==PT_BASE && sim->rng.chance(1, 1000))
				{
					//@ TEST + BASE -> BRIN + WATR (slow, no acidic group)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TEST + HSO4 -> SOOT + SO2 (concentrated-acid dehydration/charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ TEST + HSO4 -> SOOT + SO2 (concentrated-acid dehydration/charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// TEST + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ TEST + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TEST + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ TEST + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
