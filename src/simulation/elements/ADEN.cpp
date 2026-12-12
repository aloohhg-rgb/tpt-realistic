#include "simulation/ElementCommon.h"
// adenine powder (C5H5N5), purine nucleobase.
// Density ~1.45 g/cm3, decomposes ~360 C,
// cp ~1.2 J/g/K, soluble only ~0.1 g/100 mL
// (CRC Handbook; nucleobase references). Formed
// by ETOH + YEST yeast nucleic-acid extraction
// (ETOH.cpp). ITH powder, gates reachable.
// Reactions:
//     ADEN -> SOOT + AMMO (thermal pyrolysis, ammonia vented); 1/100 above 600 K
//     ADEN + WATR -> BRIN + WATR (very sparingly soluble; water kept); 1/1000
//     ADEN + ACID -> BRIN + WATR (adenine hydrochloride, acid-soluble); 1/100
//     ADEN + BASE -> BRIN + WATR (sodium adeninate, slow); 1/500
//     ADEN + THYN -> BRIN + BRIN (A-T base pair proxy, two hydrogen bonds); 1/200
//     ADEN + URAC -> BRIN + BRIN (A-U base pair proxy, RNA pairing); 1/200
//     ADEN + YEST -> BRIN + AMMO (adenine deaminase, hypoxanthine proxy + ammonia); 1/200
//     ADEN + BLEA -> CO2 + SALT (chloramine oxidation); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ADEN()
{
	Identifier = "DEFAULT_PT_ADEN";
	Name = "ADEN";
	Colour = 0xF4F1E8_rgb;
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
	Description = "Adenine, purine nucleobase. Very sparingly soluble, pairs with thymine/uracil, deaminated by yeast enzyme proxy.";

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
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 100))
	{
		//@ ADEN -> SOOT + AMMO (thermal pyrolysis, ammonia vented)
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
				// ADEN + WATR -> BRIN + WATR (very sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ ADEN + WATR -> BRIN + WATR (very sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// ADEN + ACID -> BRIN + WATR (adenine hydrochloride, acid-soluble)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ ADEN + ACID -> BRIN + WATR (adenine hydrochloride, acid-soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ADEN + BASE -> BRIN + WATR (sodium adeninate, slow)
				else if (rt==PT_BASE && sim->rng.chance(1, 500))
				{
					//@ ADEN + BASE -> BRIN + WATR (sodium adeninate, slow)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ADEN + THYN -> BRIN + BRIN (A-T base pair proxy, two hydrogen bonds)
				else if (rt==PT_THYN && sim->rng.chance(1, 200))
				{
					//@ ADEN + THYN -> BRIN + BRIN (A-T base pair proxy, two hydrogen bonds)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ADEN + URAC -> BRIN + BRIN (A-U base pair proxy, RNA pairing)
				else if (rt==PT_URAC && sim->rng.chance(1, 200))
				{
					//@ ADEN + URAC -> BRIN + BRIN (A-U base pair proxy, RNA pairing)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ADEN + YEST -> BRIN + AMMO (adenine deaminase, hypoxanthine proxy + ammonia)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ ADEN + YEST -> BRIN + AMMO (adenine deaminase, hypoxanthine proxy + ammonia)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// ADEN + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ ADEN + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
