#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// N2OX — nitrous oxide gas (N2O).
//
// Real properties: density ~1.83 kg/m3 at 25 C
// (heavier than air), boiling point -88.5 C, specific
// heat ~0.88 J/g/K, decomposes above ~600 C (873 K)
// (CRC Handbook; NIST Chemistry WebBook). Anaesthetic
// ("laughing gas"), whipped-cream propellant, rocket
// oxidiser and engine power booster: cold N2O is
// inert, hot N2O is an oxygen source. ITH so every
// hot gate is reachable; the nitrogen product is
// compressed to generic GAS where both parcels are
// tracked. Thermal decomposition:
//     2 N2O -> 2 N2 + O2
// (the parcel becomes O2, N2 compressed out; 1/50
// above 873 K). Hot fuels burn in it as in oxygen:
//     N2O + H2 -> N2 + H2O
// (N2OX becomes GAS, H2 becomes WTRV; 1/20 above
// 700 K)
//     CH4 + 4 N2O -> CO2 + 2 H2O + 4 N2 (compressed)
// (N2OX becomes WTRV, CH4 becomes CO2; 1/20 above
// 800 K)
//     CO + N2O -> CO2 + N2
// (N2OX becomes GAS, CMON becomes CO2; 1/20 above
// 800 K). Magnesium and phosphorus burn in hot N2O
// (the classic demonstration — a glowing splint
// relights, Mg keeps burning):
//     Mg + N2O -> MgO + N2
// (N2OX becomes GAS, MAGN becomes ASH; 1/20 above
// 600 K)
//     P4 + 10 N2O -> P4O10 + 10 N2 (compressed)
// (N2OX becomes GAS, PHOS becomes ASH; 1/20 above
// 600 K). Sulfur burns to SO2:
//     S + 3 N2O -> SO2 + 3 N2 (compressed)
// (N2OX becomes GAS, SULF becomes SO2; 1/50 above
// 700 K). Deliberate non-reaction: cold N2O with
// anything — it is kinetically inert at room
// temperature, which is why it is a safe propellant.
// No loop risk: O2, GAS, WTRV, CO2, ASH and SO2 never
// become N2OX.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_N2OX()
{
	Identifier = "DEFAULT_PT_N2OX";
	Name = "N2OX";
	Colour = 0xE4EAF2_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 2;

	HeatConduct = 1;
	Description = "Nitrous oxide. Laughing gas and rocket oxidiser; inert cold, decomposes hot to oxygen and burns fuels and magnesium.";

	Properties = TYPE_GAS | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition above 873 K:
	// 2 N2O -> 2 N2 + O2 (N2 compressed out, O2 kept).
	if (parts[i].temp > 873.15f && sim->rng.chance(1, 50))
	{
		//@ N2OX -> O2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_O2);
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
				// N2O + H2 -> N2 + H2O, hot.
				if (rt==PT_H2 && parts[i].temp > 700.15f && sim->rng.chance(1, 20))
				{
					//@ N2OX + H2 -> GAS + WTRV
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// Methane burns in hot N2O.
				else if (rt==PT_CH4 && parts[i].temp > 800.15f && sim->rng.chance(1, 20))
				{
					//@ N2OX + CH4 -> WTRV + CO2
					sim->part_change_type(i,x,y,PT_WTRV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// CO + N2O -> CO2 + N2, hot.
				else if (rt==PT_CMON && parts[i].temp > 800.15f && sim->rng.chance(1, 20))
				{
					//@ N2OX + CMON -> GAS + CO2
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// Magnesium burns in hot N2O.
				else if (rt==PT_MAGN && parts[i].temp > 600.15f && sim->rng.chance(1, 20))
				{
					//@ N2OX + MAGN -> GAS + ASH (MgO)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Phosphorus burns in hot N2O.
				else if (rt==PT_PHOS && parts[i].temp > 600.15f && sim->rng.chance(1, 20))
				{
					//@ N2OX + PHOS -> GAS + ASH
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Sulfur burns in hot N2O to SO2.
				else if (rt==PT_SULF && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ N2OX + SULF -> GAS + SO2
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
