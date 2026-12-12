#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PRPE — propene gas (C3H6, propylene).
//
// Real properties: density ~1.74 kg/m3 at 25 C (heavier
// than air, pools at floor level), boiling point
// -47.6 C (226 K), specific heat ~1.52 J/g/K approx.,
// thermal conductivity ~0.018 W/m/K, auto-ignition
// ~455 C (728 K) (CRC Handbook; NIST Chemistry
// WebBook). The second-largest petrochemical feedstock
// (polypropylene, propylene oxide, isopropanol). ITH
// (the PROP pattern) so the auto-ignition gate is
// reachable in update():
//     2 C3H6 + 9 O2 -> 6 CO2 + 6 H2O (compressed 1:1)
// (PRPE becomes CO2, O2 becomes WTRV; 1/20 above
// 728 K; below that the generic Flammable path ignites
// it from a flame). The C=C double bond is what
// separates it from PROP — addition reactions PROP
// cannot do, and the rates show it:
//     C3H6 + Br2 -> C3H6Br2  (both become OIL; 1/20 —
//     decolourises bromine water, the alkene test)
//     C3H6 + Cl2 -> chloropropane + HCl (compressed;
//     PRPE becomes OIL, CHLO becomes ACID; 1/50, faster
//     than PROP chlorination at 1/100)
//     C3H6 + H2O2 -> propylene oxide + H2O (PRPE
//     becomes OIL, HPOX becomes WATR; 1/100)
//     C3H6 + O3 -> ozonolysis products (compressed to
//     CO2 + WATR; 1/20, fast as alkenes are with ozone)
//     C3H6 + H2O --acid--> isopropanol (the acid is the
//     catalyst, compressed into the ACID parcel: PRPE
//     becomes OIL as the alcohol proxy, ACID becomes
//     WATR; 1/100).
// Strong oxidiser gas burns it hot: PRPE + NO2 -> CO2 +
// ACID above 600 K (1/50, the PROP pattern). No loop
// risk: CO2, WTRV, OIL, ACID and WATR never become PRPE.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PRPE()
{
	Identifier = "DEFAULT_PT_PRPE";
	Name = "PRPE";
	Colour = 0xD4E4D0_rgb;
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

	// Heavier than air (~1.74 kg/m3): pools low, like PROP.
	Weight = 2;

	HeatConduct = 1;
	Description = "Propene. Alkene feedstock gas, heavier than air; decolourises bromine, auto-ignites near 455 C.";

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
				// Auto-ignition: 2 C3H6 + 9 O2 -> 6 CO2 + 6 H2O.
				if (rt==PT_O2 && parts[i].temp > 728.15f && sim->rng.chance(1, 20))
				{
					//@ PRPE + O2 -> CO2 + WTRV (auto-ignition)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// Bromine addition: decolourises bromine.
				else if (rt==PT_BROM && sim->rng.chance(1, 20))
				{
					//@ PRPE + BROM -> 2xOIL (dibromopropane)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// Chlorination, faster than PROP (double bond).
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ PRPE + CHLO -> OIL + ACID
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// Epoxidation: propylene oxide.
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ PRPE + HPOX -> OIL + WATR (propylene oxide)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Ozonolysis, fast for an alkene.
				else if (rt==PT_OZON && sim->rng.chance(1, 20))
				{
					//@ PRPE + OZON -> CO2 + WATR
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Acid-catalysed hydration to isopropanol.
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ PRPE + ACID -> OIL + WATR (isopropanol)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// NO2 oxidises it hot (PROP pattern).
				else if (rt==PT_NO2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ PRPE + NO2 -> CO2 + ACID
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// PRPE + TITN -> PPRO + TITN (Ziegler-Natta polymerisation, catalyst kept)
				else if (rt==PT_TITN && sim->rng.chance(1, 100))
				{
					//@ PRPE + TITN -> PPRO + TITN (Ziegler-Natta polymerisation, catalyst kept)
					sim->part_change_type(i,x,y,PT_PPRO);
					return 0;
				}
			}
		}
	}
	return 0;
}
