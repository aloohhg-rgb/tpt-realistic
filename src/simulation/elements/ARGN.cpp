#include "simulation/ElementCommon.h"
// arginine powder (C6H14N4O2), most basic
// amino acid, guanidinium side chain. Density
// ~1.1 g/cm3, decomposes ~222 C, cp ~1.4 J/g/K,
// soluble ~15 g/100 mL (CRC Handbook; amino-acid
// refs). Formed by HUMS + AMMO microbial
// fermentation (HUMS.cpp). ITH powder.
// Reactions:
//     ARGN -> GAS + CO2 (thermal decarboxylation, agmatine proxy); 1/100 above 480 K
//     ARGN + WATR -> BRIN + WATR (dissolves readily; water kept); 1/50
//     ARGN + ACID -> BRIN + WATR (fastest acid dissolution, guanidinium salt); 1/20
//     ARGN + BASE -> BRIN + WATR (already protonated, slowest in alkali); 1/1000
//     ARGN + GLUC -> SOOT + SOOT (Maillard browning, guanidino group); 1/100; above 420 K
//     ARGN + YEST -> BRIN + AMMO (arginine deiminase, citrulline proxy + ammonia); 1/200
//     ARGN + BLEA -> CO2 + SALT (chloramine oxidation); 1/100
//     ARGN + COPR -> BRIN + BRIN (copper argininate chelate solution proxy); 1/200
//     ARGN + YEST -> ORNI + UREA (arginase proxy, urea-cycle closure; second YEST branch); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ARGN()
{
	Identifier = "DEFAULT_PT_ARGN";
	Name = "ARGN";
	Colour = 0xF2F2F2_rgb;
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

	Weight = 50;

	HeatConduct = 1;
	Description = "Arginine, most basic amino acid. Guanidinium side chain, fastest in acid, deiminase releases ammonia.";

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
	if (parts[i].temp > 480.15f && sim->rng.chance(1, 100))
	{
		//@ ARGN -> GAS + CO2 (thermal decarboxylation, agmatine proxy)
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
				// ARGN + WATR -> BRIN + WATR (dissolves readily; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ ARGN + WATR -> BRIN + WATR (dissolves readily; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// ARGN + ACID -> BRIN + WATR (fastest acid dissolution, guanidinium salt)
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ ARGN + ACID -> BRIN + WATR (fastest acid dissolution, guanidinium salt)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ARGN + BASE -> BRIN + WATR (already protonated, slowest in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 1000))
				{
					//@ ARGN + BASE -> BRIN + WATR (already protonated, slowest in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ARGN + GLUC -> SOOT + SOOT (Maillard browning, guanidino group)
				else if (rt==PT_GLUC && parts[i].temp > 420.15f && sim->rng.chance(1, 100))
				{
					//@ ARGN + GLUC -> SOOT + SOOT (Maillard browning, guanidino group)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// ARGN + YEST -> BRIN + AMMO (arginine deiminase, citrulline proxy + ammonia)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ ARGN + YEST -> BRIN + AMMO (arginine deiminase, citrulline proxy + ammonia)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// ARGN + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ ARGN + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ARGN + COPR -> BRIN + BRIN (copper argininate chelate solution proxy)
				else if (rt==PT_COPR && sim->rng.chance(1, 200))
				{
					//@ ARGN + COPR -> BRIN + BRIN (copper argininate chelate solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ARGN + YEST -> ORNI + UREA (arginase proxy, urea-cycle closure; second YEST branch)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ ARGN + YEST -> ORNI + UREA (arginase proxy, urea-cycle closure; second YEST branch)
					sim->part_change_type(i,x,y,PT_ORNI);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_UREA);
					return 0;
				}
			}
		}
	}
	return 0;
}
