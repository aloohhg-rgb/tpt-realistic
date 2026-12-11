#include "simulation/ElementCommon.h"
#include "simulation/RealisticLiquids.h" // Area 1: real density/viscosity table + cohesion heuristic
#include "simulation/RealisticChemistry.h"

// BRIN — brine, concentrated salt (NaCl) water.
//
// Real properties: saturated NaCl brine at 20 C is ~26 % salt by
// mass, density ~1200 kg/m3 (vs 1025 for seawater, 998 for fresh
// water), viscosity ~1.9 mPa*s (about twice fresh water). Its
// freezing point is depressed to the eutectic, -21.1 C (252 K), and
// it boils at ~108.7 C (382 K) (CRC Handbook; UNESCO seawater
// tables). Salt water is far more corrosive to iron than fresh
// water: chloride breaks down the protective oxide film, which is
// why IRON in BRIN rusts to RUST much faster than in WATR.
// Diluting brine with fresh water gives ordinary salt water
// (SLTW), and boiling brine dry leaves solid salt behind.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BRIN()
{
	Identifier = "DEFAULT_PT_BRIN";
	Name = "BRIN";
	Colour = 0x3050C8_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	// Saturated brine ~1.9 mPa*s, ~2x fresh water: slightly stronger
	// damping than SLTW (0.94).
	Loss = 0.93f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	// Saturated brine ~1200 kg/m3: denser than seawater (35).
	Weight = 40;

	DefaultProperties.temp = R_TEMP - 2.0f + 273.15f;
	HeatConduct = 60;
	// Volumetric heat capacity ~3.3 MJ/m3/K real (below water's 4.19).
	HeatCapacity = 1.8f;
	Description = "Brine. Concentrated salt water; rusts iron fast, dilutes to salt water, leaves salt when boiled dry.";

	Properties = TYPE_LIQUID | PROP_CONDUCTS | PROP_LIFE_DEC | PROP_NEUTPASS | PROP_PHOTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	// Eutectic freezing point -21.1 C (252 K); frozen brine leaves
	// ice (salt precipitation is not modelled).
	LowTemperature = 252.15f;
	LowTemperatureTransition = PT_ICEI; //@ BRIN -> ICE(BRIN)
	// Boils at ~108.7 C (382 K).
	HighTemperature = 382.0f;
	HighTemperatureTransition = ST;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Surface-tension-like cohesion, as in WATR (strength 1.0;
	// brine surface tension is close to water's).
	RealisticLiquids::ApplyLiquidCohesion(parts, i, x, y, PT_BRIN, pmap, 1.0f);

	// Boiling brine dry leaves solid salt: above ~100 C a BRIN
	// particle slowly becomes SALT (the water is lost as steam;
	// the steam itself is not spawned, matching the SLTW/ST
	// simplification of salt water boiling).
	if (parts[i].temp > 373.15f && sim->rng.chance(1, 500))
	{
		//@ BRIN -> SALT (evaporated dry)
		sim->part_change_type(i,x,y,PT_SALT);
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
				if (TYP(r)==PT_WATR && sim->rng.chance(1, 100))
				{
					// Dilution: concentrated brine + fresh water ->
					// ordinary salt water (SLTW), 1:1 per particle.
					//@ BRIN + WATR -> 2xSLTW
					sim->part_change_type(i,x,y,PT_SLTW);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SLTW);
					return 0;
				}
				else if (TYP(r)==PT_FIRE && parts[ID(r)].ctype!=PT_WATR)
				{
					sim->kill_part(ID(r));
					if (sim->rng.chance(1, 30))
					{
						sim->kill_part(i);
						return 1;
					}
				}
			}
		}
	}
	return 0;
}
