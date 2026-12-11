#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// PVCL — poly(vinyl chloride) solid, (CH2CHCl)n
// (pipes, cable insulation, window frames).
//
// Real properties: density ~1.38 g/cm3, cp ~0.9
// J/g/K, k ~0.19 W/m/K, softens ~80 C and
// dehydrochlorinates from ~200 C, releasing HCl
// (polymer references). ITH solid (POLY precedent);
// Flammable is low — PVC is self-extinguishing and
// its fire hazard is the acid gas, not the flame.
// Formed by the compressed ethylene -> EDC -> vinyl
// chloride -> PVC chain (ETHN + CHLO, ETHN.cpp) and
// by chlorinating POLY/RUBR. Every degradation
// route vents ACID (the HCl proxy):
//     PVCL (self) -> SOOT + ACID spawn
//     (dehydrochlorination; 1/50 above 500 K)
//     PVCL + O2 -> CO2 + ACID (burning PVC; 1/50
//     above 700 K)
//     PVCL + BASE -> SOOT + SALT (alkali strips HCl
//     as salt; 1/100)
//     PVCL + CAO -> SALT + ASH (lime scrubber
//     captures HCl; 1/50 above 500 K)
//     PVCL + ACET -> 2xOIL (solvent attack; 1/50)
//     PVCL + FLUO -> SALT + ACID (fluorination; 1/20)
//     PVCL + HSO4 -> SOOT + SO2 (hot acid charring;
//     1/200 above 450 K)
// Deliberate non-reactions: cold ACID/BRIN/WATR
// (why PVC pipes carry them). No loop risk.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PVCL()
{
	Identifier = "DEFAULT_PT_PVCL";
	Name = "PVCL";
	Colour = 0xD8D8DC_rgb;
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

	Flammable = 5;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 28;

	HeatConduct = 1;
	Description = "PVC. Chlorinated plastic: heat or fire releases acid fumes; lime scrubbers capture them.";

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
	if (parts[i].temp > 500.15f && sim->rng.chance(1, 50))
	{
		//@ PVCL -> SOOT + ACID (dehydrochlorination)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_ACID);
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
				// PVCL + O2 -> CO2 + ACID (burning PVC)
				if (rt==PT_O2 && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ PVCL + O2 -> CO2 + ACID (burning PVC)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// PVCL + BASE -> SOOT + SALT (alkali dehydrochlorination)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ PVCL + BASE -> SOOT + SALT (alkali dehydrochlorination)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PVCL + CAO -> SALT + ASH (lime scrubber)
				else if (rt==PT_CAO && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ PVCL + CAO -> SALT + ASH (lime scrubber)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// PVCL + ACET -> 2xOIL (solvent attack)
				else if (rt==PT_ACET && sim->rng.chance(1, 50))
				{
					//@ PVCL + ACET -> 2xOIL (solvent attack)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// PVCL + FLUO -> SALT + ACID (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ PVCL + FLUO -> SALT + ACID (fluorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// PVCL + HSO4 -> SOOT + SO2 (hot acid charring)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ PVCL + HSO4 -> SOOT + SO2 (hot acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
