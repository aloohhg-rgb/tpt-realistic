#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MTOH — methanol liquid (CH3OH).
//
// Real properties: density ~0.792 g/cm3, melting point
// -97.6 C (175.6 K), boiling point 64.7 C (337.85 K),
// specific heat ~2.53 J/g/K, thermal conductivity
// ~0.20 W/m/K, flash point 11 C, auto-ignition 464 C
// (737 K), toxic (blindness) (CRC Handbook; NIST
// Chemistry WebBook). It boils to generic PT_GAS (the
// ACET precedent): no dedicated vapour element, so — as
// with ACET/GLYC — there is deliberately NO auto-ignition
// branch here, because a liquid MTOH particle is converted
// to vapour at 337.85 K before update() could ever see it
// at 737 K (v0.7 dead-gate rule); the generic Flammable
// path still ignites it from a flame. Fully miscible with
// water (dilutes away to WATR, the ETOH pattern; 1/200).
// Sodium reacts, releasing hydrogen:
//     2 CH3OH + 2 Na -> 2 CH3ONa + H2
// (MTOH becomes SALT as a sodium methoxide proxy, SODM
// becomes H2; 1/20). Quicklime reacts similarly:
//     CaO + 2 CH3OH -> Ca(OCH3)2 + H2O
// (MTOH becomes SALT, CAO becomes WATR; 1/100). Peroxide
// oxidises it fully:
//     CH3OH + 3 H2O2 -> CO2 + 5 H2O
// (MTOH becomes CO2, HPOX becomes WATR; 1/100). Nitrogen
// dioxide, a strong oxidiser, ignites/oxidises it:
//     CH3OH + NO2 -> CO2 + ... (compressed)
// (MTOH becomes CO2, NO2 becomes ACID as the nitrous
// product proxy; 1/50). No loop risk: WATR, SALT, H2,
// CO2 and ACID never turn back into MTOH.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MTOH()
{
	Identifier = "DEFAULT_PT_MTOH";
	Name = "MTOH";
	Colour = 0xDFF2E8_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 70;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	Weight = 22;

	HeatConduct = 1;
	Description = "Methanol. Toxic flammable wood alcohol; miscible with water, reacts with sodium releasing hydrogen, oxidised by peroxide and NO2.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 337.85f;
	HighTemperatureTransition = PT_GAS; //@ MTOH -> GAS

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
				// Miscible: dilutes away into water (ETOH pattern).
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 200))
				{
					//@ MTOH + WATR -> 2xWATR (dilution)
					sim->part_change_type(i,x,y,PT_WATR);
					return 0;
				}
				// 2 CH3OH + 2 Na -> 2 CH3ONa + H2.
				else if (rt==PT_SODM && sim->rng.chance(1, 20))
				{
					//@ MTOH + SODM -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// CaO + 2 CH3OH -> Ca(OCH3)2 + H2O.
				else if (rt==PT_CAO && sim->rng.chance(1, 100))
				{
					//@ MTOH + CAO -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CH3OH + 3 H2O2 -> CO2 + 5 H2O.
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ MTOH + HPOX -> CO2 + WATR
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// NO2 oxidises methanol (compressed).
				else if (rt==PT_NO2 && sim->rng.chance(1, 50))
				{
					//@ MTOH + NO2 -> CO2 + ACID
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
			}
		}
	}

	return 0;
}
