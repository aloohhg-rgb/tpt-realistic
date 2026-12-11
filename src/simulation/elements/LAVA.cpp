#include "simulation/ElementCommon.h"
#include "graphics/RealisticVisuals.h"
#include "FIRE.h"

static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_LAVA()
{
	Identifier = "DEFAULT_PT_LAVA";
	Name = "LAVA";
	Colour = 0xE05010_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.3f;
	AirDrag = 0.02f * CFDS;
	AirLoss = 0.95f;
	// Basalt lava viscosity is 10^2-10^5 Pa*s [L1], five orders of magnitude
	// above water; the strongest per-frame damping of any liquid (0.70),
	// plus the temperature-dependent drag in Element_FIRE_update (LAVA
	// shares FIRE's update): hot lava creeps, cooling lava stiffens.
	Loss = 0.70f;
	Collision = 0.0f;
	// Slower fall than water: a viscous flow does not accelerate like water.
	Gravity = 0.10f;
	Diffusion = 0.00f;
	HotAir = 0.0003f	* CFDS;
	Falldown = 2;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 2;
	PhotonReflectWavelengths = 0x3FF00000;

	// Basalt density ~2700 kg/m3 [L1], by far the densest liquid here, so
	// lava sinks through water and oil. Game-scale weight 60 (water 30);
	// the full density ratio would be ~81 and would make displacement
	// excessively aggressive, so this is a deliberate compromise.
	Weight = 60;

	DefaultProperties.temp = R_TEMP + 1500.0f + 273.15f;
	HeatConduct = 60;
	// Volumetric heat capacity, game-scale: real basalt ~2.7 MJ/m3/K
	// vs water 4.19, so lava holds heat well but less than water.
	HeatCapacity = 1.3f;
	Description = "Molten lava. Ignites flammable materials. Generated when metals and other materials melt, solidifies when cold.";

	Properties = TYPE_LIQUID|PROP_LIFE_DEC;
	CarriesTypeIn = 1U << FIELD_CTYPE;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = MAX_TEMP;// check for lava solidification at all temperatures
	LowTemperatureTransition = ST;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &Element_FIRE_update;
	Graphics = &graphics;
	Create = &create;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*colr = cpart->life * 2 + 0xE0;
	*colg = cpart->life * 1 + 0x50;
	*colb = cpart->life / 2 + 0x10;
	if (*colr>255) *colr = 255;
	if (*colg>192) *colg = 192;
	if (*colb>128) *colb = 128;
	*firea = 40;
	*firer = *colr;
	*fireg = *colg;
	*fireb = *colb;
	// REALISM v0.4 (heat shimmer, honest alternative): a real shimmer
	// needs a resample pass over a retained pre-shimmer frame, which
	// only exists under DISPLAY_WARP — see RealisticVisuals.h and
	// REALISM-visuals.md. What a lava particle CAN do in its own
	// graphics() is wobble its glow: while hotter than the 800 K
	// shimmer threshold, firea breathes +/-10% on the shared
	// travelling sine wave (HeatGlowWobblePermille), so the glow above
	// hot lava shimmers instead of sitting flat. Gated on
	// realisticVisuals && heatShimmer (the shimmer toggle, default
	// OFF — it now gates something real for the first time). This is
	// a glow wobble, NOT a spatial shimmer: nothing is displaced,
	// and FIRE / other hot elements are untouched (their files are
	// outside this worker's scope). Cost: one sine-table lookup per
	// hot LAVA particle per frame; the body colour is untouched.
	if (gfctx.ren->realisticVisuals && gfctx.ren->heatShimmer && realistic::HeatShimmerActive(cpart->temp))
		*firea = *firea * realistic::HeatGlowWobblePermille(nx, ny, gfctx.sim->currentTick) / 1000;
	*pixel_mode |= FIRE_ADD;
	*pixel_mode |= PMODE_BLUR;
	//Returning 0 means dynamic, do not cache
	return 0;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].life = sim->rng.between(240, 359);
}
