#include "simulation/ElementCommon.h"
// CARO - beta-carotene powder (C40H56), provitamin
// A carotenoid pigment. Density ~1.0 g/cm3, mp
// 183 C, cp ~1.8 J/g/K, eleven conjugated double
// bonds (CRC Handbook; vitamin references). Fat-
// soluble, water-insoluble, bleaches fast, cleaved
// by O2 to RETI (dioxygenase compressed). Formed
// by PLNT + PHOT photosynthesis (PLNT.cpp). ITH
// powder, gates reachable.
// Reactions:
//     CARO -> SOOT + GAS (thermal decomposition); 1/100 above 440 K
//     CARO + O2 -> CO2 + WTRV (burning); 1/50; above 420 K
//     CARO + O2 -> RETI + WATR (oxidative cleavage to retinol, enzyme proxy); 1/200
//     CARO + OZON -> ACOH + O2 (ozonolysis, eleven double bonds (fastest)); 1/20
//     CARO + FATT -> BRIN + FATT (dissolves in fat, colours it; fat kept); 1/100
//     CARO + ETOH -> BRIN + BRIN (sparingly soluble in ethanol); 1/200
//     CARO + BLEA -> CO2 + SALT (bleaching of carotenoid pigment); 1/50
//     CARO + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CARO()
{
	Identifier = "DEFAULT_PT_CARO";
	Name = "CARO";
	Colour = 0xE86A10_rgb;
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

	Weight = 30;

	HeatConduct = 1;
	Description = "Beta-carotene, provitamin A pigment. Fat-soluble, bleaches and ozonises fast, cleaves to retinol.";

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
	if (parts[i].temp > 440.15f && sim->rng.chance(1, 100))
	{
		//@ CARO -> SOOT + GAS (thermal decomposition)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_GAS);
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
				// CARO + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 420.15f && sim->rng.chance(1, 50))
				{
					//@ CARO + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// CARO + O2 -> RETI + WATR (oxidative cleavage to retinol, enzyme proxy)
				else if (rt==PT_O2 && sim->rng.chance(1, 200))
				{
					//@ CARO + O2 -> RETI + WATR (oxidative cleavage to retinol, enzyme proxy)
					sim->part_change_type(i,x,y,PT_RETI);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CARO + OZON -> ACOH + O2 (ozonolysis, eleven double bonds (fastest))
				else if (rt==PT_OZON && sim->rng.chance(1, 20))
				{
					//@ CARO + OZON -> ACOH + O2 (ozonolysis, eleven double bonds (fastest))
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// CARO + FATT -> BRIN + FATT (dissolves in fat, colours it; fat kept)
				else if (rt==PT_FATT && sim->rng.chance(1, 100))
				{
					//@ CARO + FATT -> BRIN + FATT (dissolves in fat, colours it; fat kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CARO + ETOH -> BRIN + BRIN (sparingly soluble in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ CARO + ETOH -> BRIN + BRIN (sparingly soluble in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CARO + BLEA -> CO2 + SALT (bleaching of carotenoid pigment)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ CARO + BLEA -> CO2 + SALT (bleaching of carotenoid pigment)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CARO + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field)
				else if (rt==PT_PHOT && sim->rng.chance(1, 500))
				{
					//@ CARO + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field)
					sim->part_change_type(i,x,y,PT_ACOH);
					return 0;
				}
			}
		}
	}
	return 0;
}
