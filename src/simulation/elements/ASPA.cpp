#include "simulation/ElementCommon.h"
// aspartic acid powder (C4H7NO4), acidic amino
// acid, aspartame component. Density 1.66
// g/cm3, decomposes ~270 C, cp ~1.3 J/g/K,
// sparingly soluble ~0.5 g/100 mL (CRC Handbook;
// amino-acid refs). Formed by CASE + BASE
// casein hydrolysis (CASE.cpp). ITH powder.
// Reactions:
//     ASPA -> ALAN + CO2 (thermal decarboxylation, beta-alanine proxy); 1/100 above 520 K
//     ASPA + WATR -> BRIN + WATR (sparingly soluble free acid; water kept); 1/500
//     ASPA + BASE -> BRIN + WATR (sodium aspartate, fast); 1/20
//     ASPA + CALC -> BRIN + CO2 (calcium aspartate); 1/200
//     ASPA + PHEN -> BRIN + BRIN (aspartame proxy, Asp-Phe condensation); 1/200; above 350 K
//     ASPA + GLUC -> SOOT + SOOT (slow Maillard, acidic amino acid); 1/500; above 440 K
//     ASPA + YEST -> ALAN + CO2 (aspartate decarboxylase, beta-alanine proxy); 1/200
//     ASPA + BLEA -> CO2 + SALT (chloramine oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ASPA()
{
	Identifier = "DEFAULT_PT_ASPA";
	Name = "ASPA";
	Colour = 0xFAFAF5_rgb;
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
	Description = "Aspartic acid, acidic amino acid. Alkali salt fast, decarboxylates to beta-alanine proxy, aspartame with phenylalanine.";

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
		//@ ASPA -> ALAN + CO2 (thermal decarboxylation, beta-alanine proxy)
		sim->part_change_type(i,x,y,PT_ALAN);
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
				// ASPA + WATR -> BRIN + WATR (sparingly soluble free acid; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ ASPA + WATR -> BRIN + WATR (sparingly soluble free acid; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// ASPA + BASE -> BRIN + WATR (sodium aspartate, fast)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ ASPA + BASE -> BRIN + WATR (sodium aspartate, fast)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ASPA + CALC -> BRIN + CO2 (calcium aspartate)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ ASPA + CALC -> BRIN + CO2 (calcium aspartate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// ASPA + PHEN -> BRIN + BRIN (aspartame proxy, Asp-Phe condensation)
				else if (rt==PT_PHEN && parts[i].temp > 350.15f && sim->rng.chance(1, 200))
				{
					//@ ASPA + PHEN -> BRIN + BRIN (aspartame proxy, Asp-Phe condensation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ASPA + GLUC -> SOOT + SOOT (slow Maillard, acidic amino acid)
				else if (rt==PT_GLUC && parts[i].temp > 440.15f && sim->rng.chance(1, 500))
				{
					//@ ASPA + GLUC -> SOOT + SOOT (slow Maillard, acidic amino acid)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// ASPA + YEST -> ALAN + CO2 (aspartate decarboxylase, beta-alanine proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ ASPA + YEST -> ALAN + CO2 (aspartate decarboxylase, beta-alanine proxy)
					sim->part_change_type(i,x,y,PT_ALAN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// ASPA + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ ASPA + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
