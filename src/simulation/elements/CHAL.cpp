#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// CHAL — chalcopyrite powder (CuFeS2, brassy
// copper-iron sulfide).
//
// Real properties: density ~4.19 g/cm3, specific
// heat ~0.53 J/g/K approx. (CRC Handbook; NIST
// Chemistry WebBook). The world's main copper ore
// and the refractory one — contrast MALA:
//     Roasting: CHAL + O2 -> CUOX + SO2 (1/20 above
//     800 K; the iron fraction is compressed into
//     the oxide parcel, SO2 feeds the Contact
//     process, CUOX reduces onward to COPR)
//     Oxidative leaching: HNO3 1/50 (CUSO + SULF),
//     BLEA 1/50 (CUSO + SALT), HPOX 1/100
//     (CUSO + ACID, acid-mine-drainage chemistry)
//     CHAL + FLUO -> SALT + SO2 (1/20)
//     Chlorination leaching: CHAL + CHLO ->
//     SALT + SULF (1/100 above 500 K; CHLO is ITH)
//     Hot concentrated acid: CHAL + HSO4 ->
//     CUSO + SO2 (1/100 above 450 K)
// Deliberate non-reaction: cold dilute ACID
// (chalcopyrite resists it, like PYRT — sulfide
// ores need oxidation, not just acid). No loop
// risk: CUOX, CUSO, SALT and SO2 never become
// CHAL.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CHAL()
{
	Identifier = "DEFAULT_PT_CHAL";
	Name = "CHAL";
	Colour = 0xC8A838_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 42;

	HeatConduct = 1;
	Description = "Chalcopyrite. Brassy copper-iron sulfide ore; roasting and oxidative leaching win the copper, cold acid does not.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable.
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
				auto rt = TYP(r);
				// CHAL + O2 -> CUOX + SO2 (roasting)
				if (rt==PT_O2 && parts[i].temp > 800.15f && sim->rng.chance(1, 20))
				{
					//@ CHAL + O2 -> CUOX + SO2 (roasting)
					sim->part_change_type(i,x,y,PT_CUOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// CHAL + HNO3 -> CUSO + SULF (oxidative leaching)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ CHAL + HNO3 -> CUSO + SULF (oxidative leaching)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
				// CHAL + BLEA -> CUSO + SALT (oxidative leaching)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ CHAL + BLEA -> CUSO + SALT (oxidative leaching)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CHAL + HPOX -> CUSO + ACID (acid mine drainage)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ CHAL + HPOX -> CUSO + ACID (acid mine drainage)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// CHAL + FLUO -> SALT + SO2
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ CHAL + FLUO -> SALT + SO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// CHAL + CHLO -> SALT + SULF (chlorination leaching)
				else if (rt==PT_CHLO && parts[i].temp > 500.15f && sim->rng.chance(1, 100))
				{
					//@ CHAL + CHLO -> SALT + SULF (chlorination leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
				// CHAL + HSO4 -> CUSO + SO2 (hot acid leaching)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ CHAL + HSO4 -> CUSO + SO2 (hot acid leaching)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
