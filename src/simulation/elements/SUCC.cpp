#include "simulation/ElementCommon.h"
// SUCC - succinic acid powder (C4H6O4), Krebs intermediate.
// Density 1.56 g/cm3, mp 185 C, sublimes, cp ~1.2 J/g/K,
// solubility ~58 g/L (CRC Handbook). Formed by AKET
// decarboxylation. ITH powder, gates reachable.
// Reactions:
//     SUCC -> SOOT + CO2 (thermal decomposition); 1/100 above 560 K
//     SUCC + WATR -> BRIN + WATR (moderately soluble, water kept); 1/200
//     SUCC + BASE -> BRIN + WATR (sodium succinate, fast); 1/20
//     SUCC + ACID -> BRIN + WATR (near-non in acid, already a weak acid); 1/1000
//     SUCC + YEST -> FUMA + DYST (succinate dehydrogenase proxy to fumarate); 1/100
//     SUCC + O2 -> FUMA + WATR (slow oxidative dehydrogenation to fumarate); 1/500
//     SUCC + FERO -> BRIN + BRIN (iron succinate chelate, slow); 1/500
//     SUCC + BLEA -> CO2 + SALT (oxidative destruction); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_SUCC()
{
	Identifier = "DEFAULT_PT_SUCC";
	Name = "SUCC";
	Colour = 0xF0F0E0_rgb;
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
	Description = "Succinic acid, Krebs intermediate. Dehydrogenated to fumarate, alkali gives succinate salt.";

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
		//@ SUCC -> SOOT + CO2 (thermal decomposition)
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
				// SUCC + WATR -> BRIN + WATR (moderately soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ SUCC + WATR -> BRIN + WATR (moderately soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SUCC + BASE -> BRIN + WATR (sodium succinate, fast)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ SUCC + BASE -> BRIN + WATR (sodium succinate, fast)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SUCC + ACID -> BRIN + WATR (near-non in acid, already a weak acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 1000))
				{
					//@ SUCC + ACID -> BRIN + WATR (near-non in acid, already a weak acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SUCC + YEST -> FUMA + DYST (succinate dehydrogenase proxy to fumarate)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ SUCC + YEST -> FUMA + DYST (succinate dehydrogenase proxy to fumarate)
					sim->part_change_type(i,x,y,PT_FUMA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// SUCC + O2 -> FUMA + WATR (slow oxidative dehydrogenation to fumarate)
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ SUCC + O2 -> FUMA + WATR (slow oxidative dehydrogenation to fumarate)
					sim->part_change_type(i,x,y,PT_FUMA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SUCC + FERO -> BRIN + BRIN (iron succinate chelate, slow)
				else if (rt==PT_FERO && sim->rng.chance(1, 500))
				{
					//@ SUCC + FERO -> BRIN + BRIN (iron succinate chelate, slow)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// SUCC + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ SUCC + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
