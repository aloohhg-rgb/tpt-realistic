#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

static int update(UPDATE_FUNC_ARGS);

void Element::Element_IRON()
{
	Identifier = "DEFAULT_PT_IRON";
	Name = "IRON";
	Colour = 0x707070_rgb;
	MenuVisible = 1;
	MenuSection = SC_SOLIDS;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.90f;
	Loss = 0.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 1;
	Hardness = 49;

	Weight = 100;

	HeatConduct = 251;
	Description = "Rusts with salt, can be used for electrolysis of WATR.";

	Properties = TYPE_SOLID|PROP_CONDUCTS|PROP_LIFE_DEC|PROP_HOT_GLOW;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// REALISM v0.4: real melting point 1538 C = 1811 K (was the
	// upstream 1687 K / 1414 C). LAVA(IRON) resolidification in
	// Simulation::TransitionPhase reads this same value, so molten
	// iron now also freezes back to IRON below 1811 K — consistent
	// automatically. Consequence: lava at its ~1795 K spawn
	// temperature can no longer melt iron (real lava at 973-1473 K
	// cannot melt iron either — this is the physically correct
	// outcome). MIRON still solidifies at 1687 K (MIRON.cpp, outside
	// this worker's scope), so there is now a 124 K hysteresis band
	// (melt 1811 K / solidify 1687 K, i.e. undercooling) and no
	// oscillation — solidify < melt. A follow-up owning MIRON.cpp
	// should raise its LowTemperature to 1811 K; see
	// REALISM-heat-air.md §10 and RealisticThermal::TransitionTempK,
	// whose MIRON->IRON clamp target is the 1687 K game solidify
	// point for exactly this reason.
	HighTemperature = 1811.0f;
	HighTemperatureTransition = PT_LAVA; //@ IRON -> LAVA(IRON)

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].life)
		return 0;
	auto tryBreak = [&]() {
		for (auto rx = -1; rx <= 1; rx++)
		{
			for (auto ry = -1; ry <= 1; ry++)
			{
				if (rx || ry)
				{
					auto r = pmap[y+ry][x+rx];
					switch (TYP(r))
					{
					case PT_SALT:
						//@ IRON + SALT -> BMTL + SALT
						if (sim->rng.chance(1, 47))
							return true;
						break;
					case PT_SLTW:
						//@ IRON + SLTW -> BMTL + SLTW
						if (sim->rng.chance(1, 67))
							return true;
						break;
					case PT_WATR:
						//@ IRON + WATR -> BMTL + WATR
						if (sim->rng.chance(1, 1200))
							return true;
						break;
					case PT_O2:
						//@ IRON + O2 -> BMTL + O2
						if (sim->rng.chance(1, 250))
							return true;
						break;
					case PT_LO2:
						//@ IRON + LO2 -> BMTL + LO2
						return true;
					default:
						break;
					}
				}
			}
		}
		return false;
	};
	if (tryBreak())
	{
		sim->part_change_type(i,x,y,PT_BMTL);
		parts[i].tmp = sim->rng.between(20, 29);
		return 0;
	}
	// RealisticChemistry.h, reaction 7 (v0.4): chloride-rich brine
	// corrodes iron straight to rust (4 Fe + 3 O2 + 6 H2O ->
	// 4 Fe(OH)3), much faster than fresh water, which only breaks
	// iron down to BMTL (the tryBreak path above). Rusting needs an
	// oxidant as well as the chloride: the brine is the electrolyte,
	// not a reagent, so a neighbouring O2 or water particle is
	// required and is consumed — it becomes rust as well, since its
	// oxygen/hydrogen ends up in the rust scale (1 IRON + 1 oxidant
	// -> 2 RUST, particle-conserving). With no oxidant neighbour
	// the brine alone does not rust iron.
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (r && TYP(r)==PT_BRIN)
				{
					int oxX = 0, oxY = 0;
					int oxidant = RealisticChemistry::FindOxidantNeighbour(pmap, x, y, oxX, oxY);
					if (oxidant >= 0 && sim->rng.chance(1, 100))
					{
						//@ IRON + BRIN + O2/H2O -> RUST + BRIN + RUST
						sim->part_change_type(oxidant, oxX, oxY, PT_RUST);
						sim->part_change_type(i,x,y,PT_RUST);
						return 0;
					}
				}
			}
		}
	}
	// Alloying (v0.16): carburising IRON + CMON ->
	// STEL + CO2 above 900 K (Boudouard 2CO -> C + CO2,
	// carbon dissolves in hot iron; COAL pack
	// carburising accepted too, residue ASH; IRON solid to
	// 1811 K), and IRON + NICK -> 2xINVR above 1400 K
	// (both solid). Separate scan after the brine loop
	// so existing rust/break behaviour is untouched.
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				if ((TYP(r)==PT_CMON || TYP(r)==PT_COAL) && parts[i].temp > 900.15f && sim->rng.chance(1, 20))
				{
					//@ IRON + CMON/COAL -> STEL + CO2/ASH (carburising)
					auto byproduct = (TYP(r)==PT_CMON) ? PT_CO2 : PT_ASH;
					sim->part_change_type(i,x,y,PT_STEL);
					sim->part_change_type(ID(r),x+rx,y+ry,byproduct);
					return 0;
				}
				else if (TYP(r)==PT_NICK && parts[i].temp > 1400.15f && sim->rng.chance(1, 50))
				{
					//@ IRON + NICK -> 2xINVR (invar alloying)
					sim->part_change_type(i,x,y,PT_INVR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_INVR);
					return 0;
				}
			}
		}
	}
	return 0;
}
