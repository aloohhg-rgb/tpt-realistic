#include "simulation/ElementCommon.h"
// CHOL - cholesterol powder (C27H46O), the animal
// sterol. Density 1.05 g/cm3, mp 148 C, cp ~1.8
// J/g/K (CRC Handbook; lipid references). The
// unsaponifiable fraction: BASE does nothing to it,
// unlike OLEA/STEA/LINO/PALA - a deliberate
// non-reaction. Formed by LACT + FATT milk-fat
// extraction (LACT.cpp). ITH powder.
// Reactions:
//     CHOL -> GAS + SOOT (thermal decomposition); 1/100 above 550 K
//     CHOL + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     CHOL + FATT -> BRIN + FATT (dissolves in fat, lipoprotein proxy, fat kept); 1/200
//     CHOL + O2 -> CO2 + WTRV (burning); 1/50 above 550 K
//     CHOL + HSO4 -> SOOT + SO2 (acid dehydration / charring, Salkowski proxy); 1/50
//     CHOL + BLEA -> CO2 + SALT (oxidative destruction); 1/200
//     CHOL + OZON -> ACOH + O2 (oxidation to oxysterol proxy); 1/200
//     CHOL + HPOX -> ACOH + WATR (peroxide oxidation); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CHOL()
{
	Identifier = "DEFAULT_PT_CHOL";
	Name = "CHOL";
	Colour = 0xF5F0E0_rgb;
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

	Weight = 28;

	HeatConduct = 1;
	Description = "Cholesterol, sterol of animal fats. Unsaponifiable: alkali leaves it alone, unlike every fatty acid here.";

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
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 100))
	{
		//@ CHOL -> GAS + SOOT (thermal decomposition)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_SOOT);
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
				// CHOL + ETOH -> BRIN + BRIN (dissolves in ethanol)
				if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ CHOL + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CHOL + FATT -> BRIN + FATT (dissolves in fat, lipoprotein proxy, fat kept)
				else if (rt==PT_FATT && sim->rng.chance(1, 200))
				{
					//@ CHOL + FATT -> BRIN + FATT (dissolves in fat, lipoprotein proxy, fat kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CHOL + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 50))
				{
					//@ CHOL + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// CHOL + HSO4 -> SOOT + SO2 (acid dehydration / charring, Salkowski proxy)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ CHOL + HSO4 -> SOOT + SO2 (acid dehydration / charring, Salkowski proxy)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// CHOL + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ CHOL + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CHOL + OZON -> ACOH + O2 (oxidation to oxysterol proxy)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ CHOL + OZON -> ACOH + O2 (oxidation to oxysterol proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// CHOL + HPOX -> ACOH + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ CHOL + HPOX -> ACOH + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CHOL + YEST -> TEST + DYST (steroidogenesis proxy to testosterone)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ CHOL + YEST -> TEST + DYST (steroidogenesis proxy to testosterone)
					sim->part_change_type(i,x,y,PT_TEST);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// CHOL + YEST -> CORT + DYST (steroidogenesis proxy to cortisol; second YEST branch)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ CHOL + YEST -> CORT + DYST (steroidogenesis proxy to cortisol; second YEST branch)
					sim->part_change_type(i,x,y,PT_CORT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
			}
		}
	}
	return 0;
}
