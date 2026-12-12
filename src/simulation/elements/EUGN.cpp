#include "simulation/ElementCommon.h"
// EUGN - eugenol liquid (C10H12O2), clove-oil
// phenylpropanoid phenol. Density 1.06 g/cm3
// (sinks in water), bp 254 C, cp ~1.8 J/g/K,
// pKa ~10.2 (CRC Handbook; flavour references).
// Formed by PLNT + WTRV steam distillation
// (PLNT.cpp, clove proxy). Phenolic: BASE gives
// phenolate. ZNOX sets it to GEL dental cement;
// oxidation gives VANL. Liquid, GAS at 527 K
// (bp), 470-500 K gates reachable.
// Reactions:
//     EUGN -> GAS + ACOH (thermal decomposition, aldehyde proxy); 1/100 above 500 K
//     EUGN + ZNOX -> GEL + WATR (zinc oxide-eugenol dental cement sets); 1/50
//     EUGN + OZON -> VANL + O2 (oxidative cleavage to vanillin); 1/200
//     EUGN + HPOX -> VANL + WATR (peroxide oxidation to vanillin (slow)); 1/500
//     EUGN + BASE -> BRIN + WATR (phenolate formation, alkali-soluble); 1/50
//     EUGN + O2 -> CO2 + WTRV (burning); 1/50; above 470 K
//     EUGN + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/50
//     EUGN + BLEA -> ACOH + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_EUGN()
{
	Identifier = "DEFAULT_PT_EUGN";
	Name = "EUGN";
	Colour = 0xC89858_rgb;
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

	Weight = 32;

	HeatConduct = 1;
	Description = "Eugenol, clove-oil phenol, denser than water. Sets with zinc oxide as dental cement, oxidises to vanillin.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Boils/decomposes ~527 K; vapour is PT_GAS.
	HighTemperature = 527.0f;
	HighTemperatureTransition = PT_GAS; //@ EUGN -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 500.15f && sim->rng.chance(1, 100))
	{
		//@ EUGN -> GAS + ACOH (thermal decomposition, aldehyde proxy)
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
					continue;
				auto rt = TYP(r);
				// EUGN + ZNOX -> GEL + WATR (zinc oxide-eugenol dental cement sets)
				if (rt==PT_ZNOX && sim->rng.chance(1, 50))
				{
					//@ EUGN + ZNOX -> GEL + WATR (zinc oxide-eugenol dental cement sets)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// EUGN + OZON -> VANL + O2 (oxidative cleavage to vanillin)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ EUGN + OZON -> VANL + O2 (oxidative cleavage to vanillin)
					sim->part_change_type(i,x,y,PT_VANL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// EUGN + HPOX -> VANL + WATR (peroxide oxidation to vanillin (slow))
				else if (rt==PT_HPOX && sim->rng.chance(1, 500))
				{
					//@ EUGN + HPOX -> VANL + WATR (peroxide oxidation to vanillin (slow))
					sim->part_change_type(i,x,y,PT_VANL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// EUGN + BASE -> BRIN + WATR (phenolate formation, alkali-soluble)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ EUGN + BASE -> BRIN + WATR (phenolate formation, alkali-soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// EUGN + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 470.15f && sim->rng.chance(1, 50))
				{
					//@ EUGN + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// EUGN + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 50))
				{
					//@ EUGN + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// EUGN + BLEA -> ACOH + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ EUGN + BLEA -> ACOH + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
