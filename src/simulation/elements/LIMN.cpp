#include "simulation/ElementCommon.h"
// LIMN - limonene liquid (C10H16), the citrus-peel
// monoterpene hydrocarbon. Density 0.84 g/cm3,
// bp 176 C, flash point 43 C, cp ~1.8 J/g/K
// (CRC Handbook; terpene references). Two double
// bonds: fast ozonolysis, good solvent for RUBR/
// PLST, acid resinification to RESN. Formed by
// ETOH + PLNT citrus extraction (ETOH.cpp) and by
// MENT acid dehydration. Liquid, GAS at 449 K
// (bp), so 380-420 K gates are reachable.
// Reactions:
//     LIMN -> GAS + ACOH (thermal decomposition, aldehyde proxy); 1/100 above 420 K
//     LIMN + O2 -> CO2 + WTRV (burning (low flash point)); 1/50; above 380 K
//     LIMN + OZON -> ACOH + O2 (ozonolysis, two double bonds (fast)); 1/50
//     LIMN + RUBR -> OIL + OIL (solvent dissolves rubber); 1/100
//     LIMN + PLST -> OIL + OIL (solvent dissolves polystyrene); 1/200
//     LIMN + ACID -> RESN + WATR (acid-catalysed resinification to rosin-like resin); 1/200
//     LIMN + H2 -> OIL + H2 (catalytic hydrogenation to p-menthane proxy, H2 kept); 1/200
//     LIMN + ETOH -> BRIN + BRIN (miscible perfume solution); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LIMN()
{
	Identifier = "DEFAULT_PT_LIMN";
	Name = "LIMN";
	Colour = 0xEDE2AC_rgb;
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

	Weight = 25;

	HeatConduct = 1;
	Description = "Limonene, citrus-peel terpene solvent. Dissolves rubber and polystyrene, ozonises fast, resinifies in acid.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Boils/decomposes ~449 K; vapour is PT_GAS.
	HighTemperature = 449.0f;
	HighTemperatureTransition = PT_GAS; //@ LIMN -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 420.15f && sim->rng.chance(1, 100))
	{
		//@ LIMN -> GAS + ACOH (thermal decomposition, aldehyde proxy)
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
				// LIMN + O2 -> CO2 + WTRV (burning (low flash point))
				if (rt==PT_O2 && parts[i].temp > 380.15f && sim->rng.chance(1, 50))
				{
					//@ LIMN + O2 -> CO2 + WTRV (burning (low flash point))
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// LIMN + OZON -> ACOH + O2 (ozonolysis, two double bonds (fast))
				else if (rt==PT_OZON && sim->rng.chance(1, 50))
				{
					//@ LIMN + OZON -> ACOH + O2 (ozonolysis, two double bonds (fast))
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// LIMN + RUBR -> OIL + OIL (solvent dissolves rubber)
				else if (rt==PT_RUBR && sim->rng.chance(1, 100))
				{
					//@ LIMN + RUBR -> OIL + OIL (solvent dissolves rubber)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// LIMN + PLST -> OIL + OIL (solvent dissolves polystyrene)
				else if (rt==PT_PLST && sim->rng.chance(1, 200))
				{
					//@ LIMN + PLST -> OIL + OIL (solvent dissolves polystyrene)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// LIMN + ACID -> RESN + WATR (acid-catalysed resinification to rosin-like resin)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ LIMN + ACID -> RESN + WATR (acid-catalysed resinification to rosin-like resin)
					sim->part_change_type(i,x,y,PT_RESN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LIMN + H2 -> OIL + H2 (catalytic hydrogenation to p-menthane proxy, H2 kept)
				else if (rt==PT_H2 && sim->rng.chance(1, 200))
				{
					//@ LIMN + H2 -> OIL + H2 (catalytic hydrogenation to p-menthane proxy, H2 kept)
					sim->part_change_type(i,x,y,PT_OIL);
					return 0;
				}
				// LIMN + ETOH -> BRIN + BRIN (miscible perfume solution)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ LIMN + ETOH -> BRIN + BRIN (miscible perfume solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
			}
		}
	}
	// v0.37 cross reaction: Limonene citrus solvent dissolves wax to liquid wax.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_WAX) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ LIMN + WAX -> MWAX + MWAX
				sim->part_change_type(i,x,y,PT_MWAX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MWAX);
				return 0;
			}
		}
	}
	return 0;
}
