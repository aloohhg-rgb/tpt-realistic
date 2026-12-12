#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BNIT — boron nitride (BN, hexagonal "white
// graphite"), lubricant and refractory ceramic.
//
// Real properties: density ~2.1 g/cm3, cp ~0.8
// J/g/K, k ~30 W/m/K approx. (strongly
// anisotropic), sublimes ~2970 C — ITH (CRC
// Handbook). Formed in BORX.cpp: BORX + AMMO above
// 850 K -> BNIT + WATR (borax + ammonia route,
// below BORX's 1016 K melt). Like graphite it
// lubricates and ignores cold acid/brine/oil;
// unlike graphite it hydrolyses — slowly in cold
// water, fast in steam — to boric acid + ammonia,
// and oxidises hot to boric oxide:
//     BNIT + O2 -> BORX + NO2 (hot oxidation, N2
//     compressed to NO2 proxy; 1/100 above 1100 K)
//     BNIT + WTRV -> BORC + AMMO (steam hydrolysis;
//     1/50 above 900 K)
//     BNIT + WATR -> BORC + AMMO (cold hydrolysis,
//     very slow; 1/1000)
//     BNIT + BASE -> BORX + SALT (alkali attack;
//     1/100 above 600 K)
//     BNIT + FLUO -> SALT + ASH (1/20)
//     BNIT + HSO4 -> BORC + SO2 (hot conc. acid;
//     1/200 above 500 K)
//     BNIT + ALUM/LAVA(ALUM) -> ALOX + ASH
//     (aluminium reduces BN; 1/100 above 1500 K,
//     molten aluminium accepted)
// No loop risk: BORC/BORX need AMMO and heat to
// return to BNIT.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BNIT()
{
	Identifier = "DEFAULT_PT_BNIT";
	Name = "BNIT";
	Colour = 0xF4F4F0_rgb;
	MenuVisible = 1;
	MenuSection = SC_SOLIDS;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.90f;
	Loss = 0.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 1;
	Hardness = 1;

	Weight = 45;

	HeatConduct = 20;
	Description = "Boron nitride, white graphite. Lubricant ceramic; hydrolyses in steam to boric acid and ammonia.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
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
				// BNIT + O2 -> BORX + NO2 (hot oxidation)
				if (rt==PT_O2 && parts[i].temp > 1100.15f && sim->rng.chance(1, 100))
				{
					//@ BNIT + O2 -> BORX + NO2 (hot oxidation)
					sim->part_change_type(i,x,y,PT_BORX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// BNIT + WTRV -> BORC + AMMO (steam hydrolysis)
				else if (rt==PT_WTRV && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ BNIT + WTRV -> BORC + AMMO (steam hydrolysis)
					sim->part_change_type(i,x,y,PT_BORC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// BNIT + WATR -> BORC + AMMO (cold hydrolysis)
				else if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ BNIT + WATR -> BORC + AMMO (cold hydrolysis)
					sim->part_change_type(i,x,y,PT_BORC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// BNIT + BASE -> BORX + SALT (alkali attack)
				else if (rt==PT_BASE && parts[i].temp > 600.15f && sim->rng.chance(1, 100))
				{
					//@ BNIT + BASE -> BORX + SALT (alkali attack)
					sim->part_change_type(i,x,y,PT_BORX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// BNIT + FLUO -> SALT + ASH (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ BNIT + FLUO -> SALT + ASH (fluorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// BNIT + HSO4 -> BORC + SO2 (hot conc. acid)
				else if (rt==PT_HSO4 && parts[i].temp > 500.15f && sim->rng.chance(1, 200))
				{
					//@ BNIT + HSO4 -> BORC + SO2 (hot conc. acid)
					sim->part_change_type(i,x,y,PT_BORC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// BNIT + ALUM -> ALOX + ASH (aluminium reduction)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 1500.15f && sim->rng.chance(1, 100))
				{
					//@ BNIT + ALUM -> ALOX + ASH (aluminium reduction)
					sim->part_change_type(i,x,y,PT_ALOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
