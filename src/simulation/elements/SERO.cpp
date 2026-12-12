#include "simulation/ElementCommon.h"
// serotonin powder (C10H12N2O), indoleamine neurotransmitter
// . Density ~1.3 g/cm3, mp ~167 C, cp ~1.3 J/g/K, soluble as
//  salt, made from tryptophan (biochemistry references). For
// med by TRYP + YEST hydroxylation/decarboxylation proxy (TR
// YP.cpp).
// ITH powder, gates reachable.
// Reactions:
//     SERO -> SOOT + AMMO (thermal decomposition); 1/100 above 520 K
//     SERO + WATR -> BRIN + WATR (dissolves as salt, water kept); 1/200
//     SERO + ACID -> BRIN + WATR (serotonin hydrochloride); 1/100
//     SERO + BASE -> BRIN + WATR (free base, slow alkaline oxidation); 1/200
//     SERO + O2 -> SOOT + WATR (slow indole oxidation, no catechol ring); 1/500
//     SERO + YEST -> MELA + DYST (acetylation and methylation to melatonin proxy); 1/200
//     SERO + HPOX -> BRIN + WATR (peroxide oxidation); 1/200
//     SERO + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SERO()
{
	Identifier = "DEFAULT_PT_SERO";
	Name = "SERO";
	Colour = 0xD8C8E8_rgb;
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

	Weight = 36;

	HeatConduct = 1;
	Description = "Serotonin, indoleamine neurotransmitter. Converted to melatonin, deaminated to 5-HIAA proxy.";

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
		//@ SERO -> SOOT + AMMO (thermal decomposition)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_AMMO);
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
				// SERO + WATR -> BRIN + WATR (dissolves as salt, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ SERO + WATR -> BRIN + WATR (dissolves as salt, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SERO + ACID -> BRIN + WATR (serotonin hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ SERO + ACID -> BRIN + WATR (serotonin hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SERO + BASE -> BRIN + WATR (free base, slow alkaline oxidation)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ SERO + BASE -> BRIN + WATR (free base, slow alkaline oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SERO + O2 -> SOOT + WATR (slow indole oxidation, no catechol ring)
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ SERO + O2 -> SOOT + WATR (slow indole oxidation, no catechol ring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SERO + YEST -> MELA + DYST (acetylation and methylation to melatonin proxy)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ SERO + YEST -> MELA + DYST (acetylation and methylation to melatonin proxy)
					sim->part_change_type(i,x,y,PT_MELA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// SERO + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ SERO + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SERO + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ SERO + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
