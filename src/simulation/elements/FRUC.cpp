#include "simulation/ElementCommon.h"
// FRUC - fructose powder, fruit sugar (C6H12O6), sweetest common
// sugar. Density 1.69 g/cm3, cp ~1.3 J/g/K, melts/decomposes
// ~103 C, caramelises ~110 C, most soluble sugar ~4000 g/L (CRC
// Handbook; food-science references). Reducing sugar: fastest
// Maillard browning. Formed by SUCR inversion and GLUC + BASE
// isomerisation (GLUC.cpp). ITH so hot gates are reachable.
// Reactions:
//     FRUC -> SOOT + WTRV (caramelisation, lowest of the sugars); 1/100 above 383 K
//     FRUC + WATR -> BRIN + BRIN (dissolution, fastest of the sugars); 1/10
//     FRUC + YEST -> ETOH or CO2 + YEST (fermentation); 1/200
//     FRUC + ACID -> SOOT + WATR (acid dehydration via HMF to char); 1/50
//     FRUC + CASE -> SOOT + SOOT (Maillard browning, fastest reducing sugar); 1/50 [parts[i].temp > 400.15f]
//     FRUC + BASE -> GLUC + BASE (Lobry de Bruyn isomerisation to glucose, alkali kept); 1/500
//     FRUC + HPOX -> CO2 + WATR (peroxide oxidation); 1/100
//     FRUC + GLUC -> SUCR + WATR (condensation to sucrose, enzymatic synthesis compressed); 1/200 [parts[i].temp < 350.15f]

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FRUC()
{
	Identifier = "DEFAULT_PT_FRUC";
	Name = "FRUC";
	Colour = 0xF5EEDD_rgb;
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

	Weight = 24;

	HeatConduct = 1;
	Description = "Fructose (fruit sugar). Most soluble sugar, caramelises lowest at 110 C, browns fastest with protein (Maillard), ferments with yeast.";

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
	if (parts[i].temp > 383.15f && sim->rng.chance(1, 100))
	{
		//@ FRUC -> SOOT + WTRV (caramelisation, lowest of the sugars)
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
				// FRUC + WATR -> BRIN + BRIN (dissolution, fastest of the sugars)
				if (rt==PT_WATR && sim->rng.chance(1, 10))
				{
					//@ FRUC + WATR -> BRIN + BRIN (dissolution, fastest of the sugars)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// FRUC + YEST -> ETOH or CO2 + YEST (fermentation)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ FRUC + YEST -> ETOH or CO2 + YEST (fermentation)
					sim->part_change_type(i,x,y,sim->rng.chance(1, 2) ? PT_ETOH : PT_CO2);
					return 0;
				}
				// FRUC + ACID -> SOOT + WATR (acid dehydration via HMF to char)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ FRUC + ACID -> SOOT + WATR (acid dehydration via HMF to char)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// FRUC + CASE -> SOOT + SOOT (Maillard browning, fastest reducing sugar)
				else if (rt==PT_CASE && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ FRUC + CASE -> SOOT + SOOT (Maillard browning, fastest reducing sugar)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// FRUC + BASE -> GLUC + BASE (Lobry de Bruyn isomerisation to glucose, alkali kept)
				else if (rt==PT_BASE && sim->rng.chance(1, 500))
				{
					//@ FRUC + BASE -> GLUC + BASE (Lobry de Bruyn isomerisation to glucose, alkali kept)
					sim->part_change_type(i,x,y,PT_GLUC);
					return 0;
				}
				// FRUC + HPOX -> CO2 + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ FRUC + HPOX -> CO2 + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// FRUC + GLUC -> SUCR + WATR (condensation to sucrose, enzymatic synthesis compressed)
				else if (rt==PT_GLUC && parts[i].temp < 350.15f && sim->rng.chance(1, 200))
				{
					//@ FRUC + GLUC -> SUCR + WATR (condensation to sucrose, enzymatic synthesis compressed)
					sim->part_change_type(i,x,y,PT_SUCR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
