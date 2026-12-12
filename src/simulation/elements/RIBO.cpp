#include "simulation/ElementCommon.h"
// ribose powder (C5H10O5), RNA pentose sugar.
// Density ~1.68 g/cm3, mp ~95 C, cp ~1.3 J/g/K,
// very soluble in water (CRC Handbook; sugar
// references). Formed by GLUC + HPOX oxidative
// pentose-phosphate proxy (GLUC.cpp). Melting
// compressed out; ITH powder, gates reachable.
// Reactions:
//     RIBO -> SOOT + WTRV (caramelisation and charring); 1/100 above 420 K
//     RIBO + WATR -> BRIN + WATR (very soluble; water kept); 1/20
//     RIBO + YEST -> ETOH + YEST (pentose fermentation, slow; yeast kept); 1/500
//     RIBO + YEST -> DEOX + DYST (ribonucleotide reductase proxy to deoxyribose; second YEST branch); 1/500
//     RIBO + ADEN -> BRIN + BRIN (adenosine nucleoside proxy, warm condensation); 1/500; above 320 K
//     RIBO + ACID -> ACOH + WATR (acid dehydration to furfural proxy, pentose test); 1/100
//     RIBO + GLYN -> SOOT + SOOT (Maillard browning, ribose is the most reactive sugar); 1/50; above 400 K
//     RIBO + HPOX -> CO2 + WATR (peroxide oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_RIBO()
{
	Identifier = "DEFAULT_PT_RIBO";
	Name = "RIBO";
	Colour = 0xE8A81C_rgb;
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
	Description = "Ribose, RNA pentose sugar. Very soluble, acid dehydration to furfural proxy, fastest Maillard sugar.";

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
		//@ RIBO -> SOOT + WTRV (caramelisation and charring)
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
				// RIBO + WATR -> BRIN + WATR (very soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ RIBO + WATR -> BRIN + WATR (very soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// RIBO + YEST -> ETOH + YEST (pentose fermentation, slow; yeast kept)
				else if (rt==PT_YEST && sim->rng.chance(1, 500))
				{
					//@ RIBO + YEST -> ETOH + YEST (pentose fermentation, slow; yeast kept)
					sim->part_change_type(i,x,y,PT_ETOH);
					return 0;
				}
				// RIBO + YEST -> DEOX + DYST (ribonucleotide reductase proxy to deoxyribose; second YEST branch)
				else if (rt==PT_YEST && sim->rng.chance(1, 20))
				{
					//@ RIBO + YEST -> DEOX + DYST (ribonucleotide reductase proxy to deoxyribose; second YEST branch)
					sim->part_change_type(i,x,y,PT_DEOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// RIBO + ADEN -> BRIN + BRIN (adenosine nucleoside proxy, warm condensation)
				else if (rt==PT_ADEN && parts[i].temp > 320.15f && sim->rng.chance(1, 500))
				{
					//@ RIBO + ADEN -> BRIN + BRIN (adenosine nucleoside proxy, warm condensation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// RIBO + ACID -> ACOH + WATR (acid dehydration to furfural proxy, pentose test)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ RIBO + ACID -> ACOH + WATR (acid dehydration to furfural proxy, pentose test)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// RIBO + GLYN -> SOOT + SOOT (Maillard browning, ribose is the most reactive sugar)
				else if (rt==PT_GLYN && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ RIBO + GLYN -> SOOT + SOOT (Maillard browning, ribose is the most reactive sugar)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// RIBO + HPOX -> CO2 + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ RIBO + HPOX -> CO2 + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
