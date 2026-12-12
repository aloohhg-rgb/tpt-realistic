#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CMON — carbon monoxide gas (CO).
//
// Real properties: carbon monoxide density ~1.14 kg/m3 at
// STP (almost exactly air density, relative density 0.97),
// boiling point -191.5 C (81.6 K), specific heat
// ~1.04 J/g/K, thermal conductivity ~0.025 W/m/K, flammable
// in air 12.5-74 % by volume, auto-ignition 609 C (882 K),
// and highly toxic — it binds haemoglobin ~240x more
// strongly than oxygen (CRC Handbook; NIST Chemistry
// WebBook). It is the gas of incomplete combustion and the
// working reductant of the blast furnace. It burns with a
// blue flame above auto-ignition:
//     2 CO + O2 -> 2 CO2
// (both particles become CO2; 1/20 above 882 K — reachable
// via HighTemperature = ITH, the CH4/ETOV pattern; below
// that the generic Flammable path ignites it from a flame).
// It reduces iron ore — the actual blast-furnace step, coke
// first making CO:
//     Fe2O3 + 3 CO -> 2 Fe + 3 CO2
// (the CMON particle becomes CO2 and the FERO particle
// becomes IRON; 1/50 above 700 K, gate on the CMON side so
// no melt transition hides it). With steam it undergoes the
// water-gas shift reaction, the industrial route to hydrogen
// (catalyst not modelled):
//     CO + H2O -> CO2 + H2
// (CMON becomes CO2 and WTRV becomes H2; 1/200 above 700 K).
// Hydrogen peroxide oxidises it to carbon dioxide:
//     CO + H2O2 -> CO2 + H2O
// (CMON becomes CO2 and HPOX becomes WATR; 1/50). The
// reaction with chlorine (phosgene) is deliberately NOT
// implemented. No loop risk: CO2, IRON, H2 and WATR never
// turn back into CMON (COAL burning incompletely in the
// engine gives SMKE/CO2, not CMON — a documented gap).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CMON()
{
	Identifier = "DEFAULT_PT_CMON";
	Name = "CMON";
	Colour = 0xC8D2DC_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.0f;
	Diffusion = 2.0f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// Carbon monoxide ~1.14 kg/m3 at STP — near air density.
	Weight = 1;

	HeatConduct = 1;
	Description = "Carbon monoxide. Toxic, flammable gas of incomplete combustion; burns to CO2, reduces iron ore, water-gas shift with steam makes hydrogen.";

	Properties = TYPE_GAS | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// No high-temperature transition: auto-ignition gate in
	// update() must see a particle above 882 K.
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
				// Combustion above auto-ignition (882 K):
				// 2 CO + O2 -> 2 CO2.
				if (rt==PT_O2 && parts[i].temp > 882.15f && sim->rng.chance(1, 20))
				{
					//@ CMON + O2 -> 2xCO2
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// Blast-furnace reduction:
				// Fe2O3 + 3 CO -> 2 Fe + 3 CO2, above 700 K.
				else if (rt==PT_FERO && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ CMON + FERO -> CO2 + IRON
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_IRON);
					return 0;
				}
				// Water-gas shift: CO + H2O -> CO2 + H2,
				// above 700 K (catalyst not modelled).
				else if (rt==PT_WTRV && parts[i].temp > 700.15f && sim->rng.chance(1, 200))
				{
					//@ CMON + WTRV -> CO2 + H2
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Peroxide oxidation: CO + H2O2 -> CO2 + H2O.
				else if (rt==PT_HPOX && sim->rng.chance(1, 50))
				{
					//@ CMON + HPOX -> CO2 + WATR
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Hot platinum catalytic converter oxidises carbon monoxide to carbon dioxide; platinum remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PTNM) continue;
			if (parts[i].temp > 450.0f && sim->rng.chance(1, 60))
			{
				//@ CMON + PTNM -> CO2 + PTNM
				sim->part_change_type(i,x,y,PT_CO2);
				return 0;
			}
		}
	}
	return 0;
}
