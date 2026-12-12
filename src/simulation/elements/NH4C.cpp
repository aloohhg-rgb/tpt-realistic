#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// NH4C — ammonium chloride, sal ammoniac (NH4Cl).
//
// Real properties: ammonium chloride density ~1.53 g/cm3,
// specific heat ~1.57 J/g/K, thermal conductivity low
// (~0.5 W/m/K approx.); it does not melt at 1 atm but
// dissociates/sublimes at 338 C (611 K) (CRC Handbook; NIST
// Chemistry WebBook), so there is no melt transition
// (HighTemperature = ITH, the UREA/CALC pattern). It is a
// fertiliser and the classic laboratory ammonia source: with
// a base it releases ammonia gas:
//     NH4Cl + NaOH -> NH3 + NaCl + H2O
// (the NH4C particle becomes AMMO and the BASE particle
// becomes SALT as a NaCl proxy; 1/20). With potassium
// hydroxide the same displacement gives potassium chloride:
//     NH4Cl + KOH -> NH3 + KCl + H2O
// (NH4C becomes AMMO, KOH becomes SALT as a KCl proxy;
// 1/20). With quicklime — the traditional preparation,
// heating sal ammoniac with lime:
//     2 NH4Cl + CaO -> CaCl2 + 2 NH3 + H2O
// (NH4C becomes AMMO and CAO becomes CACL, the real product
// element; 1/50). Heated alone past ~611 K it dissociates:
//     NH4Cl -> NH3 + HCl
// (one particle cannot become two gases, so the NH4C
// particle becomes AMMO or ACID with equal probability —
// the ensemble is 1:1 NH3:HCl as in reality; 1/100 above
// 600 K, reachable because ITH means update() sees the hot
// particle). It is soluble in water (~372 g/L at 20 C),
// dissolving endothermically (the cooling is not modelled):
//     NH4Cl(s) -> NH4Cl(aq)
// (both particles become SLTW, the KNO3 convention; 1/100).
// No loop risk: AMMO, SALT, CACL, ACID and SLTW never turn
// back into NH4C (AMMO + ACID neutralisation gives SALT,
// not NH4C — a documented compression).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_NH4C()
{
	Identifier = "DEFAULT_PT_NH4C";
	Name = "NH4C";
	Colour = 0xECEAE4_rgb;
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

	// Ammonium chloride ~1530 kg/m3.
	Weight = 21;

	HeatConduct = 1;
	Description = "Ammonium chloride (sal ammoniac). Releases ammonia with bases and quicklime, dissociates to NH3 and HCl when heated, soluble in water.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Dissociates/sublimes at 611 K instead of melting; the
	// decomposition gate in update() needs ITH to be reachable.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal dissociation: NH4Cl -> NH3 + HCl. The particle
	// becomes AMMO or ACID with equal probability (ensemble
	// 1:1, as in reality). Gate 600 K, just below the real
	// 611 K dissociation; reachable via ITH.
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 100))
	{
		//@ NH4C -> AMMO or ACID (dissociation)
		sim->part_change_type(i,x,y,sim->rng.chance(1, 2) ? PT_AMMO : PT_ACID);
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
				// NH4Cl + NaOH -> NH3 + NaCl + H2O.
				if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ NH4C + BASE -> AMMO + SALT (NaCl)
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// NH4Cl + KOH -> NH3 + KCl + H2O.
				else if (rt==PT_KOH && sim->rng.chance(1, 20))
				{
					//@ NH4C + KOH -> AMMO + SALT (KCl)
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 NH4Cl + CaO -> CaCl2 + 2 NH3 + H2O.
				else if (rt==PT_CAO && sim->rng.chance(1, 50))
				{
					//@ NH4C + CAO -> AMMO + CACL
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CACL);
					return 0;
				}
				// Dissolves in water to SLTW (salt-water
				// proxy); endothermic cooling not modelled.
				else if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ NH4C + WATR -> 2xSLTW
					sim->part_change_type(i,x,y,PT_SLTW);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SLTW);
					return 0;
				}
			}
		}
	}
	return 0;
}
