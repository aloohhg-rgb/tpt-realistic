#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// PETE — PET polyester solid (polyethylene
// terephthalate; bottles, polyester fibre, film).
//
// Real properties: density ~1.38 g/cm3, cp ~1.2
// J/g/K, k ~0.24 W/m/K, melts ~260 C, decomposes
// ~350 C (polymer references). ITH solid (POLY
// precedent). Formed by the compressed TOLU
// oxidation/polycondensation chain (TOLU.cpp; real
// feedstock is p-xylene). The ester link hydrolyses
// like NYLN's amide but with the opposite pH
// preference — alkali fast, acid slow — and the
// glycol half comes back as GLYC (glycerol proxy
// for ethylene glycol), which is the chemical-
// recycling story:
//     PETE + BASE -> SALT + GLYC (alkaline
//     hydrolysis; 1/50 above 350 K)
//     PETE + MTOH -> OIL + GLYC (methanolysis
//     recycling; 1/200, catalyst compressed out —
//     a hot gate would be dead, MTOH boils at 338 K)
//     PETE + WTRV -> OIL + GLYC (steam hydrolysis;
//     1/200 above 500 K)
//     PETE + ACID -> OIL + WATR (acid hydrolysis,
//     slow; 1/500 above 400 K)
//     PETE + AMMO -> NYLN + GLYC (aminolysis to
//     amide, NYLN proxy; 1/200 above 400 K)
//     PETE (self) -> OIL + CO2 spawn (pyrolysis;
//     1/50 above 650 K)
//     PETE + O2 -> CO2 + WTRV (burning, low soot;
//     1/50 above 600 K)
// Deliberate non-reactions: cold WATR/BRIN/ACID
// (bottles hold drinks). Loop note: PETE -> NYLN
// by aminolysis spends AMMO and vents GLYC.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PETE()
{
	Identifier = "DEFAULT_PT_PETE";
	Name = "PETE";
	Colour = 0xDCE8F0_rgb;
	MenuVisible = 1;
	MenuSection = SC_SOLIDS;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.90f;
	Loss = 0.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 27;

	HeatConduct = 1;
	Description = "PET polyester. Bottles and fibre; hydrolysed by hot alkali, methanolysed back to glycol.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition gates in update() are
	// reachable (softening/melting not modelled).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 650.15f && sim->rng.chance(1, 50))
	{
		//@ PETE -> OIL + CO2 (pyrolysis)
		sim->part_change_type(i,x,y,PT_OIL);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_CO2);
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
				// PETE + BASE -> SALT + GLYC (alkaline hydrolysis)
				if (rt==PT_BASE && parts[i].temp > 350.15f && sim->rng.chance(1, 50))
				{
					//@ PETE + BASE -> SALT + GLYC (alkaline hydrolysis)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// PETE + MTOH -> OIL + GLYC (methanolysis)
				else if (rt==PT_MTOH && sim->rng.chance(1, 200))
				{
					//@ PETE + MTOH -> OIL + GLYC (methanolysis)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// PETE + WTRV -> OIL + GLYC (steam hydrolysis)
				else if (rt==PT_WTRV && parts[i].temp > 500.15f && sim->rng.chance(1, 200))
				{
					//@ PETE + WTRV -> OIL + GLYC (steam hydrolysis)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// PETE + ACID -> OIL + WATR (acid hydrolysis)
				else if (rt==PT_ACID && parts[i].temp > 400.15f && sim->rng.chance(1, 500))
				{
					//@ PETE + ACID -> OIL + WATR (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PETE + AMMO -> NYLN + GLYC (aminolysis)
				else if (rt==PT_AMMO && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ PETE + AMMO -> NYLN + GLYC (aminolysis)
					sim->part_change_type(i,x,y,PT_NYLN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// PETE + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ PETE + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
