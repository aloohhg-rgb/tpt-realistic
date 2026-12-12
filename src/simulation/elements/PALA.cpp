#include "simulation/ElementCommon.h"
// PALA - palmitic acid powder (C16H32O2), saturated
// C16 fatty acid of palm oil and tallow. Density
// 0.85 g/cm3, mp 63 C, cp ~2.1 J/g/K (CRC Handbook;
// lipid references). Saturated like STEA: no
// ozonolysis, no drying. Its cetyl ester is the main
// component of beeswax, hence PALA + ETOH -> BWAX
// (alcohol partner compressed to ETOH). Formed by
// FATT acid hydrolysis (FATT.cpp). ITH powder.
// Reactions:
//     PALA -> GAS + CO2 (decarboxylative decomposition); 1/100 above 550 K
//     PALA + BASE -> SOAP + WATR (neutralisation to sodium palmitate soap); 1/50
//     PALA + CALC -> GEL + SALT (calcium palmitate grease / water repellent); 1/200
//     PALA + GLYC -> FATT + WATR (esterification to tripalmitin fat); 1/200
//     PALA + ETOH -> BWAX + WATR (wax-ester formation, cetyl palmitate proxy); 1/200
//     PALA + O2 -> CO2 + WTRV (candle burning); 1/50 above 550 K
//     PALA + HSO4 -> SOOT + SO2 (concentrated-acid charring); 1/50
//     PALA + BLEA -> CO2 + SALT (oxidative destruction); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PALA()
{
	Identifier = "DEFAULT_PT_PALA";
	Name = "PALA";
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

	Weight = 28;

	HeatConduct = 1;
	Description = "Palmitic acid, saturated C16 fatty acid of palm oil. Soap and wax-ester stock; does not go rancid.";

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
		//@ PALA -> GAS + CO2 (decarboxylative decomposition)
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
				// PALA + BASE -> SOAP + WATR (neutralisation to sodium palmitate soap)
				if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ PALA + BASE -> SOAP + WATR (neutralisation to sodium palmitate soap)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PALA + CALC -> GEL + SALT (calcium palmitate grease / water repellent)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ PALA + CALC -> GEL + SALT (calcium palmitate grease / water repellent)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PALA + GLYC -> FATT + WATR (esterification to tripalmitin fat)
				else if (rt==PT_GLYC && sim->rng.chance(1, 200))
				{
					//@ PALA + GLYC -> FATT + WATR (esterification to tripalmitin fat)
					sim->part_change_type(i,x,y,PT_FATT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PALA + ETOH -> BWAX + WATR (wax-ester formation, cetyl palmitate proxy)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ PALA + ETOH -> BWAX + WATR (wax-ester formation, cetyl palmitate proxy)
					sim->part_change_type(i,x,y,PT_BWAX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PALA + O2 -> CO2 + WTRV (candle burning)
				else if (rt==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 50))
				{
					//@ PALA + O2 -> CO2 + WTRV (candle burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// PALA + HSO4 -> SOOT + SO2 (concentrated-acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ PALA + HSO4 -> SOOT + SO2 (concentrated-acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// PALA + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ PALA + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
