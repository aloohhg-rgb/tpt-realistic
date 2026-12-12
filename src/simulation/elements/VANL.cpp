#include "simulation/ElementCommon.h"
// VANL - vanillin powder (C8H8O3), vanilla
// flavour aldehyde-phenol. Density 1.06 g/cm3,
// mp 82 C, cp ~1.5 J/g/K, pKa ~7.4 (CRC
// Handbook; flavour references). Formed by EUGN
// oxidation and by SAWD + BASE lignin oxidation
// (SAWD.cpp, sulfite-liquor route compressed).
// Phenolic: BASE dissolves it (yellowing
// phenolate). ITH powder, gates reachable.
// Reactions:
//     VANL -> SOOT + CO2 (pyrolysis); 1/100 above 500 K
//     VANL + WATR -> BRIN + WATR (dissolves in water; water kept); 1/200
//     VANL + ETOH -> BRIN + BRIN (dissolves in ethanol, vanilla extract); 1/50
//     VANL + BASE -> BRIN + WATR (phenolate formation, alkali-soluble); 1/50
//     VANL + FATT -> BRIN + FATT (dissolves in fat, flavouring; fat kept); 1/100
//     VANL + O2 -> CO2 + WTRV (burning); 1/50; above 470 K
//     VANL + BLEA -> CO2 + SALT (oxidative destruction of flavour); 1/100
//     VANL + HSO4 -> SOOT + SO2 (hot acid charring); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_VANL()
{
	Identifier = "DEFAULT_PT_VANL";
	Name = "VANL";
	Colour = 0xF6EBC8_rgb;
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

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 30;

	HeatConduct = 1;
	Description = "Vanillin, vanilla flavour phenol. From eugenol oxidation or lignin; alkali-soluble, bleach destroys it.";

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
		//@ VANL -> SOOT + CO2 (pyrolysis)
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
				// VANL + WATR -> BRIN + WATR (dissolves in water; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ VANL + WATR -> BRIN + WATR (dissolves in water; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// VANL + ETOH -> BRIN + BRIN (dissolves in ethanol, vanilla extract)
				else if (rt==PT_ETOH && sim->rng.chance(1, 50))
				{
					//@ VANL + ETOH -> BRIN + BRIN (dissolves in ethanol, vanilla extract)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// VANL + BASE -> BRIN + WATR (phenolate formation, alkali-soluble)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ VANL + BASE -> BRIN + WATR (phenolate formation, alkali-soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// VANL + FATT -> BRIN + FATT (dissolves in fat, flavouring; fat kept)
				else if (rt==PT_FATT && sim->rng.chance(1, 100))
				{
					//@ VANL + FATT -> BRIN + FATT (dissolves in fat, flavouring; fat kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// VANL + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 470.15f && sim->rng.chance(1, 50))
				{
					//@ VANL + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// VANL + BLEA -> CO2 + SALT (oxidative destruction of flavour)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ VANL + BLEA -> CO2 + SALT (oxidative destruction of flavour)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// VANL + HSO4 -> SOOT + SO2 (hot acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 200))
				{
					//@ VANL + HSO4 -> SOOT + SO2 (hot acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
