#include "simulation/ElementCommon.h"
// BWAX - beeswax powder/flakes, mainly cetyl
// palmitate wax esters. Density 0.96 g/cm3, mp
// 62-64 C, cp ~2.4 J/g/K (CRC Handbook; apiculture
// references). Formed by PALA + ETOH wax-ester
// formation (PALA.cpp). Wax esters saponify only
// slowly and hot, unlike free fatty acids. ITH
// powder; melting compressed out as v0.18+.
// Reactions:
//     BWAX -> GAS + ACOH (thermal decomposition); 1/100 above 550 K
//     BWAX + BASE -> SOAP + GLYC (slow hot saponification of wax esters); 1/200 above 340 K
//     BWAX + ETOH -> BRIN + BRIN (sparingly soluble in hot ethanol, slow); 1/500
//     BWAX + O2 -> CO2 + WTRV (candle burning); 1/50 above 500 K
//     BWAX + FATT -> GEL + GEL (wax-fat balm thickening); 1/100
//     BWAX + OIL -> GEL + OIL (wax polish thickening, oil kept); 1/100
//     BWAX + BLEA -> BWAX + SALT (bleaching to white beeswax, wax kept); 1/200
//     BWAX + HSO4 -> SOOT + SO2 (concentrated-acid charring); 1/50

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BWAX()
{
	Identifier = "DEFAULT_PT_BWAX";
	Name = "BWAX";
	Colour = 0xDFB95C_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 28;

	HeatConduct = 1;
	Description = "Beeswax, wax esters. Thickens oils to polish and balm, burns as a candle, bleaches white in bleach.";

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
		//@ BWAX -> GAS + ACOH (thermal decomposition)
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
				// BWAX + BASE -> SOAP + GLYC (slow hot saponification of wax esters)
				if (rt==PT_BASE && parts[i].temp > 340.15f && sim->rng.chance(1, 200))
				{
					//@ BWAX + BASE -> SOAP + GLYC (slow hot saponification of wax esters)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
					return 0;
				}
				// BWAX + ETOH -> BRIN + BRIN (sparingly soluble in hot ethanol, slow)
				else if (rt==PT_ETOH && sim->rng.chance(1, 500))
				{
					//@ BWAX + ETOH -> BRIN + BRIN (sparingly soluble in hot ethanol, slow)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// BWAX + O2 -> CO2 + WTRV (candle burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ BWAX + O2 -> CO2 + WTRV (candle burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// BWAX + FATT -> GEL + GEL (wax-fat balm thickening)
				else if (rt==PT_FATT && sim->rng.chance(1, 100))
				{
					//@ BWAX + FATT -> GEL + GEL (wax-fat balm thickening)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
					return 0;
				}
				// BWAX + OIL -> GEL + OIL (wax polish thickening, oil kept)
				else if (rt==PT_OIL && sim->rng.chance(1, 100))
				{
					//@ BWAX + OIL -> GEL + OIL (wax polish thickening, oil kept)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// BWAX + BLEA -> BWAX + SALT (bleaching to white beeswax, wax kept)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ BWAX + BLEA -> BWAX + SALT (bleaching to white beeswax, wax kept)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// BWAX + HSO4 -> SOOT + SO2 (concentrated-acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ BWAX + HSO4 -> SOOT + SO2 (concentrated-acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
