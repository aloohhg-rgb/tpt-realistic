#include "simulation/ElementCommon.h"
#include "simulation/RealisticLiquids.h" // Area 1: real density/viscosity table + cohesion heuristic

static int update(UPDATE_FUNC_ARGS);

void Element::Element_WATR()
{
	Identifier = "DEFAULT_PT_WATR";
	Name = "WATR";
	Colour = 0x2E5FA3_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	Weight = 30; // Game-scale weight; real density ~998 kg/m3 at 20 C [W1].
	             // Kept at 30 so oil (26) floats on water and lava (60) sinks.

	DefaultProperties.temp = R_TEMP - 2.0f + 273.15f;
	HeatConduct = 29;
	// Volumetric heat capacity, game-scale: real water is 4.19 MJ/m3/K,
	// the highest of the liquids here, so water is the heat sink of the
	// game (compressed from 4.19 towards the 1.0 default to limit the
	// balance shift). See RealisticLiquids.h.
	HeatCapacity = 2.0f;
	Description = "Water. Conducts electricity, freezes, and extinguishes fires.";

	Properties = TYPE_LIQUID | PROP_CONDUCTS | PROP_LIFE_DEC | PROP_NEUTPASS | PROP_PHOTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = 273.15f;
	LowTemperatureTransition = PT_ICEI; //@ WATR -> ICEI
	HighTemperature = 373.15f; // v0.5: real 100 C = 373.15 K, coordinated with WTRV condense
	HighTemperatureTransition = PT_WTRV; //@ WATR -> WTRV

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Surface-tension-like cohesion (heuristic, not real surface tension):
	// droplets hold together and free surfaces smooth out. See
	// RealisticLiquids.h. Strength 1.0 for water (0.0728 N/m [W1]).
	RealisticLiquids::ApplyLiquidCohesion(parts, i, x, y, PT_WATR, pmap, 1.0f);

	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				if (TYP(r)==PT_SALT && sim->rng.chance(1, 50))
				{
					//@ WATR + SALT -> SLTW + SALT
					sim->part_change_type(i,x,y,PT_SLTW);
					// on average, convert 3 WATR to SLTW before SALT turns into SLTW
					if (sim->rng.chance(1, 3))
						sim->part_change_type(ID(r),x+rx,y+ry,PT_SLTW);
				}
				else if ((TYP(r)==PT_RBDM||TYP(r)==PT_LRBD) && (sim->legacy_enable||parts[i].temp>(273.15f+12.0f)) && sim->rng.chance(1, 100))
				{
					//@ WATR + RBDM/LRBD -> FIRE + RBDM/LRBD
					sim->part_change_type(i,x,y,PT_FIRE);
					parts[i].life = 4;
					parts[i].ctype = PT_WATR;
				}
				else if (TYP(r)==PT_FIRE && parts[ID(r)].ctype!=PT_WATR)
				{
					sim->kill_part(ID(r));
					if (sim->rng.chance(1, 30))
					{
						sim->kill_part(i);
						return 1;
					}
				}
				else if (TYP(r)==PT_SLTW && sim->rng.chance(1, 2000))
				{
					//@ WATR + SLTW -> 2xSLTW
					sim->part_change_type(i,x,y,PT_SLTW);
				}
				else if (TYP(r)==PT_SPRK && sim->rng.chance(1, 200))
				{
					// Electrolysis (see RealisticChemistry.h,
					// reaction 8): 2 H2O -> 2 H2 + O2. A spark
					// through water splits it; this particle
					// becomes H2 and one neighbouring WATR
					// particle becomes O2 (1:1 per particle; the
					// real 2:2:1 volume ratio is compressed).
					//@ WATR + SPRK -> H2 + O2
					sim->part_change_type(i,x,y,PT_H2);
					for (auto gx = -1; gx <= 1; gx++)
					{
						for (auto gy = -1; gy <= 1; gy++)
						{
							if ((gx || gy) && TYP(pmap[y+gy][x+gx])==PT_WATR)
							{
								sim->part_change_type(ID(pmap[y+gy][x+gx]),x+gx,y+gy,PT_O2);
								return 0;
							}
						}
					}
					return 0;
				}
				else if (TYP(r)==PT_ROCK && fabs(parts[i].vx)+fabs(parts[i].vy) >= 0.5 && sim->rng.chance(1, 1000)) // ROCK erosion
				{
					//@ WATR + ROCK -> WATR + SAND/STNE
					if (sim->rng.chance(1,3))
						sim->part_change_type(ID(r),x+rx,y+ry,PT_SAND);
					else
						sim->part_change_type(ID(r),x+rx,y+ry,PT_STNE);
				}
			}
		}
	}
	return 0;
}
