#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// LIME — limestone (calcium carbonate, CaCO3).
//
// Real properties: limestone density ~2710 kg/m3, thermal
// conductivity ~1.3-2.5 W/m/K. It fizzes in acid, releasing
// carbon dioxide:
//     CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O
// (the ACID.cpp special case turns the LIME particle into CO2 and
// charges the acid's life budget; the CaCl2 + H2O products are not
// modelled). Heated above ~825 C (1098 K) limestone calcines:
//     CaCO3 -> CaO + CO2
// (lime kilns run at ~900-1000 C), giving quicklime (CAO) plus a
// carbon-dioxide particle in a neighbouring empty cell when one is
// free. Limestone is also the main ingredient of cement, hence of
// concrete (CNCR).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LIME()
{
	Identifier = "DEFAULT_PT_LIME";
	Name = "LIME";
	Colour = 0xEFEAD8_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	// Soft and acid-soluble (ACID dissolves by Hardness too, but
	// the LIME special case in ACID.cpp releases CO2 instead).
	Hardness = 3;

	// Limestone ~2710 kg/m3.
	Weight = 80;

	HeatConduct = 40;
	Description = "Limestone. Fizzes in acid releasing CO2; calcines to quicklime above 825 C.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Calcination is handled in update() (it needs a second
	// product, CO2), so no high-temperature transition here.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Calcination: CaCO3 -> CaO + CO2 above ~825 C (1098 K).
	// The LIME particle becomes CAO; the CO2 is spawned into a
	// random empty neighbouring cell if one is free, else it is
	// lost (documented simplification: 1 particle in, 1-2 out).
	if (parts[i].temp > 1098.15f && sim->rng.chance(1, 200))
	{
		//@ LIME -> CAO + CO2
		sim->part_change_type(i,x,y,PT_CAO);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_CO2);
				break;
			}
		}
		return 0;
	}
	return 0;
}
