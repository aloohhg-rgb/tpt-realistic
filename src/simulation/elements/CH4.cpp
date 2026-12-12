#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CH4 — methane gas (CH4).
//
// Real properties: methane density ~0.00055 g/cm3 at STP
// (lighter than air), melting point -182.5 C (90.7 K),
// boiling point -161.5 C (111.7 K), specific heat
// ~2.25 J/g/K, thermal conductivity ~0.034 W/m/K, auto-ignition
// ~537 C (810 K), flammable in air between 5 % and 15 % by
// volume (CRC Handbook; NIST Chemistry WebBook). Methane is the
// main component of natural gas and of biogas, and a potent
// greenhouse gas (~80x CO2 over 20 years, IPCC AR6). It burns
// cleanly:
//     CH4 + 2 O2 -> CO2 + 2 H2O
// (compressed to 1 CH4 + 1 O2 -> 1 CO2 + 1 WTRV per particle,
// as for ETOH). Below the auto-ignition temperature the generic
// Flammable path in FIRE.cpp still ignites it from an adjacent
// flame. No loop risk: CO2 and WTRV never turn back into CH4;
// the only CH4 source is COAL pyrolysis, which consumes COAL.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CH4()
{
	Identifier = "DEFAULT_PT_CH4";
	Name = "CH4";
	Colour = 0xD8E2DA_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.0f;
	Diffusion = 3.0f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// Methane ~0.55 kg/m3 at STP — lighter than air.
	Weight = 1;

	HeatConduct = 1;
	Description = "Methane gas. Natural gas / biogas; burns cleanly to CO2 and water, auto-ignites at ~537 C, lighter than air.";

	Properties = TYPE_GAS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	// No freeze transition: no solid-methane element exists
	// (freezing point 90.7 K is noted in the header comment).
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Combustion above the auto-ignition temperature (810 K):
	// CH4 + 2 O2 -> CO2 + 2 H2O, compressed to 1 CH4 + 1 O2
	// -> 1 CO2 + 1 WTRV. (Below 810 K the generic Flammable
	// path in FIRE.cpp still ignites CH4 from an adjacent
	// flame.)
	if (parts[i].temp > 810.15f)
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
					if (TYP(r)==PT_O2 && sim->rng.chance(1, 20))
					{
						//@ CH4 + O2 -> CO2 + WTRV
						sim->part_change_type(i,x,y,PT_CO2);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
						return 0;
					}
				}
			}
		}
	}
	// v0.35 cross reaction: Plasma pyrolysis of methane gives hydrogen + carbon soot.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLSM) continue;
			if (sim->rng.chance(1, 20))
			{
				//@ CH4 + PLSM -> H2 + SOOT
				sim->part_change_type(i,x,y,PT_H2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Methane burns in liquid oxygen (rocket propellant pair) to carbon dioxide and steam.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LO2) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ CH4 + LO2 -> CO2 + WTRV
				sim->part_change_type(i,x,y,PT_CO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
				return 0;
			}
		}
	}
	return 0;
}
