#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ALOX — alumina powder (Al2O3, corundum).
//
// Real properties: density ~3.95 g/cm3, melting point
// 2072 C (2345 K), specific heat ~0.88 J/g/K, thermal
// conductivity ~30 W/m/K for polycrystalline alumina
// (CRC Handbook; NIST Chemistry WebBook). Refractory,
// abrasive, and the feedstock of aluminium smelting; the
// product of every thermite reaction in this fork was
// ASH until now. ITH (the FERO/CUOX pattern) so the hot
// gates are reachable. It is amphoteric — attacked by
// both acid and alkali, slowly when calcined:
//     Al2O3 + 6 HCl -> 2 AlCl3 + 3 H2O
// (ALOX becomes SALT, ACID becomes WATR; 1/200, slow)
//     Al2O3 + 2 NaOH -> 2 NaAlO2 + H2O
// (ALOX becomes SALT, BASE becomes WATR; 1/100)
//     Al2O3 + 2 KOH -> 2 KAlO2 + H2O
// (ALOX becomes SALT, KOH becomes WATR; 1/100)
//     Al2O3 + 3 H2SO4 -> Al2(SO4)3 + 3 H2O
// (ALOX becomes SALT, HSO4 becomes WATR; 1/100). At
// furnace temperatures carbon reduces it (the route
// electrolysis replaced, still real carbothermal
// chemistry):
//     Al2O3 + 3 C -> 2 Al + 3 CO (compressed)
// (ALOX becomes ALUM, left hot so it melts to
// LAVA(ALUM) next tick; COAL becomes CMON; 1/200 above
// 1900 K, reachable via ITH). With quicklime at kiln
// temperature it forms calcium aluminate cement phases:
//     CaO + Al2O3 -> CaAl2O4
// (both become CNCR as a cement proxy; 1/200 above
// 1200 K). No loop risk: SALT, WATR, ALUM, CMON and
// CNCR never become ALOX (ALUM oxidation gives ASH).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ALOX()
{
	Identifier = "DEFAULT_PT_ALOX";
	Name = "ALOX";
	Colour = 0xEDEEF0_rgb;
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
	Hardness = 9;

	Weight = 55;

	HeatConduct = 30;
	Description = "Alumina. Refractory aluminium oxide; amphoteric, carbothermally reduced at furnace heat, forms cement phases with lime.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Refractory (mp 2345 K); ITH keeps hot gates reachable.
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
				// Al2O3 + 3 C -> 2 Al + 3 CO, furnace heat.
				if (rt==PT_COAL && parts[i].temp > 1900.15f && sim->rng.chance(1, 200))
				{
					//@ ALOX + COAL -> ALUM + CMON (carbothermal)
					sim->part_change_type(i,x,y,PT_ALUM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CMON);
					return 0;
				}
				// CaO + Al2O3 -> CaAl2O4, kiln temperature.
				else if (rt==PT_CAO && parts[i].temp > 1200.15f && sim->rng.chance(1, 200))
				{
					//@ ALOX + CAO -> 2xCNCR (calcium aluminate)
					sim->part_change_type(i,x,y,PT_CNCR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CNCR);
					return 0;
				}
				// Amphoteric: slow acid attack (calcined).
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ ALOX + ACID -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Al2O3 + 2 NaOH -> 2 NaAlO2 + H2O.
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ ALOX + BASE -> SALT + WATR (aluminate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Al2O3 + 2 KOH -> 2 KAlO2 + H2O.
				else if (rt==PT_KOH && sim->rng.chance(1, 100))
				{
					//@ ALOX + KOH -> SALT + WATR (aluminate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Al2O3 + 3 H2SO4 -> Al2(SO4)3 + 3 H2O.
				else if (rt==PT_HSO4 && sim->rng.chance(1, 100))
				{
					//@ ALOX + HSO4 -> SALT + WATR (aluminium sulfate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}

	return 0;
}
