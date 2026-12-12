#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// FATT — fat/oil liquid, triglycerides (glycerol
// esters of fatty acids; tallow to vegetable oil).
//
// Real properties: density ~0.91 g/cm3, cp ~2.0
// J/g/K, k ~0.17 W/m/K, viscosity ~50 mPa*s,
// smoke point ~200-230 C, decomposes rather than
// boiling cleanly ~350 C (food-science references;
// CRC Handbook). Liquid with a 620 K transition
// to GAS (decomposition vapour), so the 500-550 K
// gates below are reachable. Formed by
// esterification of OIL with GLYC (OIL.cpp,
// compressed) or seeded as rendered fat. The
// ester links are the chemistry: alkali
// saponifies, steam splits, ethanol
// transesterifies to biodiesel:
//     FATT (self) -> GAS + ACOH spawn (thermal
//     decomposition, acrolein proxy as ACOH;
//     1/100 above 550 K)
//     FATT + BASE -> SOAP + GLYC (saponification;
//     1/50 above 320 K)
//     FATT + WTRV -> GLYC + OLEA (steam fat-
//     splitting; 1/100 above 450 K — OIL boils at
//     333 K, so the fatty-acid proxy flashes to
//     GAS onward at this temperature)
//     FATT + ACID -> GLYC + PALA (acid hydrolysis,
//     slower; 1/200 above 400 K)
//     FATT + O2 -> CO2 + WTRV (grease fire; 1/50
//     above 500 K)
//     FATT + OZON -> ACOH + O2 (oxidative rancidity,
//     aldehyde proxy; 1/200)
//     FATT + ETOH -> OIL + GLYC (transesterification
//     to biodiesel, OIL proxy, catalyst compressed
//     out — a hot gate would be dead, ETOH boils
//     at 351 K; 1/200)
// Deliberate non-reactions: WATR/BRIN (immiscible,
// floats), cold ACID. Loop: saponification spends
// BASE; GLYC + OIL re-esterifying to FATT vents
// WATR, nothing cycles free.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FATT()
{
	Identifier = "DEFAULT_PT_FATT";
	Name = "FATT";
	Colour = 0xE8D890_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.3f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	// Viscous (~50 mPa*s real): strong damping.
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
	Description = "Fat / vegetable oil. Saponified by alkali to soap and glycerol; goes rancid in ozone.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes ~620 K; vapour is PT_GAS, the generic
	// vapour, as for GLYC/OIL.
	HighTemperature = 620.0f;
	HighTemperatureTransition = PT_GAS; //@ FATT -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 100))
	{
		//@ FATT -> GAS + ACOH (thermal decomposition)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_ACOH);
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
				// FATT + BASE -> SOAP + GLYC (saponification)
				if (rt==PT_BASE && parts[i].temp > 320.15f && sim->rng.chance(1, 50))
				{
					//@ FATT + BASE -> SOAP + GLYC (saponification)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// FATT + WTRV -> GLYC + OLEA (steam fat-splitting)
				else if (rt==PT_WTRV && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ FATT + WTRV -> GLYC + OLEA (steam fat-splitting)
					sim->part_change_type(i,x,y,PT_GLYC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// FATT + ACID -> GLYC + PALA (acid hydrolysis, v0.25 saturated fraction)
				else if (rt==PT_ACID && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ FATT + ACID -> GLYC + PALA (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_GLYC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PALA);
					return 0;
				}
				// FATT + O2 -> CO2 + WTRV (grease fire)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ FATT + O2 -> CO2 + WTRV (grease fire)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// FATT + OZON -> ACOH + O2 (rancidity)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ FATT + OZON -> ACOH + O2 (rancidity)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// FATT + ETOH -> OIL + GLYC (biodiesel transesterification)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ FATT + ETOH -> OIL + GLYC (biodiesel transesterification)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// FATT + PLNT -> LINO + SAWD (seed-oil pressing, v0.25)
				else if (rt==PT_PLNT && sim->rng.chance(1, 500))
				{
					//@ FATT + PLNT -> LINO + SAWD (seed-oil pressing)
					sim->part_change_type(i,x,y,PT_LINO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
					return 0;
				}
			}
		}
	}
	return 0;
}
