#include "simulation/ElementCommon.h"
// VITD - cholecalciferol powder (C27H44O),
// vitamin D (D2/D3 proxy). Density ~0.97 g/cm3,
// mp 84 C, cp ~1.7 J/g/K (CRC Handbook; vitamin
// references). Fat-soluble secosteroid; formed
// only by ERGO + PHOT UV conversion, and over-
// irradiation destroys it again slowly. ITH
// powder, gates reachable.
// Reactions:
//     VITD -> SOOT + CO2 (pyrolysis); 1/100 above 520 K
//     VITD + FATT -> BRIN + FATT (dissolves in fat; fat kept); 1/100
//     VITD + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     VITD + O2 -> CO2 + WTRV (burning); 1/50; above 490 K
//     VITD + PHOT -> ACOH + PHOT (over-irradiation degradation; photon kept); 1/200
//     VITD + BLEA -> CO2 + SALT (oxidative destruction); 1/200
//     VITD + ACID -> ACOH + WATR (acid isomerisation, isotachysterol proxy); 1/500
//     VITD + OIL -> BRIN + OIL (dissolves in oil, supplement drops; oil kept); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_VITD()
{
	Identifier = "DEFAULT_PT_VITD";
	Name = "VITD";
	Colour = 0xF6F2E4_rgb;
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
	Description = "Vitamin D. Fat-soluble; made by UV light on ergosterol, destroyed by over-irradiation and acid.";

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
	if (parts[i].temp > 520.15f && sim->rng.chance(1, 100))
	{
		//@ VITD -> SOOT + CO2 (pyrolysis)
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
				// VITD + FATT -> BRIN + FATT (dissolves in fat; fat kept)
				if (rt==PT_FATT && sim->rng.chance(1, 100))
				{
					//@ VITD + FATT -> BRIN + FATT (dissolves in fat; fat kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// VITD + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ VITD + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// VITD + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 490.15f && sim->rng.chance(1, 50))
				{
					//@ VITD + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// VITD + PHOT -> ACOH + PHOT (over-irradiation degradation; photon kept)
				else if (rt==PT_PHOT && sim->rng.chance(1, 200))
				{
					//@ VITD + PHOT -> ACOH + PHOT (over-irradiation degradation; photon kept)
					sim->part_change_type(i,x,y,PT_ACOH);
					return 0;
				}
				// VITD + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ VITD + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// VITD + ACID -> ACOH + WATR (acid isomerisation, isotachysterol proxy)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ VITD + ACID -> ACOH + WATR (acid isomerisation, isotachysterol proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// VITD + OIL -> BRIN + OIL (dissolves in oil, supplement drops; oil kept)
				else if (rt==PT_OIL && sim->rng.chance(1, 100))
				{
					//@ VITD + OIL -> BRIN + OIL (dissolves in oil, supplement drops; oil kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
			}
		}
	}
	return 0;
}
