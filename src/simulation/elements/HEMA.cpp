#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// HEMA — hematite powder (Fe2O3, the principal
// iron ore).
//
// Real properties: density ~5.26 g/cm3, specific
// heat ~0.65 J/g/K, melts/decomposes ~1565 C
// (CRC Handbook; NIST Chemistry WebBook). Red
// streak, red earth pigment. ITH powder, all gates
// in update():
//     Blast furnace: Fe2O3 + 3 CO -> 2 Fe + 3 CO2
//     (MIRON + CO2; 1/20 above 700 K; CMON is ITH)
//     Carbothermal: HEMA + COAL -> MIRON + CO2
//     (1/50 above 900 K; COAL is ITH)
//     Thermite: Fe2O3 + 2 Al -> 2 Fe + Al2O3
//     (MIRON + ASH, +80 K capped at 1200 K; 1/20
//     above 900 K, ALUM solid or molten LAVA(ALUM)
//     accepted — ALUM melts at 933 K)
//     Hydrogen reduction (green steel): HEMA + H2
//     -> MIRON + WTRV (1/50 above 600 K; H2 is ITH)
//     Acid dissolution slow: ACID 1/100, HSO4 1/50
//     (SALT + WATR, ferric salts)
//     Sulfidation: HEMA + H2S -> FESU + WTRV
//     (1/100; gas-cleaning chemistry)
// MIRON is the molten-iron parcel of earlier rounds
// (FERO + COAL precedent). Deliberate non-reaction:
// WATR/O2 (already fully oxidised, unlike MAGT).
// No loop risk: MIRON, SALT, ASH and FESU never
// become HEMA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_HEMA()
{
	Identifier = "DEFAULT_PT_HEMA";
	Name = "HEMA";
	Colour = 0x8A3324_rgb;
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

	Weight = 53;

	HeatConduct = 1;
	Description = "Hematite. Iron ore Fe2O3; carbon monoxide, coal, hydrogen or aluminium (thermite) reduce it to iron.";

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
				// HEMA + CMON -> MIRON + CO2 (blast furnace)
				if (rt==PT_CMON && parts[i].temp > 700.15f && sim->rng.chance(1, 20))
				{
					//@ HEMA + CMON -> MIRON + CO2 (blast furnace)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// HEMA + COAL -> MIRON + CO2 (carbothermal)
				else if (rt==PT_COAL && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ HEMA + COAL -> MIRON + CO2 (carbothermal)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// HEMA + ALUM -> MIRON + ASH (thermite)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 900.15f && sim->rng.chance(1, 20))
				{
					//@ HEMA + ALUM -> MIRON + ASH (thermite)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = std::min(parts[i].temp + 80.0f, 1200.0f);
					return 0;
				}
				// HEMA + H2 -> MIRON + WTRV (hydrogen reduction)
				else if (rt==PT_H2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ HEMA + H2 -> MIRON + WTRV (hydrogen reduction)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// HEMA + ACID -> SALT + WATR (slow dissolution)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ HEMA + ACID -> SALT + WATR (slow dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// HEMA + HSO4 -> SALT + WATR (dissolution)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ HEMA + HSO4 -> SALT + WATR (dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// HEMA + WATR -> OCHR + WATR (weathering hydration to ochre, water unchanged)
			else if (rt==PT_WATR && sim->rng.chance(1, 500))
			{
				//@ HEMA + WATR -> OCHR + WATR (weathering to ochre)
				sim->part_change_type(i,x,y,PT_OCHR);
				return 0;
			}
			// HEMA + H2S -> FESU + WTRV (sulfidation)
				else if (rt==PT_H2S && sim->rng.chance(1, 100))
				{
					//@ HEMA + H2S -> FESU + WTRV (sulfidation)
					sim->part_change_type(i,x,y,PT_FESU);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
