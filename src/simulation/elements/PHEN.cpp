#include "simulation/ElementCommon.h"
// phenylalanine powder (C9H11NO2), aromatic
// hydrophobic amino acid. Density 1.29 g/cm3,
// decomposes ~283 C, cp ~1.3 J/g/K, soluble
// ~3 g/100 mL (CRC Handbook; amino-acid refs).
// Formed by ETOH + SEED seed-protein extraction
// (ETOH.cpp). ITH powder, gates reachable.
// Reactions:
//     PHEN -> GAS + CO2 (thermal decarboxylation, phenethylamine proxy); 1/100 above 530 K
//     PHEN + WATR -> BRIN + WATR (sparingly soluble; water kept); 1/200
//     PHEN + BASE -> BRIN + WATR (sodium phenylalaninate); 1/200
//     PHEN + ACID -> BRIN + WATR (phenylalanine hydrochloride); 1/200
//     PHEN + GLUC -> SOOT + SOOT (Maillard browning with glucose); 1/200; above 440 K
//     PHEN + BLEA -> CO2 + SALT (chloramine oxidation); 1/100
//     PHEN + OZON -> ACOH + O2 (aromatic ring ozonolysis); 1/200
//     PHEN + ETOH -> BRIN + BRIN (slightly soluble in ethanol); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PHEN()
{
	Identifier = "DEFAULT_PT_PHEN";
	Name = "PHEN";
	Colour = 0xF5F0E6_rgb;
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

	Weight = 45;

	HeatConduct = 1;
	Description = "Phenylalanine, aromatic amino acid. Sparingly soluble, ozonolysis of the ring, Maillard browning.";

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
	if (parts[i].temp > 530.15f && sim->rng.chance(1, 100))
	{
		//@ PHEN -> GAS + CO2 (thermal decarboxylation, phenethylamine proxy)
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
				// PHEN + WATR -> BRIN + WATR (sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ PHEN + WATR -> BRIN + WATR (sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// PHEN + BASE -> BRIN + WATR (sodium phenylalaninate)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ PHEN + BASE -> BRIN + WATR (sodium phenylalaninate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PHEN + ACID -> BRIN + WATR (phenylalanine hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ PHEN + ACID -> BRIN + WATR (phenylalanine hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PHEN + GLUC -> SOOT + SOOT (Maillard browning with glucose)
				else if (rt==PT_GLUC && parts[i].temp > 440.15f && sim->rng.chance(1, 200))
				{
					//@ PHEN + GLUC -> SOOT + SOOT (Maillard browning with glucose)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// PHEN + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ PHEN + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PHEN + OZON -> ACOH + O2 (aromatic ring ozonolysis)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ PHEN + OZON -> ACOH + O2 (aromatic ring ozonolysis)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// PHEN + ETOH -> BRIN + BRIN (slightly soluble in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 500))
				{
					//@ PHEN + ETOH -> BRIN + BRIN (slightly soluble in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
			}
		}
	}
	return 0;
}
