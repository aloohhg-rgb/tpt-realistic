#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// NYLN — nylon polyamide solid (nylon-6,6 class;
// fibres, gears, cable ties).
//
// Real properties: density ~1.14 g/cm3, cp ~1.7
// J/g/K, k ~0.25 W/m/K, melts ~260 C, decomposes
// ~350 C (polymer references). ITH solid (POLY
// precedent). Formed by compressed amide
// condensation (AMMO + ACOH, AMMO.cpp) and by PETE
// aminolysis. The amide link is the difference
// from POLY/PPRO: it hydrolyses — acid fast, steam
// slower, alkali slowest — which is why nylon
// fails in acid where PE survives:
//     NYLN + ACID -> SALT + WATR (acid hydrolysis;
//     1/100)
//     NYLN + WTRV -> OIL + WTRV (steam hydrolysis;
//     1/200 above 450 K, steam kept as steam)
//     NYLN + BASE -> SALT + WATR (alkaline
//     hydrolysis, slowest; 1/500 above 400 K)
//     NYLN (self) -> OIL + AMMO spawn (thermal
//     decomposition vents ammonia; 1/50 above 600 K)
//     NYLN + O2 -> CO2 + NO2 (burning: the nitrogen
//     leaves as NO2 proxy; 1/50 above 600 K)
//     NYLN + HSO4 -> OIL + SO2 (concentrated acid
//     dissolves/chars nylon; 1/50)
//     NYLN + FLUO -> ASH + ACID (fluorination; 1/20)
// Deliberate non-reactions: cold WATR/BRIN/TOLU
// (absorbs a little water, does not dissolve).
// Loop note: NYLN decomposition AMMO can re-form
// NYLN with ACOH, but only by spending the acid.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_NYLN()
{
	Identifier = "DEFAULT_PT_NYLN";
	Name = "NYLN";
	Colour = 0xE4D8C0_rgb;
	MenuVisible = 1;
	MenuSection = SC_SOLIDS;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.90f;
	Loss = 0.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 23;

	HeatConduct = 1;
	Description = "Nylon. Polyamide fibre: hydrolysed by acid and steam, unlike the polyolefins.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition gates in update() are
	// reachable (softening/melting not modelled).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 50))
	{
		//@ NYLN -> OIL + AMMO (decomposition)
		sim->part_change_type(i,x,y,PT_OIL);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_AMMO);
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
				// NYLN + ACID -> SALT + WATR (acid hydrolysis)
				if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ NYLN + ACID -> SALT + WATR (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// NYLN + WTRV -> OIL + WTRV (steam hydrolysis)
				else if (rt==PT_WTRV && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ NYLN + WTRV -> OIL + WTRV (steam hydrolysis)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// NYLN + BASE -> SALT + WATR (alkaline hydrolysis)
				else if (rt==PT_BASE && parts[i].temp > 400.15f && sim->rng.chance(1, 500))
				{
					//@ NYLN + BASE -> SALT + WATR (alkaline hydrolysis)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// NYLN + O2 -> CO2 + NO2 (burning)
				else if (rt==PT_O2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ NYLN + O2 -> CO2 + NO2 (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// NYLN + HSO4 -> OIL + SO2 (acid dissolution)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ NYLN + HSO4 -> OIL + SO2 (acid dissolution)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// NYLN + FLUO -> ASH + ACID (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ NYLN + FLUO -> ASH + ACID (fluorination)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
			}
		}
	}
	return 0;
}
