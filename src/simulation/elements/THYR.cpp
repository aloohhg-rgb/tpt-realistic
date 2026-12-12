#include "simulation/ElementCommon.h"
// thyroxine powder (C15H11I4NO4), thyroid hormone, four iodi
// ne atoms. Density ~1.9 g/cm3, decomposes ~235 C, cp ~1.0 J
// /g/K, almost insoluble in water, soluble in alkali (bioche
// mistry references). Formed by TYRO + IODN coupling proxy, 
// second IODN branch (TYRO.cpp).
// ITH powder, gates reachable.
// Reactions:
//     THYR -> SOOT + IODN (thermal decomposition); 1/100 above 560 K
//     THYR + WATR -> BRIN + WATR (almost insoluble, water kept); 1/2000
//     THYR + BASE -> BRIN + WATR (sodium thyroxine, alkali-soluble phenol); 1/100
//     THYR + ACID -> BRIN + WATR (slow in acid, no basic solubility); 1/1000
//     THYR + YEST -> BRIN + IODN (deiodinase proxy to T3, iodine vented); 1/200
//     THYR + PHOT -> BRIN + PHOT (photodeiodination proxy; photon kept as light field); 1/500
//     THYR + HPOX -> BRIN + WATR (peroxide oxidation); 1/200
//     THYR + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_THYR()
{
	Identifier = "DEFAULT_PT_THYR";
	Name = "THYR";
	Colour = 0xEDE4D2_rgb;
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

	Weight = 55;

	HeatConduct = 1;
	Description = "Thyroxine, iodinated thyroid hormone. Deiodinated by enzymes, alkali-soluble, photodeiodinates.";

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
	if (parts[i].temp > 560.15f && sim->rng.chance(1, 100))
	{
		//@ THYR -> SOOT + IODN (thermal decomposition)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_IODN);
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
					r = sim->photons[y+ry][x+rx]; // PHOT lives in photons map
				if (!r)
					continue;
				auto rt = TYP(r);
				// THYR + WATR -> BRIN + WATR (almost insoluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 2000))
				{
					//@ THYR + WATR -> BRIN + WATR (almost insoluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// THYR + BASE -> BRIN + WATR (sodium thyroxine, alkali-soluble phenol)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ THYR + BASE -> BRIN + WATR (sodium thyroxine, alkali-soluble phenol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// THYR + ACID -> BRIN + WATR (slow in acid, no basic solubility)
				else if (rt==PT_ACID && sim->rng.chance(1, 1000))
				{
					//@ THYR + ACID -> BRIN + WATR (slow in acid, no basic solubility)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// THYR + YEST -> BRIN + IODN (deiodinase proxy to T3, iodine vented)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ THYR + YEST -> BRIN + IODN (deiodinase proxy to T3, iodine vented)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_IODN);
					return 0;
				}
				// THYR + PHOT -> BRIN + PHOT (photodeiodination proxy; photon kept as light field)
				else if (rt==PT_PHOT && sim->rng.chance(1, 500))
				{
					//@ THYR + PHOT -> BRIN + PHOT (photodeiodination proxy; photon kept as light field)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// THYR + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ THYR + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// THYR + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ THYR + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
