#include "simulation/ElementCommon.h"
// uracil powder (C4H4N2O2), RNA pyrimidine
// base. Density ~1.32 g/cm3, decomposes ~335 C,
// cp ~1.3 J/g/K, soluble ~0.36 g/100 mL, acidic
// NH pKa ~9.5 (CRC Handbook; nucleobase refs).
// Formed by HUMS + GLUC microbial pyrimidine
// synthesis (HUMS.cpp) and CYTS deamination.
// ITH powder, gates reachable.
// Reactions:
//     URAC -> SOOT + CO2 (thermal pyrolysis); 1/100 above 580 K
//     URAC + WATR -> BRIN + WATR (sparingly soluble; water kept); 1/1000
//     URAC + BASE -> BRIN + WATR (sodium uracilate, acidic NH deprotonated); 1/100
//     URAC + ACID -> BRIN + WATR (slow in acid, no basic amino group); 1/1000
//     URAC + PHOT -> BRIN + PHOT (photohydrate formation, UV damage; photon kept); 1/500
//     URAC + YEST -> ALAN + CO2 (uracil catabolism to beta-alanine proxy); 1/200
//     URAC + YEST -> THYN + DYST (thymidylate synthase proxy, methylation to thymine; second YEST branch); 1/500
//     URAC + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_URAC()
{
	Identifier = "DEFAULT_PT_URAC";
	Name = "URAC";
	Colour = 0xF0EDE4_rgb;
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
	Description = "Uracil, RNA pyrimidine base. From cytosine deamination, catabolised to beta-alanine proxy, methylated to thymine.";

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
	if (parts[i].temp > 580.15f && sim->rng.chance(1, 100))
	{
		//@ URAC -> SOOT + CO2 (thermal pyrolysis)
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
					r = sim->photons[y+ry][x+rx]; // PHOT lives in photons map
				if (!r)
					continue;
				auto rt = TYP(r);
				// URAC + WATR -> BRIN + WATR (sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ URAC + WATR -> BRIN + WATR (sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// URAC + BASE -> BRIN + WATR (sodium uracilate, acidic NH deprotonated)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ URAC + BASE -> BRIN + WATR (sodium uracilate, acidic NH deprotonated)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// URAC + ACID -> BRIN + WATR (slow in acid, no basic amino group)
				else if (rt==PT_ACID && sim->rng.chance(1, 1000))
				{
					//@ URAC + ACID -> BRIN + WATR (slow in acid, no basic amino group)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// URAC + PHOT -> BRIN + PHOT (photohydrate formation, UV damage; photon kept)
				else if (rt==PT_PHOT && sim->rng.chance(1, 500))
				{
					//@ URAC + PHOT -> BRIN + PHOT (photohydrate formation, UV damage; photon kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// URAC + YEST -> ALAN + CO2 (uracil catabolism to beta-alanine proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ URAC + YEST -> ALAN + CO2 (uracil catabolism to beta-alanine proxy)
					sim->part_change_type(i,x,y,PT_ALAN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// URAC + YEST -> THYN + DYST (thymidylate synthase proxy, methylation to thymine; second YEST branch)
				else if (rt==PT_YEST && sim->rng.chance(1, 500))
				{
					//@ URAC + YEST -> THYN + DYST (thymidylate synthase proxy, methylation to thymine; second YEST branch)
					sim->part_change_type(i,x,y,PT_THYN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// URAC + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ URAC + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
