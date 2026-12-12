#include "simulation/ElementCommon.h"
// CASE - casein powder, milk protein, curd/cheese protein.
// Density ~1.3 g/cm3, cp ~1.5 J/g/K, decomposes ~200 C;
// insoluble in water (deliberate non-reaction), soluble in
// alkali as caseinate, curdles at pH 4.6 (food-science
// references). Formed by LACT + ACID curdling (LACT.cpp, milk
// proxy). ITH so hot gates are reachable.
// Reactions:
//     CASE -> SOOT + CO2 (pyrolysis); 1/100 above 473 K
//     CASE + BASE -> BRIN + SALT (alkali dissolution, sodium caseinate); 1/50
//     CASE + ACID -> BRIN + WATR (protein hydrolysis, amino-acid solution proxy); 1/200
//     CASE + FATT -> LACT + WATR (milk-solids drying proxy, lactose-bearing powder); 1/500
//     CASE + GLUC -> SOOT + SOOT (Maillard browning with glucose); 1/100 [parts[i].temp > 420.15f]
//     CASE + LIME -> GEL + SALT (lime-casein paint/glue); 1/100
//     CASE + YEST -> BRIN + YEST (cheese-ripening proteolysis proxy, microbes kept); 1/500
//     CASE + BLEA -> BRIN + SALT (oxidative protein destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CASE()
{
	Identifier = "DEFAULT_PT_CASE";
	Name = "CASE";
	Colour = 0xF5EFE0_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 19;

	HeatConduct = 1;
	Description = "Casein (milk protein). Insoluble in water, dissolves in alkali, lime-casein paint/glue, browns with sugars (Maillard).";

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
	if (parts[i].temp > 473.15f && sim->rng.chance(1, 100))
	{
		//@ CASE -> SOOT + CO2 (pyrolysis)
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
				// CASE + BASE -> BRIN + SALT (alkali dissolution, sodium caseinate)
				if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ CASE + BASE -> BRIN + SALT (alkali dissolution, sodium caseinate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.28: alkaline hydrolysis yields alkali-soluble tyrosine; second BASE branch
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ CASE + BASE -> TYRO + BRIN (casein alkaline hydrolysis, tyrosine)
					sim->part_change_type(i,x,y,PT_TYRO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// v0.29: alkaline hydrolysis yields aspartate; third BASE branch
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ CASE + BASE -> ASPA + BRIN (casein alkaline hydrolysis, aspartate)
					sim->part_change_type(i,x,y,PT_ASPA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CASE + ACID -> BRIN + WATR (protein hydrolysis, amino-acid solution proxy)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ CASE + ACID -> BRIN + WATR (protein hydrolysis, amino-acid solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.28: casein acid hydrolysis yields lysine; second ACID branch
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ CASE + ACID -> LYSN + BRIN (casein acid hydrolysis, lysine-rich)
					sim->part_change_type(i,x,y,PT_LYSN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// v0.29: casein is leucine-rich; third ACID branch
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ CASE + ACID -> LEUC + BRIN (casein acid hydrolysis, leucine-rich)
					sim->part_change_type(i,x,y,PT_LEUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CASE + FATT -> LACT + WATR (milk-solids drying proxy, lactose-bearing powder)
				else if (rt==PT_FATT && sim->rng.chance(1, 500))
				{
					//@ CASE + FATT -> LACT + WATR (milk-solids drying proxy, lactose-bearing powder)
					sim->part_change_type(i,x,y,PT_LACT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CASE + GLUC -> SOOT + SOOT (Maillard browning with glucose)
				else if (rt==PT_GLUC && parts[i].temp > 420.15f && sim->rng.chance(1, 100))
				{
					//@ CASE + GLUC -> SOOT + SOOT (Maillard browning with glucose)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// CASE + LIME -> GEL + SALT (lime-casein paint/glue)
				else if (rt==PT_LIME && sim->rng.chance(1, 100))
				{
					//@ CASE + LIME -> GEL + SALT (lime-casein paint/glue)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CASE + YEST -> BRIN + YEST (cheese-ripening proteolysis proxy, microbes kept)
				else if (rt==PT_YEST && sim->rng.chance(1, 500))
				{
					//@ CASE + YEST -> BRIN + YEST (cheese-ripening proteolysis proxy, microbes kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CASE + BLEA -> BRIN + SALT (oxidative protein destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ CASE + BLEA -> BRIN + SALT (oxidative protein destruction)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
