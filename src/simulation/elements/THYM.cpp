#include "simulation/ElementCommon.h"
// THYM - thymol powder (C10H14O), phenolic
// monoterpene antiseptic. Density 0.97 g/cm3,
// mp 50 C, bp 232 C, cp ~1.7 J/g/K, pKa ~10.6
// (CRC Handbook; terpene references). Formed by
// MENT hot oxidative dehydrogenation. Phenolic:
// BASE dissolves it as phenolate, unlike the
// hydrocarbon terpenes. Hydrogenation gives
// MENT (industrial menthol route). ITH powder.
// Reactions:
//     THYM -> GAS + SOOT (thermal decomposition); 1/100 above 490 K
//     THYM + H2 -> MENT + H2 (catalytic hydrogenation to menthol, H2 kept); 1/200
//     THYM + BASE -> BRIN + WATR (phenolate formation, alkali-soluble); 1/50
//     THYM + O2 -> CO2 + WTRV (burning); 1/50; above 450 K
//     THYM + ETOH -> BRIN + BRIN (dissolves in ethanol, antiseptic tincture); 1/50
//     THYM + CHLO -> ACOH + ACID (chlorination to chlorothymol proxy); 1/200
//     THYM + BLEA -> ACOH + SALT (oxidative destruction); 1/100
//     THYM + HSO4 -> SOOT + SO2 (sulfonation/charring in strong acid); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_THYM()
{
	Identifier = "DEFAULT_PT_THYM";
	Name = "THYM";
	Colour = 0xEDE6D0_rgb;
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

	Weight = 29;

	HeatConduct = 1;
	Description = "Thymol, phenolic antiseptic from thyme. Alkali-soluble phenolate, hydrogenates to menthol.";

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
	if (parts[i].temp > 490.15f && sim->rng.chance(1, 100))
	{
		//@ THYM -> GAS + SOOT (thermal decomposition)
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
				// THYM + H2 -> MENT + H2 (catalytic hydrogenation to menthol, H2 kept)
				if (rt==PT_H2 && sim->rng.chance(1, 200))
				{
					//@ THYM + H2 -> MENT + H2 (catalytic hydrogenation to menthol, H2 kept)
					sim->part_change_type(i,x,y,PT_MENT);
					return 0;
				}
				// THYM + BASE -> BRIN + WATR (phenolate formation, alkali-soluble)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ THYM + BASE -> BRIN + WATR (phenolate formation, alkali-soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// THYM + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 450.15f && sim->rng.chance(1, 50))
				{
					//@ THYM + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// THYM + ETOH -> BRIN + BRIN (dissolves in ethanol, antiseptic tincture)
				else if (rt==PT_ETOH && sim->rng.chance(1, 50))
				{
					//@ THYM + ETOH -> BRIN + BRIN (dissolves in ethanol, antiseptic tincture)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// THYM + CHLO -> ACOH + ACID (chlorination to chlorothymol proxy)
				else if (rt==PT_CHLO && sim->rng.chance(1, 200))
				{
					//@ THYM + CHLO -> ACOH + ACID (chlorination to chlorothymol proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// THYM + BLEA -> ACOH + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ THYM + BLEA -> ACOH + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// THYM + HSO4 -> SOOT + SO2 (sulfonation/charring in strong acid)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 200))
				{
					//@ THYM + HSO4 -> SOOT + SO2 (sulfonation/charring in strong acid)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
