#include "simulation/ElementCommon.h"
// PECT - pectin powder, plant cell-wall polysaccharide, jam
// gelling agent. Density ~1.5 g/cm3, cp ~1.3 J/g/K, decomposes
// ~200 C (food-science references). High-methoxyl pectin gels
// with sugar + acid; low-methoxyl gels with calcium. Formed by
// CITR + PLNT citrus-peel extraction (CITR.cpp). ITH so hot
// gates are reachable.
// Reactions:
//     PECT -> SOOT + CO2 (pyrolysis); 1/100 above 473 K
//     PECT + WATR -> GEL + BRIN (hot hydration to gel); 1/100 [parts[i].temp > 330.15f]
//     PECT + CITR -> GEL + BRIN (acid-set jam gel); 1/100
//     PECT + CALC -> GEL + GEL (calcium pectate crosslink gel); 1/200
//     PECT + SUCR -> GEL + GEL (sugar jam gel, acid compressed out); 1/200
//     PECT + BASE -> BRIN + SALT (alkaline beta-elimination degradation); 1/50
//     PECT + ACID -> GLUC + WATR (hydrolysis, galacturonic-acid proxy); 1/200
//     PECT + PLNT -> HUMS + PLNT (cell-wall matter composts back to humus); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PECT()
{
	Identifier = "DEFAULT_PT_PECT";
	Name = "PECT";
	Colour = 0xD8C9A3_rgb;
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
	Description = "Pectin. Jam gelling agent: gels hot with water, sugar or acid, crosslinks with calcium, degraded by alkali.";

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
		//@ PECT -> SOOT + CO2 (pyrolysis)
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
				// PECT + WATR -> GEL + BRIN (hot hydration to gel)
				if (rt==PT_WATR && parts[i].temp > 330.15f && sim->rng.chance(1, 100))
				{
					//@ PECT + WATR -> GEL + BRIN (hot hydration to gel)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// PECT + CITR -> GEL + BRIN (acid-set jam gel)
				else if (rt==PT_CITR && sim->rng.chance(1, 100))
				{
					//@ PECT + CITR -> GEL + BRIN (acid-set jam gel)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// PECT + CALC -> GEL + GEL (calcium pectate crosslink gel)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ PECT + CALC -> GEL + GEL (calcium pectate crosslink gel)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
					return 0;
				}
				// PECT + SUCR -> GEL + GEL (sugar jam gel, acid compressed out)
				else if (rt==PT_SUCR && sim->rng.chance(1, 200))
				{
					//@ PECT + SUCR -> GEL + GEL (sugar jam gel, acid compressed out)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
					return 0;
				}
				// PECT + BASE -> BRIN + SALT (alkaline beta-elimination degradation)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ PECT + BASE -> BRIN + SALT (alkaline beta-elimination degradation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PECT + ACID -> GLUC + WATR (hydrolysis, galacturonic-acid proxy)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ PECT + ACID -> GLUC + WATR (hydrolysis, galacturonic-acid proxy)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PECT + PLNT -> HUMS + PLNT (cell-wall matter composts back to humus)
				else if (rt==PT_PLNT && sim->rng.chance(1, 500))
				{
					//@ PECT + PLNT -> HUMS + PLNT (cell-wall matter composts back to humus)
					sim->part_change_type(i,x,y,PT_HUMS);
					return 0;
				}
			}
		}
	}
	return 0;
}
