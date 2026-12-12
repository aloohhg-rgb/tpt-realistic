#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ASH — wood ash.
//
// Real properties: wood ash is mostly calcium carbonate (CaCO3,
// ~25-45 %), potassium carbonate (K2CO3, "potash", ~10 %), and
// other mineral oxides; bulk density is low, ~0.5-0.9 g/cm3
// (USDA / ash-composition literature). Leaching ash with water
// dissolves the potash and gives a strongly alkaline solution
// (lye, pH ~11-13), the historical route to soap-making:
//     K2CO3 + H2O -> KHCO3 + KOH   (simplified; real leachate is a
//     mixture of potassium hydroxide/carbonate)
// In game this is compressed to ASH + WATR -> BASE (the water acts
// as solvent and is not consumed). Ash is also alkaline enough to
// be dissolved by ACID through the generic acid-dissolution path
// (Hardness 1), and it is what real fires leave behind — and since v0.4 FIRE does produce ASH (WOOD/PLNT -> ASH at 1/20 on burnout, see FIRE.cpp).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ASH()
{
	Identifier = "DEFAULT_PT_ASH";
	Name = "ASH";
	Colour = 0xB0ACA4_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.08f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.2f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// Light, fluffy powder: bulk density ~0.5-0.9 g/cm3.
	Weight = 20;

	HeatConduct = 10;
	Description = "Wood ash. Leaching it in water makes lye (alkaline); acid dissolves it.";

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
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 200))
				{
					// Lye leaching: soluble potash leaves the ash
					// and the ash particle becomes alkaline liquid.
					// The water is the solvent, not a reagent, so it
					// is unchanged (documented simplification).
					//@ ASH + WATR -> BASE + WATR
					sim->part_change_type(i,x,y,PT_BASE);
					parts[i].life = sim->rng.between(25, 74);
					return 0;
				}
			}
		}
	}
	return 0;
}
