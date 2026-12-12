#include "simulation/ElementCommon.h"
// GLUT - glutamic acid powder (C5H9NO4), acidic
// amino acid. Density 1.46 g/cm3, decomposes
// ~205 C, cp ~1.3 J/g/K, sparingly soluble as free
// acid ~0.9 g/100 mL (CRC Handbook; amino-acid
// refs). Alkali salt is MSG. Formed by HUMS +
// AMMO microbial glutamate fermentation (HUMS.cpp).
// ITH powder, gates reachable.
// Reactions:
//     GLUT -> GAS + CO2 (thermal decarboxylation, GABA proxy); 1/100 above 470 K
//     GLUT + WATR -> BRIN + WATR (sparingly soluble free acid; water kept); 1/200
//     GLUT + BASE -> BRIN + WATR (monosodium glutamate, MSG proxy, fast); 1/20
//     GLUT + CALC -> BRIN + CO2 (calcium glutamate solution proxy); 1/100
//     GLUT + ACOH -> ALAN + BRIN (transamination, pyruvate proxy); 1/500
//     GLUT + YEST -> GAS + CO2 (microbial decarboxylation to GABA proxy); 1/200
//     GLUT + GLUC -> SOOT + SOOT (slowest Maillard, amino group protonated); 1/500; above 440 K
//     GLUT + BLEA -> CO2 + SALT (chloramine oxidation); 1/100
//     GLUT + CYST -> GLTH + WATR (glutathione synthesis compressed, glycine and ATP omitted); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GLUT()
{
	Identifier = "DEFAULT_PT_GLUT";
	Name = "GLUT";
	Colour = 0xF6F3EA_rgb;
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
	Description = "Glutamic acid. Alkali makes MSG proxy fast, microbes decarboxylate it to GABA proxy, slowest Maillard reactant.";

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
	if (parts[i].temp > 470.15f && sim->rng.chance(1, 100))
	{
		//@ GLUT -> GAS + CO2 (thermal decarboxylation, GABA proxy)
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
				// GLUT + WATR -> BRIN + WATR (sparingly soluble free acid; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ GLUT + WATR -> BRIN + WATR (sparingly soluble free acid; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// GLUT + BASE -> BRIN + WATR (monosodium glutamate, MSG proxy, fast)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ GLUT + BASE -> BRIN + WATR (monosodium glutamate, MSG proxy, fast)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLUT + CALC -> BRIN + CO2 (calcium glutamate solution proxy)
				else if (rt==PT_CALC && sim->rng.chance(1, 100))
				{
					//@ GLUT + CALC -> BRIN + CO2 (calcium glutamate solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// GLUT + ACOH -> ALAN + BRIN (transamination, pyruvate proxy)
				else if (rt==PT_ACOH && sim->rng.chance(1, 500))
				{
					//@ GLUT + ACOH -> ALAN + BRIN (transamination, pyruvate proxy)
					sim->part_change_type(i,x,y,PT_ALAN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// GLUT + YEST -> GAS + CO2 (microbial decarboxylation to GABA proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ GLUT + YEST -> GAS + CO2 (microbial decarboxylation to GABA proxy)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// v0.32: glutamate dehydrogenase; second YEST branch
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ GLUT + YEST -> AKET + DYST (glutamate dehydrogenase proxy to alpha-ketoglutarate)
					sim->part_change_type(i,x,y,PT_AKET);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// GLUT + GLUC -> SOOT + SOOT (slowest Maillard, amino group protonated)
				else if (rt==PT_GLUC && parts[i].temp > 440.15f && sim->rng.chance(1, 500))
				{
					//@ GLUT + GLUC -> SOOT + SOOT (slowest Maillard, amino group protonated)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// GLUT + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ GLUT + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// GLUT + CYST -> GLTH + WATR (glutathione synthesis compressed, glycine and ATP omitted)
				else if (rt==PT_CYST && sim->rng.chance(1, 100))
				{
					//@ GLUT + CYST -> GLTH + WATR (glutathione synthesis compressed, glycine and ATP omitted)
					sim->part_change_type(i,x,y,PT_GLTH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
