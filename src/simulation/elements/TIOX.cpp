#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// TIOX — titanium white, TiO2 pigment (anatase
// grade); the modern white that replaced toxic
// lead white. Same compound as RUTI ore, refined.
//
// Real properties: density ~3.9-4.2 g/cm3, cp
// ~0.69 J/g/K, k ~8 W/m/K crystal (powder lower),
// melts ~1843 C, anatase converts to rutile on
// heating ~600-800 C (pigment references; CRC
// Handbook). Formed by oxidising TITN (TITN.cpp,
// product upgraded from ASH) or seeded. Near-inert
// by design; the attacks that work are the ore
// processes run backwards or forwards:
//     TIOX (self) -> RUTI (anatase-to-rutile
//     conversion; 1/200 above 900 K)
//     TIOX + HFAC -> SALT + WATR (HF dissolution;
//     1/50)
//     TIOX + HSO4 -> SALT + WATR (hot concentrated
//     acid, sulfate process; 1/200 above 450 K)
//     TIOX + BASE -> SALT + WATR (alkali fusion;
//     1/200 above 600 K)
//     TIOX + ALUM -> TITN + ASH (aluminothermic,
//     molten ALUM accepted; 1/100 above 1000 K)
//     TIOX + MAGN -> TITN + MGOX (magnesiothermic,
//     molten MAGN accepted; 1/50 above 1000 K)
//     TIOX + CHLO -> SALT + O2 (chloride process,
//     TiCl4 proxy, carbon compressed out; 1/100
//     above 900 K)
//     TIOX + OZON -> TIOX + O2 (photocatalytic
//     surface, ozone decomposed, pigment unchanged;
//     1/100)
// Deliberate non-reactions: ACID/BLEA/WATR/BRIN/
// FATT/O2 (the permanent, non-toxic white).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_TIOX()
{
	Identifier = "DEFAULT_PT_TIOX";
	Name = "TIOX";
	Colour = 0xFAFAFC_rgb;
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

	Weight = 45;

	HeatConduct = 3;
	Description = "Titanium white pigment, titanium dioxide. Near-inert white; only HF, hot acid/alkali fusion and furnace reduction attack it.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH powder so decomposition gates in update()
	// are reachable (pigments/dyes decompose or
	// sublime rather than melting cleanly).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 900.15f && sim->rng.chance(1, 200))
	{
		//@ TIOX -> RUTI (anatase-to-rutile conversion)
		sim->part_change_type(i,x,y,PT_RUTI);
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
				// TIOX + HFAC -> SALT + WATR (HF dissolution)
				if (rt==PT_HFAC && sim->rng.chance(1, 50))
				{
					//@ TIOX + HFAC -> SALT + WATR (HF dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TIOX + HSO4 -> SALT + WATR (hot acid dissolution)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ TIOX + HSO4 -> SALT + WATR (hot acid dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TIOX + BASE -> SALT + WATR (alkali fusion)
				else if (rt==PT_BASE && parts[i].temp > 600.15f && sim->rng.chance(1, 200))
				{
					//@ TIOX + BASE -> SALT + WATR (alkali fusion)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TIOX + ALUM -> TITN + ASH (aluminothermic reduction)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 1000.15f && sim->rng.chance(1, 100))
				{
					//@ TIOX + ALUM -> TITN + ASH (aluminothermic reduction)
					sim->part_change_type(i,x,y,PT_TITN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// TIOX + MAGN -> TITN + MGOX (magnesiothermic reduction)
				else if ((rt==PT_MAGN || (rt==PT_LAVA && parts[ID(r)].ctype==PT_MAGN)) && parts[i].temp > 1000.15f && sim->rng.chance(1, 50))
				{
					//@ TIOX + MAGN -> TITN + MGOX (magnesiothermic reduction)
					sim->part_change_type(i,x,y,PT_TITN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_MGOX);
					return 0;
				}
				// TIOX + CHLO -> SALT + O2 (chloride process)
				else if (rt==PT_CHLO && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ TIOX + CHLO -> SALT + O2 (chloride process)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// TIOX + OZON -> TIOX + O2 (photocatalytic ozone decomposition)
				else if (rt==PT_OZON && sim->rng.chance(1, 100))
				{
					//@ TIOX + OZON -> TIOX + O2 (photocatalytic ozone decomposition)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
