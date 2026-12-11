#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CNCR — wet concrete (fresh cement paste + aggregate).
//
// Real properties: fresh concrete density ~2400 kg/m3. It does not
// "dry" — it cures by hydration: cement compounds (mainly
// tricalcium silicate, C3S) react with water to form calcium
// silicate hydrate (C-S-H) gel plus calcium hydroxide:
//     2 C3S + 6 H2O -> C3S2H3 + 3 Ca(OH)2   (simplified)
// Hydration is exothermic (concrete can reach 50-70 C while
// curing) and gives the set material its strength; full curing
// takes ~28 days. In game the process is compressed to a per-tick
// chance: CNCR next to WATR cures to STNE (the closest existing
// solid; real cured concrete is not basalt, but STNE is the game's
// generic stone) and heats up slightly, and a wet pile also cures
// slowly on its own (using its own mix water). Once cured it does
// not revert.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CNCR()
{
	Identifier = "DEFAULT_PT_CNCR";
	Name = "CNCR";
	Colour = 0x8A8A82_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.94f;
	// Thick paste: barely flows.
	Loss = 0.90f;
	Collision = -0.1f;
	Gravity = 0.2f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 10;

	// Fresh concrete ~2400 kg/m3.
	Weight = 70;

	HeatConduct = 50;
	Description = "Wet concrete. Cures to stone by hydration with water; curing releases heat.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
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
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 100))
				{
					// Hydration curing: cement + water -> set
					// stone. The water particle is consumed as a
					// reagent; curing is exothermic (the new STNE
					// particle is warmed). 2 particles -> 1.
					//@ CNCR + WATR -> STNE
					sim->part_change_type(i,x,y,PT_STNE);
					parts[i].temp += 20.0f;
					sim->kill_part(ID(r));
					return 0;
				}
			}
		}
	}
	// Slow self-cure from the concrete's own mix water (real
	// curing takes ~28 days; the game compresses it heavily).
	if (sim->rng.chance(1, 10000))
	{
		//@ CNCR -> STNE (self-cure)
		sim->part_change_type(i,x,y,PT_STNE);
		parts[i].temp += 10.0f;
	}
	return 0;
}
