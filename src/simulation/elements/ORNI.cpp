#include "simulation/ElementCommon.h"
// ornithine powder (C5H12N2O2), urea-cycle carrier,
// non-protein amino acid. Density ~1.2 g/cm3,
// decomposes on heating, cp ~1.3 J/g/K, very soluble
// as hydrochloride (biochemistry references). Formed
// by ARGN + YEST arginase proxy and GLYN + ARGN.
// ITH powder, gates reachable.
// Reactions:
//     ORNI -> PUTR + CO2 (thermal decarboxylation to putrescine); 1/100 above 450 K
//     ORNI + WATR -> BRIN + WATR (dissolves readily, water kept); 1/50
//     ORNI + ACID -> BRIN + WATR (basic amino acid, fast salt formation); 1/20
//     ORNI + BASE -> BRIN + WATR (already protonated, slowest in alkali); 1/1000
//     ORNI + ATPS -> CITL + BRIN (ornithine transcarbamylase proxy, carbamoyl phosphate ATP cost compressed); 1/100
//     ORNI + YEST -> PUTR + DYST (ornithine decarboxylase proxy to putrescine); 1/100
//     ORNI + GLUC -> SOOT + SOOT (slow Maillard browning); 1/500
//     ORNI + BLEA -> CO2 + SALT (chloramine oxidation); 1/50
static int update(UPDATE_FUNC_ARGS);

void Element::Element_ORNI()
{
	Identifier = "DEFAULT_PT_ORNI";
	Name = "ORNI";
	Colour = 0xF2E8D8_rgb;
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
	Description = "Ornithine, urea-cycle carrier. Spends ATP to citrulline, decarboxylates to putrescine.";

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
	if (parts[i].temp > 450.15f && sim->rng.chance(1, 100))
	{
		//@ ORNI -> PUTR + CO2 (thermal decarboxylation to putrescine)
		sim->part_change_type(i,x,y,PT_PUTR);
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
				// ORNI + WATR -> BRIN + WATR (dissolves readily, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ ORNI + WATR -> BRIN + WATR (dissolves readily, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ORNI + ACID -> BRIN + WATR (basic amino acid, fast salt formation)
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ ORNI + ACID -> BRIN + WATR (basic amino acid, fast salt formation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ORNI + BASE -> BRIN + WATR (already protonated, slowest in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 1000))
				{
					//@ ORNI + BASE -> BRIN + WATR (already protonated, slowest in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ORNI + ATPS -> CITL + BRIN (ornithine transcarbamylase proxy, carbamoyl phosphate ATP cost compressed)
				else if (rt==PT_ATPS && sim->rng.chance(1, 100))
				{
					//@ ORNI + ATPS -> CITL + BRIN (ornithine transcarbamylase proxy, carbamoyl phosphate ATP cost compressed)
					sim->part_change_type(i,x,y,PT_CITL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ORNI + YEST -> PUTR + DYST (ornithine decarboxylase proxy to putrescine)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ ORNI + YEST -> PUTR + DYST (ornithine decarboxylase proxy to putrescine)
					sim->part_change_type(i,x,y,PT_PUTR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// ORNI + GLUC -> SOOT + SOOT (slow Maillard browning)
				else if (rt==PT_GLUC && parts[i].temp > 420.15f && sim->rng.chance(1, 500))
				{
					//@ ORNI + GLUC -> SOOT + SOOT (slow Maillard browning)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// ORNI + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ ORNI + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
