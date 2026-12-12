#include "simulation/ElementCommon.h"
// RETI - retinol liquid (C20H30O), vitamin A.
// Density ~0.95 g/cm3, mp 62 C, decomposes on
// heating, cp ~1.9 J/g/K (CRC Handbook; vitamin
// references). Fat-soluble, water-insoluble,
// air- and light-sensitive polyene alcohol. Formed
// by CARO oxidative cleavage. Liquid, GAS at
// 620 K (decomposition proxy, as v0.25 lipids),
// so 470-520 K gates are reachable.
// Reactions:
//     RETI -> GAS + ACOH (thermal decomposition); 1/100 above 520 K
//     RETI + O2 -> CO2 + WTRV (burning); 1/50; above 470 K
//     RETI + O2 -> ACOH + WATR (air oxidation, retinal proxy); 1/500
//     RETI + OZON -> ACOH + O2 (ozonolysis of polyene chain); 1/50
//     RETI + FATT -> BRIN + FATT (dissolves in fat, liver storage proxy; fat kept); 1/100
//     RETI + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     RETI + BLEA -> CO2 + SALT (oxidative destruction); 1/100
//     RETI + PHOT -> ACOH + PHOT (photodegradation, store in dark; photon kept); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_RETI()
{
	Identifier = "DEFAULT_PT_RETI";
	Name = "RETI";
	Colour = 0xF0D060_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.3f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.70f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 27;

	HeatConduct = 1;
	Description = "Retinol, vitamin A. Fat-soluble, from beta-carotene cleavage; air- and light-sensitive.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes ~620 K; vapour is PT_GAS.
	HighTemperature = 620.0f;
	HighTemperatureTransition = PT_GAS; //@ RETI -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 520.15f && sim->rng.chance(1, 100))
	{
		//@ RETI -> GAS + ACOH (thermal decomposition)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_ACOH);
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
				// RETI + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 470.15f && sim->rng.chance(1, 50))
				{
					//@ RETI + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// RETI + O2 -> ACOH + WATR (air oxidation, retinal proxy)
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ RETI + O2 -> ACOH + WATR (air oxidation, retinal proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// RETI + OZON -> ACOH + O2 (ozonolysis of polyene chain)
				else if (rt==PT_OZON && sim->rng.chance(1, 50))
				{
					//@ RETI + OZON -> ACOH + O2 (ozonolysis of polyene chain)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// RETI + FATT -> BRIN + FATT (dissolves in fat, liver storage proxy; fat kept)
				else if (rt==PT_FATT && sim->rng.chance(1, 100))
				{
					//@ RETI + FATT -> BRIN + FATT (dissolves in fat, liver storage proxy; fat kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// RETI + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ RETI + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// RETI + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ RETI + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// RETI + PHOT -> ACOH + PHOT (photodegradation, store in dark; photon kept)
				else if (rt==PT_PHOT && sim->rng.chance(1, 500))
				{
					//@ RETI + PHOT -> ACOH + PHOT (photodegradation, store in dark; photon kept)
					sim->part_change_type(i,x,y,PT_ACOH);
					return 0;
				}
			}
		}
	}
	return 0;
}
