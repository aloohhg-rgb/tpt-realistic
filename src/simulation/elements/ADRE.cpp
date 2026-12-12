#include "simulation/ElementCommon.h"
// adrenaline (epinephrine) powder (C9H13NO3), fight-or-fligh
// t hormone. Density ~1.4 g/cm3, decomposes ~211 C, cp ~1.3 
// J/g/K, sparingly soluble in water, oxidises to pink adreno
// chrome (biochemistry references). Formed by DOPA + ATPS me
// thylation proxy (DOPA.cpp).
// ITH powder, gates reachable.
// Reactions:
//     ADRE -> SOOT + AMMO (thermal decomposition); 1/100 above 540 K
//     ADRE + WATR -> BRIN + WATR (sparingly soluble, water kept); 1/500
//     ADRE + ACID -> BRIN + WATR (adrenaline hydrochloride); 1/100
//     ADRE + BASE -> SOOT + WATR (alkaline oxidation to adrenochrome/melanin proxy); 1/50
//     ADRE + O2 -> SOOT + WATR (autoxidation to adrenochrome proxy, fastest catecholamine); 1/100
//     ADRE + YEST -> BRIN + AMMO (monoamine-oxidase deamination proxy, ammonia vented); 1/200
//     ADRE + HPOX -> BRIN + WATR (peroxide oxidation); 1/100
//     ADRE + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ADRE()
{
	Identifier = "DEFAULT_PT_ADRE";
	Name = "ADRE";
	Colour = 0xF0E0C8_rgb;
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

	Weight = 38;

	HeatConduct = 1;
	Description = "Adrenaline, fight-or-flight hormone. Oxidises to adrenochrome, deaminated by enzymes.";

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
	if (parts[i].temp > 540.15f && sim->rng.chance(1, 100))
	{
		//@ ADRE -> SOOT + AMMO (thermal decomposition)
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
				// ADRE + WATR -> BRIN + WATR (sparingly soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ ADRE + WATR -> BRIN + WATR (sparingly soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ADRE + ACID -> BRIN + WATR (adrenaline hydrochloride)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ ADRE + ACID -> BRIN + WATR (adrenaline hydrochloride)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ADRE + BASE -> SOOT + WATR (alkaline oxidation to adrenochrome/melanin proxy)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ ADRE + BASE -> SOOT + WATR (alkaline oxidation to adrenochrome/melanin proxy)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ADRE + O2 -> SOOT + WATR (autoxidation to adrenochrome proxy, fastest catecholamine)
				else if (rt==PT_O2 && sim->rng.chance(1, 100))
				{
					//@ ADRE + O2 -> SOOT + WATR (autoxidation to adrenochrome proxy, fastest catecholamine)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ADRE + YEST -> BRIN + AMMO (monoamine-oxidase deamination proxy, ammonia vented)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ ADRE + YEST -> BRIN + AMMO (monoamine-oxidase deamination proxy, ammonia vented)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// ADRE + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ ADRE + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ADRE + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ ADRE + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
