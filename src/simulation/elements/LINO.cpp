#include "simulation/ElementCommon.h"
// LINO - linoleic acid liquid (C18H32O2), the
// polyunsaturated fatty acid of seed oils. Density
// 0.90 g/cm3, mp -5 C, cp ~2.0 J/g/K (CRC Handbook;
// lipid references). Two double bonds: dries in air
// (oxidative polymerisation to linoxyn film),
// rancidifies fastest, partial hydrogenation gives
// OLEA. Formed by FATT + PLNT seed-oil pressing
// (FATT.cpp). Liquid, 620 K transition to GAS.
// Reactions:
//     LINO -> GAS + ACOH (thermal decomposition, aldehyde proxy); 1/100 above 550 K
//     LINO + O2 -> CO2 + WTRV (burning); 1/50 above 500 K
//     LINO + O2 -> GEL + GEL (drying-oil oxidative polymerisation to linoxyn film); 1/200 at/below 500 K
//     LINO + BASE -> SOAP + WATR (neutralisation to sodium linoleate soap); 1/50
//     LINO + OZON -> ACOH + O2 (ozonolysis / rancidity, fastest of the ladder); 1/50
//     LINO + H2 -> OLEA + H2 (partial hydrogenation to oleic acid, catalyst/excess H2 compressed); 1/200
//     LINO + GLYC -> FATT + WATR (esterification to triglyceride fat); 1/200
//     LINO + ETOH -> OIL + WATR (ethyl linoleate biodiesel proxy); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LINO()
{
	Identifier = "DEFAULT_PT_LINO";
	Name = "LINO";
	Colour = 0xE8DC9E_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 27;

	HeatConduct = 1;
	Description = "Linoleic acid, polyunsaturated seed-oil fatty acid. Dries in air to a polymer film and goes rancid fastest.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes ~620 K; vapour is PT_GAS, as for FATT/GLYC.
	HighTemperature = 620.0f;
	HighTemperatureTransition = PT_GAS; //@ LINO -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 100))
	{
		//@ LINO -> GAS + ACOH (thermal decomposition, aldehyde proxy)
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
				// LINO + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ LINO + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// LINO + O2 -> GEL + GEL (drying-oil oxidative polymerisation to linoxyn film)
				else if (rt==PT_O2 && parts[i].temp <= 500.15f && sim->rng.chance(1, 200))
				{
					//@ LINO + O2 -> GEL + GEL (drying-oil oxidative polymerisation to linoxyn film)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
					return 0;
				}
				// LINO + BASE -> SOAP + WATR (neutralisation to sodium linoleate soap)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ LINO + BASE -> SOAP + WATR (neutralisation to sodium linoleate soap)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LINO + OZON -> ACOH + O2 (ozonolysis / rancidity, fastest of the ladder)
				else if (rt==PT_OZON && sim->rng.chance(1, 50))
				{
					//@ LINO + OZON -> ACOH + O2 (ozonolysis / rancidity, fastest of the ladder)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// LINO + H2 -> OLEA + H2 (partial hydrogenation to oleic acid, catalyst/excess H2 compressed)
				else if (rt==PT_H2 && sim->rng.chance(1, 200))
				{
					//@ LINO + H2 -> OLEA + H2 (partial hydrogenation to oleic acid, catalyst/excess H2 compressed)
					sim->part_change_type(i,x,y,PT_OLEA);
					return 0;
				}
				// LINO + GLYC -> FATT + WATR (esterification to triglyceride fat)
				else if (rt==PT_GLYC && sim->rng.chance(1, 200))
				{
					//@ LINO + GLYC -> FATT + WATR (esterification to triglyceride fat)
					sim->part_change_type(i,x,y,PT_FATT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LINO + ETOH -> OIL + WATR (ethyl linoleate biodiesel proxy)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ LINO + ETOH -> OIL + WATR (ethyl linoleate biodiesel proxy)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
