#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ACET — acetone, propanone (C3H6O).
//
// Real properties: acetone density ~0.784 g/cm3, melting point
// -94.7 C (178.5 K), boiling point 56.05 C (329.2 K), specific
// heat ~2.15 J/g/K, thermal conductivity ~0.16 W/m/K,
// auto-ignition ~465 C (738 K), flash point -20 C (CRC
// Handbook; NIST Chemistry WebBook). Acetone is the common
// solvent (nail-polish remover) and is fully miscible with
// water; it evaporates fast — the engine HighTemperature
// transition to PT_GAS at its boiling point models that, as
// for ETOH. It burns completely:
//     2 C3H6O + 9 O2 -> 6 CO2 + 6 H2O
// in reality; in game the burn is the generic Flammable path
// in FIRE.cpp (an adjacent flame ignites it), as for ETOH —
// there is deliberately NO auto-ignition branch here, because
// ACET boils at 329.2 K and its auto-ignition temperature
// (738 K) is far above that: a liquid ACET particle can never
// reach 738 K, it becomes GAS first, so such a branch would be
// unreachable (the same trap as the first v0.6 solder gate).
// No loop risk: CO2, WTRV and GAS never turn back into ACET,
// and dilution into WATR is one-way.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ACET()
{
	Identifier = "DEFAULT_PT_ACET";
	Name = "ACET";
	Colour = 0xDCEBF2_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// Acetone ~784 kg/m3 — lighter than water, floats on it.
	Weight = 11;

	HeatConduct = 1;
	Description = "Acetone solvent. Evaporates fast, mixes with water, burns completely to CO2 and water; flash point -20 C.";

	Properties = TYPE_LIQUID;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	// No freeze transition, as for ETOH/GLYC: no solid-acetone
	// element exists (freezing point 178.5 K is noted in the
	// header comment).
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Boiling point 56.05 C (329.2 K); vapour is PT_GAS, the
	// generic flammable vapour, as for ETOH (no dedicated
	// acetone vapour element exists).
	HighTemperature = 329.2f;
	HighTemperatureTransition = PT_GAS; //@ ACET -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// No combustion branch: ACET burns through the generic
	// Flammable path in FIRE.cpp (see header comment — an
	// auto-ignition branch above the 329.2 K boil would be
	// unreachable). The only update() behaviour is dilution.
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				// Miscible with water: a concentrated acetone
				// parcel dilutes away into the surrounding
				// water. 1:1 per particle; the mixture itself
				// is not modelled (no acetone/water element
				// exists) — same convention as ETOH.
				if (TYP(r)==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ ACET + WATR -> 2xWATR (dilution)
					sim->part_change_type(i,x,y,PT_WATR);
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Acetone dissolves C-4 binder, leaving inert residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLEX) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ ACET + PLEX -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Acetone dissolves TNT crystals, desensitising it to residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BANG) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ ACET + BANG -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Acetone dissolves synthetic sponge to inert residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SPNG) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ ACET + SPNG -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
