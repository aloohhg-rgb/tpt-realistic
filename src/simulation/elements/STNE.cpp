#include "simulation/ElementCommon.h"

void Element::Element_STNE()
{
	Identifier = "DEFAULT_PT_STNE";
	Name = "STNE";
	Colour = 0xA0A0A0_rgb;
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
	Meltable = 5;
	Hardness = 1;

	Weight = 90;

	HeatConduct = 150;
	Description = "Stone. Heavy particles, meltable.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// REALISM v0.5: real melting point ~1273 K (1000 C). Basalt
	// solidus is ~1000-1200 C (1273-1473 K) and dry granite solidus
	// ~950-1000 C, so 1273 K is the low end of the real range (was
	// the upstream 983 K / 710 C, far below any real rock solidus).
	// LAVA still solidifies to STNE at 973 K in Simulation.cpp,
	// 300 K below this melt point, so freshly solidified stone is
	// stable and the LAVA<->STNE pair cannot oscillate (see the
	// comment at the lava-solidification site in Simulation.cpp).
	// RealisticThermal.h tracks this value in two places — the
	// latent-heat band centre and the TransitionTempK clamp target
	// for STNE->LAVA — both updated to 1273 K with this change.
	HighTemperature = 1273.0f;
	HighTemperatureTransition = PT_LAVA; //@ STNE -> LAVA
}
