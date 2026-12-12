#include "simulation/ElementCommon.h"
#include "simulation/RealisticLiquids.h" // Area 1: real density/viscosity table + cohesion heuristic

static int update(UPDATE_FUNC_ARGS);

void Element::Element_DSTW()
{
	Identifier = "DEFAULT_PT_DSTW";
	Name = "DSTW";
	Colour = 0x3A6FB8_rgb;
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

	Weight = 30; // Same as WATR: distilled water ~998 kg/m3 [W1].

	DefaultProperties.temp = R_TEMP - 2.0f + 273.15f;
	HeatConduct = 23;
	// Same volumetric heat capacity as WATR (4.19 MJ/m3/K real, 2.0 game-scale).
	HeatCapacity = 2.0f;
	Description = "Distilled water, does not conduct electricity.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS | PROP_PHOTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = 273.15f;
	LowTemperatureTransition = PT_ICEI; //@ DSTW -> ICEI(DSTW)
	HighTemperature = 373.15f; // v0.5: real 100 C = 373.15 K, coordinated with WTRV condense
	HighTemperatureTransition = PT_WTRV; //@ DSTW -> WTRV

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Surface-tension-like cohesion, as in WATR (strength 1.0).
	RealisticLiquids::ApplyLiquidCohesion(parts, i, x, y, PT_DSTW, pmap, 1.0f);

	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				switch (TYP(r))
				{
				case PT_SALT:
					if (sim->rng.chance(1, 50))
					{
						//@ DSTW + SALT -> 2xSLTW
						sim->part_change_type(i,x,y,PT_SLTW);
						// on average, convert 3 DSTW to SLTW before SALT turns into SLTW
						if (sim->rng.chance(1, 3))
							sim->part_change_type(ID(r),x+rx,y+ry,PT_SLTW);
					}
					break;
				case PT_SLTW:
					if (sim->rng.chance(1, 2000))
					{
						//@ DSTW + SLTW -> 2xSLTW
						sim->part_change_type(i,x,y,PT_SLTW);
						break;
					}
				case PT_WATR:
					if (sim->rng.chance(1, 100))
					{
						//@ DSTW + WATR -> 2xWATR
						sim->part_change_type(i,x,y,PT_WATR);
					}
					break;
				case PT_RBDM:
				case PT_LRBD:
					if ((sim->legacy_enable||parts[i].temp>12.0f) && sim->rng.chance(1, 100))
					{
						//@ DSTW + RBDM/LRBD -> FIRE + RBDM/LRBD
						sim->part_change_type(i,x,y,PT_FIRE);
						parts[i].life = 4;
					}
					break;
				case PT_FIRE:
					sim->kill_part(ID(r));
					if (sim->rng.chance(1, 30))
					{
						sim->kill_part(i);
						return 1;
					}
					break;
				case PT_SMKE:
					if (parts[ID(r)].temp > (40 + 273.15f) && parts[ID(r)].temp < (60 + 273.15f) &&
						parts[i].temp > (40 + 273.15f) && parts[i].temp < (60 + 273.15f))
					{
						if (sim->rng.chance(1, 100))
						{
							//@ DSTW + SMKE -> BASE
							sim->part_change_type(i,x,y,PT_BASE);
							parts[i].life = 1;
							sim->kill_part(ID(r));
						}
					}
					break;
				default:
					continue;
				}
			}
		}
	}
	return 0;
}
