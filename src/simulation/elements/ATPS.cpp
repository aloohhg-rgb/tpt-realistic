#include "simulation/ElementCommon.h"
// adenosine triphosphate powder (C10H16N5O13P3),
// cellular energy currency. Density ~1.7 g/cm3,
// decomposes ~187 C, cp ~1.4 J/g/K, soluble in
// water, acid-labile phosphoanhydride bonds
// (biochemistry references). Formed by GLUC +
// YEST glycolysis ATP yield proxy (GLUC.cpp).
// ITH powder, gates reachable.
// Reactions:
//     ATPS -> BRIN + CO2 (thermal decomposition, ADP and phosphate proxy); 1/100 above 460 K
//     ATPS + WATR -> BRIN + BRIN (hydrolysis to ADP and phosphate proxy, water consumed); 1/200
//     ATPS + ACID -> BRIN + WATR (acid-labile phosphoanhydride hydrolysis, fast); 1/50
//     ATPS + BASE -> BRIN + WATR (alkali-stable, slowest hydrolysis); 1/1000
//     ATPS + YEST -> ADEN + BRIN (ATP consumption and adenine salvage proxy); 1/200
//     ATPS + CALC -> BRIN + BRIN (calcium-ATP chelate); 1/200
//     ATPS + HPOX -> BRIN + WATR (oxidative damage to ribose ring proxy); 1/200
//     ATPS + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ATPS()
{
	Identifier = "DEFAULT_PT_ATPS";
	Name = "ATPS";
	Colour = 0xF6F2E4_rgb;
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
	Description = "Adenosine triphosphate, energy currency. Acid-labile hydrolysis, calcium chelate, yeast salvage to adenine.";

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
	if (parts[i].temp > 460.15f && sim->rng.chance(1, 100))
	{
		//@ ATPS -> BRIN + CO2 (thermal decomposition, ADP and phosphate proxy)
		sim->part_change_type(i,x,y,PT_BRIN);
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
				// ATPS + WATR -> BRIN + BRIN (hydrolysis to ADP and phosphate proxy, water consumed)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ ATPS + WATR -> BRIN + BRIN (hydrolysis to ADP and phosphate proxy, water consumed)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ATPS + ACID -> BRIN + WATR (acid-labile phosphoanhydride hydrolysis, fast)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ ATPS + ACID -> BRIN + WATR (acid-labile phosphoanhydride hydrolysis, fast)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ATPS + BASE -> BRIN + WATR (alkali-stable, slowest hydrolysis)
				else if (rt==PT_BASE && sim->rng.chance(1, 1000))
				{
					//@ ATPS + BASE -> BRIN + WATR (alkali-stable, slowest hydrolysis)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ATPS + YEST -> ADEN + BRIN (ATP consumption and adenine salvage proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ ATPS + YEST -> ADEN + BRIN (ATP consumption and adenine salvage proxy)
					sim->part_change_type(i,x,y,PT_ADEN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ATPS + CALC -> BRIN + BRIN (calcium-ATP chelate)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ ATPS + CALC -> BRIN + BRIN (calcium-ATP chelate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ATPS + HPOX -> BRIN + WATR (oxidative damage to ribose ring proxy)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ ATPS + HPOX -> BRIN + WATR (oxidative damage to ribose ring proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ATPS + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ ATPS + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
