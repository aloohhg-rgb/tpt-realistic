#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MONL — monel (Ni-Cu seawater alloy).
//
// Real properties: density ~8.8 g/cm3, cp ~0.43 J/g/K, k ~22
// W/m/K, melts ~1350 C (CRC Handbook; MatWeb). Formed in
// NICK.cpp: NICK + COPR/LAVA(COPR) above 1300 K -> 2xMONL.
// Reactions (7):
//     MONL + ACID -> SALT + H2 (very slow) (1/200)
//     MONL + HNO3 -> SALT + NO2 (1/50)
//     MONL + AMMO -> SALT + WATR (ammine complex) (1/100)
//     MONL + CHLO -> 2xSALT (hot chlorination) (1/100)
//     MONL + O2 -> CUOX + ASH (hot scale) (1/100)
//     MONL + SULF -> 2xSOOT (sulfidation) (1/100)
//     MONL + HSO4 -> CUSO + SO2 (hot acid, slow) (1/200)
// Deliberate non-reaction: BRIN/WATR — monel is the seawater
// alloy; contrast DURL pitting and STEL rusting in the same
// brine.
// No loop risk: products never become MONL.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MONL()
{
	Identifier = "DEFAULT_PT_MONL";
	Name = "MONL";
	Colour = 0xA8B0A0_rgb;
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

	Weight = 125;

	HeatConduct = 22;
	Description = "Monel (nickel-copper). Seawater alloy; ignores brine that pits duralumin, dissolves in ammonia and nitric acid.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1623.15f;
	HighTemperatureTransition = PT_LAVA; //@ MONL -> LAVA(MONL)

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
				// MONL + ACID -> SALT + H2 (very slow)
				if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ MONL + ACID -> SALT + H2 (very slow)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// MONL + HNO3 -> SALT + NO2
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ MONL + HNO3 -> SALT + NO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// MONL + AMMO -> SALT + WATR (ammine complex)
				else if (rt==PT_AMMO && sim->rng.chance(1, 100))
				{
					//@ MONL + AMMO -> SALT + WATR (ammine complex)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MONL + CHLO -> 2xSALT (hot chlorination)
				else if (rt==PT_CHLO && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ MONL + CHLO -> 2xSALT (hot chlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// MONL + O2 -> CUOX + ASH (hot scale)
				else if (rt==PT_O2 && parts[i].temp > 1100.15f && sim->rng.chance(1, 100))
				{
					//@ MONL + O2 -> CUOX + ASH (hot scale)
					sim->part_change_type(i,x,y,PT_CUOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// MONL + SULF -> 2xSOOT (sulfidation)
				else if (rt==PT_SULF && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ MONL + SULF -> 2xSOOT (sulfidation)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// MONL + HSO4 -> CUSO + SO2 (hot acid, slow)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ MONL + HSO4 -> CUSO + SO2 (hot acid, slow)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
