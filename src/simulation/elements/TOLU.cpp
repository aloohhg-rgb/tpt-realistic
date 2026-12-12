#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// TOLU — toluene liquid (C6H5CH3, methylbenzene).
//
// Real properties: density ~0.867 g/cm3 (floats on
// water, immiscible), boiling point 110.6 C (384 K),
// specific heat ~1.70 J/g/K, flash point 4 C,
// auto-ignition ~480 C (CRC Handbook; NIST Chemistry
// WebBook). Paint thinner and TNT feedstock. Burns
// through the generic Flammable path; no auto-ignition
// branch (753 K is unreachable for a liquid boiling at
// 384 K — the BENZ precedent). The methyl group is the
// difference from BENZ:
//     Hot PERM oxidises the side chain to benzoic acid
//     (OIL + ASH; 1/50 above 330 K, below the boil —
//     the reaction BENZ famously refuses, v0.13)
//     Nitration toward TNT (OIL + WATR; 1/100, the
//     H2SO4 catalyst compressed out)
//     Side-chain halogenation (light compressed out):
//     BROM and CHLO both give OIL + ACID at 1/100.
//     Sulfonation hot (OIL + WATR; 1/200 above 340 K,
//     below the 384 K boil). FLUO destroys it
//     (SOOT + ACID, +80 K capped; 1/20). As a solvent
//     it dissolves wax (both OIL; 1/50). Deliberate
//     non-reaction: WATR (immiscible, Weight). No loop
//     risk: OIL, ASH, WATR, ACID and SOOT never become
//     TOLU.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_TOLU()
{
	Identifier = "DEFAULT_PT_TOLU";
	Name = "TOLU";
	Colour = 0xE4EBE6_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 9;

	HeatConduct = 1;
	Description = "Toluene. Aromatic solvent; permanganate oxidises its methyl group (unlike benzene), nitration leads toward TNT.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 383.75f;
	HighTemperatureTransition = PT_GAS; //@ TOLU -> GAS (boiling);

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
				// TOLU + PERM -> OIL + ASH (side-chain oxidation, unlike BENZ)
				if (rt==PT_PERM && parts[i].temp > 330.15f && sim->rng.chance(1, 50))
				{
					//@ TOLU + PERM -> OIL + ASH (side-chain oxidation, unlike BENZ)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// TOLU + HNO3 -> OIL + WATR (nitration)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 100))
				{
					//@ TOLU + HNO3 -> OIL + WATR (nitration)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TOLU + BROM -> OIL + ACID (benzyl bromide)
				else if (rt==PT_BROM && sim->rng.chance(1, 100))
				{
					//@ TOLU + BROM -> OIL + ACID (benzyl bromide)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// TOLU + CHLO -> OIL + ACID (benzyl chloride)
				else if (rt==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ TOLU + CHLO -> OIL + ACID (benzyl chloride)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// TOLU + HSO4 -> OIL + WATR (sulfonation)
				else if (rt==PT_HSO4 && parts[i].temp > 340.15f && sim->rng.chance(1, 200))
				{
					//@ TOLU + HSO4 -> OIL + WATR (sulfonation)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TOLU + FLUO -> SOOT + ACID
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ TOLU + FLUO -> SOOT + ACID
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					parts[i].temp = std::min(parts[i].temp + 80.0f, 450.0f);
					return 0;
				}
				// TOLU + WAX -> 2xOIL (dissolving)
				else if (rt==PT_WAX && sim->rng.chance(1, 50))
				{
					//@ TOLU + WAX -> 2xOIL (dissolving)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// TOLU + O2 -> PETE + WATR (oxidation/polycondensation chain, compressed)
				else if (rt==PT_O2 && parts[i].temp > 350.15f && sim->rng.chance(1, 200))
				{
					//@ TOLU + O2 -> PETE + WATR (oxidation/polycondensation chain, compressed)
					sim->part_change_type(i,x,y,PT_PETE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
