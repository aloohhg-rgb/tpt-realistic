#include "simulation/ElementCommon.h"
// PINN - alpha-pinene liquid (C10H16), main
// component of turpentine. Density 0.86 g/cm3,
// bp 156 C, flash point 33 C, cp ~1.8 J/g/K
// (CRC Handbook; terpene references). Formed by
// WOOD + WTRV steam distillation (WOOD.cpp).
// Weak acid isomerises it toward CAMP (industrial
// camphor route, compressed); strong acid
// polymerises it to RESN terpene resin. Liquid,
// GAS at 429 K (bp), 370-410 K gates reachable.
// Reactions:
//     PINN -> GAS + ACOH (thermal decomposition, aldehyde proxy); 1/100 above 410 K
//     PINN + O2 -> CO2 + WTRV (burning (low flash point)); 1/50; above 370 K
//     PINN + OZON -> ACOH + O2 (ozonolysis); 1/100
//     PINN + ACID -> CAMP + ACID (acid isomerisation toward camphor, acid catalyst kept (slow)); 1/500
//     PINN + HSO4 -> RESN + SO2 (strong-acid polymerisation to terpene resin); 1/100
//     PINN + RUBR -> OIL + OIL (turpentine solvent dissolves rubber); 1/100
//     PINN + H2 -> OIL + H2 (catalytic hydrogenation to pinane proxy, H2 kept); 1/200
//     PINN + BLEA -> ACOH + SALT (oxidative destruction); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PINN()
{
	Identifier = "DEFAULT_PT_PINN";
	Name = "PINN";
	Colour = 0xDCE8CC_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.3f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.70f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 30;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 26;

	HeatConduct = 1;
	Description = "Alpha-pinene, turpentine terpene from pine wood. Isomerises in acid toward camphor, resinifies in strong acid.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Boils/decomposes ~429 K; vapour is PT_GAS.
	HighTemperature = 429.0f;
	HighTemperatureTransition = PT_GAS; //@ PINN -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 410.15f && sim->rng.chance(1, 100))
	{
		//@ PINN -> GAS + ACOH (thermal decomposition, aldehyde proxy)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_ACOH);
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
				// PINN + O2 -> CO2 + WTRV (burning (low flash point))
				if (rt==PT_O2 && parts[i].temp > 370.15f && sim->rng.chance(1, 50))
				{
					//@ PINN + O2 -> CO2 + WTRV (burning (low flash point))
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// PINN + OZON -> ACOH + O2 (ozonolysis)
				else if (rt==PT_OZON && sim->rng.chance(1, 100))
				{
					//@ PINN + OZON -> ACOH + O2 (ozonolysis)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// PINN + ACID -> CAMP + ACID (acid isomerisation toward camphor, acid catalyst kept (slow))
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ PINN + ACID -> CAMP + ACID (acid isomerisation toward camphor, acid catalyst kept (slow))
					sim->part_change_type(i,x,y,PT_CAMP);
					return 0;
				}
				// PINN + HSO4 -> RESN + SO2 (strong-acid polymerisation to terpene resin)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 100))
				{
					//@ PINN + HSO4 -> RESN + SO2 (strong-acid polymerisation to terpene resin)
					sim->part_change_type(i,x,y,PT_RESN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// PINN + RUBR -> OIL + OIL (turpentine solvent dissolves rubber)
				else if (rt==PT_RUBR && sim->rng.chance(1, 100))
				{
					//@ PINN + RUBR -> OIL + OIL (turpentine solvent dissolves rubber)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// PINN + H2 -> OIL + H2 (catalytic hydrogenation to pinane proxy, H2 kept)
				else if (rt==PT_H2 && sim->rng.chance(1, 200))
				{
					//@ PINN + H2 -> OIL + H2 (catalytic hydrogenation to pinane proxy, H2 kept)
					sim->part_change_type(i,x,y,PT_OIL);
					return 0;
				}
				// PINN + BLEA -> ACOH + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ PINN + BLEA -> ACOH + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Turpentine pinene dissolves wax to liquid wax polish.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_WAX) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ PINN + WAX -> MWAX + MWAX
				sim->part_change_type(i,x,y,PT_MWAX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MWAX);
				return 0;
			}
		}
	}
	return 0;
}
