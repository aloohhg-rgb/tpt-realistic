#include "simulation/ElementCommon.h"
// LECI - lecithin powder, phosphatidylcholine-rich
// phospholipid emulsifier (soy, egg yolk). Density
// ~1.03 g/cm3, cp ~1.9 J/g/K, decomposes ~250 C
// (lipid/food-science references). Amphiphilic: the
// emulsifier pole of v0.25 - it gels fat/oil/water
// mixtures instead of separating. Formed by ETOH +
// SEED solvent extraction (ETOH.cpp, soy proxy).
// ITH powder so hot gates are reachable.
// Reactions:
//     LECI -> SOOT + CO2 (pyrolysis); 1/100 above 523 K
//     LECI + WATR -> GEL + BRIN (hydration to emulsion gel); 1/100
//     LECI + FATT -> GEL + FATT (emulsifies fat, fat kept); 1/100
//     LECI + OIL -> GEL + OIL (emulsifies oil, oil kept); 1/100
//     LECI + BASE -> SOAP + BRIN (alkaline hydrolysis / saponification); 1/100
//     LECI + ACID -> BRIN + WATR (acid hydrolysis); 1/200
//     LECI + O2 -> CO2 + ASH (burning); 1/50 above 500 K
//     LECI + BLEA -> BRIN + SALT (oxidative destruction); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LECI()
{
	Identifier = "DEFAULT_PT_LECI";
	Name = "LECI";
	Colour = 0xD8B060_rgb;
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

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 24;

	HeatConduct = 1;
	Description = "Lecithin, phospholipid emulsifier from soy and egg yolk. Disperses fat and oil into water as an emulsion gel.";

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
	if (parts[i].temp > 523.15f && sim->rng.chance(1, 100))
	{
		//@ LECI -> SOOT + CO2 (pyrolysis)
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
				// LECI + WATR -> GEL + BRIN (hydration to emulsion gel)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ LECI + WATR -> GEL + BRIN (hydration to emulsion gel)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LECI + FATT -> GEL + FATT (emulsifies fat, fat kept)
				else if (rt==PT_FATT && sim->rng.chance(1, 100))
				{
					//@ LECI + FATT -> GEL + FATT (emulsifies fat, fat kept)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// LECI + OIL -> GEL + OIL (emulsifies oil, oil kept)
				else if (rt==PT_OIL && sim->rng.chance(1, 100))
				{
					//@ LECI + OIL -> GEL + OIL (emulsifies oil, oil kept)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// LECI + BASE -> SOAP + BRIN (alkaline hydrolysis / saponification)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ LECI + BASE -> SOAP + BRIN (alkaline hydrolysis / saponification)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LECI + ACID -> BRIN + WATR (acid hydrolysis)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ LECI + ACID -> BRIN + WATR (acid hydrolysis)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LECI + O2 -> CO2 + ASH (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ LECI + O2 -> CO2 + ASH (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// LECI + BLEA -> BRIN + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ LECI + BLEA -> BRIN + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	// v0.35 cross reaction: Lecithin emulsifies diesel into a stable emulsion (GEL proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DESL) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ LECI + DESL -> GEL + GEL
				sim->part_change_type(i,x,y,PT_GEL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
				return 0;
			}
		}
	}
	return 0;
}
