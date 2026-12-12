#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BARI — barium metal (Ba).
//
// Real properties: barium density ~3.51 g/cm3, melting point
// 727 C (1000 K), boiling point 1897 C (2170 K), specific
// heat ~0.204 J/g/K, thermal conductivity ~18.4 W/m/K (CRC
// Handbook; NIST Chemistry WebBook). Barium is the heaviest
// stable alkaline-earth metal in the fork's series
// (MAGN < STRN < BARI reactivity down group 2); its soluble
// compounds are toxic, though insoluble BaSO4 is the
// radiology contrast meal. Rates below sit one band faster
// than STRN's, matching the group trend. With water:
//     Ba + 2 H2O -> Ba(OH)2 + H2
// (the BARI particle becomes BASE as a Ba(OH)2 proxy, the
// SODM/STRN convention, and the water particle becomes H2,
// both left at 450 K from the exothermic heat — hotter than
// STRN's 400 K; 1/10 vs STRN 1/20). With acid:
//     Ba + 2 HCl -> BaCl2 + H2
// (BARI becomes H2, ACID becomes SALT as a BaCl2 proxy;
// 1/5, the fastest acid rate in the fork — barium is above
// strontium/magnesium 1/10 in the series). In air it
// tarnishes rapidly to barium oxide:
//     2 Ba + O2 -> 2 BaO
// (both become ASH; 1/20 with no temperature gate, faster
// than STRN 1/50). Heated, like magnesium, it keeps burning
// even in carbon dioxide, stripping the oxygen:
//     Ba + CO2 -> BaO + C
// (the BARI particle becomes ASH as BaO and the CO2 particle
// becomes SOOT as carbon; 1/50 above 900 K, below the
// 1000 K melt so solid BARI can reach the gate). No loop
// risk: BASE, H2, SALT, ASH and SOOT never turn back into
// BARI.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BARI()
{
	Identifier = "DEFAULT_PT_BARI";
	Name = "BARI";
	Colour = 0xC4BBA6_rgb;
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
	Hardness = 0;

	// Barium ~3510 kg/m3.
	Weight = 49;

	HeatConduct = 18;
	Description = "Barium metal. Very reactive alkaline-earth metal; reacts fast with water and acid releasing hydrogen, tarnishes in air, burns in hot CO2.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1000.15f;
	HighTemperatureTransition = PT_LAVA; //@ BARI -> LAVA(BARI)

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
				// Ba + 2 H2O -> Ba(OH)2 + H2. Both left at
				// 450 K (exothermic); 1:1 compressed.
				if ((rt==PT_WATR || rt==PT_DSTW || rt==PT_SLTW) && sim->rng.chance(1, 10))
				{
					//@ BARI + WATR -> BASE + H2 (Ba(OH)2)
					sim->part_change_type(i,x,y,PT_BASE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					parts[i].temp = 450.0f;
					parts[ID(r)].temp = 450.0f;
					return 0;
				}
				// Ba + 2 HCl -> BaCl2 + H2.
				else if (rt==PT_ACID && sim->rng.chance(1, 5))
				{
					//@ BARI + ACID -> H2 + SALT (BaCl2)
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Rapid tarnish: 2 Ba + O2 -> 2 BaO, no gate.
				else if (rt==PT_O2 && sim->rng.chance(1, 20))
				{
					//@ BARI + O2 -> 2xASH (BaO)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Burns in CO2 when hot: Ba + CO2 -> BaO + C.
				// Gate 900 K < 1000.15 K melt (reachable).
				else if (rt==PT_CO2 && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ BARI + CO2 -> ASH + SOOT (BaO + C)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
			}
		}
	}
	return 0;
}
