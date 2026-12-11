#include "simulation/ElementCommon.h"
// SSPH - single superphosphate powder, monocalcium
// phosphate + gypsum mixture from acidulating phosphate
// rock. Density ~2.2 g/cm3 (solid), cp ~1.0 J/g/K approx.
// (fertiliser references). ITH. Formed from APAT + HSO4
// (APAT.cpp) and PHAC + CALC (PHAC.cpp product upgrade).
// Only its monocalcium part is water-soluble; lime and
// limestone revert it to unavailable apatite.
// Reactions:
//     SSPH -> GYPS + WTRV (gypsum-component dehydration); 1/200 above 450 K
//     SSPH + WATR -> GYPS + PHAC (soluble phosphate leaches, gypsum remains); 1/100
//     SSPH + AMMO -> DAPH + GYPS (ammoniated superphosphate); 1/50
//     SSPH + BASE -> APAT + SALT (alkali reversion to apatite); 1/50
//     SSPH + CALC -> APAT + CO2 (calcareous-soil reversion); 1/200
//     SSPH + ACID -> PHAC + GYPS (further acidulation); 1/100
//     SSPH + RUST -> ASH + GYPS (iron-oxide phosphate fixation (FePO4 proxy)); 1/500
//     SSPH + PLNT -> WATR + 2xPLNT (slow phosphorus uptake, plant sprouts); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SSPH()
{
	Identifier = "DEFAULT_PT_SSPH";
	Name = "SSPH";
	Colour = 0xB8A888_rgb;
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

	Weight = 44;

	HeatConduct = 1;
	Description = "Single superphosphate. Acidulated phosphate rock: leaches acidic phosphate, reverts to apatite in limy soil.";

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
	if (parts[i].temp > 450.15f && sim->rng.chance(1, 200))
	{
		//@ SSPH -> GYPS + WTRV (gypsum-component dehydration)
		sim->part_change_type(i,x,y,PT_GYPS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_WTRV);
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
				// SSPH + WATR -> GYPS + PHAC (soluble phosphate leaches, gypsum remains)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ SSPH + WATR -> GYPS + PHAC (soluble phosphate leaches, gypsum remains)
					sim->part_change_type(i,x,y,PT_GYPS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PHAC);
					return 0;
				}
				// SSPH + AMMO -> DAPH + GYPS (ammoniated superphosphate)
				else if (rt==PT_AMMO && sim->rng.chance(1, 50))
				{
					//@ SSPH + AMMO -> DAPH + GYPS (ammoniated superphosphate)
					sim->part_change_type(i,x,y,PT_DAPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GYPS);
					return 0;
				}
				// SSPH + BASE -> APAT + SALT (alkali reversion to apatite)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ SSPH + BASE -> APAT + SALT (alkali reversion to apatite)
					sim->part_change_type(i,x,y,PT_APAT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// SSPH + CALC -> APAT + CO2 (calcareous-soil reversion)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ SSPH + CALC -> APAT + CO2 (calcareous-soil reversion)
					sim->part_change_type(i,x,y,PT_APAT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// SSPH + ACID -> PHAC + GYPS (further acidulation)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ SSPH + ACID -> PHAC + GYPS (further acidulation)
					sim->part_change_type(i,x,y,PT_PHAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GYPS);
					return 0;
				}
				// SSPH + RUST -> ASH + GYPS (iron-oxide phosphate fixation (FePO4 proxy))
				else if (rt==PT_RUST && sim->rng.chance(1, 500))
				{
					//@ SSPH + RUST -> ASH + GYPS (iron-oxide phosphate fixation (FePO4 proxy))
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GYPS);
					return 0;
				}
				// SSPH + PLNT -> WATR + 2xPLNT (slow phosphorus uptake, plant sprouts)
				else if (rt==PT_PLNT && sim->rng.chance(1, 200))
				{
					//@ SSPH + PLNT -> WATR + 2xPLNT (slow phosphorus uptake, plant sprouts)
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
