#include "simulation/ElementCommon.h"
// POTC - potassium chloride powder, KCl, muriate of
// potash. Density 1.98 g/cm3, cp 0.69 J/g/K, melts 770 C
// (CRC Handbook). ITH, melting not modelled. Formed by
// KOH + ACID and KCLO decomposition (product upgrades in
// KOH.cpp/KCLO.cpp, SALT proxy retired for KCl). Neutral
// salt: alkali and cold acid do nothing to it.
// Reactions:
//     POTC + WATR -> BRIN + BRIN (dissolution, very soluble); 1/20
//     POTC + HSO4 -> SALT + ACID (Mannheim process, K2SO4 + HCl); 1/100 above 400 K
//     POTC + HNO3 -> KNO3 + ACID (nitrate conversion, HCl by-product); 1/100
//     POTC + PHAC -> SALT + ACID (hot phosphoric acid, KH2PO4 proxy + HCl); 1/200 above 400 K
//     POTC + AGNO -> AGCL + SALT (chloride precipitation test); 1/20
//     POTC + FLUO -> SALT + CHLO (fluorination, KF proxy + Cl2); 1/50
//     POTC + PLNT -> WATR + 2xPLNT (potassium uptake, plant sprouts); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_POTC()
{
	Identifier = "DEFAULT_PT_POTC";
	Name = "POTC";
	Colour = 0xF0E8E0_rgb;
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

	HeatConduct = 1;
	Description = "Potassium chloride potash (muriate of potash). Very soluble; hot sulfuric acid makes sulfate and HCl (Mannheim process).";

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
				// POTC + WATR -> BRIN + BRIN (dissolution, very soluble)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ POTC + WATR -> BRIN + BRIN (dissolution, very soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// POTC + HSO4 -> SALT + ACID (Mannheim process, K2SO4 + HCl)
				else if (rt==PT_HSO4 && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ POTC + HSO4 -> SALT + ACID (Mannheim process, K2SO4 + HCl)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// POTC + HNO3 -> KNO3 + ACID (nitrate conversion, HCl by-product)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 100))
				{
					//@ POTC + HNO3 -> KNO3 + ACID (nitrate conversion, HCl by-product)
					sim->part_change_type(i,x,y,PT_KNO3);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// POTC + PHAC -> SALT + ACID (hot phosphoric acid, KH2PO4 proxy + HCl)
				else if (rt==PT_PHAC && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ POTC + PHAC -> SALT + ACID (hot phosphoric acid, KH2PO4 proxy + HCl)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// POTC + AGNO -> AGCL + SALT (chloride precipitation test)
				else if (rt==PT_AGNO && sim->rng.chance(1, 20))
				{
					//@ POTC + AGNO -> AGCL + SALT (chloride precipitation test)
					sim->part_change_type(i,x,y,PT_AGCL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// POTC + FLUO -> SALT + CHLO (fluorination, KF proxy + Cl2)
				else if (rt==PT_FLUO && sim->rng.chance(1, 50))
				{
					//@ POTC + FLUO -> SALT + CHLO (fluorination, KF proxy + Cl2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CHLO);
					return 0;
				}
				// POTC + PLNT -> WATR + 2xPLNT (potassium uptake, plant sprouts)
				else if (rt==PT_PLNT && sim->rng.chance(1, 200))
				{
					//@ POTC + PLNT -> WATR + 2xPLNT (potassium uptake, plant sprouts)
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
