#include "simulation/ElementCommon.h"
#include "simulation/RealisticLiquids.h" // Area 1: real density/viscosity table + cohesion heuristic

static int update(UPDATE_FUNC_ARGS);

void Element::Element_OIL()
{
	Identifier = "DEFAULT_PT_OIL";
	Name = "OIL";
	Colour = 0x404010_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	// Crude oil is ~10-100x as viscous as water (~50 mPa*s mid-range [O1]);
	// stronger per-frame velocity damping than water (0.88 vs 0.95), plus
	// the temperature-dependent drag in update() below. Oil therefore
	// spreads measurably slower than water, and thins as it heats.
	Loss = 0.88f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 20;
	Explosive = 0;
	Meltable = 0;
	Hardness = 5;

	// Crude oil density ~870 kg/m3 [O1] vs water ~998 kg/m3: lighter, so
	// oil floats on water. Game-scale weight 26 (water 30).
	Weight = 26;

	HeatConduct = 42;
	// Volumetric heat capacity, game-scale: real crude ~1.65 MJ/m3/K
	// vs water 4.19, so oil heats/cools faster than water.
	HeatCapacity = 0.8f;
	Description = "Flammable, turns into GAS at low pressure or high temperature.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 333.0f;
	HighTemperatureTransition = PT_GAS; //@ OIL -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Temperature-dependent viscosity [O1]: cold oil is thick and barely
	// flows; hot oil thins out and spreads almost like water.
	float drag = RealisticLiquids::OilViscosityDrag(parts[i].temp);
	parts[i].vx *= drag;
	parts[i].vy *= drag;

	// Surface-tension-like cohesion, weaker than water: crude oil surface
	// tension is ~0.025-0.030 N/m vs water's 0.073 N/m.
	RealisticLiquids::ApplyLiquidCohesion(parts, i, x, y, PT_OIL, pmap, 0.5f);
	// v0.19: fatty-acid proxy esterifies with glycerol
	// to triglyceride fat, venting water (compressed;
	// ungated because OIL boils at 333 K).
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				if (TYP(r)==PT_GLYC && sim->rng.chance(1, 200))
				{
					//@ OIL + GLYC -> FATT + WATR (esterification)
					sim->part_change_type(i,x,y,PT_FATT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
