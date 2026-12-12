#include "simulation/ElementCommon.h"
// AMSU - ammonium sulfate powder, (NH4)2SO4, the classic
// nitrogen/sulfur fertiliser. Density 1.77 g/cm3, cp ~1.4
// J/g/K approx. (CRC Handbook; fertiliser references).
// Decomposes above ~235 C releasing NH3; very soluble.
// ITH so hot gates are reachable. Formed from AMMO + HSO4
// (AMMO.cpp) and GYPS + AMMO (GYPS.cpp, Merseburg process,
// CO2 compressed out). Alkali/lime drives off its ammonia:
// the surface-application volatilisation loss.
// Reactions:
//     AMSU -> AMMO + SALT (thermal decomposition, NH3 + bisulfate residue); 1/100 above 500 K
//     AMSU + WATR -> BRIN + BRIN (dissolution, fertiliser solution); 1/50
//     AMSU + BASE -> AMMO + SALT (alkali drives off ammonia (volatilisation)); 1/20
//     AMSU + CAO -> AMMO + GYPS (quicklime drives off ammonia); 1/50
//     AMSU + KOH -> AMMO + SALT (potash alkali drives off ammonia); 1/20
//     AMSU + ASH -> AMMO + SALT (wood-ash alkalinity drives off ammonia); 1/200
//     AMSU + PHAC -> MAPH + SALT (phosphate metathesis in solution); 1/200
//     AMSU + PLNT -> WATR + 2xPLNT (nitrogen uptake, plant sprouts); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_AMSU()
{
	Identifier = "DEFAULT_PT_AMSU";
	Name = "AMSU";
	Colour = 0xDED8C8_rgb;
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

	Weight = 36;

	HeatConduct = 1;
	Description = "Ammonium sulfate fertiliser. Dissolves in water, releases ammonia with lime or alkali (volatilisation), feeds plants.";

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
	if (parts[i].temp > 500.15f && sim->rng.chance(1, 100))
	{
		//@ AMSU -> AMMO + SALT (thermal decomposition, NH3 + bisulfate residue)
		sim->part_change_type(i,x,y,PT_AMMO);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_SALT);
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
				// AMSU + WATR -> BRIN + BRIN (dissolution, fertiliser solution)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ AMSU + WATR -> BRIN + BRIN (dissolution, fertiliser solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// AMSU + BASE -> AMMO + SALT (alkali drives off ammonia (volatilisation))
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ AMSU + BASE -> AMMO + SALT (alkali drives off ammonia (volatilisation))
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AMSU + CAO -> AMMO + GYPS (quicklime drives off ammonia)
				else if (rt==PT_CAO && sim->rng.chance(1, 50))
				{
					//@ AMSU + CAO -> AMMO + GYPS (quicklime drives off ammonia)
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GYPS);
					return 0;
				}
				// AMSU + KOH -> AMMO + SALT (potash alkali drives off ammonia)
				else if (rt==PT_KOH && sim->rng.chance(1, 20))
				{
					//@ AMSU + KOH -> AMMO + SALT (potash alkali drives off ammonia)
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AMSU + ASH -> AMMO + SALT (wood-ash alkalinity drives off ammonia)
				else if (rt==PT_ASH && sim->rng.chance(1, 200))
				{
					//@ AMSU + ASH -> AMMO + SALT (wood-ash alkalinity drives off ammonia)
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AMSU + PHAC -> MAPH + SALT (phosphate metathesis in solution)
				else if (rt==PT_PHAC && sim->rng.chance(1, 200))
				{
					//@ AMSU + PHAC -> MAPH + SALT (phosphate metathesis in solution)
					sim->part_change_type(i,x,y,PT_MAPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AMSU + PLNT -> WATR + 2xPLNT (nitrogen uptake, plant sprouts)
				else if (rt==PT_PLNT && sim->rng.chance(1, 100))
				{
					//@ AMSU + PLNT -> WATR + 2xPLNT (nitrogen uptake, plant sprouts)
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
