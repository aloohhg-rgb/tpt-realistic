#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// SO3 — sulfur trioxide gas (the Contact-process intermediate).
//
// Real properties: molar mass 80.06, gas density ~3.6 kg/m3
// at STP (heavier than SO2, pools low), melting point
// 16.9 C, boiling point 44.8 C, specific heat ~0.50 J/g/K
// approx. (CRC Handbook; NIST Chemistry WebBook). The
// acid anhydride of sulfuric acid; in industry it is
// absorbed into concentrated acid (oleum) because direct
// hydration makes a corrosive mist. ITH (the PRPE
// pattern) so the decomposition gate is reachable:
//     SO3 + H2O -> H2SO4   (violently exothermic; SO3
//     becomes HSO4, the water parcel is the solvent and
//     is unchanged, +40 K capped at 360 K; 1/5)
//     SO3 + 2 NaOH -> Na2SO4 + H2O (SALT + WATR; 1/10)
//     SO3 + CaCO3 -> CaSO4 + CO2  (GYPS + CO2; 1/20 —
//     flue-gas desulfurisation chemistry)
//     SO3 + CaO -> CaSO4          (both become GYPS,
//     anhydrite compressed to the gypsum parcel; 1/20)
//     SO3 + 2 NH3 + H2O -> (NH4)2SO4 (SALT + WATR,
//     fertiliser; 1/10)
//     SO3 chars glucose like concentrated H2SO4
//     (SOOT + WATR, +30 K capped; 1/50).
// Above ~1100 K it decomposes back to SO2 + O2 (the
// equilibrium that forces the Contact process to run at
// ~450 C over a catalyst — see SO2.cpp, where PTNM
// catalysis and ozonolysis now produce SO3, closing the
// sulfur cycle: SULF/PYRT/GALN/FESU -> SO2 -> SO3 ->
// HSO4). DefaultPH(SO3) = 0.0 is recorded in
// RealisticChemistry.h; there is no MixPH call site
// because SO3 hydrates to HSO4 first. No free loop:
// decomposition needs >1100 K, hydration consumes the
// SO3 parcel.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SO3()
{
	Identifier = "DEFAULT_PT_SO3";
	Name = "SO3";
	Colour = 0xE8E0C8_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.15f;
	Diffusion = 1.5f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// SO3 ~3.6 kg/m3 at STP: heavier than SO2, pools low.
	Weight = 4;

	HeatConduct = 1;
	Description = "Sulfur trioxide. Contact-process gas; hydrates violently to sulfuric acid, chars sugar, decomposes when very hot.";

	Properties = TYPE_GAS | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the >1100 K decomposition gate in update()
	// is reachable (the PRPE pattern).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition: 2 SO3 -> 2 SO2 + O2 above
	// ~1100 K (equilibrium shifts back; Contact process
	// runs cooler for this reason). O2 spawns in a free
	// neighbour cell when one exists (KCLO pattern).
	if (parts[i].temp > 1100.15f && sim->rng.chance(1, 100))
	{
		//@ SO3 -> SO2 + O2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_SO2);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_O2);
				break;
			}
		}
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
				// SO3 + WATR -> HSO4 + WATR (hydration, exothermic)
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 5))
				{
					//@ SO3 + WATR -> HSO4 + WATR (hydration, exothermic)
					sim->part_change_type(i,x,y,PT_HSO4);
					parts[i].temp = std::min(parts[i].temp + 40.0f, 360.0f);
					return 0;
				}
				// SO3 + BASE -> SALT + WATR (sulfate)
				else if (rt==PT_BASE && sim->rng.chance(1, 10))
				{
					//@ SO3 + BASE -> SALT + WATR (sulfate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SO3 + CALC -> GYPS + CO2 (desulfurisation)
				else if (rt==PT_CALC && sim->rng.chance(1, 20))
				{
					//@ SO3 + CALC -> GYPS + CO2 (desulfurisation)
					sim->part_change_type(i,x,y,PT_GYPS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// SO3 + CAO -> 2xGYPS (calcium sulfate)
				else if (rt==PT_CAO && sim->rng.chance(1, 20))
				{
					//@ SO3 + CAO -> 2xGYPS (calcium sulfate)
					sim->part_change_type(i,x,y,PT_GYPS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GYPS);
					return 0;
				}
				// SO3 + AMMO -> SALT + WATR (ammonium sulfate)
				else if (rt==PT_AMMO && sim->rng.chance(1, 10))
				{
					//@ SO3 + AMMO -> SALT + WATR (ammonium sulfate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SO3 + GLUC -> SOOT + WATR (dehydration charring)
				else if (rt==PT_GLUC && sim->rng.chance(1, 50))
				{
					//@ SO3 + GLUC -> SOOT + WATR (dehydration charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					parts[i].temp = std::min(parts[i].temp + 30.0f, 400.0f);
					return 0;
				}
			}
		}
	}
	return 0;
}
