#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// RUST — hydrated iron(III) oxide, Fe2O3.nH2O (rust).
//
// Real properties: rust is a porous, flaky oxide, not a single compound;
// the main phase is hydrated iron(III) oxide, Fe2O3.nH2O. Hematite
// (Fe2O3) density 5.26 g/cm3; rust itself ~3.9-4.3 g/cm3 (CRC
// Handbook). Thermal conductivity is low for an iron compound,
// ~10 W/m/K, i.e. rust insulates the metal underneath. Fe2O3
// decomposes/melts around 1565 C (1838 K).
// Formation (see RealisticChemistry.h, reaction 7):
//     4 Fe + 3 O2 + 6 H2O -> 4 Fe(OH)3
// i.e. iron needs BOTH water and oxygen to rust; dry air or
// oxygen-free water alone does not rust it. Chloride (salt/brine)
// accelerates rusting strongly, which is why IRON in BRIN and BMTL
// in salt water turn into RUST. Reduction back to iron needs a
// reducing atmosphere at high temperature:
//     Fe2O3 + 3 H2 -> 2 Fe + 3 H2O   (above ~500 C / 773 K)

static int update(UPDATE_FUNC_ARGS);

void Element::Element_RUST()
{
	Identifier = "DEFAULT_PT_RUST";
	Name = "RUST";
	Colour = 0x8B4513_rgb;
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
	Hardness = 5;

	// Dense oxide powder: real rust ~3900-4300 kg/m3, hematite 5260.
	Weight = 80;

	HeatConduct = 30;
	Description = "Rust. Forms when iron corrodes in water and air, faster in brine. Reducible back to iron with hot hydrogen.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1838.0f;
	HighTemperatureTransition = PT_LAVA; //@ RUST -> LAVA(RUST)

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Hydrogen reduction of rust (see header comment): Fe2O3 + 3 H2
	// -> 2 Fe + 3 H2O, needs > ~500 C. One RUST + one H2 particle
	// become one IRON + one WTRV particle (1:1 particle-conserving;
	// the real 1:3 stoichiometry is compressed, as everywhere).
	if (parts[i].temp > 773.15f)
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
					if (TYP(r)==PT_H2 && sim->rng.chance(1, 100))
					{
						//@ RUST + H2 -> IRON + WTRV
						sim->part_change_type(i,x,y,PT_IRON);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
						return 0;
					}
				}
			}
		}
	}
	return 0;
}
