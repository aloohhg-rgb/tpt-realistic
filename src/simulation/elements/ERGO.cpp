#include "simulation/ElementCommon.h"
// ERGO - ergosterol powder (C28H44O), fungal
// sterol and provitamin D2. Density ~1.04 g/cm3,
// mp 160 C, cp ~1.7 J/g/K (CRC Handbook; vitamin
// references). UV light (PHOT) opens the B ring to
// vitamin D (VITD proxy for D2/D3); unsaponifiable
// like CHOL, so BASE does nothing. Formed by
// ETOH + YEST yeast extraction (ETOH.cpp). ITH
// powder, gates reachable.
// Reactions:
//     ERGO -> SOOT + CO2 (pyrolysis); 1/100 above 500 K
//     ERGO + PHOT -> VITD + PHOT (UV conversion to vitamin D; photon kept as light field); 1/20
//     ERGO + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     ERGO + FATT -> BRIN + FATT (dissolves in fat; fat kept); 1/200
//     ERGO + O2 -> CO2 + WTRV (burning); 1/50; above 470 K
//     ERGO + BLEA -> CO2 + SALT (oxidative destruction); 1/200
//     ERGO + HSO4 -> SOOT + SO2 (sterol acid dehydration, Salkowski proxy); 1/100
//     ERGO + OZON -> ACOH + O2 (oxidation to oxysterol proxy); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ERGO()
{
	Identifier = "DEFAULT_PT_ERGO";
	Name = "ERGO";
	Colour = 0xEFE8D6_rgb;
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
	Description = "Ergosterol, yeast sterol. UV light converts it to vitamin D; unsaponifiable, fat-soluble.";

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
		//@ ERGO -> SOOT + CO2 (pyrolysis)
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
				// ERGO + PHOT -> VITD + PHOT (UV conversion to vitamin D; photon kept as light field)
				if (rt==PT_PHOT && sim->rng.chance(1, 20))
				{
					//@ ERGO + PHOT -> VITD + PHOT (UV conversion to vitamin D; photon kept as light field)
					sim->part_change_type(i,x,y,PT_VITD);
					return 0;
				}
				// ERGO + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ ERGO + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// ERGO + FATT -> BRIN + FATT (dissolves in fat; fat kept)
				else if (rt==PT_FATT && sim->rng.chance(1, 200))
				{
					//@ ERGO + FATT -> BRIN + FATT (dissolves in fat; fat kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// ERGO + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 470.15f && sim->rng.chance(1, 50))
				{
					//@ ERGO + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// ERGO + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ ERGO + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ERGO + HSO4 -> SOOT + SO2 (sterol acid dehydration, Salkowski proxy)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 100))
				{
					//@ ERGO + HSO4 -> SOOT + SO2 (sterol acid dehydration, Salkowski proxy)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// ERGO + OZON -> ACOH + O2 (oxidation to oxysterol proxy)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ ERGO + OZON -> ACOH + O2 (oxidation to oxysterol proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
