#include "simulation/ElementCommon.h"
// OLEA - oleic acid liquid (C18H34O2), the cis-
// monounsaturated fatty acid of olive oil. Density
// 0.895 g/cm3, mp 13 C, cp ~2.0 J/g/K, decomposes
// ~360 C (CRC Handbook; lipid references). One
// double bond: hydrogenates to STEA, ozonises
// slowly, does NOT dry in air (non-drying oil).
// Formed by FATT steam fat-splitting (FATT.cpp).
// Liquid, 620 K transition to GAS, so 500-550 K
// gates are reachable.
// Reactions:
//     OLEA -> GAS + ACOH (thermal decomposition, aldehyde proxy); 1/100 above 550 K
//     OLEA + BASE -> SOAP + WATR (neutralisation to sodium oleate soap); 1/50
//     OLEA + CALC -> GEL + SALT (calcium oleate grease thickener); 1/200
//     OLEA + H2 -> STEA + H2 (catalytic hydrogenation to stearic acid, catalyst/excess H2 compressed); 1/200
//     OLEA + O2 -> CO2 + WTRV (burning); 1/50 above 500 K
//     OLEA + OZON -> ACOH + O2 (ozonolysis / oxidative rancidity, aldehyde proxy); 1/200
//     OLEA + GLYC -> FATT + WATR (esterification to triglyceride fat); 1/200
//     OLEA + ETOH -> OIL + WATR (ethyl oleate biodiesel proxy); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_OLEA()
{
	Identifier = "DEFAULT_PT_OLEA";
	Name = "OLEA";
	Colour = 0xDFD08A_rgb;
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
	Description = "Oleic acid, the monounsaturated fatty acid of olive oil. Hydrogenates to stearic acid, saponifies to soap, goes rancid in ozone.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes ~620 K; vapour is PT_GAS, as for FATT/GLYC.
	HighTemperature = 620.0f;
	HighTemperatureTransition = PT_GAS; //@ OLEA -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 100))
	{
		//@ OLEA -> GAS + ACOH (thermal decomposition, aldehyde proxy)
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
				// OLEA + BASE -> SOAP + WATR (neutralisation to sodium oleate soap)
				if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ OLEA + BASE -> SOAP + WATR (neutralisation to sodium oleate soap)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// OLEA + CALC -> GEL + SALT (calcium oleate grease thickener)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ OLEA + CALC -> GEL + SALT (calcium oleate grease thickener)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// OLEA + H2 -> STEA + H2 (catalytic hydrogenation to stearic acid, catalyst/excess H2 compressed)
				else if (rt==PT_H2 && sim->rng.chance(1, 200))
				{
					//@ OLEA + H2 -> STEA + H2 (catalytic hydrogenation to stearic acid, catalyst/excess H2 compressed)
					sim->part_change_type(i,x,y,PT_STEA);
					return 0;
				}
				// OLEA + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ OLEA + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// OLEA + OZON -> ACOH + O2 (ozonolysis / oxidative rancidity, aldehyde proxy)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ OLEA + OZON -> ACOH + O2 (ozonolysis / oxidative rancidity, aldehyde proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// OLEA + GLYC -> FATT + WATR (esterification to triglyceride fat)
				else if (rt==PT_GLYC && sim->rng.chance(1, 200))
				{
					//@ OLEA + GLYC -> FATT + WATR (esterification to triglyceride fat)
					sim->part_change_type(i,x,y,PT_FATT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// OLEA + ETOH -> OIL + WATR (ethyl oleate biodiesel proxy)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ OLEA + ETOH -> OIL + WATR (ethyl oleate biodiesel proxy)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
