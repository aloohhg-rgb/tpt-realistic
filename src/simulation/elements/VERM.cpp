#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// VERM — vermilion/cinnabar, HgS, mercury(II)
// sulfide; the scarlet pigment, and the ore from
// which mercury is roasted.
//
// Real properties: density ~8.1 g/cm3, cp ~0.21
// J/g/K, k ~0.5 W/m/K powder-effective, sublimes/
// decomposes ~580 C (mineral references; CRC
// Handbook). Famously insoluble in cold HCl and
// alkali, but roasting in air or retorting with
// iron/lime recovers MERC, and oxidising bleach or
// chlorine converts it to soluble mercury salts.
// Formed by heating SULF with MERC (SULF.cpp, dry
// process) or seeded as cinnabar ore. Light
// darkening to black metacinnabar is not modelled
// (no photon-dose state):
//     VERM (self) -> MERC + SO2 spawn (thermal
//     decomposition; 1/50 above 850 K)
//     VERM + O2 -> MERC + SO2 (roasting to mercury;
//     1/50 above 700 K)
//     VERM + IRON -> MERC + FESU (iron retort;
//     1/100 above 600 K)
//     VERM + CAO -> MERC + SALT (lime retort, CaS
//     proxy; 1/100 above 700 K)
//     VERM + H2 -> MERC + H2S (hydrogen reduction;
//     1/100 above 600 K)
//     VERM + HNO3 -> SALT + SO2 (hot oxidising acid,
//     slow; 1/500 above 400 K)
//     VERM + BLEA -> SALT + SALT (bleach oxidation
//     to soluble mercury salt proxy; 1/200)
//     VERM + CHLO -> SALT + ACID (chlorination;
//     1/200)
// Deliberate non-reactions: cold ACID/BASE/WATR/
// BRIN/FATT (permanent in oil, insoluble salt).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_VERM()
{
	Identifier = "DEFAULT_PT_VERM";
	Name = "VERM";
	Colour = 0xD8341C_rgb;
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

	Weight = 70;

	HeatConduct = 1;
	Description = "Vermilion pigment, mercury sulfide. Roasting it recovers mercury; insoluble in cold acid, attacked by bleach and chlorine.";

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
	if (parts[i].temp > 850.15f && sim->rng.chance(1, 50))
	{
		//@ VERM -> MERC + SO2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_MERC);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_SO2);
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
				// VERM + O2 -> MERC + SO2 (roasting to mercury)
				if (rt==PT_O2 && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ VERM + O2 -> MERC + SO2 (roasting to mercury)
					sim->part_change_type(i,x,y,PT_MERC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// VERM + IRON -> MERC + FESU (iron retort)
				else if (rt==PT_IRON && parts[i].temp > 600.15f && sim->rng.chance(1, 100))
				{
					//@ VERM + IRON -> MERC + FESU (iron retort)
					sim->part_change_type(i,x,y,PT_MERC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_FESU);
					return 0;
				}
				// VERM + CAO -> MERC + SALT (lime retort)
				else if (rt==PT_CAO && parts[i].temp > 700.15f && sim->rng.chance(1, 100))
				{
					//@ VERM + CAO -> MERC + SALT (lime retort)
					sim->part_change_type(i,x,y,PT_MERC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// VERM + H2 -> MERC + H2S (hydrogen reduction)
				else if (rt==PT_H2 && parts[i].temp > 600.15f && sim->rng.chance(1, 100))
				{
					//@ VERM + H2 -> MERC + H2S (hydrogen reduction)
					sim->part_change_type(i,x,y,PT_MERC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// VERM + HNO3 -> SALT + SO2 (hot oxidising acid)
				else if (rt==PT_HNO3 && parts[i].temp > 400.15f && sim->rng.chance(1, 500))
				{
					//@ VERM + HNO3 -> SALT + SO2 (hot oxidising acid)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// VERM + BLEA -> SALT + SALT (bleach oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ VERM + BLEA -> SALT + SALT (bleach oxidation)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// VERM + CHLO -> SALT + ACID (chlorination)
				else if (rt==PT_CHLO && sim->rng.chance(1, 200))
				{
					//@ VERM + CHLO -> SALT + ACID (chlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
			}
		}
	}
	return 0;
}
