#include "simulation/ElementCommon.h"
// creatine powder (C4H9N3O2), muscle energy buffer.
// Density ~1.3 g/cm3, decomposes ~303 C, cp ~1.3
// J/g/K, sparingly soluble ~14 g/L (CRC Handbook;
// biochemistry references). Formed by GLYN + ARGN.
// ITH powder, gates reachable.
// Reactions:
//     CREA -> GAS + CO2 (thermal decomposition, amine proxy); 1/100 above 570 K
//     CREA + WATR -> BRIN + WATR (sparingly soluble, water kept); 1/500
//     CREA + ACID -> BRIN + WATR (acid cyclisation to creatinine proxy); 1/200
//     CREA + BASE -> BRIN + WATR (alkaline salt); 1/200
//     CREA + ATPS -> BRIN + BRIN (creatine kinase proxy to phosphocreatine solution, ATP spent); 1/100
//     CREA + GLUC -> SOOT + SOOT (very slow Maillard browning); 1/1000
//     CREA + YEST -> UREA + DYST (microbial creatine degradation to urea); 1/500
//     CREA + BLEA -> CO2 + SALT (chloramine oxidation); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_CREA()
{
	Identifier = "DEFAULT_PT_CREA";
	Name = "CREA";
	Colour = 0xF5F2E8_rgb;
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

	Weight = 33;

	HeatConduct = 1;
	Description = "Creatine, muscle energy buffer. With ATP gives phosphocreatine proxy, acid gives creatinine.";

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
	if (parts[i].temp > 570.15f && sim->rng.chance(1, 100))
	{
		//@ CREA -> GAS + CO2 (thermal decomposition, amine proxy)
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
				// CREA + WATR -> BRIN + WATR (sparingly soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ CREA + WATR -> BRIN + WATR (sparingly soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CREA + ACID -> BRIN + WATR (acid cyclisation to creatinine proxy)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ CREA + ACID -> BRIN + WATR (acid cyclisation to creatinine proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CREA + BASE -> BRIN + WATR (alkaline salt)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ CREA + BASE -> BRIN + WATR (alkaline salt)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CREA + ATPS -> BRIN + BRIN (creatine kinase proxy to phosphocreatine solution, ATP spent)
				else if (rt==PT_ATPS && sim->rng.chance(1, 100))
				{
					//@ CREA + ATPS -> BRIN + BRIN (creatine kinase proxy to phosphocreatine solution, ATP spent)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CREA + GLUC -> SOOT + SOOT (very slow Maillard browning)
				else if (rt==PT_GLUC && parts[i].temp > 420.15f && sim->rng.chance(1, 1000))
				{
					//@ CREA + GLUC -> SOOT + SOOT (very slow Maillard browning)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// CREA + YEST -> UREA + DYST (microbial creatine degradation to urea)
				else if (rt==PT_YEST && sim->rng.chance(1, 500))
				{
					//@ CREA + YEST -> UREA + DYST (microbial creatine degradation to urea)
					sim->part_change_type(i,x,y,PT_UREA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// CREA + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ CREA + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
