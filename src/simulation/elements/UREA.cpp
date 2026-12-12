#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// UREA — urea, carbamide ((NH2)2CO).
//
// Real properties: urea density ~1.32 g/cm3, melting /
// decomposition point ~133 C (406 K — it decomposes as it
// melts, so there is no engine melt transition; HighTemperature
// is ITH and the decomposition is handled in update() below,
// the CALC pattern), specific heat ~1.55 J/g/K, thermal
// conductivity ~0.25 W/m/K (CRC Handbook; NIST Chemistry
// WebBook). Urea is the world's most-used nitrogen fertiliser,
// the main nitrogen carrier in urine, and the first organic
// compound synthesised from inorganic starting materials
// (Wohler, 1828). In water it hydrolyses, very slowly without
// the urease enzyme (the uncatalysed half-life at 25 C is
// measured in years) and faster when hot:
//     (NH2)2CO + H2O -> 2 NH3 + CO2
// (the UREA particle becomes AMMO and the WATR particle becomes
// CO2; the in-game rate is enormously accelerated — 1/500 at
// room temperature, 1/100 above 350 K — so the test scene shows
// it at all, and the acceleration is stated here rather than
// hidden). Heated past ~400 K it decomposes, releasing ammonia
// (the first step is to biuret plus NH3; the biuret / cyanuric
// acid residue is not tracked, the KNO3 decomposition pattern):
//     (NH2)2CO -> NH3 + residue
// (the UREA particle becomes AMMO, 1/100 above 400.15 K).
// Urea is also very soluble in water (~1080 g/L at 20 C), so it
// dissolves: the UREA particle becomes WATR (urea in solution;
// no urea-solution element exists, and the solution is not salty,
// so WATR — not SLTW — is the honest proxy), 1/1000. No loop
// risk: AMMO and CO2 never turn back into UREA, and WATR never
// regenerates it.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_UREA()
{
	Identifier = "DEFAULT_PT_UREA";
	Name = "UREA";
	Colour = 0xF2F2EA_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// Urea ~1320 kg/m3.
	Weight = 18;

	HeatConduct = 1;
	Description = "Urea fertiliser. Hydrolyses slowly in water to ammonia and CO2 (faster when hot), decomposes above ~400 K releasing ammonia, very soluble in water.";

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
	// Thermal decomposition: urea -> NH3 + residue. The UREA
	// particle becomes AMMO (the biuret / cyanuric acid residue
	// is not tracked); slow (1/100) above 400.15 K, just below
	// the ~406 K decomposition point — the solid decomposes as
	// it would melt, so there is no melt transition to gate on.
	if (parts[i].temp > 400.15f && sim->rng.chance(1, 100))
	{
		//@ UREA -> AMMO (thermal decomposition)
		sim->part_change_type(i,x,y,PT_AMMO);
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
				// Hydrolysis: (NH2)2CO + H2O -> 2 NH3 + CO2.
				// The UREA particle becomes AMMO and the WATR
				// particle becomes CO2; 1:1 per particle, the
				// real 1:2 ammonia stoichiometry is compressed.
				// Rate 1/500 at room temperature, 1/100 above
				// 350 K — still enormously faster than the real
				// uncatalysed reaction (half-life of years),
				// compressed so the scene shows it.
				// v0.23: soil urease in humus hydrolyses urea
				// far faster than plain water (days, not years).
				if (rt==PT_HUMS && sim->rng.chance(1, 50))
				{
					//@ UREA + HUMS -> AMMO + CO2 (soil urease hydrolysis)
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				else if (rt==PT_WATR)
				{
					int rate = parts[i].temp > 350.15f ? 100 : 500;
					if (sim->rng.chance(1, rate))
					{
						//@ UREA + WATR -> AMMO + CO2 (hydrolysis)
						sim->part_change_type(i,x,y,PT_AMMO);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
						return 0;
					}
					// Urea is very soluble: it dissolves into
					// the water instead. The UREA particle
					// becomes WATR (urea in solution); the
					// water particle is unchanged. Much slower
					// than the hydrolysis branch above so the
					// hydrolysis stays visible in the scene.
					else if (sim->rng.chance(1, 1000))
					{
						//@ UREA + WATR -> WATR (dissolved urea)
						sim->part_change_type(i,x,y,PT_WATR);
						return 0;
					}
				}
			}
		}
	}
	// v0.34 cross reaction: Urea runway de-icer melts ice to brine.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ICEI) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ UREA + ICEI -> BRIN + WATR
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Urea de-icer melts snow, hydrolysing toward ammonia base.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SNOW) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ UREA + SNOW -> BASE + DSTW
				sim->part_change_type(i,x,y,PT_BASE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DSTW);
				return 0;
			}
		}
	}
	return 0;
}
