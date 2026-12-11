#include "simulation/ElementCommon.h"
// PEAT - peat solid, waterlogged partly-decayed plant
// matter. Bulk density ~0.4 g/cm3, cp ~1.9 J/g/K approx.
// (soil-science references). ITH. Formed from waterlogged
// SAWD (SAWD.cpp, very slow). Dried peat is a fuel and a
// smouldering-fire hazard; buried and heated over
// geological time it coalifies to COAL releasing CH4
// (compressed into the 700 K gate).
// Reactions:
//     PEAT -> COAL + CH4 (coalification, methane released); 1/200 above 700 K
//     PEAT -> SOOT + CO2 (pyrolysis / smouldering char); 1/100 above 550 K
//     PEAT + O2 -> CO2 + ASH (peat fuel burning); 1/50 above 450 K
//     PEAT + WATR -> HUMS + BRIN (waterlogged decay to humus, acidic leachate); 1/500
//     PEAT + BASE -> BRIN + WATR (alkali extraction, humate solution); 1/200
//     PEAT + ACID -> SOOT + CO2 (acid dehydration charring); 1/500
//     PEAT + CALC -> HUMS + CO2 (limed peat compost); 1/200
//     PEAT + PLNT -> HUMS + 2xPLNT (peat growing medium, slow sprout); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PEAT()
{
	Identifier = "DEFAULT_PT_PEAT";
	Name = "PEAT";
	Colour = 0x3A2A18_rgb;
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

	Flammable = 40;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 18;

	HeatConduct = 1;
	Description = "Peat. Waterlogged plant matter: burns as fuel, smoulders, and coalifies to coal with methane under heat.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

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
	if (parts[i].temp > 700.15f && sim->rng.chance(1, 200))
	{
		//@ PEAT -> COAL + CH4 (coalification, methane released)
		sim->part_change_type(i,x,y,PT_COAL);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_CH4);
				break;
			}
		}
		return 0;
	}
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 100))
	{
		//@ PEAT -> SOOT + CO2 (pyrolysis / smouldering char)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_CO2);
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
				// PEAT + O2 -> CO2 + ASH (peat fuel burning)
				if (rt==PT_O2 && parts[i].temp > 450.15f && sim->rng.chance(1, 50))
				{
					//@ PEAT + O2 -> CO2 + ASH (peat fuel burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// PEAT + WATR -> HUMS + BRIN (waterlogged decay to humus, acidic leachate)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ PEAT + WATR -> HUMS + BRIN (waterlogged decay to humus, acidic leachate)
					sim->part_change_type(i,x,y,PT_HUMS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// PEAT + BASE -> BRIN + WATR (alkali extraction, humate solution)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ PEAT + BASE -> BRIN + WATR (alkali extraction, humate solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PEAT + ACID -> SOOT + CO2 (acid dehydration charring)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ PEAT + ACID -> SOOT + CO2 (acid dehydration charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// PEAT + CALC -> HUMS + CO2 (limed peat compost)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ PEAT + CALC -> HUMS + CO2 (limed peat compost)
					sim->part_change_type(i,x,y,PT_HUMS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// PEAT + PLNT -> HUMS + 2xPLNT (peat growing medium, slow sprout)
				else if (rt==PT_PLNT && sim->rng.chance(1, 500))
				{
					//@ PEAT + PLNT -> HUMS + 2xPLNT (peat growing medium, slow sprout)
					for (auto gx = -1; gx <= 1; gx++)
					{
						for (auto gy = -1; gy <= 1; gy++)
						{
							if ((gx || gy) && !pmap[y+gy][x+gx])
							{
								auto np = sim->create_part(-1, x+gx, y+gy, PT_PLNT);
								if (np >= 0)
								{
									parts[np].life = 0;
									parts[np].ctype = parts[ID(r)].ctype;
								}
								sim->part_change_type(i,x,y,PT_HUMS);
								return 0;
							}
						}
					}
				}
			}
		}
	}
	return 0;
}
