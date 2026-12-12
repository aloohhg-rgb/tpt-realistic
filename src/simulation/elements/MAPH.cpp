#include "simulation/ElementCommon.h"
// MAPH - monoammonium phosphate powder, NH4H2PO4 (MAP),
// starter fertiliser. Density 1.80 g/cm3, cp ~1.1 J/g/K
// approx. (CRC Handbook; fertiliser references). Acidic in
// solution, decomposes above ~190 C. ITH so hot gates are
// reachable. Formed from PHAC + AMMO (PHAC.cpp). One more
// ammonia makes DAPH; lime reverses it to unavailable
// calcium phosphate (fixation).
// Reactions:
//     MAPH -> PHAC + AMMO (thermal decomposition); 1/100 above 460 K
//     MAPH + WATR -> BRIN + BRIN (dissolution, acidic fertiliser solution); 1/50
//     MAPH + AMMO -> DAPH + WATR (ammoniation to DAP (below 400 K: cooled reactor)); 1/20 below 400 K
//     MAPH + BASE -> DAPH + WATR (neutralisation step to DAP); 1/50
//     MAPH + CALC -> SSPH + CO2 (calcareous-soil reversion); 1/200
//     MAPH + LIME -> APAT + AMMO (lime fixation, ammonia lost); 1/100
//     MAPH + RUST -> ASH + WATR (iron-oxide phosphate fixation (FePO4 proxy)); 1/500
//     MAPH + PLNT -> WATR + 2xPLNT (phosphorus uptake, plant sprouts); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MAPH()
{
	Identifier = "DEFAULT_PT_MAPH";
	Name = "MAPH";
	Colour = 0xEEE6D4_rgb;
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
	Description = "Monoammonium phosphate (MAP) fertiliser. Acidic, soluble; ammoniation makes DAP, lime fixes it back to apatite.";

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
	if (parts[i].temp > 460.15f && sim->rng.chance(1, 100))
	{
		//@ MAPH -> PHAC + AMMO (thermal decomposition)
		sim->part_change_type(i,x,y,PT_PHAC);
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
				// MAPH + WATR -> BRIN + BRIN (dissolution, acidic fertiliser solution)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ MAPH + WATR -> BRIN + BRIN (dissolution, acidic fertiliser solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// MAPH + AMMO -> DAPH + WATR (ammoniation to DAP (below 400 K: cooled reactor))
				else if (rt==PT_AMMO && parts[i].temp < 400.15f && sim->rng.chance(1, 20))
				{
					//@ MAPH + AMMO -> DAPH + WATR (ammoniation to DAP (below 400 K: cooled reactor))
					sim->part_change_type(i,x,y,PT_DAPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MAPH + BASE -> DAPH + WATR (neutralisation step to DAP)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ MAPH + BASE -> DAPH + WATR (neutralisation step to DAP)
					sim->part_change_type(i,x,y,PT_DAPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MAPH + CALC -> SSPH + CO2 (calcareous-soil reversion)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ MAPH + CALC -> SSPH + CO2 (calcareous-soil reversion)
					sim->part_change_type(i,x,y,PT_SSPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// MAPH + LIME -> APAT + AMMO (lime fixation, ammonia lost)
				else if (rt==PT_LIME && sim->rng.chance(1, 100))
				{
					//@ MAPH + LIME -> APAT + AMMO (lime fixation, ammonia lost)
					sim->part_change_type(i,x,y,PT_APAT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// MAPH + RUST -> ASH + WATR (iron-oxide phosphate fixation (FePO4 proxy))
				else if (rt==PT_RUST && sim->rng.chance(1, 500))
				{
					//@ MAPH + RUST -> ASH + WATR (iron-oxide phosphate fixation (FePO4 proxy))
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MAPH + PLNT -> WATR + 2xPLNT (phosphorus uptake, plant sprouts)
				else if (rt==PT_PLNT && sim->rng.chance(1, 100))
				{
					//@ MAPH + PLNT -> WATR + 2xPLNT (phosphorus uptake, plant sprouts)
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
	// v0.36 cross reaction: Phosphate fertiliser feeds vine growth into plant.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_VINE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ MAPH + VINE -> DYST + PLNT
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_PLNT);
				return 0;
			}
		}
	}
	return 0;
}
