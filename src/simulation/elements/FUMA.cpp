#include "simulation/ElementCommon.h"
// FUMA - fumaric acid powder (C4H4O4), Krebs intermediate, food acid.
// Density 1.63 g/cm3, sublimes ~287 C, cp ~1.1 J/g/K, very
// sparingly soluble ~6 g/L, ethanol-soluble (CRC Handbook).
// Formed by SUCC dehydrogenation. ITH powder.
// Reactions:
//     FUMA -> SOOT + CO2 (thermal decomposition); 1/100 above 560 K
//     FUMA + WATR -> MALC + WATR (slow hydration to malate, fumarase compressed, water kept); 1/500
//     FUMA + BASE -> BRIN + WATR (sodium fumarate, fast); 1/20
//     FUMA + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/200
//     FUMA + YEST -> MALC + DYST (fumarase proxy hydration to malate); 1/100
//     FUMA + HPOX -> BRIN + WATR (peroxide epoxidation proxy); 1/200
//     FUMA + ACID -> BRIN + WATR (near-non in acid, already a weak acid); 1/1000
//     FUMA + BLEA -> CO2 + SALT (oxidative destruction); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_FUMA()
{
	Identifier = "DEFAULT_PT_FUMA";
	Name = "FUMA";
	Colour = 0xF6F6F0_rgb;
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
	Description = "Fumaric acid, Krebs intermediate. Hydrated to malate, sparingly soluble, alkali gives fumarate.";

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
	if (parts[i].temp > 560.15f && sim->rng.chance(1, 100))
	{
		//@ FUMA -> SOOT + CO2 (thermal decomposition)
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
				// FUMA + WATR -> MALC + WATR (slow hydration to malate, fumarase compressed, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ FUMA + WATR -> MALC + WATR (slow hydration to malate, fumarase compressed, water kept)
					sim->part_change_type(i,x,y,PT_MALC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// FUMA + BASE -> BRIN + WATR (sodium fumarate, fast)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ FUMA + BASE -> BRIN + WATR (sodium fumarate, fast)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// FUMA + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ FUMA + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// FUMA + YEST -> MALC + DYST (fumarase proxy hydration to malate)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ FUMA + YEST -> MALC + DYST (fumarase proxy hydration to malate)
					sim->part_change_type(i,x,y,PT_MALC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// FUMA + HPOX -> BRIN + WATR (peroxide epoxidation proxy)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ FUMA + HPOX -> BRIN + WATR (peroxide epoxidation proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// FUMA + ACID -> BRIN + WATR (near-non in acid, already a weak acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 1000))
				{
					//@ FUMA + ACID -> BRIN + WATR (near-non in acid, already a weak acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// FUMA + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ FUMA + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
