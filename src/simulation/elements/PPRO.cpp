#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// PPRO — polypropylene solid, (CH2CHCH3)n
// (ropes, containers, car parts).
//
// Real properties: density ~0.90 g/cm3 (lightest
// commodity plastic), cp ~1.9 J/g/K, k ~0.22
// W/m/K, melts ~160 C, decomposes ~350-400 C
// (polymer references). ITH solid, softening not
// modelled (POLY precedent). Formed by Ziegler-
// Natta polymerisation of PRPE over TITN (PRPE.cpp,
// catalyst unconsumed). The tertiary carbon in
// every repeat unit is its weakness: ozone and
// peroxide ageing run far faster than POLY, and it
// dissolves in hot aromatic solvent (the xylene
// test that separates it from PE):
//     PPRO (self) -> OIL (pyrolysis; 1/50 above
//     620 K, below POLY's 650 K)
//     PPRO + O2 -> CO2 + WTRV (burning; 1/50 above
//     580 K)
//     PPRO + OZON -> ASH + O2 (ozone ageing; 1/200,
//     vs POLY 1/500 — tertiary C-H)
//     PPRO + PERM -> OIL + ASH (oxidative ageing
//     hot; 1/100 above 350 K)
//     PPRO + TOLU -> 2xOIL (hot-solvent dissolution;
//     1/100 above 350 K, below TOLU's 384 K boil)
//     PPRO + FLUO -> ASH + ACID (fluorination; 1/20)
//     PPRO + HSO4 -> SOOT + SO2 (hot acid charring;
//     1/200 above 450 K)
// Deliberate non-reactions: cold ACID/BASE/BRIN/
// WATR and cold TOLU (needs the heat). No loop
// risk: OIL/ASH/CO2 never become PPRO.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PPRO()
{
	Identifier = "DEFAULT_PT_PPRO";
	Name = "PPRO";
	Colour = 0xE8E2D2_rgb;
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

	Flammable = 30;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 20;

	HeatConduct = 1;
	Description = "Polypropylene. Tougher than polyethylene but ages faster in ozone and dissolves in hot solvent.";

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
	if (parts[i].temp > 620.15f && sim->rng.chance(1, 50))
	{
		//@ PPRO -> OIL (pyrolysis)
		sim->part_change_type(i,x,y,PT_OIL);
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
				// v0.22: PP/PE trilayer separator lamination/
				// stretching at room temperature, ungated (a hot
				// gate would fight SEPR's 430 K shutdown gate).
				if (rt==PT_POLY && sim->rng.chance(1, 200))
				{
					//@ PPRO + POLY -> 2xSEPR (separator lamination)
					sim->part_change_type(i,x,y,PT_SEPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SEPR);
					return 0;
				}
				// PPRO + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 580.15f && sim->rng.chance(1, 50))
				{
					//@ PPRO + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// PPRO + OZON -> ASH + O2 (ozone ageing)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ PPRO + OZON -> ASH + O2 (ozone ageing)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// PPRO + PERM -> OIL + ASH (oxidative ageing)
				else if (rt==PT_PERM && parts[i].temp > 350.15f && sim->rng.chance(1, 100))
				{
					//@ PPRO + PERM -> OIL + ASH (oxidative ageing)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// PPRO + TOLU -> 2xOIL (hot solvent)
				else if (rt==PT_TOLU && parts[i].temp > 350.15f && sim->rng.chance(1, 100))
				{
					//@ PPRO + TOLU -> 2xOIL (hot solvent)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// PPRO + FLUO -> ASH + ACID (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ PPRO + FLUO -> ASH + ACID (fluorination)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// PPRO + HSO4 -> SOOT + SO2 (hot acid charring)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ PPRO + HSO4 -> SOOT + SO2 (hot acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
