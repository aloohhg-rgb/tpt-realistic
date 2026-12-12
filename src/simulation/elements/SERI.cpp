#include "simulation/ElementCommon.h"
// serine powder (C3H7NO3), hydroxyl amino
// acid. Density ~1.5 g/cm3, decomposes ~228 C,
// cp ~1.3 J/g/K, soluble ~5 g/100 mL (CRC
// Handbook; amino-acid refs). Formed by HUMS +
// GLUC microbial synthesis (HUMS.cpp). ITH
// powder, gates reachable.
// Reactions:
//     SERI -> GAS + CO2 (thermal decarboxylation, ethanolamine proxy); 1/100 above 480 K
//     SERI + WATR -> BRIN + WATR (dissolves; water kept); 1/100
//     SERI + YEST -> ACOH + AMMO (serine dehydratase, pyruvate proxy + ammonia); 1/200
//     SERI + GLUC -> SOOT + SOOT (Maillard browning with glucose); 1/200; above 430 K
//     SERI + HSO4 -> SOOT + SO2 (acid dehydration and charring); 1/200
//     SERI + BASE -> BRIN + WATR (sodium serinate); 1/100
//     SERI + ACID -> BRIN + WATR (serine hydrochloride); 1/200
//     SERI + BLEA -> CO2 + SALT (chloramine oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SERI()
{
	Identifier = "DEFAULT_PT_SERI";
	Name = "SERI";
	Colour = 0xFFFFFF_rgb;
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

	Weight = 35;

	HeatConduct = 1;
	Description = "Serine, hydroxyl amino acid. Dehydratase gives pyruvate proxy and ammonia, acid charring.";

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
	if (parts[i].temp > 480.15f && sim->rng.chance(1, 100))
	{
		//@ SERI -> GAS + CO2 (thermal decarboxylation, ethanolamine proxy)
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
				// SERI + WATR -> BRIN + WATR (dissolves; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ SERI + WATR -> BRIN + WATR (dissolves; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// SERI + YEST -> ACOH + AMMO (serine dehydratase, pyruvate proxy + ammonia)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ SERI + YEST -> ACOH + AMMO (serine dehydratase, pyruvate proxy + ammonia)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// SERI + GLUC -> SOOT + SOOT (Maillard browning with glucose)
				else if (rt==PT_GLUC && parts[i].temp > 430.15f && sim->rng.chance(1, 200))
				{
					//@ SERI + GLUC -> SOOT + SOOT (Maillard browning with glucose)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// SERI + HSO4 -> SOOT + SO2 (acid dehydration and charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 200))
				{
					//@ SERI + HSO4 -> SOOT + SO2 (acid dehydration and charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// SERI + BASE -> BRIN + WATR (sodium serinate)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ SERI + BASE -> BRIN + WATR (sodium serinate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SERI + ACID -> BRIN + WATR (serine hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ SERI + ACID -> BRIN + WATR (serine hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SERI + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ SERI + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
