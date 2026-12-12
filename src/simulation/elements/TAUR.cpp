#include "simulation/ElementCommon.h"
// taurine powder (C2H7NO3S), sulfonic-acid osmolyte.
// Density ~1.7 g/cm3, decomposes ~300 C, cp ~1.2
// J/g/K, soluble ~64 g/L (CRC Handbook). Formed by
// CYST + O2 cysteine dioxygenase proxy. ITH powder,
// gates reachable.
// Reactions:
//     TAUR -> SO2 + GAS (thermal decomposition, sulfur volatiles); 1/100 above 570 K
//     TAUR + WATR -> BRIN + WATR (dissolves, water kept); 1/100
//     TAUR + BASE -> BRIN + WATR (sulfonate salt in alkali); 1/100
//     TAUR + ACID -> BRIN + WATR (already a strongish acid, near-non in acid); 1/1000
//     TAUR + BLEA -> BRIN + SALT (taurine chloramine formation, hypochlorite scavenger); 1/20
//     TAUR + HPOX -> BRIN + WATR (peroxide floor, poor peroxide scavenger); 1/1000
//     TAUR + GLUC -> SOOT + SOOT (slow Maillard browning); 1/500
//     TAUR + YEST -> SO2 + AMMO (microbial taurine degradation to sulfite proxy plus ammonia); 1/500
static int update(UPDATE_FUNC_ARGS);

void Element::Element_TAUR()
{
	Identifier = "DEFAULT_PT_TAUR";
	Name = "TAUR";
	Colour = 0xE8F2F0_rgb;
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

	Flammable = 5;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 35;

	HeatConduct = 1;
	Description = "Taurine, sulfonic osmolyte. Fastest bleach scavenger as taurine chloramine, from cysteine.";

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
	if (parts[i].temp > 570.15f && sim->rng.chance(1, 100))
	{
		//@ TAUR -> SO2 + GAS (thermal decomposition, sulfur volatiles)
		sim->part_change_type(i,x,y,PT_SO2);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_GAS);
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
				// TAUR + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ TAUR + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TAUR + BASE -> BRIN + WATR (sulfonate salt in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ TAUR + BASE -> BRIN + WATR (sulfonate salt in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TAUR + ACID -> BRIN + WATR (already a strongish acid, near-non in acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 1000))
				{
					//@ TAUR + ACID -> BRIN + WATR (already a strongish acid, near-non in acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TAUR + BLEA -> BRIN + SALT (taurine chloramine formation, hypochlorite scavenger)
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ TAUR + BLEA -> BRIN + SALT (taurine chloramine formation, hypochlorite scavenger)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// TAUR + HPOX -> BRIN + WATR (peroxide floor, poor peroxide scavenger)
				else if (rt==PT_HPOX && sim->rng.chance(1, 1000))
				{
					//@ TAUR + HPOX -> BRIN + WATR (peroxide floor, poor peroxide scavenger)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TAUR + GLUC -> SOOT + SOOT (slow Maillard browning)
				else if (rt==PT_GLUC && parts[i].temp > 420.15f && sim->rng.chance(1, 500))
				{
					//@ TAUR + GLUC -> SOOT + SOOT (slow Maillard browning)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// TAUR + YEST -> SO2 + AMMO (microbial taurine degradation to sulfite proxy plus ammonia)
				else if (rt==PT_YEST && sim->rng.chance(1, 500))
				{
					//@ TAUR + YEST -> SO2 + AMMO (microbial taurine degradation to sulfite proxy plus ammonia)
					sim->part_change_type(i,x,y,PT_SO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
			}
		}
	}
	return 0;
}
