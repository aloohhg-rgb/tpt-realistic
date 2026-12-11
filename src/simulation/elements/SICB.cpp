#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SICB — silicon carbide (SiC, carborundum),
// abrasive, heating-element and refractory ceramic.
//
// Real properties: density ~3.21 g/cm3, cp ~0.69
// J/g/K, k ~120 W/m/K (ceramic that conducts heat
// like a metal), decomposes ~2700 C without
// melting — ITH (CRC Handbook). Formed in
// SAND.cpp by the Acheson process: SAND + GRPH
// above 1800 K -> SICB + CMON. Resists ordinary
// acids (deliberate non-reaction with cold ACID/
// HNO3/BRIN); fails to oxidation (protective
// silica scale), steam, fluorine, chlorination
// (which leaves porous carbon — GRPH), molten
// alkali and lime slag:
//     SICB + O2 -> SAND + CO2 (passive oxidation;
//     1/100 above 1200 K)
//     SICB + WTRV -> SAND + H2 (steam oxidation;
//     1/100 above 1200 K)
//     SICB + FLUO -> SALT + ASH (1/20)
//     SICB + CHLO -> SALT + GRPH (chlorination
//     leaves carbon; 1/50 above 900 K)
//     SICB + BASE -> SALT + ASH (molten alkali;
//     1/100 above 600 K)
//     SICB + HSO4 -> SAND + SO2 (hot conc. acid,
//     slow; 1/200 above 600 K)
//     SICB + CAO -> CNCR + CMON (lime slag;
//     1/100 above 1300 K)
// GRPH from chlorination can re-form SICB only
// with SAND above 1800 K: energy-costly, no loop.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SICB()
{
	Identifier = "DEFAULT_PT_SICB";
	Name = "SICB";
	Colour = 0x2E4A3A_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 1;
	Hardness = 1;

	Weight = 70;

	HeatConduct = 80;
	Description = "Silicon carbide. Abrasive and refractory; oxidises to a silica scale, resists ordinary acid.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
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
				// SICB + O2 -> SAND + CO2 (passive oxidation)
				if (rt==PT_O2 && parts[i].temp > 1200.15f && sim->rng.chance(1, 100))
				{
					//@ SICB + O2 -> SAND + CO2 (passive oxidation)
					sim->part_change_type(i,x,y,PT_SAND);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// SICB + WTRV -> SAND + H2 (steam oxidation)
				else if (rt==PT_WTRV && parts[i].temp > 1200.15f && sim->rng.chance(1, 100))
				{
					//@ SICB + WTRV -> SAND + H2 (steam oxidation)
					sim->part_change_type(i,x,y,PT_SAND);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// SICB + FLUO -> SALT + ASH (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ SICB + FLUO -> SALT + ASH (fluorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// SICB + CHLO -> SALT + GRPH (chlorination carbon)
				else if (rt==PT_CHLO && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ SICB + CHLO -> SALT + GRPH (chlorination carbon)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GRPH);
					return 0;
				}
				// SICB + BASE -> SALT + ASH (molten alkali attack)
				else if (rt==PT_BASE && parts[i].temp > 600.15f && sim->rng.chance(1, 100))
				{
					//@ SICB + BASE -> SALT + ASH (molten alkali attack)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// SICB + HSO4 -> SAND + SO2 (hot conc. acid)
				else if (rt==PT_HSO4 && parts[i].temp > 600.15f && sim->rng.chance(1, 200))
				{
					//@ SICB + HSO4 -> SAND + SO2 (hot conc. acid)
					sim->part_change_type(i,x,y,PT_SAND);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// SICB + CAO -> CNCR + CMON (lime slag)
				else if (rt==PT_CAO && parts[i].temp > 1300.15f && sim->rng.chance(1, 100))
				{
					//@ SICB + CAO -> CNCR + CMON (lime slag)
					sim->part_change_type(i,x,y,PT_CNCR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CMON);
					return 0;
				}
			}
		}
	}
	return 0;
}
