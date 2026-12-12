#include "simulation/ElementCommon.h"
// valine powder (C5H11NO2), branched-chain
// hydrophobic amino acid. Density 1.32 g/cm3,
// decomposes ~315 C, cp ~1.4 J/g/K, soluble
// ~8.8 g/100 mL (CRC Handbook; amino-acid refs).
// Formed by WOOL + BASE keratin hydrolysis
// (WOOL.cpp). ITH powder, gates reachable.
// Reactions:
//     VALN -> GAS + CO2 (thermal decarboxylation, isobutylamine proxy); 1/100 above 560 K
//     VALN + WATR -> BRIN + WATR (dissolves; water kept); 1/100
//     VALN + ETOH -> BRIN + BRIN (hydrophobic side chain dissolves in ethanol); 1/200
//     VALN + GLUC -> SOOT + SOOT (slow Maillard, hydrophobic amino acid); 1/500; above 450 K
//     VALN + O2 -> CO2 + WTRV (burning, window below self gate); 1/200; above 520 K
//     VALN + BASE -> BRIN + WATR (sodium valinate); 1/200
//     VALN + ACID -> BRIN + WATR (valine hydrochloride); 1/200
//     VALN + BLEA -> CO2 + SALT (chloramine oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_VALN()
{
	Identifier = "DEFAULT_PT_VALN";
	Name = "VALN";
	Colour = 0xF5F5F5_rgb;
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
	Description = "Valine, branched-chain amino acid. Hydrophobic, slow Maillard, burns below its decomposition gate.";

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
	if (parts[i].temp > 560.15f && sim->rng.chance(1, 100))
	{
		//@ VALN -> GAS + CO2 (thermal decarboxylation, isobutylamine proxy)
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
				// VALN + WATR -> BRIN + WATR (dissolves; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ VALN + WATR -> BRIN + WATR (dissolves; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// VALN + ETOH -> BRIN + BRIN (hydrophobic side chain dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ VALN + ETOH -> BRIN + BRIN (hydrophobic side chain dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// VALN + GLUC -> SOOT + SOOT (slow Maillard, hydrophobic amino acid)
				else if (rt==PT_GLUC && parts[i].temp > 450.15f && sim->rng.chance(1, 500))
				{
					//@ VALN + GLUC -> SOOT + SOOT (slow Maillard, hydrophobic amino acid)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// VALN + O2 -> CO2 + WTRV (burning, window below self gate)
				else if (rt==PT_O2 && parts[i].temp > 520.15f && sim->rng.chance(1, 200))
				{
					//@ VALN + O2 -> CO2 + WTRV (burning, window below self gate)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// VALN + BASE -> BRIN + WATR (sodium valinate)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ VALN + BASE -> BRIN + WATR (sodium valinate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// VALN + ACID -> BRIN + WATR (valine hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ VALN + ACID -> BRIN + WATR (valine hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// VALN + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ VALN + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
