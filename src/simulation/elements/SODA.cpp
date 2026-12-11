#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SODA — sodium bicarbonate powder (NaHCO3, baking soda).
//
// Real properties: NaHCO3 density ~2.20 g/cm3, specific heat
// ~1.05 J/g/K (approx.), thermal conductivity low (~0.5 W/m/K
// approx., CRC Handbook). It is a mild alkali (solution pH ~8.3)
// that fizzes in acid:
//     NaHCO3 + HCl -> NaCl + CO2 + H2O
// (the familiar baking-soda-and-vinegar reaction; textbook
// chemistry). Heated above ~80 C (353 K) it decomposes:
//     2 NaHCO3 -> Na2CO3 + CO2 + H2O
// (sodium carbonate, washing soda). In game the NaCl / Na2CO3
// NaCl product has no element of its own, so SALT is the
// proxy there; since v0.13 the Na2CO3 product is real SODC
// (the carbonate cycle closes: SODC + CO2 -> SODA).
// the water product is not modelled. SODA is also dissolved by
// ACID through the generic acid-dissolution path (Hardness 3),
// but the SODA special case below runs first and gives CO2.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SODA()
{
	Identifier = "DEFAULT_PT_SODA";
	Name = "SODA";
	Colour = 0xF5F5F0_rgb;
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
	Hardness = 3;

	// NaHCO3 ~2200 kg/m3.
	Weight = 60;

	HeatConduct = 20;
	Description = "Baking soda. Fizzes in acid releasing CO2; decomposes above 80 C to washing soda and CO2.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Thermal decomposition is handled in update() (it needs a
	// second product, CO2), so no high-temperature transition.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition above ~80 C (353 K):
	// 2 NaHCO3 -> Na2CO3 + CO2 + H2O. The SODA particle becomes
	// SODC (sodium carbonate, real since v0.13); the CO2 spawns into
	// a neighbouring empty cell when one is free, else lost.
	if (parts[i].temp > 353.15f && sim->rng.chance(1, 200))
	{
		//@ SODA -> SODC + CO2 (heated)
		sim->part_change_type(i,x,y,PT_SODC);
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
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				// Neutralisation: NaHCO3 + HCl -> NaCl + CO2 +
				// H2O. The SODA particle becomes CO2 and the
				// ACID particle becomes SALT (proxy for NaCl);
				// the water product is not modelled. 1:1.
				if (TYP(r)==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ SODA + ACID -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
