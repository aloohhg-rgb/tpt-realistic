#include "simulation/ElementCommon.h"
// FOLA - folic acid powder (C19H19N7O6), vitamin
// B9. Density ~1.68 g/cm3, decomposes ~250 C,
// cp ~1.3 J/g/K (CRC Handbook; vitamin
// references). Sparingly water-soluble, soluble
// as folate in alkali, light-sensitive pteridine.
// Formed by HUMS + GLUC microbial synthesis
// (HUMS.cpp, gut/soil bacteria compressed). ITH
// powder, gates reachable.
// Reactions:
//     FOLA -> SOOT + CO2 (thermal decomposition); 1/100 above 500 K
//     FOLA + WATR -> BRIN + WATR (sparingly soluble; water kept); 1/500
//     FOLA + BASE -> BRIN + WATR (folate salt, alkali-soluble); 1/100
//     FOLA + PHOT -> ACOH + PHOT (photolysis, light-sensitive; photon kept); 1/200
//     FOLA + BLEA -> CO2 + SALT (oxidative destruction); 1/100
//     FOLA + HPOX -> ACOH + WATR (peroxide oxidation); 1/200
//     FOLA + ETOH -> BRIN + BRIN (sparingly soluble in ethanol); 1/500
//     FOLA + O2 -> CO2 + WTRV (burning); 1/50; above 470 K

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FOLA()
{
	Identifier = "DEFAULT_PT_FOLA";
	Name = "FOLA";
	Colour = 0xF0C040_rgb;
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
	Description = "Folic acid, vitamin B9. Sparingly soluble, alkali-soluble folate, destroyed by light and bleach.";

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
		//@ FOLA -> SOOT + CO2 (thermal decomposition)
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
				// FOLA + WATR -> BRIN + WATR (sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ FOLA + WATR -> BRIN + WATR (sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// FOLA + BASE -> BRIN + WATR (folate salt, alkali-soluble)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ FOLA + BASE -> BRIN + WATR (folate salt, alkali-soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// FOLA + PHOT -> ACOH + PHOT (photolysis, light-sensitive; photon kept)
				else if (rt==PT_PHOT && sim->rng.chance(1, 200))
				{
					//@ FOLA + PHOT -> ACOH + PHOT (photolysis, light-sensitive; photon kept)
					sim->part_change_type(i,x,y,PT_ACOH);
					return 0;
				}
				// FOLA + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ FOLA + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// FOLA + HPOX -> ACOH + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ FOLA + HPOX -> ACOH + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// FOLA + ETOH -> BRIN + BRIN (sparingly soluble in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 500))
				{
					//@ FOLA + ETOH -> BRIN + BRIN (sparingly soluble in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// FOLA + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 470.15f && sim->rng.chance(1, 50))
				{
					//@ FOLA + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
