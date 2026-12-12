#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// STAR — starch powder, (C6H10O5)n glucose
// polymer (amylose/amylopectin), plant energy store.
//
// Real properties: density ~1.5 g/cm3, cp ~1.2
// J/g/K, gelatinises in water at ~60-70 C,
// dextrinises/chars above ~200 C (food-science
// references; CRC Handbook). ITH powder. Formed
// by plants polymerising GLUC (GLUC.cpp, PLNT
// kept). The glucose polymer hydrolyses back to
// GLUC with acid, but raw starch resists yeast —
// brewing needs malting/amylase first:
//     STAR (self) -> SOOT + WTRV spawn (dextrin-
//     isation/charring; 1/50 above 550 K)
//     STAR + WATR -> PSTE + WATR (hot-water
//     gelatinisation to starch paste, water
//     unchanged; 1/50 above 340 K, under the
//     373 K boil)
//     STAR + ACID -> GLUC + WATR (acid hydrolysis
//     to glucose syrup; 1/50)
//     STAR + BASE -> PSTE + SALT (cold alkaline
//     gelatinisation; 1/100)
//     STAR + BLEA -> GLUC + SALT (oxidised starch,
//     compressed to its sugar end; 1/200)
//     STAR + HSO4 -> SOOT + SO2 (acid charring; 1/50)
//     STAR + O2 -> CO2 + WTRV (burning; 1/50 >500 K)
// Deliberate non-reactions: YEST (raw starch is
// not fermentable without amylase — contrast
// GLUC), cold WATR (insoluble granules), BRIN.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_STAR()
{
	Identifier = "DEFAULT_PT_STAR";
	Name = "STAR";
	Colour = 0xF0EAD8_rgb;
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
	Description = "Starch powder. Gelatinises in hot water to paste, hydrolyses to glucose; yeast cannot ferment it raw.";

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
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 50))
	{
		//@ STAR -> SOOT + WTRV (charring)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_WTRV);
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
				// STAR + WATR -> PSTE + WATR (gelatinisation)
				if (rt==PT_WATR && parts[i].temp > 340.15f && sim->rng.chance(1, 50))
				{
					//@ STAR + WATR -> PSTE + WATR (gelatinisation)
					sim->part_change_type(i,x,y,PT_PSTE);
					return 0;
				}
				// STAR + ACID -> GLUC + WATR (acid hydrolysis)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ STAR + ACID -> GLUC + WATR (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// STAR + BASE -> PSTE + SALT (alkaline gelatinisation)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ STAR + BASE -> PSTE + SALT (alkaline gelatinisation)
					sim->part_change_type(i,x,y,PT_PSTE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// STAR + BLEA -> GLUC + SALT (oxidised starch)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ STAR + BLEA -> GLUC + SALT (oxidised starch)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// STAR + HSO4 -> SOOT + SO2 (acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ STAR + HSO4 -> SOOT + SO2 (acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// v0.24: malting - germinating seed amylase
				// hydrolyses starch to maltose; seed kept.
				else if (rt==PT_SEED && sim->rng.chance(1, 200))
				{
					//@ STAR + SEED -> MALT + SEED (malting, amylase hydrolysis)
					sim->part_change_type(i,x,y,PT_MALT);
					return 0;
				}
				// STAR + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ STAR + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
