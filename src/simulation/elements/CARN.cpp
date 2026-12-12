#include "simulation/ElementCommon.h"
// L-carnitine powder (C7H15NO3), fatty-acid shuttle,
// zwitterion. Density ~1.2 g/cm3, decomposes
// ~197 C, cp ~1.3 J/g/K, very soluble, hygroscopic
// (biochemistry references). Formed by LYSN + YEST
// trimethyllysine pathway proxy. ITH powder.
// Reactions:
//     CARN -> GAS + CO2 (thermal decomposition, trimethylamine proxy); 1/100 above 520 K
//     CARN + WATR -> BRIN + WATR (very soluble, water kept); 1/20
//     CARN + ACID -> BRIN + WATR (salt formation); 1/100
//     CARN + BASE -> BRIN + WATR (already zwitterionic, slow in alkali); 1/500
//     CARN + FATT -> BRIN + BRIN (acylcarnitine shuttle proxy solution); 1/200
//     CARN + YEST -> GAS + DYST (microbial trimethylamine formation proxy); 1/200
//     CARN + ETOH -> BRIN + BRIN (sparingly soluble in ethanol); 1/500
//     CARN + BLEA -> CO2 + SALT (oxidative destruction); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_CARN()
{
	Identifier = "DEFAULT_PT_CARN";
	Name = "CARN";
	Colour = 0xF2EEE8_rgb;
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
	Description = "L-Carnitine, fatty-acid shuttle. Carries fat as acylcarnitine proxy, microbes make trimethylamine.";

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
		//@ CARN -> GAS + CO2 (thermal decomposition, trimethylamine proxy)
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
				// CARN + WATR -> BRIN + WATR (very soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ CARN + WATR -> BRIN + WATR (very soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CARN + ACID -> BRIN + WATR (salt formation)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ CARN + ACID -> BRIN + WATR (salt formation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CARN + BASE -> BRIN + WATR (already zwitterionic, slow in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 500))
				{
					//@ CARN + BASE -> BRIN + WATR (already zwitterionic, slow in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CARN + FATT -> BRIN + BRIN (acylcarnitine shuttle proxy solution)
				else if (rt==PT_FATT && sim->rng.chance(1, 200))
				{
					//@ CARN + FATT -> BRIN + BRIN (acylcarnitine shuttle proxy solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CARN + YEST -> GAS + DYST (microbial trimethylamine formation proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ CARN + YEST -> GAS + DYST (microbial trimethylamine formation proxy)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// CARN + ETOH -> BRIN + BRIN (sparingly soluble in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 500))
				{
					//@ CARN + ETOH -> BRIN + BRIN (sparingly soluble in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CARN + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ CARN + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
