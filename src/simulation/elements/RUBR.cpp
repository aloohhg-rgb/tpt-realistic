#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// RUBR — natural rubber solid (cis-1,4-
// polyisoprene; tyres, seals, gloves).
//
// Real properties: density ~0.92 g/cm3, cp ~1.9
// J/g/K, k ~0.15 W/m/K, decomposes ~300 C
// (polymer references). ITH solid (POLY
// precedent). Seeded element (latex tapping and
// coagulation compressed out; FELS precedent).
// Every repeat unit carries a double bond, so
// rubber is the ozone-fragile elastomer — the
// opposite end of the ageing ladder from POLY —
// and sulfur crosslinks it (vulcanisation, the
// partner SULF is consumed into the network, ASH
// filler proxy, the RUBR particle itself stays):
//     RUBR + SULF -> RUBR + ASH (vulcanisation;
//     1/50 above 400 K)
//     RUBR + OZON -> ASH + O2 (ozonolysis cracking;
//     1/20, fastest of the polymers)
//     RUBR + TOLU -> 2xOIL (solvent swelling/
//     dissolution of unvulcanised rubber; 1/50)
//     RUBR + CHLO -> PVCL + ACID (chlorinated
//     rubber, PVCL proxy; 1/100)
//     RUBR + PERM -> OIL + ASH (oxidative ageing;
//     1/50 above 350 K)
//     RUBR + O2 -> CO2 + SOOT (burning, sooty; 1/50
//     above 550 K)
//     RUBR + HSO4 -> SOOT + SO2 (hot acid charring;
//     1/200 above 400 K)
// Deliberate non-reactions: WATR/BRIN/cold ACID/
// BASE (seals and gloves). No loop risk.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_RUBR()
{
	Identifier = "DEFAULT_PT_RUBR";
	Name = "RUBR";
	Colour = 0x2E2A28_rgb;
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

	Flammable = 40;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 21;

	HeatConduct = 1;
	Description = "Natural rubber. Vulcanises with hot sulfur, cracks fast in ozone, swells in solvents.";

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
				// RUBR + SULF -> RUBR + ASH (vulcanisation)
				if (rt==PT_SULF && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ RUBR + SULF -> RUBR + ASH (vulcanisation)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// RUBR + OZON -> ASH + O2 (ozonolysis cracking)
				else if (rt==PT_OZON && sim->rng.chance(1, 20))
				{
					//@ RUBR + OZON -> ASH + O2 (ozonolysis cracking)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// RUBR + TOLU -> 2xOIL (solvent swelling)
				else if (rt==PT_TOLU && sim->rng.chance(1, 50))
				{
					//@ RUBR + TOLU -> 2xOIL (solvent swelling)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// RUBR + CHLO -> PVCL + ACID (chlorinated rubber)
				else if (rt==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ RUBR + CHLO -> PVCL + ACID (chlorinated rubber)
					sim->part_change_type(i,x,y,PT_PVCL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// RUBR + PERM -> OIL + ASH (oxidative ageing)
				else if (rt==PT_PERM && parts[i].temp > 350.15f && sim->rng.chance(1, 50))
				{
					//@ RUBR + PERM -> OIL + ASH (oxidative ageing)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// RUBR + O2 -> CO2 + SOOT (burning)
				else if (rt==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 50))
				{
					//@ RUBR + O2 -> CO2 + SOOT (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// RUBR + HSO4 -> SOOT + SO2 (hot acid charring)
				else if (rt==PT_HSO4 && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ RUBR + HSO4 -> SOOT + SO2 (hot acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Rubber swells and dissolves in benzene.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BENZ) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ RUBR + BENZ -> GOO + GOO
				sim->part_change_type(i,x,y,PT_GOO);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GOO);
				return 0;
			}
		}
	}
	return 0;
}
