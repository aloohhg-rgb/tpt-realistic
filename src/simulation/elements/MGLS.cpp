#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MGLS — molten glass (soda-lime glass melt).
//
// Real properties: soda-lime glass (window glass) melts over
// ~1400-1600 C and is worked as a very viscous liquid; its density
// is ~2500 kg/m3 molten (2530 solid), specific heat ~1200 J/kg/K,
// thermal conductivity ~1 W/m/K (CRC Handbook; glass-technology
// references). It has no sharp melting point — it softens over a
// range — so the game uses a single set point of 1473 K (1200 C):
// below it MGLS becomes solid GLAS. Quenching molten glass in water
// freezes it fast; the thermal shock often fractures it, so a
// quenched particle sometimes becomes broken glass (BGLA) instead
// of GLAS. GLAS itself melts at 1973 K in this game, so MGLS is the
// low-temperature end of the same material.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MGLS()
{
	Identifier = "DEFAULT_PT_MGLS";
	Name = "MGLS";
	Colour = 0xFF8030_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	// Molten glass is extremely viscous (orders of magnitude above
	// lava at working temperature): the strongest damping of any
	// liquid here, on top of the temperature drag of lava.
	Loss = 0.65f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	// Molten soda-lime glass ~2500 kg/m3.
	Weight = 70;

	DefaultProperties.temp = 1673.15f;
	HeatConduct = 60;
	HeatCapacity = 1.2f;
	Description = "Molten glass. Sets to glass below 1200 C; quenching in water can shatter it.";

	Properties = TYPE_LIQUID | PROP_HOT_GLOW | PROP_LIFE_DEC | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	// Glass transition / set point, 1200 C (softening range
	// ~1400-1600 C real; a single game value, see header comment).
	LowTemperature = 1473.0f;
	LowTemperatureTransition = PT_GLAS; //@ MGLS -> GLAS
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
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 20))
				{
					// Quench: molten glass freezes on contact with
					// water. Thermal shock fractures it ~1/4 of the
					// time (BGLA); the water flashes to steam ~1/2
					// of the time (the rest just heats up).
					//@ MGLS + WATR -> GLAS/BGLA + WTRV/WATR
					if (sim->rng.chance(1, 4))
						sim->part_change_type(i,x,y,PT_BGLA);
					else
						sim->part_change_type(i,x,y,PT_GLAS);
					if (sim->rng.chance(1, 2))
						sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
