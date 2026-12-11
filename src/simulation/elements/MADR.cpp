#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// MADR — madder dye, alizarin from madder root;
// the historic red dye and red-lake pigment.
//
// Real properties: alizarin density ~1.5 g/cm3,
// cp ~1.2 J/g/K (organic dye, polymer value class;
// dye references; CRC Handbook). A mordant dye:
// with alum it bonds fast to protein fibre (WOOL),
// poorly to cellulose (COTT) — fibre identity from
// v0.19 as a rate table — and precipitated on alum
// it is the red lake pigment. Organic, so bleach
// and ozone fade it where mineral reds (OCHR/VERM)
// persist. Formed by ethanol extraction of PLNT
// (ETOH.cpp, root proxy, plant kept) or seeded:
//     MADR (self) -> SOOT + CO2 spawn (pyrolysis;
//     1/50 above 550 K)
//     MADR + O2 -> CO2 + WTRV (burning; 1/50 >500 K)
//     MADR + BLEA -> ASH + SALT (bleach fading;
//     1/20)
//     MADR + OZON -> ASH + O2 (ozone fading; 1/50)
//     MADR + BASE -> SALT + WATR (alkaline shift and
//     dissolution, spent proxy; 1/100)
//     MADR + WOOL -> WOOL + WOOL (mordant dyeing,
//     dyed fibre proxy, mordant compressed; 1/100)
//     MADR + COTT -> COTT + COTT (poor cellulose
//     uptake; 1/500)
//     MADR + ALUM -> OCHR + SALT (red lake on alum,
//     OCHR as red-lake proxy; 1/100)
// Deliberate non-reactions: cold WATR/BRIN
// (sparingly soluble), cold ACID (yellow shift not
// modelled — only the litmus pair carries pH
// colour state).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MADR()
{
	Identifier = "DEFAULT_PT_MADR";
	Name = "MADR";
	Colour = 0xA81E32_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 22;

	HeatConduct = 1;
	Description = "Madder red dye (alizarin). Dyes wool fast, cotton poorly; bleach and ozone fade it, alum makes a red lake.";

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
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 50))
	{
		//@ MADR -> SOOT + CO2 (pyrolysis)
		sim->part_change_type(i,x,y,PT_SOOT);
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
				// MADR + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ MADR + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// MADR + BLEA -> ASH + SALT (bleach fading)
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ MADR + BLEA -> ASH + SALT (bleach fading)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// MADR + OZON -> ASH + O2 (ozone fading)
				else if (rt==PT_OZON && sim->rng.chance(1, 50))
				{
					//@ MADR + OZON -> ASH + O2 (ozone fading)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// MADR + BASE -> SALT + WATR (alkaline dissolution)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ MADR + BASE -> SALT + WATR (alkaline dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MADR + WOOL -> WOOL + WOOL (mordant dyeing of wool)
				else if (rt==PT_WOOL && sim->rng.chance(1, 100))
				{
					//@ MADR + WOOL -> WOOL + WOOL (mordant dyeing of wool)
					sim->part_change_type(i,x,y,PT_WOOL);
					return 0;
				}
				// MADR + COTT -> COTT + COTT (poor cotton uptake)
				else if (rt==PT_COTT && sim->rng.chance(1, 500))
				{
					//@ MADR + COTT -> COTT + COTT (poor cotton uptake)
					sim->part_change_type(i,x,y,PT_COTT);
					return 0;
				}
				// MADR + ALUM -> OCHR + SALT (red lake formation)
				else if (rt==PT_ALUM && sim->rng.chance(1, 100))
				{
					//@ MADR + ALUM -> OCHR + SALT (red lake formation)
					sim->part_change_type(i,x,y,PT_OCHR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
