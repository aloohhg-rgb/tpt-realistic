#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// GYPS — plaster of Paris (calcium sulfate hemihydrate, CaSO4.1/2H2O).
//
// Real properties: plaster of Paris is made by heating gypsum
// (CaSO4.2H2O) to ~150 C, driving off water:
//     CaSO4.2H2O -> CaSO4.1/2H2O + 3/2 H2O
// Mixed with water it sets back to gypsum, hardening in minutes:
//     CaSO4.1/2H2O + 3/2 H2O -> CaSO4.2H2O
// (CRC Handbook; gypsum density ~2.32 g/cm3, set plaster ~2.3 g/cm3,
// thermal conductivity ~0.5 W/m/K). The set solid is hard and
// brittle, so the game proxies it as STNE (as cured CNCR does).
// In game, compressed 1:1: one GYPS + one WATR -> one STNE, the
// water being chemically incorporated into the set plaster.
// Dry GYPS is a powder; it does not set without water, and heating
// it further does not melt it (it dehydrates instead, which the
// game does not model separately).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GYPS()
{
	Identifier = "DEFAULT_PT_GYPS";
	Name = "GYPS";
	Colour = 0xE8E0D0_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.3f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 4;

	// Gypsum ~2320 kg/m3.
	Weight = 80;

	HeatConduct = 25;
	Description = "Plaster of Paris. Sets hard with water (gypsum); dry powder does nothing.";

	Properties = TYPE_PART;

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
	// Setting: CaSO4.1/2H2O + 3/2 H2O -> CaSO4.2H2O.
	// One GYPS + one neighbouring WATR -> one STNE (set plaster);
	// the water particle is consumed (incorporated into the solid).
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				// v0.23: Merseburg process, CaSO4 + 2 NH3 + CO2
				// + H2O -> (NH4)2SO4 + CaCO3 (CO2 compressed out).
				if (TYP(r)==PT_AMMO && sim->rng.chance(1, 500))
				{
					//@ GYPS + AMMO -> AMSU + CALC (Merseburg process)
					sim->part_change_type(i,x,y,PT_AMSU);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CALC);
					return 0;
				}
				else if (TYP(r)==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ GYPS + WATR -> STNE
					sim->kill_part(ID(r));
					sim->part_change_type(i,x,y,PT_STNE);
					return 0;
				}
			}
		}
	}
	return 0;
}
