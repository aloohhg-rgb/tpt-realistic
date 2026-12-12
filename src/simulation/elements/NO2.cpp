#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// NO2 — nitrogen dioxide gas (NO2).
//
// Real properties: brown gas, density ~1.88 kg/m3 at 25 C
// (heavier than air), boiling point 21.2 C (294.3 K),
// specific heat ~0.85 J/g/K, thermal conductivity
// ~0.015 W/m/K approx.; in equilibrium with colourless
// N2O4 below ~150 C (dimer not modelled), a strong
// oxidiser and a cause of acid rain (CRC Handbook; NIST
// Chemistry WebBook). With water it makes nitric acid:
//     3 NO2 + H2O -> 2 HNO3 + NO
// (NO2 becomes HNO3 and WATR becomes ACID as the NO/HNO3
// ensemble proxy, compressed 1:1; 1/20. The HNO3 -> NO2
// thermal decomposition closes a real cycle, but it needs
// heat input and consumes water, so it cannot run away).
// Bases scrub it (nitrite + nitrate):
//     2 NO2 + 2 NaOH -> NaNO2 + NaNO3 + H2O
// (NO2 becomes SALT, BASE becomes WATR; 1/20). It oxidises
// hydrogen sulfide to sulfur:
//     2 NO2 + 2 H2S -> 2 S + ... (compressed)
// (NO2 becomes WATR, H2S becomes SULF; 1/50). Strongly
// heated it decomposes:
//     2 NO2 -> 2 NO + O2
// (NO2 becomes O2 as the oxygen product proxy, NO not
// tracked; 1/200 above 900 K — reachable via ITH).
// Methanol oxidation by NO2 lives in MTOH.cpp. No loop
// risk beyond the documented HNO3 cycle above.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_NO2()
{
	Identifier = "DEFAULT_PT_NO2";
	Name = "NO2";
	Colour = 0xA85A20_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.1f;
	Diffusion = 1.5f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 3;

	HeatConduct = 1;
	Description = "Nitrogen dioxide. Brown toxic oxidising gas of acid rain; dissolves in water to nitric acid, scrubbed by bases.";

	Properties = TYPE_GAS | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// No high-temperature transition: hot gates in update()
	// must see the particle hot (CH4/CMON pattern).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition above 900 K (ITH, reachable).
	if (parts[i].temp > 900.15f && sim->rng.chance(1, 200))
	{
		//@ NO2 -> O2 (decomposition, NO not tracked)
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
				// 3 NO2 + H2O -> 2 HNO3 + NO, compressed 1:1.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 20))
				{
					//@ NO2 + WATR -> HNO3 + ACID
					sim->part_change_type(i,x,y,PT_HNO3);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// 2 NO2 + 2 NaOH -> NaNO2 + NaNO3 + H2O (scrubbing).
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ NO2 + BASE -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// NO2 oxidises H2S to elemental sulfur.
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ NO2 + H2S -> WATR + SULF
					sim->part_change_type(i,x,y,PT_WATR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
			}
		}
	}

	// v0.35 cross reaction: NO2 fumigation damages plant tissue; nitrate solution (BRIN proxy) + dead tissue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLNT) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ NO2 + PLNT -> BRIN + DYST
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
