#include "simulation/ElementCommon.h"
// putrescine dihydrochloride powder (C4H12N2.2HCl),
// polyamine salt. Density ~1.2 g/cm3, decomposes
// on strong heating, cp ~1.3 J/g/K, very soluble
// (biochemistry references). Formed by ORNI + YEST
// and ORNI thermal decarboxylation. ITH powder.
// Reactions:
//     PUTR -> GAS + AMMO (thermal decomposition, amine volatiles); 1/100 above 540 K
//     PUTR + WATR -> BRIN + WATR (very soluble, water kept); 1/20
//     PUTR + ACID -> BRIN + WATR (diamine salt, fast in acid); 1/20
//     PUTR + BASE -> BRIN + WATR (already protonated, slowest in alkali); 1/1000
//     PUTR + GLUC -> SOOT + SOOT (Maillard browning, two amino groups); 1/200
//     PUTR + BLEA -> CO2 + SALT (chloramine oxidation, fast); 1/20
//     PUTR + O2 -> GAS + WATR (diamine oxidase proxy toward GABA, amine proxy); 1/500
//     PUTR + YEST -> GAS + DYST (microbial putrescine catabolism, GABA proxy); 1/200
static int update(UPDATE_FUNC_ARGS);

void Element::Element_PUTR()
{
	Identifier = "DEFAULT_PT_PUTR";
	Name = "PUTR";
	Colour = 0xF2E2E8_rgb;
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

	Weight = 30;

	HeatConduct = 1;
	Description = "Putrescine dihydrochloride, polyamine. From ornithine, oxidised toward GABA proxy.";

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
	if (parts[i].temp > 540.15f && sim->rng.chance(1, 100))
	{
		//@ PUTR -> GAS + AMMO (thermal decomposition, amine volatiles)
		sim->part_change_type(i,x,y,PT_GAS);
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
				// PUTR + WATR -> BRIN + WATR (very soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ PUTR + WATR -> BRIN + WATR (very soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PUTR + ACID -> BRIN + WATR (diamine salt, fast in acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ PUTR + ACID -> BRIN + WATR (diamine salt, fast in acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PUTR + BASE -> BRIN + WATR (already protonated, slowest in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 1000))
				{
					//@ PUTR + BASE -> BRIN + WATR (already protonated, slowest in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PUTR + GLUC -> SOOT + SOOT (Maillard browning, two amino groups)
				else if (rt==PT_GLUC && parts[i].temp > 420.15f && sim->rng.chance(1, 200))
				{
					//@ PUTR + GLUC -> SOOT + SOOT (Maillard browning, two amino groups)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// PUTR + BLEA -> CO2 + SALT (chloramine oxidation, fast)
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ PUTR + BLEA -> CO2 + SALT (chloramine oxidation, fast)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PUTR + O2 -> GAS + WATR (diamine oxidase proxy toward GABA, amine proxy)
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ PUTR + O2 -> GAS + WATR (diamine oxidase proxy toward GABA, amine proxy)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PUTR + YEST -> GAS + DYST (microbial putrescine catabolism, GABA proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ PUTR + YEST -> GAS + DYST (microbial putrescine catabolism, GABA proxy)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
			}
		}
	}
	return 0;
}
