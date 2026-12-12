#include "simulation/ElementCommon.h"
// LYSN - lysine powder (C6H14N2O2), basic amino
// acid. Density ~1.1 g/cm3, decomposes ~224 C,
// cp ~1.5 J/g/K, very water-soluble (CRC Handbook;
// amino-acid refs). Side-chain epsilon-amino group
// makes it the fastest Maillard reactant. Formed
// by CASE + ACID casein hydrolysis (CASE.cpp).
// ITH powder, gates reachable.
// Reactions:
//     LYSN -> GAS + CO2 (thermal decarboxylation, cadaverine proxy); 1/100 above 480 K
//     LYSN + WATR -> BRIN + WATR (very soluble; water kept); 1/20
//     LYSN + GLUC -> SOOT + SOOT (fastest Maillard browning, epsilon-amino group); 1/50; above 400 K
//     LYSN + ACID -> BRIN + WATR (lysine hydrochloride, supplement form); 1/50
//     LYSN + BASE -> BRIN + WATR (already basic, slow salt formation); 1/200
//     LYSN + BLEA -> CO2 + SALT (chloramine oxidation); 1/50
//     LYSN + HSO4 -> SOOT + SO2 (acid charring); 1/100
//     LYSN + O2 -> CO2 + WTRV (burning); 1/50; above 450 K
//     LYSN + YEST -> CARN + DYST (trimethyllysine pathway compressed, carnitine synthesis); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LYSN()
{
	Identifier = "DEFAULT_PT_LYSN";
	Name = "LYSN";
	Colour = 0xFFF8DC_rgb;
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

	Weight = 30;

	HeatConduct = 1;
	Description = "Lysine, basic amino acid. Fastest Maillard browning (side-chain amino group), very soluble, lysine HCl with acid.";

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
	if (parts[i].temp > 480.15f && sim->rng.chance(1, 100))
	{
		//@ LYSN -> GAS + CO2 (thermal decarboxylation, cadaverine proxy)
		sim->part_change_type(i,x,y,PT_GAS);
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
				// LYSN + WATR -> BRIN + WATR (very soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ LYSN + WATR -> BRIN + WATR (very soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// LYSN + GLUC -> SOOT + SOOT (fastest Maillard browning, epsilon-amino group)
				else if (rt==PT_GLUC && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ LYSN + GLUC -> SOOT + SOOT (fastest Maillard browning, epsilon-amino group)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// LYSN + ACID -> BRIN + WATR (lysine hydrochloride, supplement form)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ LYSN + ACID -> BRIN + WATR (lysine hydrochloride, supplement form)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LYSN + BASE -> BRIN + WATR (already basic, slow salt formation)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ LYSN + BASE -> BRIN + WATR (already basic, slow salt formation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LYSN + BLEA -> CO2 + SALT (chloramine oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ LYSN + BLEA -> CO2 + SALT (chloramine oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LYSN + HSO4 -> SOOT + SO2 (acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 100))
				{
					//@ LYSN + HSO4 -> SOOT + SO2 (acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// LYSN + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 450.15f && sim->rng.chance(1, 50))
				{
					//@ LYSN + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// LYSN + YEST -> CARN + DYST (trimethyllysine pathway compressed, carnitine synthesis)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ LYSN + YEST -> CARN + DYST (trimethyllysine pathway compressed, carnitine synthesis)
					sim->part_change_type(i,x,y,PT_CARN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
			}
		}
	}
	return 0;
}
