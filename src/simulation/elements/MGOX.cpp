#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MGOX — magnesium oxide, magnesia (MgO).
//
// Real properties: magnesium oxide density ~3.58 g/cm3,
// melting point 2852 C (3125 K), boiling point 3600 C
// (3873 K), specific heat ~0.92 J/g/K, thermal conductivity
// ~30-60 W/m/K (CRC Handbook; NIST Chemistry WebBook). MgO is
// the refractory lining of furnaces and crucibles — one of the
// most heat-resistant common oxides — and the white powder left
// when magnesium burns:
//     2 Mg + O2 -> 2 MgO
// (MAGN + O2 now produces MGOX instead of the ASH proxy used
// in v0.5). MgO hydrates slowly in water to magnesium
// hydroxide, a mild alkali (milk of magnesia):
//     MgO + H2O -> Mg(OH)2
// (the MGOX particle becomes BASE — the game's alkali proxy —
// at 1/100; the water is the solvent, so it is unchanged, as
// in the ASH/POTA lye convention). No loop risk: BASE never
// turns back into MGOX, and MAGN never regenerates from MGOX.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MGOX()
{
	Identifier = "DEFAULT_PT_MGOX";
	Name = "MGOX";
	Colour = 0xF5F5F0_rgb;
	MenuVisible = 1;
	MenuSection = SC_SOLIDS;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.90f;
	Loss = 0.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 1;
	Hardness = 1;

	// Magnesium oxide ~3580 kg/m3.
	Weight = 50;

	HeatConduct = 45;
	Description = "Magnesium oxide (magnesia). Refractory white powder from burning magnesium; hydrates slowly in water to a mild alkali.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 3125.15f;
	HighTemperatureTransition = PT_LAVA; //@ MGOX -> LAVA(MGOX)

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
				// MgO + H2O -> Mg(OH)2 (milk of magnesia, a
				// mild alkali). Slow (1/100): MgO hydrates
				// far more slowly than CaO slakes. The MGOX
				// particle becomes BASE (alkali proxy); the
				// water is the solvent, so it is unchanged.
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ MGOX + WATR -> BASE + WATR (Mg(OH)2)
					sim->part_change_type(i,x,y,PT_BASE);
					parts[i].life = sim->rng.between(25, 74);
					return 0;
				}
			}
		}
	}
	return 0;
}
