#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MIRON — molten iron.
//
// Real properties: iron melts at 1538 C (1811 K); liquid iron
// density is ~7000 kg/m3 (7870 solid), dynamic viscosity only
// ~6 mPa*s at the melting point, i.e. it flows almost as freely as
// water, and specific heat ~830 J/kg/K (CRC Handbook). This game
// melts solid IRON at 1687 K, so MIRON solidifies back to IRON at
// the same 1687 K to stay consistent with IRON.cpp (the real
// 1811 K value is documented in REALISM.md as a known gap).
// Molten iron oxidises fast in air (mill scale, FeO/Fe3O4/Fe2O3),
// which is why MIRON next to O2 slowly becomes RUST; quenching it
// in water freezes it to solid IRON and flashes the water to steam.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MIRON()
{
	Identifier = "DEFAULT_PT_MIRON";
	Name = "MIRON";
	Colour = 0xFF9A28_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	// Liquid iron is a thin liquid (~6 mPa*s real): flows freely.
	Loss = 0.90f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	// Liquid iron ~7000 kg/m3.
	Weight = 100;

	DefaultProperties.temp = 1873.15f;
	HeatConduct = 251;
	HeatCapacity = 0.9f;
	Description = "Molten iron. Freezes to iron below 1414 C; oxidises to rust in air, quenches to iron in water.";

	Properties = TYPE_LIQUID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_LIFE_DEC;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	// v0.5: matches IRON.cpp melting point (1811 K, real iron melt
	// 1538 C = 1811 K). Melt fires on temp >= 1811 K, solidify on
	// temp < 1811 K (strict), so the shared boundary is clean, like
	// the WTRV/WATR 373.15 K boundary; the v0.4 124 K undercooling
	// hysteresis (solidify 1687 K) is gone.
	LowTemperature = 1811.0f;
	LowTemperatureTransition = PT_IRON; //@ MIRON -> IRON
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
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 10))
				{
					// Quench: molten iron freezes, water flashes to
					// steam. 1:1 per particle (real mass ratio is
					// ~1 iron : 0.3 water, compressed as elsewhere).
					//@ MIRON + WATR -> IRON + WTRV
					sim->part_change_type(i,x,y,PT_IRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				else if (TYP(r)==PT_O2 && parts[i].temp > 1273.15f && sim->rng.chance(1, 200))
				{
					// High-temperature oxidation (mill scale):
					// molten iron + oxygen -> iron oxide (RUST).
					// The oxygen is consumed and becomes rust as
					// well — its oxygen ends up in the oxide scale:
					// 1 MIRON + 1 O2 -> 2 RUST,
					// particle-conserving (RealisticChemistry.h,
					// reaction 7, v0.4).
					//@ MIRON + O2 -> RUST + RUST
					sim->part_change_type(ID(r),x+rx,y+ry,PT_RUST);
					sim->part_change_type(i,x,y,PT_RUST);
					return 0;
				}
			}
		}
	}
	return 0;
}
