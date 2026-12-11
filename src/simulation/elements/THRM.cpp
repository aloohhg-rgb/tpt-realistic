#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

static int update(UPDATE_FUNC_ARGS);

void Element::Element_THRM()
{
	Identifier = "DEFAULT_PT_THRM";
	Name = "THRM";
	Colour = 0xA08090_rgb;
	MenuVisible = 1;
	MenuSection = SC_EXPLOSIVE;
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
	Meltable = 2;
	Hardness = 2;

	Weight = 90;

	HeatConduct = 211;
	Description = "Thermite. Burns into extremely hot molten metal.";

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
	// Thermite ignition (see RealisticChemistry.h, reaction 4):
	// Fe2O3 + 2 Al -> 2 Fe + Al2O3. Real thermite ignites only above
	// ~1200 C (1473 K) and then burns self-sustaining at ~2500 C, needing
	// no air (the iron oxide is its own oxidiser). If this particle has
	// been heated to the ignition temperature by any means (e.g. conducted
	// heat from hot metal, with no flame in contact), ignite it here.
	// Flame/lava/plasma contact ignites THRM separately in FIRE.cpp
	// (Element_FIRE_update, Area 1's file); both routes converge on the
	// same burn state below, so there is no double handling: once this
	// particle has become LAVA, this update no longer runs for it.
	// The burn state is LAVA carrying THRM at 3500 K with tmp = 20;
	// Simulation.cpp holds it at 3500 K while tmp > 0 and solidifies it
	// to BMTL (molten iron -> iron) on cooling, which is the correct
	// product. No Al2O3 slag particle is produced (simplification).
	if (parts[i].temp >= 1473.0f)
	{
		//@ THRM -> LAVA(THRM), 3500 K, self-sustaining burn
		sim->part_change_type(i, x, y, PT_LAVA);
		parts[i].ctype = PT_THRM;
		parts[i].life = 400;
		parts[i].temp = 3500.0f;
		parts[i].tmp = 20;
		return 1;
	}
	return 0;
}
