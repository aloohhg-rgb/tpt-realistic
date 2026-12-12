#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CALH — slaked lime powder (Ca(OH)2).
//
// Real properties: density ~2.21 g/cm3, decomposes at
// ~512 C (785 K) to CaO + H2O, specific heat
// ~1.18 J/g/K, solubility only ~1.7 g/L at 20 C — a
// saturated solution (limewater) has pH ~12.4 (CRC
// Handbook; NIST Chemistry WebBook). Mortar, soil
// treatment and the limewater CO2 test. Above 785 K
// the engine converts it to CAO (the water is lost as
// untracked steam), so every branch below is under
// that transition and reachable. It dissolves only
// sparingly (v0.11 pH deepening — the first base-side
// parcel weaker than BASE pH 13: the dissolved parcel
// becomes BASE with stored pH 12.4, so MixPH against
// acids is asymmetric in the base's disfavour):
//     Ca(OH)2(s) -> Ca2+ + 2 OH- (saturated, pH 12.4)
// (CALH becomes BASE with tmp2 = StorePH(12.4), the
// water parcel is unchanged; 1/100, slow because
// sparingly soluble). Acids neutralise it:
//     Ca(OH)2 + 2 HCl -> CaCl2 + 2 H2O
// (CALH becomes SALT, ACID becomes WATR; 1/20)
//     Ca(OH)2 + H2SO4 -> CaSO4 + 2 H2O
// (CALH becomes GYPS, HSO4 becomes WATR; 1/20). The
// limewater test / mortar carbonation:
//     Ca(OH)2 + CO2 -> CaCO3 + H2O
// (CALH becomes CALC, CO2 becomes WATR; 1/20). With
// ammonium chloride it releases ammonia (laboratory
// preparation):
//     Ca(OH)2 + 2 NH4Cl -> CaCl2 + 2 NH3 + 2 H2O
// (CALH becomes CACL, NH4C becomes AMMO; 1/20). With
// copper sulfate it makes Bordeaux mixture fungicide
// (copper hydroxide proxy):
//     Ca(OH)2 + CuSO4 -> Cu(OH)2 + CaSO4
// (CALH becomes GYPS, CUSO becomes CUOX as a copper
// hydroxide/oxide proxy; 1/50). No loop risk: BASE,
// SALT, WATR, GYPS, CALC, CACL, AMMO and CUOX never
// become CALH (CAO slaking to CALH is not modelled).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CALH()
{
	Identifier = "DEFAULT_PT_CALH";
	Name = "CALH";
	Colour = 0xEFF0E6_rgb;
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

	Weight = 22;

	HeatConduct = 1;
	Description = "Slaked lime, calcium hydroxide. Sparingly soluble base (limewater pH 12.4); carbonates in CO2, releases ammonia from ammonium salts.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 785.15f;
	HighTemperatureTransition = PT_CAO; //@ CALH -> CAO (decomposition)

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
				// Sparingly soluble: dissolves to limewater, pH 12.4.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ CALH + WATR -> BASE pH 12.4 (limewater)
					sim->part_change_type(i,x,y,PT_BASE);
					parts[i].tmp2 = RealisticChemistry::StorePH(12.4f);
					return 0;
				}
				// Ca(OH)2 + 2 HCl -> CaCl2 + 2 H2O.
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ CALH + ACID -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Ca(OH)2 + H2SO4 -> CaSO4 + 2 H2O.
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ CALH + HSO4 -> GYPS + WATR
					sim->part_change_type(i,x,y,PT_GYPS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Limewater test: Ca(OH)2 + CO2 -> CaCO3 + H2O.
				else if (rt==PT_CO2 && sim->rng.chance(1, 20))
				{
					//@ CALH + CO2 -> CALC + WATR
					sim->part_change_type(i,x,y,PT_CALC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Ca(OH)2 + 2 NH4Cl -> CaCl2 + 2 NH3 + 2 H2O.
				else if (rt==PT_NH4C && sim->rng.chance(1, 20))
				{
					//@ CALH + NH4C -> CACL + AMMO
					sim->part_change_type(i,x,y,PT_CACL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
				// Bordeaux mixture: Ca(OH)2 + CuSO4 -> Cu(OH)2 + CaSO4.
				else if (rt==PT_CUSO && sim->rng.chance(1, 50))
				{
					//@ CALH + CUSO -> GYPS + CUOX
					sim->part_change_type(i,x,y,PT_GYPS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CUOX);
					return 0;
				}
			}
		}
	}

	// v0.35 cross reaction: Lime scrubbing of acid gas (flue-gas desulfurisation) gives gypsum + water.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CAUS) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ CALH + CAUS -> GYPS + WATR
				sim->part_change_type(i,x,y,PT_GYPS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Lime stabilisation of clay soil gives cementitious material (CNCR proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CLST) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ CALH + CLST -> CNCR + CNCR
				sim->part_change_type(i,x,y,PT_CNCR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CNCR);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Slaked lime in carbonated water precipitates calcite (limewater test).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CBNW) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ CALH + CBNW -> CALC + WATR
				sim->part_change_type(i,x,y,PT_CALC);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	return 0;
}
