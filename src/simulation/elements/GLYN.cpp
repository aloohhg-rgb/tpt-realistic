#include "simulation/ElementCommon.h"
// GLYN - glycine powder (C2H5NO2), simplest amino
// acid, ~1/3 of gelatin residues. Density 1.61
// g/cm3, decomposes ~290 C, cp ~1.2 J/g/K, soluble
// ~25 g/100 mL (CRC Handbook; amino-acid refs).
// Formed by GELT + ACID gelatin hydrolysis
// (GELT.cpp). ITH powder, gates reachable.
// Reactions:
//     GLYN -> GAS + CO2 (thermal decarboxylation, methylamine proxy); 1/100 above 520 K
//     GLYN + WATR -> BRIN + WATR (dissolves readily; water kept); 1/50
//     GLYN + BASE -> BRIN + WATR (sodium glycinate); 1/100
//     GLYN + COPR -> BRIN + BRIN (copper glycinate chelate solution proxy); 1/100
//     GLYN + GLUC -> SOOT + SOOT (Maillard browning with glucose); 1/100; above 420 K
//     GLYN + GLYN -> GELT + WATR (peptide condensation, diketopiperazine proxy); 1/200; above 400 K
//     GLYN + BLEA -> CO2 + SALT (chloramine oxidation); 1/100
//     GLYN + ACID -> BRIN + WATR (glycine hydrochloride solution); 1/200
//     GLYN + ARGN -> CREA + ORNI (AGAT plus methylation compressed, creatine synthesis); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GLYN()
{
	Identifier = "DEFAULT_PT_GLYN";
	Name = "GLYN";
	Colour = 0xF8F5EE_rgb;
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

	Weight = 35;

	HeatConduct = 1;
	Description = "Glycine, simplest amino acid. Chelates copper, Maillard browning, peptide condensation when hot.";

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
		//@ GLYN -> GAS + CO2 (thermal decarboxylation, methylamine proxy)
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
				// GLYN + WATR -> BRIN + WATR (dissolves readily; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ GLYN + WATR -> BRIN + WATR (dissolves readily; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// GLYN + BASE -> BRIN + WATR (sodium glycinate)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ GLYN + BASE -> BRIN + WATR (sodium glycinate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLYN + COPR -> BRIN + BRIN (copper glycinate chelate solution proxy)
				else if (rt==PT_COPR && sim->rng.chance(1, 100))
				{
					//@ GLYN + COPR -> BRIN + BRIN (copper glycinate chelate solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// GLYN + GLUC -> SOOT + SOOT (Maillard browning with glucose)
				else if (rt==PT_GLUC && parts[i].temp > 420.15f && sim->rng.chance(1, 100))
				{
					//@ GLYN + GLUC -> SOOT + SOOT (Maillard browning with glucose)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// GLYN + GLYN -> GELT + WATR (peptide condensation, diketopiperazine proxy)
				else if (rt==PT_GLYN && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ GLYN + GLYN -> GELT + WATR (peptide condensation, diketopiperazine proxy)
					sim->part_change_type(i,x,y,PT_GELT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLYN + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ GLYN + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// GLYN + ACID -> BRIN + WATR (glycine hydrochloride solution)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ GLYN + ACID -> BRIN + WATR (glycine hydrochloride solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLYN + ARGN -> CREA + ORNI (AGAT plus methylation compressed, creatine synthesis)
				else if (rt==PT_ARGN && sim->rng.chance(1, 100))
				{
					//@ GLYN + ARGN -> CREA + ORNI (AGAT plus methylation compressed, creatine synthesis)
					sim->part_change_type(i,x,y,PT_CREA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ORNI);
					return 0;
				}
			}
		}
	}
	return 0;
}
