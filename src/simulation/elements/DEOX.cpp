#include "simulation/ElementCommon.h"
// deoxyribose powder (C5H10O4), DNA pentose
// sugar, no 2'-OH. Density ~1.5 g/cm3, mp ~91 C,
// cp ~1.3 J/g/K, very soluble (CRC Handbook;
// sugar references). Formed by RIBO + YEST
// ribonucleotide reductase proxy (RIBO.cpp).
// Melting compressed out; ITH powder.
// Reactions:
//     DEOX -> SOOT + WTRV (caramelisation and charring); 1/100 above 420 K
//     DEOX + WATR -> BRIN + WATR (very soluble; water kept); 1/20
//     DEOX + YEST -> ETOH + YEST (pentose fermentation, slowest, no 2-prime OH; yeast kept); 1/1000
//     DEOX + ACID -> ACOH + WATR (acid dehydration, Dische reaction proxy); 1/100
//     DEOX + BASE -> BRIN + WATR (alkaline isomerisation, deoxyribulose proxy); 1/200
//     DEOX + CYTS -> BRIN + BRIN (deoxycytidine nucleoside proxy, warm condensation); 1/500; above 320 K
//     DEOX + GLYN -> SOOT + SOOT (Maillard browning, slower than ribose); 1/200; above 400 K
//     DEOX + HPOX -> CO2 + WATR (peroxide oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_DEOX()
{
	Identifier = "DEFAULT_PT_DEOX";
	Name = "DEOX";
	Colour = 0xFAF0DC_rgb;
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
	Description = "Deoxyribose, DNA pentose sugar. No 2-prime hydroxyl: slower Maillard and fermentation than ribose.";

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
	if (parts[i].temp > 420.15f && sim->rng.chance(1, 100))
	{
		//@ DEOX -> SOOT + WTRV (caramelisation and charring)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_WTRV);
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
				// DEOX + WATR -> BRIN + WATR (very soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ DEOX + WATR -> BRIN + WATR (very soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// DEOX + YEST -> ETOH + YEST (pentose fermentation, slowest, no 2-prime OH; yeast kept)
				else if (rt==PT_YEST && sim->rng.chance(1, 1000))
				{
					//@ DEOX + YEST -> ETOH + YEST (pentose fermentation, slowest, no 2-prime OH; yeast kept)
					sim->part_change_type(i,x,y,PT_ETOH);
					return 0;
				}
				// DEOX + ACID -> ACOH + WATR (acid dehydration, Dische reaction proxy)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ DEOX + ACID -> ACOH + WATR (acid dehydration, Dische reaction proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// DEOX + BASE -> BRIN + WATR (alkaline isomerisation, deoxyribulose proxy)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ DEOX + BASE -> BRIN + WATR (alkaline isomerisation, deoxyribulose proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// DEOX + CYTS -> BRIN + BRIN (deoxycytidine nucleoside proxy, warm condensation)
				else if (rt==PT_CYTS && parts[i].temp > 320.15f && sim->rng.chance(1, 500))
				{
					//@ DEOX + CYTS -> BRIN + BRIN (deoxycytidine nucleoside proxy, warm condensation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// DEOX + GLYN -> SOOT + SOOT (Maillard browning, slower than ribose)
				else if (rt==PT_GLYN && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ DEOX + GLYN -> SOOT + SOOT (Maillard browning, slower than ribose)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// DEOX + HPOX -> CO2 + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ DEOX + HPOX -> CO2 + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
