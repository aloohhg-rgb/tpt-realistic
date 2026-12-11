#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// INVR — invar (Fe-Ni 64/36 low-expansion alloy).
//
// Real properties: density ~8.1 g/cm3, cp ~0.50 J/g/K, k ~13
// W/m/K, melts ~1430 C, expansion ~1.2e-6/K (recorded, not
// simulated) (CRC Handbook; MatWeb). Formed in IRON.cpp:
// IRON + NICK above 1400 K -> 2xINVR.
// Reactions (7):
//     INVR + BRIN -> RUST (slow chloride rusting) (1/500)
//     INVR + WATR -> RUST (very slow rusting) (1/1000)
//     INVR + ACID -> SALT + H2 (1/50)
//     INVR + HNO3 -> SALT + NO2 (1/50)
//     INVR + O2 -> FERO + ASH (hot scale) (1/100)
//     INVR + CHLO -> 2xSALT (hot chlorination) (1/100)
//     INVR + SULF -> FESU + ASH (sulfidation) (1/100)
// Deliberate non-reaction: BASE (iron-nickel resists alkali,
// caustic plant service). Rust rates are 5-2x slower than
// STEL: nickel content made visible.
// No loop risk: products never become INVR.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_INVR()
{
	Identifier = "DEFAULT_PT_INVR";
	Name = "INVR";
	Colour = 0x9AA0A8_rgb;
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

	Weight = 115;

	HeatConduct = 13;
	Description = "Invar (iron-nickel). Almost zero thermal expansion; nickel slows rusting versus steel.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1703.15f;
	HighTemperatureTransition = PT_LAVA; //@ INVR -> LAVA(INVR)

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
				// INVR + BRIN -> RUST (slow chloride rusting)
				if (rt==PT_BRIN && sim->rng.chance(1, 500))
				{
					//@ INVR + BRIN -> RUST (slow chloride rusting)
					sim->part_change_type(i,x,y,PT_RUST);
					return 0;
				}
				// INVR + WATR -> RUST (very slow rusting)
				else if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ INVR + WATR -> RUST (very slow rusting)
					sim->part_change_type(i,x,y,PT_RUST);
					return 0;
				}
				// INVR + ACID -> SALT + H2
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ INVR + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// INVR + HNO3 -> SALT + NO2
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ INVR + HNO3 -> SALT + NO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// INVR + O2 -> FERO + ASH (hot scale)
				else if (rt==PT_O2 && parts[i].temp > 1000.15f && sim->rng.chance(1, 100))
				{
					//@ INVR + O2 -> FERO + ASH (hot scale)
					sim->part_change_type(i,x,y,PT_FERO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// INVR + CHLO -> 2xSALT (hot chlorination)
				else if (rt==PT_CHLO && parts[i].temp > 800.15f && sim->rng.chance(1, 100))
				{
					//@ INVR + CHLO -> 2xSALT (hot chlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// INVR + SULF -> FESU + ASH (sulfidation)
				else if (rt==PT_SULF && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ INVR + SULF -> FESU + ASH (sulfidation)
					sim->part_change_type(i,x,y,PT_FESU);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
