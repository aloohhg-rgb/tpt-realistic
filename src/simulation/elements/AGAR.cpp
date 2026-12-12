#include "simulation/ElementCommon.h"
// AGAR - agar powder, red-algae polysaccharide,
// microbiology/food gelling agent. Density ~1.5 g/cm3, cp ~1.4
// J/g/K, decomposes ~200 C; must near-boil (~85-95 C) to
// dissolve, sets ~35 C, large thermal hysteresis
// (food-science/microbiology references). Yeast cannot ferment
// it (why it is the culture-medium gel; deliberate
// non-reaction). Formed by hot SAWD + WATR extraction (SAWD.cpp,
// seaweed compressed to plant matter). ITH so hot gates are
// reachable.
// Reactions:
//     AGAR -> SOOT + CO2 (pyrolysis); 1/100 above 473 K
//     AGAR + WATR -> GEL + BRIN (near-boiling dissolution to gel, hysteresis compressed); 1/20 [parts[i].temp > 355.15f]
//     AGAR + ACID -> GLUC + WATR (acid hydrolysis, galactose proxy; acid prevents gelling); 1/100
//     AGAR + BASE -> GEL + SALT (alkali-treated agar, stronger gel); 1/500
//     AGAR + BLEA -> BRIN + SALT (oxidative degradation); 1/200
//     AGAR + SUCR -> GEL + GEL (sweet agar gel, wagashi); 1/500
//     AGAR + PLNT -> HUMS + PLNT (algae matter decays to humus); 1/500
//     AGAR + O2 -> CO2 + ASH (burning); 1/50 [parts[i].temp > 500.15f]

static int update(UPDATE_FUNC_ARGS);

void Element::Element_AGAR()
{
	Identifier = "DEFAULT_PT_AGAR";
	Name = "AGAR";
	Colour = 0xE8E0CC_rgb;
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

	Weight = 21;

	HeatConduct = 1;
	Description = "Agar. Algae gelling agent: only dissolves near boiling, sets on cooling; yeast cannot ferment it, unlike sugars.";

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
		//@ AGAR -> SOOT + CO2 (pyrolysis)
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
				// AGAR + WATR -> GEL + BRIN (near-boiling dissolution to gel, hysteresis compressed)
				if (rt==PT_WATR && parts[i].temp > 355.15f && sim->rng.chance(1, 20))
				{
					//@ AGAR + WATR -> GEL + BRIN (near-boiling dissolution to gel, hysteresis compressed)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// AGAR + ACID -> GLUC + WATR (acid hydrolysis, galactose proxy; acid prevents gelling)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ AGAR + ACID -> GLUC + WATR (acid hydrolysis, galactose proxy; acid prevents gelling)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// AGAR + BASE -> GEL + SALT (alkali-treated agar, stronger gel)
				else if (rt==PT_BASE && sim->rng.chance(1, 500))
				{
					//@ AGAR + BASE -> GEL + SALT (alkali-treated agar, stronger gel)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGAR + BLEA -> BRIN + SALT (oxidative degradation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ AGAR + BLEA -> BRIN + SALT (oxidative degradation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGAR + SUCR -> GEL + GEL (sweet agar gel, wagashi)
				else if (rt==PT_SUCR && sim->rng.chance(1, 500))
				{
					//@ AGAR + SUCR -> GEL + GEL (sweet agar gel, wagashi)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
					return 0;
				}
				// AGAR + PLNT -> HUMS + PLNT (algae matter decays to humus)
				else if (rt==PT_PLNT && sim->rng.chance(1, 500))
				{
					//@ AGAR + PLNT -> HUMS + PLNT (algae matter decays to humus)
					sim->part_change_type(i,x,y,PT_HUMS);
					return 0;
				}
				// AGAR + O2 -> CO2 + ASH (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ AGAR + O2 -> CO2 + ASH (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
