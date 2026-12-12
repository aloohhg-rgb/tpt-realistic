#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

void Element::Element_GUNP()
{
	Identifier = "DEFAULT_PT_GUNP";
	Name = "GUN";
	Colour = 0x3A3A3E_rgb;
	MenuVisible = 1;
	MenuSection = SC_EXPLOSIVE;
	Enabled = 1;

	Advection = 0.7f;
	AirDrag = 0.02f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.80f;
	Collision = -0.1f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	// Burn rate (see RealisticChemistry.h, reaction 5): black powder
	// deflagrates — a subsonic burn front — it does not detonate, and its
	// nitrate is an internal oxidiser, so it needs no air. In FIRE.cpp
	// the ignition chance per tick per adjacent flame is Flammable/1000.
	// 400 (was 600) still makes GUNP 20x more ignitable than OIL/WOOD
	// (Flammable 20), so a pile burns fast, but the front now takes
	// several ticks to cross a pile instead of flashing it in 1-2 ticks.
	// Explosive = 1 is kept: burning raises pressure, which is the
	// in-game stand-in for a confined powder explosion. Auto-ignition at
	// 673 K (400 C) below matches real black powder (~300-450 C).
	Flammable = 400;
	Explosive = 1;
	Meltable = 0;
	Hardness = 10;

	Weight = 85;

	HeatConduct = 97;
	Description = "Gunpowder. Light dust, explodes on contact with fire or spark.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 673.0f;
	HighTemperatureTransition = PT_FIRE; //@ GUNP -> FIRE
}
