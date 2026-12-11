#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// SPHA — sphalerite powder (ZnS, zinc blende).
//
// Real properties: density ~4.09 g/cm3, specific
// heat ~0.47 J/g/K approx., melts ~1850 C under
// pressure (CRC Handbook; NIST Chemistry WebBook).
// The principal zinc ore; the sulfur must leave
// before the metal can be won:
//     Roasting: 2 ZnS + 3 O2 -> 2 ZnO + 2 SO2
//     (ZNOX + SO2; 1/20 above 800 K — then the
//     existing ZNOX + COAL -> ZINC chain applies,
//     and the SO2 feeds the Contact process)
//     Lime roasting: SPHA + CAO -> ZNOX + ASH
//     (CaS compressed to ASH; 1/100 above 900 K;
//     CAO is ITH)
//     ZnS + 2 HCl -> ZnCl2 + H2S, but slow and
//     passivating (SALT + H2S; 1/100 — contrast
//     FESU at 1/10, the school H2S preparation)
//     Oxidative leaching: HNO3 1/50 (SALT + SULF),
//     HPOX 1/50 and BLEA 1/50 (sulfate, SALT
//     products), FLUO 1/20 (SALT + SO2)
// Deliberate non-reaction: IRON (zinc is above
// iron in the reactivity series, so iron cannot
// precipitate zinc — contrast GALN + IRON, v0.14).
// No loop risk: ZNOX, SALT, ASH and SO2 never
// become SPHA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SPHA()
{
	Identifier = "DEFAULT_PT_SPHA";
	Name = "SPHA";
	Colour = 0x7A5A2E_rgb;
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

	Weight = 41;

	HeatConduct = 1;
	Description = "Sphalerite. Zinc ore ZnS; roasting gives zinc oxide and sulfur dioxide, acids release hydrogen sulfide slowly.";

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
				// SPHA + O2 -> ZNOX + SO2 (roasting)
				if (rt==PT_O2 && parts[i].temp > 800.15f && sim->rng.chance(1, 20))
				{
					//@ SPHA + O2 -> ZNOX + SO2 (roasting)
					sim->part_change_type(i,x,y,PT_ZNOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// SPHA + CAO -> ZNOX + ASH (lime roasting)
				else if (rt==PT_CAO && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ SPHA + CAO -> ZNOX + ASH (lime roasting)
					sim->part_change_type(i,x,y,PT_ZNOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// SPHA + ACID -> SALT + H2S (slow, passivating)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ SPHA + ACID -> SALT + H2S (slow, passivating)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// SPHA + HNO3 -> SALT + SULF (oxidative leaching)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ SPHA + HNO3 -> SALT + SULF (oxidative leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
				// SPHA + HPOX -> SALT + WATR (sulfate leaching)
				else if (rt==PT_HPOX && sim->rng.chance(1, 50))
				{
					//@ SPHA + HPOX -> SALT + WATR (sulfate leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SPHA + BLEA -> 2xSALT (oxidative leaching)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ SPHA + BLEA -> 2xSALT (oxidative leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// SPHA + FLUO -> SALT + SO2
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ SPHA + FLUO -> SALT + SO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
