#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// GELT — gelatin powder, hydrolysed collagen, the
// emulsion binder of photographic film (and a food
// protein). Density ~1.3 g/cm3, cp ~1.5 J/g/K
// approx., chars above ~300 C (food/materials
// references). Formed by hot-water extraction of
// LETH (LETH.cpp, collagen hydrolysis; cold water
// only rots leather, hot water extracts gelatin):
//     GELT + WATR -> GEL + WATR (swelling/hydration
//     to a gel, water kept; 1/50)
//     GELT + AGBR -> FILM + FILM (emulsion coating,
//     base compressed in; 1/100)
//     GELT + AGCL -> FILM + FILM (chloride
//     emulsion / salted coating; 1/200)
//     GELT + BASE -> SALT + WATR (alkaline
//     hydrolysis; 1/100 above 350 K)
//     GELT + ACID -> SALT + WATR (acid hydrolysis;
//     1/100)
//     GELT + BLEA -> ASH + SALT (bleach damage;
//     1/50)
//     GELT + OZON -> ASH + O2 (ozone damage; 1/200)
//     GELT (self) -> SOOT + AMMO spawn (protein
//     pyrolysis; 1/50 above 550 K)
// Deliberate non-reactions: BRIN, THIO (fixer
// swells gelatin but does not dissolve it cold).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GELT()
{
	Identifier = "DEFAULT_PT_GELT";
	Name = "GELT";
	Colour = 0xEAD9B0_rgb;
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

	Weight = 24;

	HeatConduct = 1;
	Description = "Gelatin. Collagen protein powder: swells in water to GEL, coats silver bromide into film emulsion, hydrolysed by acid/alkali.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition/photolysis gates in
	// update() are reachable (no clean melt modelled
	// for photographic salts/proteins; v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// GELT -> SOOT + AMMO (protein pyrolysis)
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 50))
	{
		//@ GELT -> SOOT + AMMO (protein pyrolysis)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_AMMO);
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
				// GELT + WATR -> GEL + WATR (swelling to gel)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ GELT + WATR -> GEL + WATR (swelling to gel)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// GELT + AGBR -> FILM + FILM (emulsion coating)
				else if (rt==PT_AGBR && sim->rng.chance(1, 100))
				{
					//@ GELT + AGBR -> FILM + FILM (emulsion coating)
					sim->part_change_type(i,x,y,PT_FILM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_FILM);
					return 0;
				}
				// GELT + AGCL -> FILM + FILM (emulsion coating)
				else if (rt==PT_AGCL && sim->rng.chance(1, 200))
				{
					//@ GELT + AGCL -> FILM + FILM (emulsion coating)
					sim->part_change_type(i,x,y,PT_FILM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_FILM);
					return 0;
				}
				// v0.24: gelatin + sugar sets to a sweet gel
				// (gummy/marshmallow proxy, water compressed).
				else if (rt==PT_SUCR && sim->rng.chance(1, 200))
				{
					//@ GELT + SUCR -> GEL + GEL (sweet gelatin gel)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
					return 0;
				}
				// GELT + BASE -> SALT + WATR (alkaline hydrolysis)
				else if (rt==PT_BASE && parts[i].temp > 350.15f && sim->rng.chance(1, 100))
				{
					//@ GELT + BASE -> SALT + WATR (alkaline hydrolysis)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.29: collagen is proline-rich; second BASE branch
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ GELT + BASE -> PROL + BRIN (collagen alkaline hydrolysis, proline-rich)
					sim->part_change_type(i,x,y,PT_PROL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// GELT + ACID -> SALT + WATR (acid hydrolysis)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ GELT + ACID -> SALT + WATR (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.28: gelatin is ~1/3 glycine; second ACID branch
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ GELT + ACID -> GLYN + BRIN (gelatin acid hydrolysis, glycine-rich)
					sim->part_change_type(i,x,y,PT_GLYN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// GELT + BLEA -> ASH + SALT (bleach damage)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ GELT + BLEA -> ASH + SALT (bleach damage)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// GELT + OZON -> ASH + O2 (ozone damage)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ GELT + OZON -> ASH + O2 (ozone damage)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
