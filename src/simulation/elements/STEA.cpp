#include "simulation/ElementCommon.h"
// STEA - stearic acid powder (C18H36O2), saturated
// C18 fatty acid. Density 0.94 g/cm3, mp 69 C,
// cp ~2.1 J/g/K (CRC Handbook; lipid references).
// No double bond: no ozonolysis, no drying - the
// saturated end of the LINO-OLEA-STEA ladder.
// Formed by OLEA hydrogenation (OLEA.cpp). ITH
// powder so hot gates are reachable; melting is
// compressed out (powder above mp, as v0.18+).
// Reactions:
//     STEA -> GAS + CO2 (decarboxylative decomposition); 1/100 above 573 K
//     STEA + BASE -> SOAP + WATR (neutralisation to sodium stearate soap); 1/50
//     STEA + CALC -> GEL + SALT (calcium stearate lubricant / mould release); 1/200
//     STEA + GLYC -> FATT + WATR (esterification to tristearin fat); 1/200
//     STEA + ETOH -> OIL + WATR (ethyl stearate ester proxy, slow); 1/500
//     STEA + O2 -> CO2 + WTRV (candle burning); 1/50 above 550 K
//     STEA + HSO4 -> SOOT + SO2 (concentrated-acid charring); 1/50
//     STEA + BLEA -> CO2 + SALT (oxidative destruction); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_STEA()
{
	Identifier = "DEFAULT_PT_STEA";
	Name = "STEA";
	Colour = 0xF0EAD8_rgb;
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
	Description = "Stearic acid, saturated C18 fatty acid. Candle and soap stock; no double bond, so it does not go rancid or dry.";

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
	if (parts[i].temp > 573.15f && sim->rng.chance(1, 100))
	{
		//@ STEA -> GAS + CO2 (decarboxylative decomposition)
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
				// STEA + BASE -> SOAP + WATR (neutralisation to sodium stearate soap)
				if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ STEA + BASE -> SOAP + WATR (neutralisation to sodium stearate soap)
					sim->part_change_type(i,x,y,PT_SOAP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// STEA + CALC -> GEL + SALT (calcium stearate lubricant / mould release)
				else if (rt==PT_CALC && sim->rng.chance(1, 200))
				{
					//@ STEA + CALC -> GEL + SALT (calcium stearate lubricant / mould release)
					sim->part_change_type(i,x,y,PT_GEL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// STEA + GLYC -> FATT + WATR (esterification to tristearin fat)
				else if (rt==PT_GLYC && sim->rng.chance(1, 200))
				{
					//@ STEA + GLYC -> FATT + WATR (esterification to tristearin fat)
					sim->part_change_type(i,x,y,PT_FATT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// STEA + ETOH -> OIL + WATR (ethyl stearate ester proxy, slow)
				else if (rt==PT_ETOH && sim->rng.chance(1, 500))
				{
					//@ STEA + ETOH -> OIL + WATR (ethyl stearate ester proxy, slow)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// STEA + O2 -> CO2 + WTRV (candle burning)
				else if (rt==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 50))
				{
					//@ STEA + O2 -> CO2 + WTRV (candle burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// STEA + HSO4 -> SOOT + SO2 (concentrated-acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ STEA + HSO4 -> SOOT + SO2 (concentrated-acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// STEA + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ STEA + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
