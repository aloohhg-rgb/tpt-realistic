#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ETOV — ethanol vapour (C2H5OH gas).
//
// Real properties: ethanol vapour density ~1.59 kg/m3 at STP
// (heavier than air, relative density 1.59), specific heat
// ~1.42 J/g/K, thermal conductivity ~0.015 W/m/K, flammable
// in air between 3.3 % and 19 % by volume, auto-ignition
// 363 C (636 K) (CRC Handbook / NIST). It burns cleanly:
//     C2H5OH + 3 O2 -> 2 CO2 + 3 H2O
// (the real 1:3 stoichiometry is compressed to 1:1 per
// particle: the ETOV particle becomes CO2 and the O2 particle
// becomes WTRV, as in ETOH.cpp).
// This element exists because the auto-ignition temperature
// (636 K) is far above the liquid boiling point (351.5 K):
// a liquid ETOH particle is converted to vapour by the engine
// (TransitionPhase runs before update()) long before it can
// reach 636 K, so an auto-ignition branch in ETOH.cpp could
// never fire — it was dead code, removed in v0.7. The
// physically correct place for ethanol auto-ignition is the
// vapour phase, i.e. here, the same pattern as CH4 (810 K)
// and ETHN (723 K): no engine high-temperature transition
// (HighTemperature = ITH), so update() can actually see a
// particle above 636 K. Below 636 K the generic Flammable
// path in FIRE.cpp still ignites ETOV from an adjacent flame.
// ETOV condenses back to liquid ETOH below 351.5 K (the
// boiling point), mirroring WTRV -> WATR; a vapour particle
// stamped at room temperature therefore condenses at once.
// No loop risk: CO2 and WTRV never turn back into ETOV, and
// ETOH boils to ETOV, which condenses to ETOH — a closed
// phase pair with a 0 K gap at the shared 351.5 K boundary,
// like WATR/WTRV at 373.15 K.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ETOV()
{
	Identifier = "DEFAULT_PT_ETOV";
	Name = "ETOV";
	Colour = 0xDCE8F0_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 1.0f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.0f;
	Diffusion = 0.75f;
	HotAir = 0.001f	* CFDS;
	Falldown = 0;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// Ethanol vapour ~1.59 kg/m3 at STP — heavier than air,
	// so it sinks slowly (Weight 2, vs 1 for CH4/ETHN).
	Weight = 2;

	HeatConduct = 1;
	Description = "Ethanol vapour. Flammable; auto-ignites above 363 C, burns to CO2 and water, condenses to ETOH below 78 C.";

	Properties = TYPE_GAS | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	// Condenses to liquid ethanol below the 351.5 K boiling
	// point (the engine's pressure correction applies here,
	// as for WTRV, because the transition target is a liquid).
	LowTemperature = 351.5f;
	LowTemperatureTransition = PT_ETOH; //@ ETOV -> ETOH
	// No high-temperature transition: the auto-ignition
	// reaction in update() must be able to see a particle
	// above 636 K (an engine transition would convert it
	// first, the same trap as the old ETOH branch).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Combustion above the auto-ignition temperature (636 K):
	// C2H5OH + 3 O2 -> 2 CO2 + 3 H2O, compressed to 1 ETOV +
	// 1 O2 -> 1 CO2 + 1 WTRV. (Below 636 K the generic
	// Flammable path in FIRE.cpp still ignites ETOV from an
	// adjacent flame.)
	if (parts[i].temp > 636.15f)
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
						//@ ETOV + O2 -> CO2 + WTRV
						sim->part_change_type(i,x,y,PT_CO2);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
						return 0;
					}
				}
			}
		}
	}
	return 0;
}
