#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// RUTI — rutile powder (TiO2, titanium ore and
// white-pigment feedstock).
//
// Real properties: density ~4.23 g/cm3, specific
// heat ~0.69 J/g/K, melts 1843 C (CRC Handbook;
// NIST Chemistry WebBook). One of the most inert
// oxides known — the end member of this round's
// reactivity ladder (MALA reacts with everything,
// RUTI with almost nothing):
//     Magnesiothermic: RUTI + MAGN -> TITN + MGOX
//     (+60 K capped at 1300 K; 1/50 above 1000 K,
//     MAGN solid or molten LAVA(MAGN) accepted —
//     MAGN melts at 923 K. The Kroll process
//     reduces TiCl4 with Mg; direct Mg reduction
//     of TiO2 is the same chemistry compressed)
//     Aluminothermic: RUTI + ALUM -> TITN + ASH
//     (+60 K capped; 1/100 above 1000 K, molten
//     ALUM accepted)
//     Carbothermal: RUTI + COAL -> TITN + CO2
//     (1/100 above 1200 K; in reality this gives
//     titanium carbide — compressed to the metal
//     parcel, recorded as a proxy)
//     RUTI + HFAC -> SALT + WATR (fluorotitanate;
//     1/20 — HF is the classic exception)
//     Hot concentrated acid digestion (sulfate
//     process): RUTI + HSO4 -> SALT + WATR
//     (1/100 above 450 K)
//     Alkali fusion: RUTI + BASE -> SALT + WATR
//     (titanate; 1/100)
//     RUTI + CAO -> 2xASH (calcium titanate,
//     perovskite proxy; 1/100 above 1000 K; CAO
//     is ITH)
// Deliberate non-reactions: cold ACID and HNO3
// (pigment-grade inertness). No loop risk: TITN,
// MGOX, SALT and ASH never become RUTI.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_RUTI()
{
	Identifier = "DEFAULT_PT_RUTI";
	Name = "RUTI";
	Colour = 0x7E3B26_rgb;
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

	Weight = 42;

	HeatConduct = 1;
	Description = "Rutile. Titanium ore TiO2; only magnesium, aluminium, carbon at furnace heat or HF attack this inert oxide.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable.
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
				// RUTI + MAGN -> TITN + MGOX (magnesiothermic)
				if ((rt==PT_MAGN || (rt==PT_LAVA && parts[ID(r)].ctype==PT_MAGN)) && parts[i].temp > 1000.15f && sim->rng.chance(1, 50))
				{
					//@ RUTI + MAGN -> TITN + MGOX (magnesiothermic)
					sim->part_change_type(i,x,y,PT_TITN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_MGOX);
					parts[i].temp = std::min(parts[i].temp + 60.0f, 1300.0f);
					return 0;
				}
				// RUTI + ALUM -> TITN + ASH (aluminothermic)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 1000.15f && sim->rng.chance(1, 100))
				{
					//@ RUTI + ALUM -> TITN + ASH (aluminothermic)
					sim->part_change_type(i,x,y,PT_TITN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = std::min(parts[i].temp + 60.0f, 1300.0f);
					return 0;
				}
				// RUTI + COAL -> TITN + CO2 (carbothermal)
				else if (rt==PT_COAL && parts[i].temp > 1200.15f && sim->rng.chance(1, 100))
				{
					//@ RUTI + COAL -> TITN + CO2 (carbothermal)
					sim->part_change_type(i,x,y,PT_TITN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// RUTI + HFAC -> SALT + WATR (fluorotitanate)
				else if (rt==PT_HFAC && sim->rng.chance(1, 20))
				{
					//@ RUTI + HFAC -> SALT + WATR (fluorotitanate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// RUTI + HSO4 -> SALT + WATR (sulfate process)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ RUTI + HSO4 -> SALT + WATR (sulfate process)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// RUTI + BASE -> SALT + WATR (alkali fusion)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ RUTI + BASE -> SALT + WATR (alkali fusion)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// RUTI + CAO -> 2xASH (calcium titanate)
				else if (rt==PT_CAO && parts[i].temp > 1000.15f && sim->rng.chance(1, 100))
				{
					//@ RUTI + CAO -> 2xASH (calcium titanate)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
