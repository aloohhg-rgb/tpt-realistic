#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// MAGT — magnetite powder (Fe3O4, lodestone).
//
// Real properties: density ~5.17 g/cm3, specific
// heat ~0.67 J/g/K, melts ~1597 C, ferrimagnetic
// (CRC Handbook; NIST Chemistry WebBook). The
// magnetism has no engine hook here, so it is
// recorded, not simulated. Mixed Fe(II)/Fe(III)
// oxide, so unlike HEMA it can still oxidise:
//     4 Fe3O4 + O2 -> 6 Fe2O3 (MAGT becomes HEMA,
//     the O2 parcel is the oxidant reservoir and is
//     unchanged; 1/50 above 800 K)
// Reduction mirrors HEMA (blast furnace CMON 1/20
// above 700 K, COAL 1/50 above 900 K, H2 1/50 above
// 600 K, all to MIRON) and magnetite thermite
// (ALUM solid or molten, MIRON + ASH, +80 K capped;
// 1/20 above 900 K). Acids dissolve it slowly:
// ACID 1/100, HSO4 1/50 (SALT + WATR). ITH powder;
// CMON/COAL/H2 neighbours are ITH and ALUM's molten
// form is accepted, so every gate is reachable.
// No loop risk: HEMA is the one inter-ore product
// and HEMA never becomes MAGT (oxidation only).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MAGT()
{
	Identifier = "DEFAULT_PT_MAGT";
	Name = "MAGT";
	Colour = 0x2A2A2E_rgb;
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

	Weight = 52;

	HeatConduct = 1;
	Description = "Magnetite. Magnetic iron ore Fe3O4; oxidises to hematite when hot, reduced by CO, coal, hydrogen or aluminium.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable.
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
				// MAGT + O2 -> HEMA + O2 (oxidation to hematite)
				if (rt==PT_O2 && parts[i].temp > 800.15f && sim->rng.chance(1, 50))
				{
					//@ MAGT + O2 -> HEMA + O2 (oxidation to hematite)
					sim->part_change_type(i,x,y,PT_HEMA);
					return 0;
				}
				// MAGT + CMON -> MIRON + CO2 (blast furnace)
				else if (rt==PT_CMON && parts[i].temp > 700.15f && sim->rng.chance(1, 20))
				{
					//@ MAGT + CMON -> MIRON + CO2 (blast furnace)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// MAGT + COAL -> MIRON + CO2 (carbothermal)
				else if (rt==PT_COAL && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ MAGT + COAL -> MIRON + CO2 (carbothermal)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// MAGT + ALUM -> MIRON + ASH (thermite)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 900.15f && sim->rng.chance(1, 20))
				{
					//@ MAGT + ALUM -> MIRON + ASH (thermite)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = std::min(parts[i].temp + 80.0f, 1200.0f);
					return 0;
				}
				// MAGT + H2 -> MIRON + WTRV (hydrogen reduction)
				else if (rt==PT_H2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ MAGT + H2 -> MIRON + WTRV (hydrogen reduction)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// MAGT + ACID -> SALT + WATR (slow dissolution)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ MAGT + ACID -> SALT + WATR (slow dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MAGT + HSO4 -> SALT + WATR (dissolution)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ MAGT + HSO4 -> SALT + WATR (dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
