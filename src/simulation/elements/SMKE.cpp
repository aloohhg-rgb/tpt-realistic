#include "simulation/ElementCommon.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);

void Element::Element_SMKE()
{
	Identifier = "DEFAULT_PT_SMKE";
	Name = "SMKE";
	Colour = 0x222222_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 0.9f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.97f;
	Loss = 0.20f;
	Collision = 0.0f;
	Gravity = -0.1f;
	Diffusion = 0.00f;
	HotAir = 0.001f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 1;

	DefaultProperties.temp = R_TEMP + 320.0f + 273.15f;
	HeatConduct = 88;
	Description = "Smoke, created by fire.";

	Properties = TYPE_GAS|PROP_LIFE_DEC|PROP_LIFE_KILL_DEC;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 625.0f;
	HighTemperatureTransition = PT_FIRE; //@ SMKE -> FIRE

	Update = &update;
	Graphics = &graphics;
}

static int update(UPDATE_FUNC_ARGS)
{
	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;

	// Cold smoke clears: smoke that has cooled near ambient temperature
	// dissipates twice as fast instead of lingering at full life.
	if (parts[i].temp < 320.0f)
		parts[i].life -= 1;

	// Embers: hot smoke (e.g. the 600 K ember left by a dying flame, see
	// Element_FIRE_update) can set fuel alight on contact, like a spark
	// landing on kindling. Only in open air (surround_space), as in the
	// FIRE ignition code, and only while still hot (> 550 K).
	if (parts[i].temp > 550.0f && surround_space)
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
					auto rt = TYP(r);
					if (elements[rt].Flammable && sim->rng.chance(elements[rt].Flammable, 4000))
					{
						sim->part_change_type(ID(r), x+rx, y+ry, PT_FIRE);
						parts[ID(r)].temp = restrict_flt(elements[PT_FIRE].DefaultProperties.temp + (elements[rt].Flammable/2), MIN_TEMP, MAX_TEMP);
						parts[ID(r)].life = sim->rng.between(180, 259);
						parts[ID(r)].tmp = parts[ID(r)].ctype = 0;
					}
				}
			}
		}
	}
	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*colr = 55;
	*colg = 55;
	*colb = 55;

	*firea = 75;
	*firer = 55;
	*fireg = 55;
	*fireb = 55;

	*pixel_mode = PMODE_NONE; //Clear default, don't draw pixel
	*pixel_mode |= FIRE_BLEND;
	//Returning 1 means static, cache as we please
	return 1;
}
