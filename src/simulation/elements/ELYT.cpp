#include "simulation/ElementCommon.h"
// ELYT - lithium-ion electrolyte liquid, LiPF6 dissolved
// in carbonate solvent (EC/DMC). Density ~1.2 g/cm3, cp
// ~1.8 J/g/K approx., flammable, vents/decomposes above
// ~150-200 C (battery-materials references). Liquid with
// a 450 K transition to GAS so the 380-420 K gates below
// are reachable. Formed by dissolving LIPF in ACET
// (LIPF.cpp, carbonate solvent proxy). Moisture is its
// enemy: hydrolysis makes HF.
// Reactions:
//     ELYT -> GAS + CO2 (hot venting/decomposition); 1/100 above 420 K
//     ELYT + WATR -> HFAC + ACOH (moisture hydrolysis to HF); 1/100
//     ELYT + LITH -> ASH + H2 (lithium metal attack, SEI/gas); 1/50
//     ELYT + GRPH -> ASH (SEI coating consumes electrolyte, graphite kept); 1/500
//     ELYT + O2 -> CO2 + WTRV (burning electrolyte); 1/50 above 380 K
//     ELYT + BASE -> SALT + GLYC (carbonate saponification proxy); 1/200
//     ELYT + ACID -> HFAC + CO2 (acid decomposition); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ELYT()
{
	Identifier = "DEFAULT_PT_ELYT";
	Name = "ELYT";
	Colour = 0xE4DCA8_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.3f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.90f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 60;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 24;

	HeatConduct = 1;
	Description = "Lithium-ion electrolyte (LiPF6 in carbonate solvent). Flammable, vents when hot, hydrolyses to HF with moisture.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 450.0f;
	HighTemperatureTransition = PT_GAS; //@ ELYT -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 420.15f && sim->rng.chance(1, 100))
	{
		//@ ELYT -> GAS + CO2 (hot venting/decomposition)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_CO2);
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
				// ELYT + WATR -> HFAC + ACOH (moisture hydrolysis to HF)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ ELYT + WATR -> HFAC + ACOH (moisture hydrolysis to HF)
					sim->part_change_type(i,x,y,PT_HFAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACOH);
					return 0;
				}
				// ELYT + LITH -> ASH + H2 (lithium metal attack, SEI/gas)
				else if ((rt==PT_LITH || (rt==PT_LAVA && parts[ID(r)].ctype==PT_LITH)) && sim->rng.chance(1, 50))
				{
					//@ ELYT + LITH -> ASH + H2 (lithium metal attack, SEI/gas)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// ELYT + GRPH -> ASH (SEI coating consumes electrolyte, graphite kept)
				else if (rt==PT_GRPH && sim->rng.chance(1, 500))
				{
					//@ ELYT + GRPH -> ASH (SEI coating consumes electrolyte, graphite kept)
					sim->part_change_type(i,x,y,PT_ASH);
					return 0;
				}
				// ELYT + O2 -> CO2 + WTRV (burning electrolyte)
				else if (rt==PT_O2 && parts[i].temp > 380.15f && sim->rng.chance(1, 50))
				{
					//@ ELYT + O2 -> CO2 + WTRV (burning electrolyte)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// ELYT + BASE -> SALT + GLYC (carbonate saponification proxy)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ ELYT + BASE -> SALT + GLYC (carbonate saponification proxy)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// ELYT + ACID -> HFAC + CO2 (acid decomposition)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ ELYT + ACID -> HFAC + CO2 (acid decomposition)
					sim->part_change_type(i,x,y,PT_HFAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
