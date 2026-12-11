#include "simulation/ElementCommon.h"
// DAPH - diammonium phosphate powder, (NH4)2HPO4 (DAP),
// the world's commonest phosphate fertiliser. Density
// 1.62 g/cm3, cp ~1.2 J/g/K approx. (CRC Handbook;
// fertiliser references). Decomposes from ~155 C losing
// NH3 back to MAP. ITH so hot gates are reachable.
// Formed by ammoniating MAPH (MAPH.cpp, gate below 400 K
// so the decomposition ammonia cannot re-form it hot).
// Reactions:
//     DAPH -> MAPH + AMMO (thermal ammonia loss back to MAP); 1/100 above 430 K
//     DAPH + WATR -> BRIN + BRIN (dissolution, fertiliser solution); 1/50
//     DAPH + ACID -> MAPH + SALT (acidification back to MAP); 1/50
//     DAPH + HSO4 -> MAPH + SALT (sulfuric acidification back to MAP); 1/20
//     DAPH + BASE -> AMMO + SALT (alkali drives off ammonia); 1/20
//     DAPH + CALC -> SSPH + AMMO (calcareous-soil reversion, ammonia lost); 1/200
//     DAPH + CAO -> APAT + AMMO (lime fixation, ammonia lost); 1/50
//     DAPH + PLNT -> WATR + 2xPLNT (starter-fertiliser uptake, plant sprouts); 1/50

static int update(UPDATE_FUNC_ARGS);

void Element::Element_DAPH()
{
	Identifier = "DEFAULT_PT_DAPH";
	Name = "DAPH";
	Colour = 0xC8B890_rgb;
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

	Weight = 34;

	HeatConduct = 1;
	Description = "Diammonium phosphate (DAP) fertiliser. Loses ammonia when hot or limed, acid turns it back to MAP, feeds plants fast.";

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
	if (parts[i].temp > 430.15f && sim->rng.chance(1, 100))
	{
		//@ DAPH -> MAPH + AMMO (thermal ammonia loss back to MAP)
		sim->part_change_type(i,x,y,PT_MAPH);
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
				// DAPH + WATR -> BRIN + BRIN (dissolution, fertiliser solution)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ DAPH + WATR -> BRIN + BRIN (dissolution, fertiliser solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// DAPH + ACID -> MAPH + SALT (acidification back to MAP)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ DAPH + ACID -> MAPH + SALT (acidification back to MAP)
					sim->part_change_type(i,x,y,PT_MAPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// DAPH + HSO4 -> MAPH + SALT (sulfuric acidification back to MAP)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ DAPH + HSO4 -> MAPH + SALT (sulfuric acidification back to MAP)
					sim->part_change_type(i,x,y,PT_MAPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// DAPH + BASE -> AMMO + SALT (alkali drives off ammonia)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ DAPH + BASE -> AMMO + SALT (alkali drives off ammonia)
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// DAPH + CALC -> SSPH + AMMO (calcareous-soil reversion, ammonia lost)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ DAPH + CALC -> SSPH + AMMO (calcareous-soil reversion, ammonia lost)
					sim->part_change_type(i,x,y,PT_SSPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// DAPH + CAO -> APAT + AMMO (lime fixation, ammonia lost)
				else if (rt==PT_CAO && sim->rng.chance(1, 50))
				{
					//@ DAPH + CAO -> APAT + AMMO (lime fixation, ammonia lost)
					sim->part_change_type(i,x,y,PT_APAT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// DAPH + PLNT -> WATR + 2xPLNT (starter-fertiliser uptake, plant sprouts)
				else if (rt==PT_PLNT && sim->rng.chance(1, 50))
				{
					//@ DAPH + PLNT -> WATR + 2xPLNT (starter-fertiliser uptake, plant sprouts)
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
								sim->part_change_type(i,x,y,PT_WATR);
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
