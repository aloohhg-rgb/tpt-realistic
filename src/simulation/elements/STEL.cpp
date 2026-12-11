#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// STEL — steel (Fe-C alloy, ~0.2-1% C).
//
// Real properties: density ~7.85 g/cm3, cp ~0.49 J/g/K, k
// ~50 W/m/K, melts ~1500 C (CRC Handbook; MatWeb). Formed in
// IRON.cpp: IRON + CMON above 900 K -> STEL + CO2
// (carburising, Boudouard 2CO -> C + CO2).
// Reactions (7):
//     STEL + BRIN -> RUST (chloride rusting) (1/100)
//     STEL + WATR -> RUST (slow rusting) (1/500)
//     STEL + ACID -> SALT + H2 (1/20)
//     STEL + CHLO -> 2xSALT (hot chlorination) (1/50)
//     STEL + O2 -> FERO + ASH (mill scale) (1/50)
//     STEL + SULF -> FESU + ASH (sulfidation) (1/100)
//     STEL + CO2 -> IRON + CMON (decarburisation) (1/50)
// Deliberate non-reaction: concentrated HNO3 passivates
// steel (the acid tanker paradox). Decarburisation is one-
// way loss of carbon; re-carburising needs CMON heat again,
// no free loop.
// No loop risk: products never become STEL.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_STEL()
{
	Identifier = "DEFAULT_PT_STEL";
	Name = "STEL";
	Colour = 0x8A9199_rgb;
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

	Weight = 112;

	HeatConduct = 50;
	Description = "Steel (iron-carbon alloy). Stronger than iron but still rusts; decarburises back to iron in hot CO2.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1773.15f;
	HighTemperatureTransition = PT_LAVA; //@ STEL -> LAVA(STEL)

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
				// STEL + BRIN -> RUST (chloride rusting)
				if (rt==PT_BRIN && sim->rng.chance(1, 100))
				{
					//@ STEL + BRIN -> RUST (chloride rusting)
					sim->part_change_type(i,x,y,PT_RUST);
					return 0;
				}
				// STEL + WATR -> RUST (slow rusting)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ STEL + WATR -> RUST (slow rusting)
					sim->part_change_type(i,x,y,PT_RUST);
					return 0;
				}
				// STEL + ACID -> SALT + H2
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ STEL + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// STEL + CHLO -> 2xSALT (hot chlorination)
				else if (rt==PT_CHLO && parts[i].temp > 800.15f && sim->rng.chance(1, 50))
				{
					//@ STEL + CHLO -> 2xSALT (hot chlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// STEL + O2 -> FERO + ASH (mill scale)
				else if (rt==PT_O2 && parts[i].temp > 1000.15f && sim->rng.chance(1, 50))
				{
					//@ STEL + O2 -> FERO + ASH (mill scale)
					sim->part_change_type(i,x,y,PT_FERO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// STEL + SULF -> FESU + ASH (sulfidation)
				else if (rt==PT_SULF && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ STEL + SULF -> FESU + ASH (sulfidation)
					sim->part_change_type(i,x,y,PT_FESU);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// STEL + CO2 -> IRON + CMON (decarburisation)
				else if (rt==PT_CO2 && parts[i].temp > 1000.15f && sim->rng.chance(1, 50))
				{
					//@ STEL + CO2 -> IRON + CMON (decarburisation)
					sim->part_change_type(i,x,y,PT_IRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CMON);
					return 0;
				}
			}
		}
	}
	return 0;
}
