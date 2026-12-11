#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SOOT — soot (fine carbon particles).
//
// Real properties: soot is mostly elemental carbon (with adsorbed
// organics), true density ~1.8-2.1 g/cm3 but extremely fluffy in
// bulk; it is the visible product of incomplete combustion
// (fuel-rich flames). Chemically it is carbon, so in hot oxygen it
// burns to carbon dioxide:
//     C + O2 -> CO2
// (real soot oxidation in flames is significant above ~600-800 C).
// SOOT is flammable, so FIRE ignites it through the generic
// flammable path; the O2 reaction below is the slow, flameless
// oxidation of hot soot. FIRE produces SOOT since v0.4 (OIL/GUNP -> SOOT at 1/30 on burnout, see FIRE.cpp).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SOOT()
{
	Identifier = "DEFAULT_PT_SOOT";
	Name = "SOOT";
	Colour = 0x1A1A1A_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.08f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 20;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// True density ~1.8-2.1 g/cm3, but very fluffy; light in game.
	Weight = 15;

	HeatConduct = 20;
	Description = "Soot. Fine carbon from incomplete combustion; burns in hot oxygen to carbon dioxide.";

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
	// Flameless oxidation of hot carbon: C + O2 -> CO2. Needs
	// both heat (> ~800 K) and an oxygen neighbour; 1:1 per
	// particle (the O2 particle is consumed and becomes CO2).
	if (parts[i].temp > 800.0f)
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
					if (TYP(r)==PT_O2 && sim->rng.chance(1, 50))
					{
						//@ SOOT + O2 -> CO2 + CO2
						sim->part_change_type(i,x,y,PT_CO2);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
						return 0;
					}
				}
			}
		}
	}
	return 0;
}
