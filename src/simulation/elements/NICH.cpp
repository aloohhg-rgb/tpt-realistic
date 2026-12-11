#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// NICH — nichrome (Ni-Cr 80/20 heating alloy).
//
// Real properties: density ~8.4 g/cm3, cp ~0.45 J/g/K, k ~15
// W/m/K, melts ~1400 C (CRC Handbook; MatWeb). Formed in
// NICK.cpp: NICK + CHRM above 1400 K -> 2xNICH.
// Reactions (7):
//     NICH + O2 -> 2xASH (slow protective scale) (1/500)
//     NICH + ACID -> SALT + H2 (very slow) (1/200)
//     NICH + CHLO -> 2xSALT (hot chlorination) (1/100)
//     NICH + SULF -> 2xSOOT (sulfidation, its weakness) (1/50)
//     NICH + H2S -> SOOT + H2 (hot sulfidation) (1/100)
//     NICH + FLUO -> 2xSALT (1/50)
//     NICH + HSO4 -> SALT + SO2 (hot acid, slow) (1/200)
// Deliberate non-reactions: HNO3 and BRIN (passivated by
// Cr2O3 film) and O2 below 1200 K — why heating elements
// survive in air.
// No loop risk: products never become NICH.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_NICH()
{
	Identifier = "DEFAULT_PT_NICH";
	Name = "NICH";
	Colour = 0xC0B8A8_rgb;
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

	Weight = 120;

	HeatConduct = 15;
	Description = "Nichrome (nickel-chromium). Heating-element alloy; protective oxide resists hot air, but sulfur attacks it.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1673.15f;
	HighTemperatureTransition = PT_LAVA; //@ NICH -> LAVA(NICH)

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
				// NICH + O2 -> 2xASH (slow protective scale)
				if (rt==PT_O2 && parts[i].temp > 1200.15f && sim->rng.chance(1, 500))
				{
					//@ NICH + O2 -> 2xASH (slow protective scale)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// NICH + ACID -> SALT + H2 (very slow)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ NICH + ACID -> SALT + H2 (very slow)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// NICH + CHLO -> 2xSALT (hot chlorination)
				else if (rt==PT_CHLO && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ NICH + CHLO -> 2xSALT (hot chlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// NICH + SULF -> 2xSOOT (sulfidation, its weakness)
				else if (rt==PT_SULF && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ NICH + SULF -> 2xSOOT (sulfidation, its weakness)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// NICH + H2S -> SOOT + H2 (hot sulfidation)
				else if (rt==PT_H2S && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ NICH + H2S -> SOOT + H2 (hot sulfidation)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// NICH + FLUO -> 2xSALT
				else if (rt==PT_FLUO && sim->rng.chance(1, 50))
				{
					//@ NICH + FLUO -> 2xSALT
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// NICH + HSO4 -> SALT + SO2 (hot acid, slow)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ NICH + HSO4 -> SALT + SO2 (hot acid, slow)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
