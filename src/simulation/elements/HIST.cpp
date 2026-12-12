#include "simulation/ElementCommon.h"
// HIST - histidine powder (C6H9N3O2), imidazole
// amino acid. Density ~1.5 g/cm3, decomposes
// ~287 C, cp ~1.4 J/g/K, soluble ~4 g/100 mL
// (CRC Handbook; amino-acid refs). Imidazole side
// chain chelates transition metals. Formed by
// ETOH + YEST yeast-extract extraction (ETOH.cpp).
// ITH powder, gates reachable.
// Reactions:
//     HIST -> GAS + CO2 (thermal decarboxylation, histamine proxy); 1/100 above 520 K
//     HIST + WATR -> BRIN + WATR (dissolves; water kept); 1/100
//     HIST + COPR -> BRIN + BRIN (strong copper chelation solution proxy); 1/50
//     HIST + NICK -> BRIN + BRIN (nickel chelation, His-tag proxy); 1/100
//     HIST + ACID -> BRIN + WATR (histidine hydrochloride solution); 1/100
//     HIST + BASE -> BRIN + WATR (sodium histidinate); 1/200
//     HIST + PHOT -> ACOH + PHOT (photooxidation; photon kept as light field); 1/500
//     HIST + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_HIST()
{
	Identifier = "DEFAULT_PT_HIST";
	Name = "HIST";
	Colour = 0xF0EAD6_rgb;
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

	Weight = 34;

	HeatConduct = 1;
	Description = "Histidine, imidazole amino acid. Strong metal chelator (copper, nickel), decarboxylates to histamine proxy.";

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
		//@ HIST -> GAS + CO2 (thermal decarboxylation, histamine proxy)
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
					r = sim->photons[y+ry][x+rx]; // PHOT lives in photons map
				if (!r)
					continue;
				auto rt = TYP(r);
				// HIST + WATR -> BRIN + WATR (dissolves; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ HIST + WATR -> BRIN + WATR (dissolves; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// HIST + COPR -> BRIN + BRIN (strong copper chelation solution proxy)
				else if (rt==PT_COPR && sim->rng.chance(1, 50))
				{
					//@ HIST + COPR -> BRIN + BRIN (strong copper chelation solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// HIST + NICK -> BRIN + BRIN (nickel chelation, His-tag proxy)
				else if (rt==PT_NICK && sim->rng.chance(1, 100))
				{
					//@ HIST + NICK -> BRIN + BRIN (nickel chelation, His-tag proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// HIST + ACID -> BRIN + WATR (histidine hydrochloride solution)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ HIST + ACID -> BRIN + WATR (histidine hydrochloride solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// HIST + BASE -> BRIN + WATR (sodium histidinate)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ HIST + BASE -> BRIN + WATR (sodium histidinate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// HIST + PHOT -> ACOH + PHOT (photooxidation; photon kept as light field)
				else if (rt==PT_PHOT && sim->rng.chance(1, 500))
				{
					//@ HIST + PHOT -> ACOH + PHOT (photooxidation; photon kept as light field)
					sim->part_change_type(i,x,y,PT_ACOH);
					return 0;
				}
				// HIST + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ HIST + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
