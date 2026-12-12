#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// PLST — polystyrene solid, (CH2CHC6H5)n (foam
// packaging, cases, disposable cutlery).
//
// Real properties: density ~1.05 g/cm3 (foam far
// less), cp ~1.3 J/g/K, k ~0.13 W/m/K, softens
// ~100 C, depolymerises back toward styrene above
// ~350 C (polymer references). ITH solid (POLY
// precedent). Formed by the compressed BENZ + ETHN
// -> ethylbenzene -> styrene -> polymer chain
// (BENZ.cpp). The aromatic ring makes it the
// solvent-sensitive plastic and the sooty burner:
//     PLST (self) -> GAS (depolymerisation to
//     styrene vapour, GAS proxy; 1/50 above 650 K)
//     PLST + ACET -> 2xOIL (acetone collapses PS
//     foam on contact; 1/20)
//     PLST + TOLU -> 2xOIL (aromatic solvent; 1/50)
//     PLST + BENZ -> 2xOIL (aromatic solvent; 1/50)
//     PLST + O2 -> SOOT + CO2 (sooty burning; 1/50
//     above 600 K)
//     PLST + FLUO -> SOOT + ACID (fluorination; 1/20)
//     PLST + HSO4 -> SOOT + SO2 (hot acid charring /
//     sulfonation resin; 1/200 above 450 K)
// Deliberate non-reactions: WATR/BRIN/cold ACID/
// BASE (foam floats and survives them). No loop
// risk: GAS/OIL/SOOT never become PLST.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PLST()
{
	Identifier = "DEFAULT_PT_PLST";
	Name = "PLST";
	Colour = 0xF2F0EA_rgb;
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

	Weight = 22;

	HeatConduct = 1;
	Description = "Polystyrene. Foam and cases; dissolves instantly in acetone and aromatic solvents, burns sooty.";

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
	if (parts[i].temp > 650.15f && sim->rng.chance(1, 50))
	{
		//@ PLST -> GAS (depolymerisation)
		sim->part_change_type(i,x,y,PT_GAS);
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
				// PLST + ACET -> 2xOIL (acetone collapse)
				if (rt==PT_ACET && sim->rng.chance(1, 20))
				{
					//@ PLST + ACET -> 2xOIL (acetone collapse)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// PLST + TOLU -> 2xOIL (solvent)
				else if (rt==PT_TOLU && sim->rng.chance(1, 50))
				{
					//@ PLST + TOLU -> 2xOIL (solvent)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// PLST + BENZ -> 2xOIL (solvent)
				else if (rt==PT_BENZ && sim->rng.chance(1, 50))
				{
					//@ PLST + BENZ -> 2xOIL (solvent)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// PLST + O2 -> SOOT + CO2 (sooty burning)
				else if (rt==PT_O2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ PLST + O2 -> SOOT + CO2 (sooty burning)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// PLST + FLUO -> SOOT + ACID (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ PLST + FLUO -> SOOT + ACID (fluorination)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// PLST + HSO4 -> SOOT + SO2 (hot acid charring)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ PLST + HSO4 -> SOOT + SO2 (hot acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
