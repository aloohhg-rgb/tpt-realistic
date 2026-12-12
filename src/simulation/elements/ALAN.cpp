#include "simulation/ElementCommon.h"
// ALAN - alanine powder (C3H7NO2). Density 1.42
// g/cm3, decomposes ~297 C, cp ~1.3 J/g/K, soluble
// ~17 g/100 mL (CRC Handbook; amino-acid refs).
// Formed by HUMS + GLUC microbial synthesis
// (HUMS.cpp) and GLUT transamination (GLUT.cpp).
// ITH powder, gates reachable.
// Reactions:
//     ALAN -> GAS + CO2 (thermal decarboxylation, ethylamine proxy); 1/100 above 530 K
//     ALAN + WATR -> BRIN + WATR (dissolves; water kept); 1/100
//     ALAN + BASE -> BRIN + WATR (sodium alaninate); 1/100
//     ALAN + GLUC -> SOOT + SOOT (Maillard browning, slower than GLYN/LYSN); 1/200; above 430 K
//     ALAN + YEST -> ACOH + CO2 (microbial deamination, pyruvate proxy); 1/200
//     ALAN + BLEA -> CO2 + SALT (chloramine oxidation); 1/100
//     ALAN + ACID -> BRIN + WATR (alanine hydrochloride solution); 1/200
//     ALAN + O2 -> CO2 + WTRV (burning); 1/50; above 500 K

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ALAN()
{
	Identifier = "DEFAULT_PT_ALAN";
	Name = "ALAN";
	Colour = 0xF7F2E8_rgb;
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
	Description = "Alanine. Microbial deamination to pyruvate proxy, Maillard browning, decarboxylates to ethylamine proxy.";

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
	if (parts[i].temp > 530.15f && sim->rng.chance(1, 100))
	{
		//@ ALAN -> GAS + CO2 (thermal decarboxylation, ethylamine proxy)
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
				// ALAN + WATR -> BRIN + WATR (dissolves; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ ALAN + WATR -> BRIN + WATR (dissolves; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// ALAN + BASE -> BRIN + WATR (sodium alaninate)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ ALAN + BASE -> BRIN + WATR (sodium alaninate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ALAN + GLUC -> SOOT + SOOT (Maillard browning, slower than GLYN/LYSN)
				else if (rt==PT_GLUC && parts[i].temp > 430.15f && sim->rng.chance(1, 200))
				{
					//@ ALAN + GLUC -> SOOT + SOOT (Maillard browning, slower than GLYN/LYSN)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// ALAN + YEST -> ACOH + CO2 (microbial deamination, pyruvate proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ ALAN + YEST -> ACOH + CO2 (microbial deamination, pyruvate proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// ALAN + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ ALAN + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ALAN + ACID -> BRIN + WATR (alanine hydrochloride solution)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ ALAN + ACID -> BRIN + WATR (alanine hydrochloride solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ALAN + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ ALAN + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
