#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ETHN — ethene / ethylene gas (C2H4).
//
// Real properties: ethene density ~1.18 kg/m3 at STP (slightly
// lighter than air), melting point -169.2 C (104 K), boiling
// point -103.7 C (169.5 K), specific heat ~1.53 J/g/K, thermal
// conductivity ~0.02 W/m/K, auto-ignition ~450 C (723 K)
// (CRC Handbook / NIST). It is colourless in reality; the pale
// blue-grey colour here is only so the player can see it, the
// same convention as SO2. It burns cleanly in plenty of air:
//     C2H4 + 3 O2 -> 2 CO2 + 2 H2O
// (the real 1:3 stoichiometry is compressed to 1:1 per particle:
// the ETHN particle becomes CO2 and the O2 particle becomes
// WTRV). In a flame with too little oxygen it burns incompletely
// and makes soot — ethene flames are famously smoky — which is
// modelled as ETHN touching FIRE becoming SOOT (carbon). Ethene
// is also the simplest alkene and the feedstock for polyethylene,
// but polymerisation needs a catalyst and pressure, so it is not
// modelled. Ethene is flammable (Flammable 100) but not
// explosive on its own; the generic Flammable path in FIRE.cpp
// also ignites it from an adjacent flame below auto-ignition.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ETHN()
{
	Identifier = "DEFAULT_PT_ETHN";
	Name = "ETHN";
	Colour = 0xC8DCE8_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.00f;
	Diffusion = 2.0f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// Ethene ~1.18 kg/m3 at STP, slightly lighter than air.
	Weight = 1;

	HeatConduct = 30;
	Description = "Ethene gas. Flammable; burns cleanly to CO2 and water, burns sooty in a flame.";

	Properties = TYPE_GAS;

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
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				// Clean combustion above the auto-ignition
				// temperature (723 K): C2H4 + 3 O2 -> 2 CO2 +
				// 2 H2O, compressed to 1 ETHN + 1 O2 -> 1 CO2
				// + 1 WTRV. (Below 723 K the generic Flammable
				// path in FIRE.cpp still ignites ETHN from an
				// adjacent flame.)
				if (TYP(r)==PT_O2 && parts[i].temp > 723.15f && sim->rng.chance(1, 20))
				{
					//@ ETHN + O2 -> CO2 + WTRV
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// Sooty incomplete combustion in a flame:
				// ethene flames make carbon soot when oxygen
				// is short. The ETHN particle becomes SOOT;
				// the FIRE particle is left alone.
				else if (TYP(r)==PT_FIRE && sim->rng.chance(1, 10))
				{
					//@ ETHN + FIRE -> SOOT (incomplete combustion)
					sim->part_change_type(i,x,y,PT_SOOT);
					return 0;
				}
				// ETHN + TITN -> POLY + TITN (Ziegler-Natta polymerisation, catalyst kept)
				else if (TYP(r)==PT_TITN && sim->rng.chance(1, 100))
				{
					//@ ETHN + TITN -> POLY + TITN (Ziegler-Natta polymerisation, catalyst kept)
					sim->part_change_type(i,x,y,PT_POLY);
					return 0;
				}
				// ETHN + CHLO -> PVCL + ACID (EDC/VCM/PVC chain, compressed)
				else if (TYP(r)==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ ETHN + CHLO -> PVCL + ACID (EDC/VCM/PVC chain, compressed)
					sim->part_change_type(i,x,y,PT_PVCL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// ETHN + FLUO -> TEFL + ACID (fluorination/polymerisation, compressed)
				else if (TYP(r)==PT_FLUO && sim->rng.chance(1, 50))
				{
					//@ ETHN + FLUO -> TEFL + ACID (fluorination/polymerisation, compressed)
					sim->part_change_type(i,x,y,PT_TEFL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
			}
		}
	}
	return 0;
}
