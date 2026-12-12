#include "simulation/ElementCommon.h"
// thymine powder (C5H6N2O2), DNA pyrimidine
// base; THYN because THYM is thymol. Density
// ~1.3 g/cm3, decomposes ~316 C, cp ~1.3 J/g/K,
// soluble ~0.37 g/100 mL, acidic NH pKa ~9.9
// (CRC Handbook; nucleobase references). Formed
// by HUMS + AMMO microbial synthesis (HUMS.cpp).
// ITH powder, gates reachable.
// Reactions:
//     THYN -> SOOT + CO2 (thermal pyrolysis); 1/100 above 560 K
//     THYN + WATR -> BRIN + WATR (sparingly soluble; water kept); 1/1000
//     THYN + BASE -> BRIN + WATR (sodium thymine salt, acidic NH deprotonated); 1/100
//     THYN + ACID -> BRIN + WATR (slow in acid, no basic amino group); 1/1000
//     THYN + PHOT -> BRIN + PHOT (cyclobutane photodimer proxy, classic UV lesion; photon kept); 1/200
//     THYN + DEOX -> BRIN + BRIN (thymidine nucleoside proxy, warm condensation); 1/500; above 320 K
//     THYN + O2 -> CO2 + WTRV (burning, window below self gate); 1/50; above 500 K
//     THYN + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_THYN()
{
	Identifier = "DEFAULT_PT_THYN";
	Name = "THYN";
	Colour = 0xF4F0E6_rgb;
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

	Weight = 34;

	HeatConduct = 1;
	Description = "Thymine, DNA pyrimidine base (not thymol). Acidic NH, UV photodimerisation, pairs with adenine.";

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
		//@ THYN -> SOOT + CO2 (thermal pyrolysis)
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
					r = sim->photons[y+ry][x+rx]; // PHOT lives in photons map
				if (!r)
					continue;
				auto rt = TYP(r);
				// THYN + WATR -> BRIN + WATR (sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ THYN + WATR -> BRIN + WATR (sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// THYN + BASE -> BRIN + WATR (sodium thymine salt, acidic NH deprotonated)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ THYN + BASE -> BRIN + WATR (sodium thymine salt, acidic NH deprotonated)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// THYN + ACID -> BRIN + WATR (slow in acid, no basic amino group)
				else if (rt==PT_ACID && sim->rng.chance(1, 1000))
				{
					//@ THYN + ACID -> BRIN + WATR (slow in acid, no basic amino group)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// THYN + PHOT -> BRIN + PHOT (cyclobutane photodimer proxy, classic UV lesion; photon kept)
				else if (rt==PT_PHOT && sim->rng.chance(1, 200))
				{
					//@ THYN + PHOT -> BRIN + PHOT (cyclobutane photodimer proxy, classic UV lesion; photon kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// THYN + DEOX -> BRIN + BRIN (thymidine nucleoside proxy, warm condensation)
				else if (rt==PT_DEOX && parts[i].temp > 320.15f && sim->rng.chance(1, 500))
				{
					//@ THYN + DEOX -> BRIN + BRIN (thymidine nucleoside proxy, warm condensation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// THYN + O2 -> CO2 + WTRV (burning, window below self gate)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ THYN + O2 -> CO2 + WTRV (burning, window below self gate)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// THYN + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ THYN + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
