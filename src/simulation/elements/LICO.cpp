#include "simulation/ElementCommon.h"
// LICO - lithium cobalt oxide powder (LiCoO2), the original
// lithium-ion cathode. Density ~5.05 g/cm3, cp ~0.85 J/g/K
// approx. (battery-materials references; CRC Handbook).
// Delithiated/charged cobalt oxide is thermally unstable:
// above ~200 C it releases O2 and oxidises electrolyte -
// the thermal-runaway step. ITH so hot gates are reachable.
// Formed by calcining COBT with LITH (COBT.cpp, air O2
// compressed out; gate 420 K below the 480 K runaway gate).
// Reactions:
//     LICO -> ASH + O2 (thermal runaway oxygen release); 1/50 above 480 K
//     LICO + ELYT -> ASH + CO2 (cathode oxidises electrolyte); 1/20 above 420 K
//     LICO + ACID -> SALT + WATR (acid leaching, recycling); 1/50
//     LICO + HSO4 -> SALT + WATR (sulfate leaching); 1/20
//     LICO + GRPH -> COBT + CO2 (carbothermal recycling); 1/100 above 500 K
//     LICO + H2 -> COBT + WTRV (hydrogen reduction); 1/100 above 500 K
//     LICO + WATR -> ASH + BASE (moisture degradation, LiOH leach); 1/500
//     LICO + COAL -> COBT + CO2 (smelter recycling); 1/50 above 700 K

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LICO()
{
	Identifier = "DEFAULT_PT_LICO";
	Name = "LICO";
	Colour = 0x2A2A35_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.08f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.2f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 51;

	HeatConduct = 1;
	Description = "Lithium cobalt oxide cathode. Releases oxygen and oxidises electrolyte when hot (thermal runaway); acid leaches it for recycling.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable (v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 480.15f && sim->rng.chance(1, 50))
	{
		//@ LICO -> ASH + O2 (thermal runaway oxygen release)
		sim->part_change_type(i,x,y,PT_ASH);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_O2);
				break;
			}
		}
		return 0;
	}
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
				// LICO + ELYT -> ASH + CO2 (cathode oxidises electrolyte)
				if (rt==PT_ELYT && parts[i].temp > 420.15f && sim->rng.chance(1, 20))
				{
					//@ LICO + ELYT -> ASH + CO2 (cathode oxidises electrolyte)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// LICO + ACID -> SALT + WATR (acid leaching, recycling)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ LICO + ACID -> SALT + WATR (acid leaching, recycling)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LICO + HSO4 -> SALT + WATR (sulfate leaching)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ LICO + HSO4 -> SALT + WATR (sulfate leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LICO + GRPH -> COBT + CO2 (carbothermal recycling)
				else if (rt==PT_GRPH && parts[i].temp > 500.15f && sim->rng.chance(1, 100))
				{
					//@ LICO + GRPH -> COBT + CO2 (carbothermal recycling)
					sim->part_change_type(i,x,y,PT_COBT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// LICO + H2 -> COBT + WTRV (hydrogen reduction)
				else if (rt==PT_H2 && parts[i].temp > 500.15f && sim->rng.chance(1, 100))
				{
					//@ LICO + H2 -> COBT + WTRV (hydrogen reduction)
					sim->part_change_type(i,x,y,PT_COBT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// LICO + WATR -> ASH + BASE (moisture degradation, LiOH leach)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ LICO + WATR -> ASH + BASE (moisture degradation, LiOH leach)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BASE);
					return 0;
				}
				// LICO + COAL -> COBT + CO2 (smelter recycling)
				else if (rt==PT_COAL && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ LICO + COAL -> COBT + CO2 (smelter recycling)
					sim->part_change_type(i,x,y,PT_COBT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
