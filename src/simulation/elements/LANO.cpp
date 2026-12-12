#include "simulation/ElementCommon.h"
// LANO - lanolin liquid, wool wax (sterol esters).
// Density 0.94 g/cm3, mp 38-44 C, cp ~2.0 J/g/K
// (CRC Handbook; cosmetic-science references).
// Absorbs roughly its own weight of water into a
// stable ointment emulsion - with LECI, the
// emulsifier pole. Formed by WOOL + WATR scouring
// (WOOL.cpp). Viscous liquid, 620 K to GAS.
// Reactions:
//     LANO -> GAS + ACOH (thermal decomposition); 1/100 above 550 K
//     LANO + WATR -> GEL + BRIN (water absorption to ointment emulsion); 1/100
//     LANO + BASE -> SOAP + GLYC (slow saponification); 1/200
//     LANO + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     LANO + O2 -> CO2 + WTRV (burning); 1/50 above 500 K
//     LANO + FATT -> GEL + FATT (ointment-base blending, fat kept); 1/100
//     LANO + BLEA -> BRIN + SALT (oxidative destruction / bleaching); 1/200
//     LANO + OZON -> ACOH + O2 (slow oxidative rancidity); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LANO()
{
	Identifier = "DEFAULT_PT_LANO";
	Name = "LANO";
	Colour = 0xE0C898_rgb;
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

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 28;

	HeatConduct = 1;
	Description = "Lanolin, wool wax. Absorbs water into an ointment emulsion and blends with fats; scoured from wool with water.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes ~620 K; vapour is PT_GAS, as for FATT/GLYC.
	HighTemperature = 620.0f;
	HighTemperatureTransition = PT_GAS; //@ LANO -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 100))
	{
		//@ LANO -> GAS + ACOH (thermal decomposition)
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
				// LANO + WATR -> GEL + BRIN (water absorption to ointment emulsion)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ LANO + WATR -> GEL + BRIN (water absorption to ointment emulsion)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LANO + BASE -> SOAP + GLYC (slow saponification)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ LANO + BASE -> SOAP + GLYC (slow saponification)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// LANO + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ LANO + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LANO + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ LANO + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// LANO + FATT -> GEL + FATT (ointment-base blending, fat kept)
				else if (rt==PT_FATT && sim->rng.chance(1, 100))
				{
					//@ LANO + FATT -> GEL + FATT (ointment-base blending, fat kept)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// LANO + BLEA -> BRIN + SALT (oxidative destruction / bleaching)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ LANO + BLEA -> BRIN + SALT (oxidative destruction / bleaching)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LANO + OZON -> ACOH + O2 (slow oxidative rancidity)
				else if (rt==PT_OZON && sim->rng.chance(1, 500))
				{
					//@ LANO + OZON -> ACOH + O2 (slow oxidative rancidity)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
