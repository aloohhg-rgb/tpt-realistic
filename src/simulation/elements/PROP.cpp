#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PROP — propane gas (C3H8).
//
// Real properties: density ~1.83 kg/m3 at 25 C (heavier
// than air, pools at floor level), boiling point
// -42.1 C (231 K), specific heat ~1.67 J/g/K, thermal
// conductivity ~0.018 W/m/K, auto-ignition ~470 C
// (743 K) (CRC Handbook; NIST Chemistry WebBook). LPG
// fuel gas. ITH (the CH4 pattern) so the auto-ignition
// gate is reachable in update():
//     C3H8 + 5 O2 -> 3 CO2 + 4 H2O (compressed 1:1)
// (PROP becomes CO2, O2 becomes WTRV; 1/20 above 743 K;
// below that the generic Flammable path ignites it from
// a flame). Chlorine chlorinates it (free-radical
// substitution, daylight proxy as elsewhere):
//     C3H8 + Cl2 -> C3H7Cl + HCl
// (PROP becomes OIL as a liquid chloropropane proxy,
// CHLO becomes ACID; 1/100). Strong oxidisers burn it:
//     C3H8 + NO2 -> CO2 + nitrous products (compressed)
// (PROP becomes CO2, NO2 becomes ACID; 1/50 above 600 K)
//     C3H8 + H2O2 -> CO2 + H2O (compressed)
// (PROP becomes CO2, HPOX becomes WATR; 1/100). It is
// absorbed by oil (physical solubility, the reason LPG
// dissolves in lubricants): PROP becomes OIL, the oil
// parcel is unchanged (1/200). No loop risk: CO2, WTRV,
// OIL, ACID and WATR never become PROP.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PROP()
{
	Identifier = "DEFAULT_PT_PROP";
	Name = "PROP";
	Colour = 0xDCE2E6_rgb;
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

	// Heavier than air (~1.83 kg/m3): pools low, unlike CH4.
	Weight = 2;

	HeatConduct = 1;
	Description = "Propane. LPG fuel gas, heavier than air; auto-ignites near 470 C, chlorinated by chlorine, absorbed by oil.";

	Properties = TYPE_GAS | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// No high-temperature transition: the auto-ignition
	// gate in update() must see the particle hot.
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
				// Auto-ignition: C3H8 + 5 O2 -> 3 CO2 + 4 H2O.
				if (rt==PT_O2 && parts[i].temp > 743.15f && sim->rng.chance(1, 20))
				{
					//@ PROP + O2 -> CO2 + WTRV (auto-ignition)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// C3H8 + Cl2 -> C3H7Cl + HCl.
				else if (rt==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ PROP + CHLO -> OIL + ACID (chloropropane + HCl)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// NO2 oxidises propane when hot (compressed).
				else if (rt==PT_NO2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ PROP + NO2 -> CO2 + ACID
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// Peroxide oxidises propane (compressed).
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ PROP + HPOX -> CO2 + WATR
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Physical absorption into oil (solubility).
				else if (rt==PT_OIL && sim->rng.chance(1, 200))
				{
					//@ PROP + OIL -> OIL (absorption)
					sim->part_change_type(i,x,y,PT_OIL);
					return 0;
				}
			}
		}
	}

	// v0.35 cross reaction: Propane burns in liquid oxygen (rocket propellant pair) to CO2 + steam.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LO2) continue;
			if (parts[i].temp > 650.0f && sim->rng.chance(1, 20))
			{
				//@ PROP + LO2 -> CO2 + WTRV
				sim->part_change_type(i,x,y,PT_CO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
				return 0;
			}
		}
	}
	return 0;
}
