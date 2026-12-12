#include "simulation/ElementCommon.h"
// THIA - thiamine powder (C12H17ClN4OS as
// hydrochloride), vitamin B1. Density ~1.3 g/cm3,
// decomposes ~248 C, cp ~1.4 J/g/K (CRC Handbook;
// vitamin references). Water-soluble but the most
// fragile B vitamin: destroyed by hot water,
// alkali and sulfite (SO2) preservative. Formed
// by ETOH + YEST yeast-extract extraction
// (ETOH.cpp). ITH powder, gates reachable.
// Reactions:
//     THIA -> SOOT + CO2 (thermal decomposition); 1/100 above 500 K
//     THIA + WATR -> ACOH + WATR (hot-water destruction in cooking; water kept); 1/100; above 360 K
//     THIA + WATR -> BRIN + WATR (dissolves in cold water; water kept); 1/50
//     THIA + BASE -> ACOH + WATR (alkali-labile, baking soda destroys B1); 1/50
//     THIA + BLEA -> ACOH + SALT (oxidation, thiochrome proxy); 1/100
//     THIA + SO2 -> ACOH + SALT (sulfite cleavage, preservative destroys B1); 1/100
//     THIA + ETOH -> BRIN + BRIN (slightly soluble in ethanol); 1/200
//     THIA + O2 -> CO2 + WTRV (burning); 1/50; above 470 K

static int update(UPDATE_FUNC_ARGS);

void Element::Element_THIA()
{
	Identifier = "DEFAULT_PT_THIA";
	Name = "THIA";
	Colour = 0xF6F1E6_rgb;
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

	Weight = 32;

	HeatConduct = 1;
	Description = "Thiamine, vitamin B1. Water-soluble but fragile: hot water, alkali and sulfite destroy it.";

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
	if (parts[i].temp > 500.15f && sim->rng.chance(1, 100))
	{
		//@ THIA -> SOOT + CO2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_SOOT);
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
				// THIA + WATR -> ACOH + WATR (hot-water destruction in cooking; water kept)
				if (rt==PT_WATR && parts[i].temp > 360.15f && sim->rng.chance(1, 100))
				{
					//@ THIA + WATR -> ACOH + WATR (hot-water destruction in cooking; water kept)
					sim->part_change_type(i,x,y,PT_ACOH);
					return 0;
				}
				// THIA + WATR -> BRIN + WATR (dissolves in cold water; water kept)
				else if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ THIA + WATR -> BRIN + WATR (dissolves in cold water; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// THIA + BASE -> ACOH + WATR (alkali-labile, baking soda destroys B1)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ THIA + BASE -> ACOH + WATR (alkali-labile, baking soda destroys B1)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// THIA + BLEA -> ACOH + SALT (oxidation, thiochrome proxy)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ THIA + BLEA -> ACOH + SALT (oxidation, thiochrome proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// THIA + SO2 -> ACOH + SALT (sulfite cleavage, preservative destroys B1)
				else if (rt==PT_SO2 && sim->rng.chance(1, 100))
				{
					//@ THIA + SO2 -> ACOH + SALT (sulfite cleavage, preservative destroys B1)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// THIA + ETOH -> BRIN + BRIN (slightly soluble in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ THIA + ETOH -> BRIN + BRIN (slightly soluble in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// THIA + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 470.15f && sim->rng.chance(1, 50))
				{
					//@ THIA + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
