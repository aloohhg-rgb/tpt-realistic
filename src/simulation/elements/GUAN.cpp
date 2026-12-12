#include "simulation/ElementCommon.h"
// guanine powder (C5H5N5O), purine nucleobase.
// Density ~1.6 g/cm3, decomposes ~360 C,
// cp ~1.2 J/g/K, almost insoluble in water
// ~0.0007 g/100 mL, soluble in alkali (CRC
// Handbook; nucleobase references). Formed by
// ETOH + YEST extraction (ETOH.cpp). ITH powder.
// Reactions:
//     GUAN -> SOOT + AMMO (thermal pyrolysis, ammonia vented); 1/100 above 600 K
//     GUAN + WATR -> BRIN + WATR (almost insoluble; water kept); 1/2000
//     GUAN + ACID -> BRIN + WATR (guanine hydrochloride); 1/200
//     GUAN + BASE -> BRIN + WATR (sodium guaninate, alkali-soluble); 1/100
//     GUAN + CYTS -> BRIN + BRIN (G-C base pair proxy, three hydrogen bonds, strongest pair); 1/50
//     GUAN + YEST -> BRIN + AMMO (guanine deaminase, xanthine proxy + ammonia); 1/200
//     GUAN + HPOX -> BRIN + WATR (oxidation to 8-oxoguanine proxy, oxidative DNA damage); 1/200
//     GUAN + BLEA -> CO2 + SALT (chloramine oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GUAN()
{
	Identifier = "DEFAULT_PT_GUAN";
	Name = "GUAN";
	Colour = 0xEEEEE6_rgb;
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
	Description = "Guanine, purine nucleobase. Almost insoluble in water, alkali-soluble, strongest pairing with cytosine.";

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
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 100))
	{
		//@ GUAN -> SOOT + AMMO (thermal pyrolysis, ammonia vented)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_AMMO);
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
				// GUAN + WATR -> BRIN + WATR (almost insoluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 2000))
				{
					//@ GUAN + WATR -> BRIN + WATR (almost insoluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// GUAN + ACID -> BRIN + WATR (guanine hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ GUAN + ACID -> BRIN + WATR (guanine hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GUAN + BASE -> BRIN + WATR (sodium guaninate, alkali-soluble)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ GUAN + BASE -> BRIN + WATR (sodium guaninate, alkali-soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GUAN + CYTS -> BRIN + BRIN (G-C base pair proxy, three hydrogen bonds, strongest pair)
				else if (rt==PT_CYTS && sim->rng.chance(1, 50))
				{
					//@ GUAN + CYTS -> BRIN + BRIN (G-C base pair proxy, three hydrogen bonds, strongest pair)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// GUAN + YEST -> BRIN + AMMO (guanine deaminase, xanthine proxy + ammonia)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ GUAN + YEST -> BRIN + AMMO (guanine deaminase, xanthine proxy + ammonia)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// GUAN + HPOX -> BRIN + WATR (oxidation to 8-oxoguanine proxy, oxidative DNA damage)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ GUAN + HPOX -> BRIN + WATR (oxidation to 8-oxoguanine proxy, oxidative DNA damage)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GUAN + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ GUAN + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
