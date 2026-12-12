#include "simulation/ElementCommon.h"
// AKET - alpha-ketoglutarate salt powder (C5H4O5 salt), Krebs and
// nitrogen hub. Density ~1.5 g/cm3, decarboxylates on heating,
// cp ~1.2 J/g/K, soluble as salt (biochemistry references).
// Formed by ISOC decarboxylation and GLUT + YEST glutamate
// dehydrogenase proxy. ITH powder, gates reachable.
// Reactions:
//     AKET -> SUCC + CO2 (thermal decomposition); 1/100 above 520 K
//     AKET + WATR -> BRIN + WATR (dissolves, water kept); 1/100
//     AKET + BASE -> BRIN + WATR (alpha-ketoglutarate salt in alkali); 1/50
//     AKET + AMMO -> GLUT + WATR (reductive amination to glutamate proxy); 1/200
//     AKET + YEST -> SUCC + DYST (alpha-ketoglutarate dehydrogenase proxy); 1/100
//     AKET + HPOX -> SUCC + CO2 (peroxide oxidative decarboxylation to succinate); 1/100
//     AKET + ACID -> BRIN + WATR (slow in acid); 1/500
//     AKET + BLEA -> CO2 + SALT (oxidative destruction); 1/100
static int update(UPDATE_FUNC_ARGS);

void Element::Element_AKET()
{
	Identifier = "DEFAULT_PT_AKET";
	Name = "AKET";
	Colour = 0xF0EDE4_rgb;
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

	Weight = 40;

	HeatConduct = 1;
	Description = "Alpha-ketoglutarate, Krebs and nitrogen hub. Aminated to glutamate, decarboxylates to succinate.";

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
	if (parts[i].temp > 520.15f && sim->rng.chance(1, 100))
	{
		//@ AKET -> SUCC + CO2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_SUCC);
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
				// AKET + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ AKET + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// AKET + BASE -> BRIN + WATR (alpha-ketoglutarate salt in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ AKET + BASE -> BRIN + WATR (alpha-ketoglutarate salt in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// AKET + AMMO -> GLUT + WATR (reductive amination to glutamate proxy)
				else if (rt==PT_AMMO && sim->rng.chance(1, 200))
				{
					//@ AKET + AMMO -> GLUT + WATR (reductive amination to glutamate proxy)
					sim->part_change_type(i,x,y,PT_GLUT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// AKET + YEST -> SUCC + DYST (alpha-ketoglutarate dehydrogenase proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ AKET + YEST -> SUCC + DYST (alpha-ketoglutarate dehydrogenase proxy)
					sim->part_change_type(i,x,y,PT_SUCC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// AKET + HPOX -> SUCC + CO2 (peroxide oxidative decarboxylation to succinate)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ AKET + HPOX -> SUCC + CO2 (peroxide oxidative decarboxylation to succinate)
					sim->part_change_type(i,x,y,PT_SUCC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// AKET + ACID -> BRIN + WATR (slow in acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ AKET + ACID -> BRIN + WATR (slow in acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// AKET + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ AKET + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
