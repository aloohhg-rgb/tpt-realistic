#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PHOS — white phosphorus (P4).
//
// Real properties: white phosphorus density ~1.82 g/cm3,
// melting point 44.1 C (317.3 K), boiling point 280.5 C
// (553.7 K), specific heat ~0.77 J/g/K, thermal conductivity
// ~0.24 W/m/K (CRC Handbook). It is pyrophoric: it ignites
// spontaneously in air at about 34 C (307 K):
//     P4 + 5 O2 -> P4O10
// (phosphorus pentoxide, a white smoke that hydrolyses in moist
// air to phosphoric acid; SMKE is used as the visible white-smoke
// proxy since no P4O10 element exists). That is why white
// phosphorus is stored under water in reality — and in the game
// the same rule holds: the reaction needs an O2 neighbour, so a
// PHOS particle fully surrounded by WATR cannot ignite. Note the
// ignition temperature (307 K) is below the melting point
// (317 K), so in air it burns before it can melt; molten
// phosphorus is therefore not modelled and HighTemperature is
// left at ITH. White phosphorus is also extremely toxic (a
// fraction of a gram can be lethal) and its burns are severe
// because it keeps reigniting — the game models no health
// effects, but the description says it is toxic. It glows faint
// green in the dark in reality (chemiluminescence); the game
// has no glow model for powders, so that is omitted.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PHOS()
{
	Identifier = "DEFAULT_PT_PHOS";
	Name = "PHOS";
	Colour = 0xF0E8C8_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.3f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 60;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// White phosphorus ~1820 kg/m3.
	Weight = 26;

	HeatConduct = 1;
	Description = "White phosphorus. Ignites spontaneously in air above 34 C; safe stored under water. Extremely toxic.";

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
	// Spontaneous ignition in air above ~307 K:
	// P4 + 5 O2 -> P4O10. 1:1 per particle, both particles
	// become SMKE as a white-smoke proxy for P4O10; the real
	// 1:5 stoichiometry is compressed. Because an O2 neighbour
	// is required, PHOS under water (no adjacent O2) does not
	// ignite — exactly how white phosphorus is stored.
	if (parts[i].temp > 307.15f)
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
					if (TYP(r)==PT_O2 && sim->rng.chance(1, 5))
					{
						//@ PHOS + O2 -> 2xSMKE (P4O10)
						sim->part_change_type(i,x,y,PT_SMKE);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_SMKE);
						return 0;
					}
				}
			}
		}
	}
	return 0;
}
