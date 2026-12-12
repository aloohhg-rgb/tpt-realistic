#include "simulation/ElementCommon.h"
// dopamine powder (C8H11NO2), catecholamine neurotransmitter
// . Density ~1.3 g/cm3, mp ~128 C (dec), cp ~1.3 J/g/K, solu
// ble as hydrochloride, catechol autoxidises in air/alkali (
// biochemistry references). Formed by TYRO + YEST hydroxylat
// ion/decarboxylation proxy (TYRO.cpp).
// ITH powder, gates reachable.
// Reactions:
//     DOPA -> SOOT + AMMO (thermal decomposition); 1/100 above 500 K
//     DOPA + WATR -> BRIN + WATR (dissolves, water kept); 1/100
//     DOPA + ACID -> BRIN + WATR (dopamine hydrochloride); 1/100
//     DOPA + BASE -> SOOT + WATR (alkaline catechol oxidation to melanin proxy); 1/50
//     DOPA + O2 -> SOOT + WATR (autoxidation to quinone/melanin proxy); 1/200
//     DOPA + FERO -> BRIN + BRIN (iron-catecholate chelate); 1/200
//     DOPA + ATPS -> ADRE + BRIN (methylation pathway to adrenaline proxy (noradrenaline compressed out)); 1/200
//     DOPA + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_DOPA()
{
	Identifier = "DEFAULT_PT_DOPA";
	Name = "DOPA";
	Colour = 0xE8D8B0_rgb;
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
	Description = "Dopamine, catecholamine neurotransmitter. Autoxidises to melanin, iron chelate, methylated to adrenaline.";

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
	if (parts[i].temp > 500.15f && sim->rng.chance(1, 100))
	{
		//@ DOPA -> SOOT + AMMO (thermal decomposition)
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
				// DOPA + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ DOPA + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// DOPA + ACID -> BRIN + WATR (dopamine hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ DOPA + ACID -> BRIN + WATR (dopamine hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// DOPA + BASE -> SOOT + WATR (alkaline catechol oxidation to melanin proxy)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ DOPA + BASE -> SOOT + WATR (alkaline catechol oxidation to melanin proxy)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// DOPA + O2 -> SOOT + WATR (autoxidation to quinone/melanin proxy)
				else if (rt==PT_O2 && sim->rng.chance(1, 200))
				{
					//@ DOPA + O2 -> SOOT + WATR (autoxidation to quinone/melanin proxy)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// DOPA + FERO -> BRIN + BRIN (iron-catecholate chelate)
				else if (rt==PT_FERO && sim->rng.chance(1, 200))
				{
					//@ DOPA + FERO -> BRIN + BRIN (iron-catecholate chelate)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// DOPA + ATPS -> ADRE + BRIN (methylation pathway to adrenaline proxy (noradrenaline compressed out))
				else if (rt==PT_ATPS && sim->rng.chance(1, 200))
				{
					//@ DOPA + ATPS -> ADRE + BRIN (methylation pathway to adrenaline proxy (noradrenaline compressed out))
					sim->part_change_type(i,x,y,PT_ADRE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// DOPA + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ DOPA + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
