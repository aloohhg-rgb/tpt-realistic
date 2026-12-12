#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// MALA — malachite powder (Cu2(CO3)(OH)2, green
// copper carbonate ore).
//
// Real properties: density ~4.0 g/cm3, specific
// heat ~0.8 J/g/K approx., decomposes from
// ~220 C (CRC Handbook; NIST Chemistry WebBook).
// Ornamental stone and oxidised-zone copper ore;
// the carbonate makes it the most reactive ore
// here:
//     Calcination: MALA -> CUOX + CO2 above 523 K
//     (spawn pattern; 1/50 — then CUOX + COAL/H2/
//     CMON -> COPR chains from earlier rounds)
//     Effervescence: MALA + HSO4 -> CUSO + CO2
//     (1/10, heap leaching) and MALA + ACID ->
//     CUSO + CO2 (1/10, the carbonate test)
//     MALA + HNO3 -> SALT + CO2 (copper nitrate;
//     1/20)
//     Ammonia complex: MALA + AMMO -> SALT + WATR
//     (deep-blue tetraammine compressed to SALT;
//     1/50)
//     Direct smelting: MALA + COAL -> COPR + CO2
//     (1/50 above 800 K; COAL is ITH)
//     Tarnish: MALA + H2S -> SOOT + CO2 (black
//     CuS; 1/50)
// Deliberate non-reaction: WATR (insoluble; the
// green patina survives rain). No loop risk:
// CUOX, CUSO, SALT, COPR and SOOT never become
// MALA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MALA()
{
	Identifier = "DEFAULT_PT_MALA";
	Name = "MALA";
	Colour = 0x1F7A4D_rgb;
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

	Weight = 40;

	HeatConduct = 1;
	Description = "Malachite. Green copper carbonate ore; effervesces in acid to blue copper sulfate, calcines to copper oxide.";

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
	// Thermal decomposition (spawn pattern: the second
	// product spawns in a free neighbour cell when one
	// exists, else is lost).
	if (parts[i].temp > 523.15f && sim->rng.chance(1, 50))
	{
		//@ MALA -> CUOX + CO2 (calcination)
		sim->part_change_type(i,x,y,PT_CUOX);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_CO2);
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
				// MALA + HSO4 -> CUSO + CO2 (heap leaching)
				if (rt==PT_HSO4 && sim->rng.chance(1, 10))
				{
					//@ MALA + HSO4 -> CUSO + CO2 (heap leaching)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// MALA + ACID -> CUSO + CO2 (effervescence)
				else if (rt==PT_ACID && sim->rng.chance(1, 10))
				{
					//@ MALA + ACID -> CUSO + CO2 (effervescence)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// MALA + HNO3 -> SALT + CO2 (copper nitrate)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 20))
				{
					//@ MALA + HNO3 -> SALT + CO2 (copper nitrate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// MALA + AMMO -> SALT + WATR (ammine complex)
				else if (rt==PT_AMMO && sim->rng.chance(1, 50))
				{
					//@ MALA + AMMO -> SALT + WATR (ammine complex)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MALA + COAL -> COPR + CO2 (direct smelting)
				else if (rt==PT_COAL && parts[i].temp > 800.15f && sim->rng.chance(1, 50))
				{
					//@ MALA + COAL -> COPR + CO2 (direct smelting)
					sim->part_change_type(i,x,y,PT_COPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// MALA + H2S -> SOOT + CO2 (black sulfide tarnish)
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ MALA + H2S -> SOOT + CO2 (black sulfide tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
