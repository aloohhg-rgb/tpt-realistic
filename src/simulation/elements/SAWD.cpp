#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// v0.19: hot alkali kraft-pulps sawdust to cellulose
// (CELL): lignin dissolves into the spent liquor
// (SALT proxy), fibres remain. SAWD and BASE are
// both ITH, so the 400 K gate is reachable.
static int update(UPDATE_FUNC_ARGS);

void Element::Element_SAWD()
{
	Identifier = "DEFAULT_PT_SAWD";
	Name = "SAWD";
	Colour = 0xF0F0A0_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.7f;
	AirDrag = 0.02f * CFDS;
	AirLoss = 0.96f;
	Loss = 0.80f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
       	Hardness = 29;

	Weight = 18;

	HeatConduct = 70;
	Description = "Sawdust. Floats on water.";

	Properties = TYPE_PART | PROP_NEUTPASS;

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
				auto rt = TYP(r);
				// SAWD + BASE -> CELL + SALT (kraft pulping)
				if (rt==PT_BASE && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ SAWD + BASE -> CELL + SALT (kraft pulping)
					sim->part_change_type(i,x,y,PT_CELL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
