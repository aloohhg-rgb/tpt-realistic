#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SO2 — sulfur dioxide gas.
//
// Real properties: SO2 density ~2.63 kg/m3 at STP (~2.3x air),
// boiling point -10 C (263 K), specific heat ~0.62 J/g/K,
// thermal conductivity ~0.0086 W/m/K (CRC Handbook). The real
// gas is colourless; the pale blue-grey colour here is only so
// the player can see it. It is toxic and choking (the smell of
// burning sulfur / struck matches) and very soluble in water,
// where it forms sulfurous acid:
//     SO2 + H2O <=> H2SO3
// (textbook chemistry; the equilibrium is written as SO2 + WATR
// -> ACID with the water acting as solvent, as with CHLO
// hydrolysis). Dissolved SO2 / sulfurous acid damages plant
// leaves (acid-gas injury), and like CO2 the gas is heavier than
// air, pools in low spots, and smothers flames. SO2 is the
// product of sulfur combustion (SULF.cpp) and of burning
// sulfur-bearing fuels; oxidising it further to SO3 needs a
// catalyst (the industrial Contact process) and is not modelled.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SO2()
{
	Identifier = "DEFAULT_PT_SO2";
	Name = "SO2";
	Colour = 0xC8D8E0_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.15f;
	Diffusion = 1.5f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// SO2 ~2.63 kg/m3, ~2.3x air: heavier than O2/CO2 in game.
	Weight = 3;

	HeatConduct = 30;
	Description = "Sulfur dioxide gas. Dissolves in water to sulfurous acid, smothers flames, damages plants.";

	Properties = TYPE_GAS | PROP_DEADLY;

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
				// Dissolves in water to sulfurous acid:
				// SO2 + H2O <=> H2SO3. The water is the solvent
				// and is unchanged; the SO2 particle becomes
				// ACID (same convention as CHLO hydrolysis).
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ SO2 + WATR -> ACID + WATR
					sim->part_change_type(i,x,y,PT_ACID);
					return 0;
				}
				// Smothers flames like CO2 (inert blanket gas).
				else if (TYP(r)==PT_FIRE && sim->rng.chance(1, 30))
				{
					//@ SO2 + FIRE -> SO2 (fire smothered)
					sim->kill_part(ID(r));
					return 0;
				}
				// Acid-gas injury to plants: leaves are damaged
				// and the plant particle is destroyed; the SO2
				// is not consumed.
				else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 500))
				{
					//@ SO2 + PLNT -> SO2 (plant destroyed)
					sim->kill_part(ID(r));
					return 0;
				}
			}
		}
	}
	return 0;
}
