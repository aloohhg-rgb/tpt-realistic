#include "simulation/ElementCommon.h"
// cytosine powder (C4H5N3O), pyrimidine
// nucleobase. Density ~1.55 g/cm3, decomposes
// ~320 C, cp ~1.2 J/g/K, soluble ~0.77 g/100 mL
// (CRC Handbook; nucleobase references). Formed
// by HUMS + PLNT plant DNA turnover (HUMS.cpp).
// ITH powder, gates reachable.
// Reactions:
//     CYTS -> SOOT + AMMO (thermal pyrolysis, ammonia vented); 1/100 above 560 K
//     CYTS + WATR -> BRIN + WATR (sparingly soluble; water kept); 1/500
//     CYTS + WATR -> URAC + AMMO (hydrolytic deamination to uracil, hot water; second WATR branch); 1/500; above 350 K
//     CYTS + ACID -> BRIN + WATR (cytosine hydrochloride); 1/100
//     CYTS + BASE -> BRIN + WATR (sodium cytosine salt, slow); 1/500
//     CYTS + YEST -> URAC + AMMO (cytosine deaminase to uracil + ammonia); 1/100
//     CYTS + PHOT -> BRIN + PHOT (photohydrate formation, UV damage; photon kept); 1/500
//     CYTS + BLEA -> CO2 + SALT (chloramine oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CYTS()
{
	Identifier = "DEFAULT_PT_CYTS";
	Name = "CYTS";
	Colour = 0xF3F3EC_rgb;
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
	Description = "Cytosine, pyrimidine nucleobase. Deaminates to uracil, photohydrate under light, pairs with guanine.";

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
		//@ CYTS -> SOOT + AMMO (thermal pyrolysis, ammonia vented)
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
					r = sim->photons[y+ry][x+rx]; // PHOT lives in photons map
				if (!r)
					continue;
				auto rt = TYP(r);
				// CYTS + WATR -> BRIN + WATR (sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ CYTS + WATR -> BRIN + WATR (sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CYTS + WATR -> URAC + AMMO (hydrolytic deamination to uracil, hot water; second WATR branch)
				else if (rt==PT_WATR && parts[i].temp > 350.15f && sim->rng.chance(1, 500))
				{
					//@ CYTS + WATR -> URAC + AMMO (hydrolytic deamination to uracil, hot water; second WATR branch)
					sim->part_change_type(i,x,y,PT_URAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// CYTS + ACID -> BRIN + WATR (cytosine hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ CYTS + ACID -> BRIN + WATR (cytosine hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CYTS + BASE -> BRIN + WATR (sodium cytosine salt, slow)
				else if (rt==PT_BASE && sim->rng.chance(1, 500))
				{
					//@ CYTS + BASE -> BRIN + WATR (sodium cytosine salt, slow)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CYTS + YEST -> URAC + AMMO (cytosine deaminase to uracil + ammonia)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ CYTS + YEST -> URAC + AMMO (cytosine deaminase to uracil + ammonia)
					sim->part_change_type(i,x,y,PT_URAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// CYTS + PHOT -> BRIN + PHOT (photohydrate formation, UV damage; photon kept)
				else if (rt==PT_PHOT && sim->rng.chance(1, 500))
				{
					//@ CYTS + PHOT -> BRIN + PHOT (photohydrate formation, UV damage; photon kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CYTS + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ CYTS + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
