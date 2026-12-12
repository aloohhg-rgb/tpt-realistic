#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// POLY — polyethylene solid, (CH2CH2)n, the
// commonest plastic (bags, bottles, pipe).
//
// Real properties: density ~0.94 g/cm3, cp ~2.3
// J/g/K, k ~0.4 W/m/K, softens/melts ~130 C,
// decomposes ~400 C (polymer references; CRC
// Handbook). ITH solid: softening/melting is not
// modelled (a LAVA(POLY) melt would freeze back as
// rock-like solid, wrong for a thermoplastic), so
// the decomposition gates in update() are reachable
// instead. Formed by Ziegler-Natta polymerisation
// of ETHN over a TITN catalyst particle (ETHN.cpp,
// catalyst unconsumed). The saturated hydrocarbon
// chain is famously inert to cold acid/alkali/water
// and fails only to heat, fire, fluorine, hot
// oxidising acid, slow ozone ageing, and hot
// chlorination (chlorinated polyethylene):
//     POLY (self) -> OIL (pyrolysis wax/oil; 1/50
//     above 650 K)
//     POLY + O2 -> CO2 + WTRV (clean-ish burn; 1/50
//     above 600 K)
//     POLY + CHLO -> PVCL + ACID (chlorination;
//     1/100 above 400 K)
//     POLY + FLUO -> ASH + ACID (fluorination; 1/20)
//     POLY + HSO4 -> SOOT + SO2 (hot acid charring,
//     slow; 1/200 above 450 K)
//     POLY + HNO3 -> OIL + NO2 (hot oxidising acid;
//     1/200 above 400 K)
//     POLY + OZON -> ASH + O2 (ozone ageing, very
//     slow — PE has no double bonds; 1/500)
// Deliberate non-reactions: cold ACID/BASE/BRIN/
// WATR/TOLU (why PE bottles store chemicals). Loop:
// POLY -> PVCL is downhill chlorination; PVCL never
// returns to POLY.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_POLY()
{
	Identifier = "DEFAULT_PT_POLY";
	Name = "POLY";
	Colour = 0xE8E4D8_rgb;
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
	Description = "Polyethylene. Waxy inert plastic: resists acid and alkali, pyrolyses to oil, chlorinates to PVC-like resin.";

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
		//@ POLY -> OIL (pyrolysis)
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
				// POLY + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ POLY + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// POLY + CHLO -> PVCL + ACID (chlorination)
				else if (rt==PT_CHLO && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ POLY + CHLO -> PVCL + ACID (chlorination)
					sim->part_change_type(i,x,y,PT_PVCL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// POLY + FLUO -> ASH + ACID (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ POLY + FLUO -> ASH + ACID (fluorination)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// POLY + HSO4 -> SOOT + SO2 (hot acid charring)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ POLY + HSO4 -> SOOT + SO2 (hot acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// POLY + HNO3 -> OIL + NO2 (oxidising acid)
				else if (rt==PT_HNO3 && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ POLY + HNO3 -> OIL + NO2 (oxidising acid)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// POLY + OZON -> ASH + O2 (slow ozone ageing)
				else if (rt==PT_OZON && sim->rng.chance(1, 500))
				{
					//@ POLY + OZON -> ASH + O2 (slow ozone ageing)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
