#include "simulation/ElementCommon.h"
// LIFP - lithium iron phosphate powder (LiFePO4), the
// olivine lithium-ion cathode. Density ~3.6 g/cm3, cp ~0.9
// J/g/K approx. (battery-materials references). The strong
// P-O bond keeps oxygen bound to far higher temperature
// than LICO - the safety contrast is the rate table below.
// ITH. Formed hydrothermally from FERO + PHAC (FERO.cpp,
// lithium source compressed out; gate 380 K below PHAC
// 431 K transition and the 700 K decomposition gate).
// Reactions:
//     LIFP -> ASH + O2 (phosphate oxygen release, far hotter than LICO); 1/200 above 700 K
//     LIFP + ELYT -> ASH + CO2 (electrolyte oxidation, slow); 1/200 above 550 K
//     LIFP + ACID -> SALT + PHAC (acid leaching); 1/100
//     LIFP + HSO4 -> SALT + PHAC (sulfate leaching); 1/50
//     LIFP + GRPH -> IRON + CO2 (carbothermal recycling); 1/100 above 800 K
//     LIFP + BASE -> ASH + SALT (alkaline degradation, slow); 1/500
//     LIFP + COAL -> IRON + CO2 (smelter recycling); 1/100 above 900 K
//     LIFP + OZON -> ASH + O2 (surface oxidation); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LIFP()
{
	Identifier = "DEFAULT_PT_LIFP";
	Name = "LIFP";
	Colour = 0x4E5A4C_rgb;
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

	Weight = 36;

	HeatConduct = 1;
	Description = "Lithium iron phosphate cathode. Phosphate-bound oxygen makes it far more thermally stable than LICO; acid leaches it.";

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
	if (parts[i].temp > 700.15f && sim->rng.chance(1, 200))
	{
		//@ LIFP -> ASH + O2 (phosphate oxygen release, far hotter than LICO)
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
				// LIFP + ELYT -> ASH + CO2 (electrolyte oxidation, slow)
				if (rt==PT_ELYT && parts[i].temp > 550.15f && sim->rng.chance(1, 200))
				{
					//@ LIFP + ELYT -> ASH + CO2 (electrolyte oxidation, slow)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// LIFP + ACID -> SALT + PHAC (acid leaching)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ LIFP + ACID -> SALT + PHAC (acid leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PHAC);
					return 0;
				}
				// LIFP + HSO4 -> SALT + PHAC (sulfate leaching)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ LIFP + HSO4 -> SALT + PHAC (sulfate leaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PHAC);
					return 0;
				}
				// LIFP + GRPH -> IRON + CO2 (carbothermal recycling)
				else if (rt==PT_GRPH && parts[i].temp > 800.15f && sim->rng.chance(1, 100))
				{
					//@ LIFP + GRPH -> IRON + CO2 (carbothermal recycling)
					sim->part_change_type(i,x,y,PT_IRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// LIFP + BASE -> ASH + SALT (alkaline degradation, slow)
				else if (rt==PT_BASE && sim->rng.chance(1, 500))
				{
					//@ LIFP + BASE -> ASH + SALT (alkaline degradation, slow)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LIFP + COAL -> IRON + CO2 (smelter recycling)
				else if (rt==PT_COAL && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ LIFP + COAL -> IRON + CO2 (smelter recycling)
					sim->part_change_type(i,x,y,PT_IRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// LIFP + OZON -> ASH + O2 (surface oxidation)
				else if (rt==PT_OZON && sim->rng.chance(1, 500))
				{
					//@ LIFP + OZON -> ASH + O2 (surface oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
