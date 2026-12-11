#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// CELL — cellulose powder/pulp, (C6H10O5)n, the
// structural polymer of plant cell walls and the
// feedstock of paper and textiles.
//
// Real properties: fibre density ~1.5 g/cm3, cp
// ~1.3 J/g/K, k ~0.1 W/m/K (bulk pulp lower),
// decomposes ~300-350 C without melting (polymer
// references; CRC Handbook). ITH powder (GLUC/POLY
// precedent) so decomposition gates are reachable.
// Formed by kraft pulping of SAWD in hot BASE
// (SAWD.cpp). Hydrolysis cuts the glycosidic bonds
// back to glucose; concentrated acid dehydrates it
// to carbon; bleached pulp is pressed to paper:
//     CELL (self) -> OIL + CO2 spawn (pyrolysis
//     volatiles, levoglucosan proxy; 1/50 >600 K)
//     CELL + O2 -> CO2 + WTRV (burning; 1/50 >550 K)
//     CELL + ACID -> GLUC + WATR (acid hydrolysis;
//     1/100 above 350 K)
//     CELL + HSO4 -> SOOT + SO2 (concentrated-acid
//     charring, works cold; 1/50)
//     CELL + BASE -> SALT + GLUC (hot alkaline
//     degradation, very slow; 1/500 above 400 K)
//     CELL + BLEA -> PAPR + WATR (bleached pulp
//     pressed to paper, compressed; 1/100)
//     CELL + OZON -> ASH + O2 (oxidative ageing;
//     1/200)
//     CELL + PERM -> ASH + SALT (permanganate
//     oxidation; 1/200)
// Deliberate non-reactions: cold WATR/BRIN (pulp
// swells, does not dissolve), cold BASE (alkali
// swells cellulose — mercerisation — degradation
// needs heat). Loop: CELL -> PAPR spends BLEA;
// PAPR soaking back to CELL cannot cycle free.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CELL()
{
	Identifier = "DEFAULT_PT_CELL";
	Name = "CELL";
	Colour = 0xEDE6D0_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 22;

	HeatConduct = 1;
	Description = "Cellulose pulp. Kraft-pulped from sawdust; bleaches to paper, hydrolyses to glucose, chars in acid.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition gates in update() are
	// reachable (no clean melt for natural polymers).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 50))
	{
		//@ CELL -> OIL + CO2 (pyrolysis)
		sim->part_change_type(i,x,y,PT_OIL);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_CO2);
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
				// CELL + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 50))
				{
					//@ CELL + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// CELL + ACID -> GLUC + WATR (acid hydrolysis)
				else if (rt==PT_ACID && parts[i].temp > 350.15f && sim->rng.chance(1, 100))
				{
					//@ CELL + ACID -> GLUC + WATR (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CELL + HSO4 -> SOOT + SO2 (acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ CELL + HSO4 -> SOOT + SO2 (acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// CELL + BASE -> SALT + GLUC (alkaline degradation)
				else if (rt==PT_BASE && parts[i].temp > 400.15f && sim->rng.chance(1, 500))
				{
					//@ CELL + BASE -> SALT + GLUC (alkaline degradation)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLUC);
					return 0;
				}
				// CELL + BLEA -> PAPR + WATR (bleached pulp to paper)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ CELL + BLEA -> PAPR + WATR (bleached pulp to paper)
					sim->part_change_type(i,x,y,PT_PAPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CELL + OZON -> ASH + O2 (oxidative ageing)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ CELL + OZON -> ASH + O2 (oxidative ageing)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// CELL + PERM -> ASH + SALT (permanganate oxidation)
				else if (rt==PT_PERM && sim->rng.chance(1, 200))
				{
					//@ CELL + PERM -> ASH + SALT (permanganate oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
