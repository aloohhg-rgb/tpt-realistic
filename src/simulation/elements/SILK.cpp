#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// SILK — silk fibre solid, fibroin protein
// (little sulfur, unlike wool keratin).
//
// Real properties: fibre density ~1.34 g/cm3, cp
// ~1.38 J/g/K, k ~0.05 W/m/K assembly, decomposes
// ~300 C (textile references). ITH solid. Seeded
// (spun by silkworms). Between cotton and wool in
// identity: hot alkali dissolves it (slower than
// wool), acid also hydrolyses it (unlike wool),
// and it yellows under oxidative ageing:
//     SILK (self) -> SOOT + AMMO spawn (protein
//     pyrolysis; 1/50 above 550 K)
//     SILK + O2 -> CO2 + NO2 (burning; nitrogen
//     leaves as NO2, little sulfur for SO2 —
//     contrast WOOL; 1/50 above 600 K)
//     SILK + BASE -> SALT + WATR (hot alkaline
//     dissolution, slower than wool; 1/200 >350 K)
//     SILK + ACID -> SALT + WATR (acid hydrolysis;
//     1/200)
//     SILK + BLEA -> ASH + SALT (bleach damage;
//     1/50)
//     SILK + OZON -> ASH + O2 (yellowing/oxidative
//     ageing; 1/200)
//     SILK + PERM -> ASH + SALT (permanganate
//     oxidation; 1/100)
// Deliberate non-reactions: WATR (degumming needs
// hot soap, compressed out), BRIN, cold BASE.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SILK()
{
	Identifier = "DEFAULT_PT_SILK";
	Name = "SILK";
	Colour = 0xF2E4C8_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 19;

	HeatConduct = 1;
	Description = "Silk fibre. Fibroin protein: yellows in ozone, dissolved by hot alkali, weak to acid.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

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
		//@ SILK -> SOOT + AMMO (protein pyrolysis)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_AMMO);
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
				// SILK + O2 -> CO2 + NO2 (burning)
				if (rt==PT_O2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ SILK + O2 -> CO2 + NO2 (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// SILK + BASE -> SALT + WATR (alkaline dissolution)
				else if (rt==PT_BASE && parts[i].temp > 350.15f && sim->rng.chance(1, 200))
				{
					//@ SILK + BASE -> SALT + WATR (alkaline dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SILK + ACID -> SALT + WATR (acid hydrolysis)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ SILK + ACID -> SALT + WATR (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SILK + BLEA -> ASH + SALT (bleach damage)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ SILK + BLEA -> ASH + SALT (bleach damage)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// SILK + OZON -> ASH + O2 (yellowing)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ SILK + OZON -> ASH + O2 (yellowing)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// SILK + PERM -> ASH + SALT (permanganate oxidation)
				else if (rt==PT_PERM && sim->rng.chance(1, 100))
				{
					//@ SILK + PERM -> ASH + SALT (permanganate oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
