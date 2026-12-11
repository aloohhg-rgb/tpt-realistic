#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// OCHR — yellow ochre, goethite FeO(OH), the
// oldest pigment (cave paintings); earth pigment
// of hydrated iron oxide with clay/silica.
//
// Real properties: goethite density ~4.3 g/cm3
// (ochre earth ~2.5-3.5), cp ~0.65 J/g/K, k ~1
// W/m/K powder-effective (mineral references; CRC
// Handbook). Heating dehydrates it to red hematite
// (yellow ochre -> red ochre, ~250-350 C), the
// oldest deliberate pigment transformation. Formed
// by weathering/hydration of HEMA in WATR (HEMA.cpp,
// very slow) or seeded as dug earth. Iron-oxide
// permanence is the point: alkali, bleach, ozone
// and water do nothing, only acid dissolves it
// slowly and a furnace reduces it like any ore:
//     OCHR (self) -> HEMA + WTRV spawn (calcination
//     to red ochre; 1/50 above 600 K)
//     OCHR + ACID -> SALT + WATR (slow dissolution;
//     1/200)
//     OCHR + HSO4 -> SALT + WATR (dissolution; 1/100)
//     OCHR + CMON -> MIRON + CO2 (furnace reduction,
//     ochre as iron ore; 1/50 above 700 K)
//     OCHR + ALUM -> MIRON + ASH (aluminothermic,
//     molten ALUM accepted; 1/100 above 900 K)
//     OCHR + H2S -> FESU + WTRV (sulfide darkening;
//     1/200)
//     OCHR + SO2 -> SALT + WATR (acid-rain attack,
//     very slow; 1/500)
// Deliberate non-reactions: BASE/BLEA/OZON/WATR/
// BRIN/FATT (fresco- and oil-fast permanent
// pigment). Loop: calcination vents WTRV; HEMA
// rehydrating to OCHR is 1/500 weathering, nothing
// cycles free.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_OCHR()
{
	Identifier = "DEFAULT_PT_OCHR";
	Name = "OCHR";
	Colour = 0xC8862A_rgb;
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

	Weight = 40;

	HeatConduct = 2;
	Description = "Yellow ochre pigment (goethite). Calcines to red hematite; permanent in alkali, bleach and water.";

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
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 50))
	{
		//@ OCHR -> HEMA + WTRV (calcination to red ochre)
		sim->part_change_type(i,x,y,PT_HEMA);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_WTRV);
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
				// OCHR + ACID -> SALT + WATR (slow acid dissolution)
				if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ OCHR + ACID -> SALT + WATR (slow acid dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// OCHR + HSO4 -> SALT + WATR (acid dissolution)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 100))
				{
					//@ OCHR + HSO4 -> SALT + WATR (acid dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// OCHR + CMON -> MIRON + CO2 (furnace reduction)
				else if (rt==PT_CMON && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ OCHR + CMON -> MIRON + CO2 (furnace reduction)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// OCHR + ALUM -> MIRON + ASH (aluminothermic reduction)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ OCHR + ALUM -> MIRON + ASH (aluminothermic reduction)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// OCHR + H2S -> FESU + WTRV (sulfide darkening)
				else if (rt==PT_H2S && sim->rng.chance(1, 200))
				{
					//@ OCHR + H2S -> FESU + WTRV (sulfide darkening)
					sim->part_change_type(i,x,y,PT_FESU);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// OCHR + SO2 -> SALT + WATR (acid-rain attack)
				else if (rt==PT_SO2 && sim->rng.chance(1, 500))
				{
					//@ OCHR + SO2 -> SALT + WATR (acid-rain attack)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
