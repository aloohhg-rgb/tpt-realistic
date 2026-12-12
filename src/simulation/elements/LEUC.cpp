#include "simulation/ElementCommon.h"
// leucine powder (C6H13NO2), branched-chain
// hydrophobic amino acid. Density 1.29 g/cm3,
// decomposes ~293 C, cp ~1.4 J/g/K, soluble
// ~2.2 g/100 mL (CRC Handbook; amino-acid refs).
// Formed by CASE + ACID casein hydrolysis
// (CASE.cpp). ITH powder, gates reachable.
// Reactions:
//     LEUC -> GAS + CO2 (thermal decarboxylation, isoamylamine proxy); 1/100 above 530 K
//     LEUC + WATR -> BRIN + WATR (sparingly soluble; water kept); 1/200
//     LEUC + YEST -> ETOH + CO2 (Ehrlich pathway, isoamyl alcohol proxy); 1/200
//     LEUC + ETOH -> BRIN + BRIN (hydrophobic side chain dissolves in ethanol); 1/200
//     LEUC + GLUC -> SOOT + SOOT (Maillard browning with glucose); 1/200; above 440 K
//     LEUC + O2 -> CO2 + WTRV (burning, window below self gate); 1/200; above 500 K
//     LEUC + BASE -> BRIN + WATR (sodium leucinate); 1/200
//     LEUC + BLEA -> CO2 + SALT (chloramine oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LEUC()
{
	Identifier = "DEFAULT_PT_LEUC";
	Name = "LEUC";
	Colour = 0xFAF7EE_rgb;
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
	Description = "Leucine, branched-chain amino acid. Yeast Ehrlich pathway gives fusel alcohol proxy.";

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
		//@ LEUC -> GAS + CO2 (thermal decarboxylation, isoamylamine proxy)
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
				// LEUC + WATR -> BRIN + WATR (sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ LEUC + WATR -> BRIN + WATR (sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// LEUC + YEST -> ETOH + CO2 (Ehrlich pathway, isoamyl alcohol proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ LEUC + YEST -> ETOH + CO2 (Ehrlich pathway, isoamyl alcohol proxy)
					sim->part_change_type(i,x,y,PT_ETOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// LEUC + ETOH -> BRIN + BRIN (hydrophobic side chain dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ LEUC + ETOH -> BRIN + BRIN (hydrophobic side chain dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LEUC + GLUC -> SOOT + SOOT (Maillard browning with glucose)
				else if (rt==PT_GLUC && parts[i].temp > 440.15f && sim->rng.chance(1, 200))
				{
					//@ LEUC + GLUC -> SOOT + SOOT (Maillard browning with glucose)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// LEUC + O2 -> CO2 + WTRV (burning, window below self gate)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 200))
				{
					//@ LEUC + O2 -> CO2 + WTRV (burning, window below self gate)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// LEUC + BASE -> BRIN + WATR (sodium leucinate)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ LEUC + BASE -> BRIN + WATR (sodium leucinate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LEUC + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ LEUC + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
