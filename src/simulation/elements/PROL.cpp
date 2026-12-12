#include "simulation/ElementCommon.h"
// proline powder (C5H9NO2), secondary-amine
// amino acid, abundant in collagen. Density
// 1.35 g/cm3, decomposes ~221 C, cp ~1.3 J/g/K,
// extremely soluble ~162 g/100 mL (CRC Handbook;
// amino-acid refs). Formed by GELT + BASE
// collagen hydrolysis (GELT.cpp). ITH powder.
// Reactions:
//     PROL -> GAS + CO2 (thermal decarboxylation, pyrrolidine proxy); 1/100 above 470 K
//     PROL + WATR -> BRIN + WATR (most soluble amino acid; water kept); 1/10
//     PROL + ETOH -> BRIN + BRIN (soluble in ethanol, unlike most amino acids); 1/50
//     PROL + GLUC -> SOOT + SOOT (slowest Maillard, secondary amine); 1/1000; above 450 K
//     PROL + HPOX -> BRIN + WATR (hydroxylation, hydroxyproline proxy); 1/200
//     PROL + BLEA -> CO2 + SALT (slow chloramine oxidation, secondary amine); 1/500
//     PROL + ACID -> BRIN + WATR (proline hydrochloride); 1/100
//     PROL + BASE -> BRIN + WATR (sodium prolinate); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PROL()
{
	Identifier = "DEFAULT_PT_PROL";
	Name = "PROL";
	Colour = 0xFFFFFF_rgb;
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
	Description = "Proline, secondary-amine amino acid. Most soluble amino acid, slowest Maillard, collagen-rich.";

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
		//@ PROL -> GAS + CO2 (thermal decarboxylation, pyrrolidine proxy)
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
				// PROL + WATR -> BRIN + WATR (most soluble amino acid; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 10))
				{
					//@ PROL + WATR -> BRIN + WATR (most soluble amino acid; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// PROL + ETOH -> BRIN + BRIN (soluble in ethanol, unlike most amino acids)
				else if (rt==PT_ETOH && sim->rng.chance(1, 50))
				{
					//@ PROL + ETOH -> BRIN + BRIN (soluble in ethanol, unlike most amino acids)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// PROL + GLUC -> SOOT + SOOT (slowest Maillard, secondary amine)
				else if (rt==PT_GLUC && parts[i].temp > 450.15f && sim->rng.chance(1, 1000))
				{
					//@ PROL + GLUC -> SOOT + SOOT (slowest Maillard, secondary amine)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// PROL + HPOX -> BRIN + WATR (hydroxylation, hydroxyproline proxy)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ PROL + HPOX -> BRIN + WATR (hydroxylation, hydroxyproline proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PROL + BLEA -> CO2 + SALT (slow chloramine oxidation, secondary amine)
				else if (rt==PT_BLEA && sim->rng.chance(1, 500))
				{
					//@ PROL + BLEA -> CO2 + SALT (slow chloramine oxidation, secondary amine)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PROL + ACID -> BRIN + WATR (proline hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ PROL + ACID -> BRIN + WATR (proline hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PROL + BASE -> BRIN + WATR (sodium prolinate)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ PROL + BASE -> BRIN + WATR (sodium prolinate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
