#include "simulation/ElementCommon.h"
// ZNCL - zinc chloride powder (ZnCl2), Leclanche dry-cell
// electrolyte and soldering flux. Density ~2.91 g/cm3,
// cp ~0.73 J/g/K, melts 290 C, boils 732 C, strongly
// deliquescent (CRC Handbook). ITH so the roasting gate
// is reachable. Formed by ZNOX + ACID (ZNOX.cpp, product
// upgraded from SALT), ZINC + ACID (ZINC.cpp, upgraded)
// and ZINC + CHLO (ZINC.cpp).
// Reactions:
//     ZNCL + WATR -> 2xBRIN (deliquescence/dissolution); 1/20
//     ZNCL + BASE -> ZNOX + SALT (hydroxide precipitation, oxide proxy); 1/20
//     ZNCL + KOH -> ZNOX + SALT (alkali precipitation); 1/20
//     ZNCL + AMMO -> SALT + WATR (ammine complex); 1/50
//     ZNCL + H2S -> ASH + ACID (ZnS precipitation proxy); 1/50
//     ZNCL + MAGN -> ZINC + SALT (displacement); 1/50
//     ZNCL + ALUM -> ZINC + SALT (displacement); 1/100
//     ZNCL + O2 -> ZNOX + CHLO (roasting); 1/100 above 800 K

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ZNCL()
{
	Identifier = "DEFAULT_PT_ZNCL";
	Name = "ZNCL";
	Colour = 0xE2E8DC_rgb;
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

	Weight = 29;

	HeatConduct = 1;
	Description = "Zinc chloride. Deliquescent Leclanche-cell electrolyte salt; precipitates zinc oxide with alkali.";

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
				// ZNCL + WATR -> 2xBRIN (deliquescence/dissolution)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ ZNCL + WATR -> 2xBRIN (deliquescence/dissolution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ZNCL + BASE -> ZNOX + SALT (hydroxide precipitation, oxide proxy)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ ZNCL + BASE -> ZNOX + SALT (hydroxide precipitation, oxide proxy)
					sim->part_change_type(i,x,y,PT_ZNOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ZNCL + KOH -> ZNOX + SALT (alkali precipitation)
				else if (rt==PT_KOH && sim->rng.chance(1, 20))
				{
					//@ ZNCL + KOH -> ZNOX + SALT (alkali precipitation)
					sim->part_change_type(i,x,y,PT_ZNOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ZNCL + AMMO -> SALT + WATR (ammine complex)
				else if (rt==PT_AMMO && sim->rng.chance(1, 50))
				{
					//@ ZNCL + AMMO -> SALT + WATR (ammine complex)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ZNCL + H2S -> ASH + ACID (ZnS precipitation proxy)
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ ZNCL + H2S -> ASH + ACID (ZnS precipitation proxy)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// ZNCL + MAGN -> ZINC + SALT (displacement)
				else if (rt==PT_MAGN && sim->rng.chance(1, 50))
				{
					//@ ZNCL + MAGN -> ZINC + SALT (displacement)
					sim->part_change_type(i,x,y,PT_ZINC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ZNCL + ALUM -> ZINC + SALT (displacement)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && sim->rng.chance(1, 100))
				{
					//@ ZNCL + ALUM -> ZINC + SALT (displacement)
					sim->part_change_type(i,x,y,PT_ZINC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ZNCL + O2 -> ZNOX + CHLO (roasting)
				else if (rt==PT_O2 && parts[i].temp > 800.15f && sim->rng.chance(1, 100))
				{
					//@ ZNCL + O2 -> ZNOX + CHLO (roasting)
					sim->part_change_type(i,x,y,PT_ZNOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CHLO);
					return 0;
				}
			}
		}
	}
	return 0;
}
