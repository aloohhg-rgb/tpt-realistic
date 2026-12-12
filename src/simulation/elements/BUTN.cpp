#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BUTN — butane gas (C4H10).
//
// Real properties: density ~2.48 kg/m3 at 25 C (much
// heavier than air, pools at floor level — the LPG
// leak hazard), boiling point -0.5 C (273 K), specific
// heat ~1.72 J/g/K, auto-ignition ~405 C (678 K) (CRC
// Handbook; NIST Chemistry WebBook). Lighter/LPG fuel.
// ITH (the PROP pattern) so the auto-ignition gate is
// reachable in update():
//     2 C4H10 + 13 O2 -> 8 CO2 + 10 H2O (compressed 1:1)
// (BUTN becomes CO2, O2 becomes WTRV; 1/20 above
// 678 K; below that the generic Flammable path ignites
// it from a flame). Chlorine chlorinates it
// (free-radical substitution):
//     C4H10 + Cl2 -> C4H9Cl + HCl
// (BUTN becomes OIL as a liquid chlorobutane proxy,
// CHLO becomes ACID; 1/100). Strong oxidisers burn it:
//     C4H10 + NO2 -> CO2 + nitrous products (compressed)
// (BUTN becomes CO2, NO2 becomes ACID; 1/50 above
// 600 K)
//     C4H10 + H2O2 -> CO2 + H2O (compressed)
// (BUTN becomes CO2, HPOX becomes WATR; 1/100)
//     C4H10 + O3 -> CO2 + H2O (compressed)
// (BUTN becomes CO2, OZON becomes WTRV; 1/20 above
// 500 K — ozone ignites fuels readily). It is absorbed
// by oil (physical solubility, the PROP pattern):
// BUTN becomes OIL, the oil parcel is unchanged
// (1/200). No loop risk: CO2, WTRV, OIL, ACID and WATR
// never become BUTN.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BUTN()
{
	Identifier = "DEFAULT_PT_BUTN";
	Name = "BUTN";
	Colour = 0xD0DCE8_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.1f;
	Diffusion = 2.0f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 2;

	HeatConduct = 1;
	Description = "Butane gas. LPG fuel, much heavier than air; auto-ignites near 405 C, chlorinated by chlorine, absorbed by oil.";

	Properties = TYPE_GAS | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH keeps the hot gates in update() reachable.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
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
				// Auto-ignition: 2 C4H10 + 13 O2 -> 8 CO2 + 10 H2O.
				if (rt==PT_O2 && parts[i].temp > 678.15f && sim->rng.chance(1, 20))
				{
					//@ BUTN + O2 -> CO2 + WTRV (auto-ignition)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// Ozone ignites hot butane (compressed).
				else if (rt==PT_OZON && parts[i].temp > 500.15f && sim->rng.chance(1, 20))
				{
					//@ BUTN + OZON -> CO2 + WTRV
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// C4H10 + Cl2 -> C4H9Cl + HCl.
				else if (rt==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ BUTN + CHLO -> OIL + ACID (chlorobutane + HCl)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// NO2 oxidises butane when hot (compressed).
				else if (rt==PT_NO2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ BUTN + NO2 -> CO2 + ACID
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// Peroxide oxidises butane (compressed).
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ BUTN + HPOX -> CO2 + WATR
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Physical absorption into oil (solubility).
				else if (rt==PT_OIL && sim->rng.chance(1, 200))
				{
					//@ BUTN + OIL -> OIL (absorption)
					sim->part_change_type(i,x,y,PT_OIL);
					return 0;
				}
			}
		}
	}

	// v0.38 cross reaction: Butane burns in liquid oxygen to carbon dioxide and steam.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LO2) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ BUTN + LO2 -> CO2 + WTRV
				sim->part_change_type(i,x,y,PT_CO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
				return 0;
			}
		}
	}
	return 0;
}
