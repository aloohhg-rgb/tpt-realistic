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
				// v0.23: nitrogen-rich composting of sawdust
				// (moisture/microbes compressed out) -> humus.
				if (rt==PT_AMMO && sim->rng.chance(1, 200))
				{
					//@ SAWD + AMMO -> HUMS + WATR (composting)
					sim->part_change_type(i,x,y,PT_HUMS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.24: near-boiling water extraction of agar
				// from algae/plant matter (seaweed compressed
				// to plant litter); checked before peat below.
				else if (rt==PT_WATR && parts[i].temp > 355.15f && sim->rng.chance(1, 200))
				{
					//@ SAWD + WATR -> AGAR + BRIN (hot agar extraction)
					sim->part_change_type(i,x,y,PT_AGAR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// v0.23: waterlogged plant litter accumulates
				// as peat, very slow, acidic leachate.
				else if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ SAWD + WATR -> PEAT + BRIN (peat accumulation)
					sim->part_change_type(i,x,y,PT_PEAT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// SAWD + BASE -> CELL + SALT (kraft pulping)
				else if (rt==PT_BASE && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ SAWD + BASE -> CELL + SALT (kraft pulping)
					sim->part_change_type(i,x,y,PT_CELL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.26: alkaline lignin oxidation to
				// vanillin (sulfite-liquor route); rolled
				// after kraft above, capped below VANL's
				// 500 K pyrolysis gate.
				else if (rt==PT_BASE && parts[i].temp > 400.15f && parts[i].temp < 490.15f && sim->rng.chance(1, 500))
				{
					//@ SAWD + BASE -> VANL + SALT (lignin oxidation to vanillin)
					sim->part_change_type(i,x,y,PT_VANL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
