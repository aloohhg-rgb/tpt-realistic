#include "simulation/ElementCommon.h"
// SUCR - sucrose powder, table sugar (C12H22O11), the plant
// transport sugar. Density 1.59 g/cm3, cp ~1.25 J/g/K,
// caramelises ~160 C, very soluble ~2000 g/L (CRC Handbook;
// food-science references). Non-reducing sugar: no direct
// Maillard until inverted. Formed by FRUC + GLUC condensation
// (FRUC.cpp, enzymatic synthesis compressed). ITH so hot gates
// are reachable.
// Reactions:
//     SUCR -> SOOT + WTRV (caramelisation); 1/100 above 433 K
//     SUCR + WATR -> BRIN + BRIN (dissolution, sugar syrup); 1/20
//     SUCR + ACID -> GLUC + FRUC (acid inversion to glucose + fructose); 1/50
//     SUCR + CITR -> GLUC + FRUC (citric-acid inversion, candy making); 1/100
//     SUCR + YEST -> ETOH or CO2 + YEST (fermentation after yeast invertase, slow); 1/500
//     SUCR + HSO4 -> SOOT + SO2 (concentrated-acid dehydration, sugar snake); 1/20
//     SUCR + PLNT -> GLUC + PLNT (plant invertase splits transport sugar); 1/200
//     SUCR + BLEA -> CO2 + SALT (oxidative destruction); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SUCR()
{
	Identifier = "DEFAULT_PT_SUCR";
	Name = "SUCR";
	Colour = 0xFAF7F0_rgb;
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

	Weight = 23;

	HeatConduct = 1;
	Description = "Sucrose (table sugar). Dissolves to syrup, inverts to glucose + fructose with acid, caramelises at 160 C, ferments slowly via yeast invertase.";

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
	if (parts[i].temp > 433.15f && sim->rng.chance(1, 100))
	{
		//@ SUCR -> SOOT + WTRV (caramelisation)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_WTRV);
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
				// SUCR + WATR -> BRIN + BRIN (dissolution, sugar syrup)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ SUCR + WATR -> BRIN + BRIN (dissolution, sugar syrup)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// SUCR + ACID -> GLUC + FRUC (acid inversion to glucose + fructose)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ SUCR + ACID -> GLUC + FRUC (acid inversion to glucose + fructose)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_FRUC);
					return 0;
				}
				// SUCR + CITR -> GLUC + FRUC (citric-acid inversion, candy making)
				else if (rt==PT_CITR && sim->rng.chance(1, 100))
				{
					//@ SUCR + CITR -> GLUC + FRUC (citric-acid inversion, candy making)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_FRUC);
					return 0;
				}
				// SUCR + YEST -> ETOH or CO2 + YEST (fermentation after yeast invertase, slow)
				else if (rt==PT_YEST && sim->rng.chance(1, 500))
				{
					//@ SUCR + YEST -> ETOH or CO2 + YEST (fermentation after yeast invertase, slow)
					sim->part_change_type(i,x,y,sim->rng.chance(1, 2) ? PT_ETOH : PT_CO2);
					return 0;
				}
				// SUCR + HSO4 -> SOOT + SO2 (concentrated-acid dehydration, sugar snake)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ SUCR + HSO4 -> SOOT + SO2 (concentrated-acid dehydration, sugar snake)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// SUCR + PLNT -> GLUC + PLNT (plant invertase splits transport sugar)
				else if (rt==PT_PLNT && sim->rng.chance(1, 200))
				{
					//@ SUCR + PLNT -> GLUC + PLNT (plant invertase splits transport sugar)
					sim->part_change_type(i,x,y,PT_GLUC);
					return 0;
				}
				// SUCR + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ SUCR + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
