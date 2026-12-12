#include "simulation/ElementCommon.h"
// ASCO - ascorbic acid powder (C6H8O6), vitamin C.
// Density 1.65 g/cm3, decomposes ~190 C, cp ~1.2
// J/g/K, pKa1 ~4.2, very water-soluble (CRC
// Handbook; vitamin references). Water-soluble
// antioxidant pole: sacrificially reduces BLEA,
// HPOX, IODN and RUST, air-oxidises slowly, and
// regenerates TOCP (TOCP.cpp). Formed by ETOH +
// PLNT fruit extraction (ETOH.cpp). ITH powder,
// gates reachable.
// Reactions:
//     ASCO -> ACOH + CO2 (thermal decomposition, dehydroascorbic proxy); 1/100 above 450 K
//     ASCO + WATR -> BRIN + WATR (dissolves readily; water kept); 1/20
//     ASCO + BASE -> BRIN + WATR (ascorbate formation, alkali destroys vitamin); 1/50
//     ASCO + O2 -> ACOH + WATR (slow air oxidation); 1/500
//     ASCO + RUST -> BRIN + BRIN (reductive dissolution of rust, Fe(II) solution proxy); 1/100
//     ASCO + BLEA -> CO2 + SALT (sacrificial antioxidant, fast); 1/50
//     ASCO + HPOX -> ACOH + WATR (peroxide scavenging); 1/100
//     ASCO + IODN -> BRIN + SALT (reduces iodine to iodide, titration); 1/50

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ASCO()
{
	Identifier = "DEFAULT_PT_ASCO";
	Name = "ASCO";
	Colour = 0xF8F6EE_rgb;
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
	Description = "Ascorbic acid, vitamin C. Water-soluble antioxidant; reduces bleach, peroxide, iodine and rust, dissolves fast.";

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
	if (parts[i].temp > 450.15f && sim->rng.chance(1, 100))
	{
		//@ ASCO -> ACOH + CO2 (thermal decomposition, dehydroascorbic proxy)
		sim->part_change_type(i,x,y,PT_ACOH);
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
				// ASCO + WATR -> BRIN + WATR (dissolves readily; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ ASCO + WATR -> BRIN + WATR (dissolves readily; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// ASCO + BASE -> BRIN + WATR (ascorbate formation, alkali destroys vitamin)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ ASCO + BASE -> BRIN + WATR (ascorbate formation, alkali destroys vitamin)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ASCO + O2 -> ACOH + WATR (slow air oxidation)
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ ASCO + O2 -> ACOH + WATR (slow air oxidation)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.32: ascorbate catabolism to oxalate; second O2 branch
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ ASCO + O2 -> OXAL + WATR (ascorbate catabolism to oxalate proxy)
					sim->part_change_type(i,x,y,PT_OXAL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ASCO + RUST -> BRIN + BRIN (reductive dissolution of rust, Fe(II) solution proxy)
				else if (rt==PT_RUST && sim->rng.chance(1, 100))
				{
					//@ ASCO + RUST -> BRIN + BRIN (reductive dissolution of rust, Fe(II) solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ASCO + BLEA -> CO2 + SALT (sacrificial antioxidant, fast)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ ASCO + BLEA -> CO2 + SALT (sacrificial antioxidant, fast)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ASCO + HPOX -> ACOH + WATR (peroxide scavenging)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ ASCO + HPOX -> ACOH + WATR (peroxide scavenging)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ASCO + IODN -> BRIN + SALT (reduces iodine to iodide, titration)
				else if (rt==PT_IODN && sim->rng.chance(1, 50))
				{
					//@ ASCO + IODN -> BRIN + SALT (reduces iodine to iodide, titration)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Ascorbic acid reduces permanganate to manganese dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PERM) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ ASCO + PERM -> DYST + MNDX
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MNDX);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Ascorbic acid reduces orange dichromate to green chromium(III) (gel proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PDIC) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ ASCO + PDIC -> DYST + GEL
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
				return 0;
			}
		}
	}
	return 0;
}
