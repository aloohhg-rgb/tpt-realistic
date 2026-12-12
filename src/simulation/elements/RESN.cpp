#include "simulation/ElementCommon.h"
// RESN - rosin powder, mainly abietic acid
// (C20H30O2) from pine oleoresin. Density
// ~1.07 g/cm3, softens ~70-80 C, cp ~1.7 J/g/K
// (CRC Handbook; resin references). Formed by
// PINN strong-acid polymerisation, LIMN acid
// resinification and ETOH + WOOD extraction
// (ETOH.cpp). Carboxylic resin acid: BASE gives
// rosin SOAP. ITH powder, gates reachable.
// Reactions:
//     RESN -> GAS + SOOT (thermal decomposition); 1/100 above 550 K
//     RESN + BASE -> SOAP + WATR (saponification to rosin soap); 1/100
//     RESN + SOLD -> GEL + SOLD (molten rosin flux cleans solder; solder kept); 1/100; above 400 K
//     RESN + ETOH -> BRIN + BRIN (dissolves in ethanol, tincture/varnish); 1/100
//     RESN + OIL -> GEL + OIL (rosin-oil varnish; oil kept); 1/100
//     RESN + RUBR -> GEL + RUBR (tackifier for rubber; rubber kept); 1/200
//     RESN + CALC -> GEL + SALT (calcium resinate drier/grease); 1/200
//     RESN + O2 -> CO2 + WTRV (burning); 1/50; above 500 K

static int update(UPDATE_FUNC_ARGS);

void Element::Element_RESN()
{
	Identifier = "DEFAULT_PT_RESN";
	Name = "RESN";
	Colour = 0xD8A838_rgb;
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

	Flammable = 20;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 30;

	HeatConduct = 1;
	Description = "Rosin, pine resin acids. Saponifies to rosin soap, fluxes solder, tackifies rubber, varnishes oil.";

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
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 100))
	{
		//@ RESN -> GAS + SOOT (thermal decomposition)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_SOOT);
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
				// RESN + BASE -> SOAP + WATR (saponification to rosin soap)
				if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ RESN + BASE -> SOAP + WATR (saponification to rosin soap)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// RESN + SOLD -> GEL + SOLD (molten rosin flux cleans solder; solder kept)
				else if ((rt==PT_SOLD || (rt==PT_LAVA && parts[ID(r)].ctype==PT_SOLD)) && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ RESN + SOLD -> GEL + SOLD (molten rosin flux cleans solder; solder kept)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// RESN + ETOH -> BRIN + BRIN (dissolves in ethanol, tincture/varnish)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ RESN + ETOH -> BRIN + BRIN (dissolves in ethanol, tincture/varnish)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// RESN + OIL -> GEL + OIL (rosin-oil varnish; oil kept)
				else if (rt==PT_OIL && sim->rng.chance(1, 100))
				{
					//@ RESN + OIL -> GEL + OIL (rosin-oil varnish; oil kept)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// RESN + RUBR -> GEL + RUBR (tackifier for rubber; rubber kept)
				else if (rt==PT_RUBR && sim->rng.chance(1, 200))
				{
					//@ RESN + RUBR -> GEL + RUBR (tackifier for rubber; rubber kept)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// RESN + CALC -> GEL + SALT (calcium resinate drier/grease)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ RESN + CALC -> GEL + SALT (calcium resinate drier/grease)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// RESN + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ RESN + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
