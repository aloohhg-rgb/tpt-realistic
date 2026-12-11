#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// CERI — cerium metal (Ce, the lighter-flint lanthanide).
//
// Real properties: density ~6.77 g/cm3, melting point
// 798 C (1068 K), specific heat ~0.192 J/g/K, thermal
// conductivity ~11 W/m/K (CRC Handbook; NIST Chemistry
// WebBook). The most abundant rare-earth metal; ferro-
// cerium flints spark because cerium is pyrophoric.
// All gates sit below the 1068 K melt:
//     Ce + O2 -> CeO2 (both ASH, +60 K capped at
//     900 K; 1/20 above 500 K — hot oxidation, the
//     flint reaction)
//     2 Ce + 6 H2O -> 2 Ce(OH)3 + 3 H2 (ASH + H2;
//     1/100 — slow cold, unlike SODM/POTA)
//     2 Ce + 6 HCl -> 2 CeCl3 + 3 H2 (SALT + H2; 1/20)
//     Ce + steam -> CeO2 + H2 (ASH + H2; 1/50 above
//     600 K, below melt)
//     Ce + Cl2 -> CeCl3 (2xSALT; 1/50 above 400 K),
//     Ce + F2 -> CeF3 (2xSALT; 1/20),
//     2 Ce + 3 S -> Ce2S3 (2xSOOT; 1/100 above 600 K;
//     SULF is ITH so the neighbour survives the gate).
// No loop risk: ASH, H2, SALT and SOOT never become
// CERI.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CERI()
{
	Identifier = "DEFAULT_PT_CERI";
	Name = "CERI";
	Colour = 0xC0C4C8_rgb;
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
	Meltable = 0;
	Hardness = 0;

	Weight = 100;

	HeatConduct = 1;
	Description = "Cerium. Pyrophoric lanthanide metal (lighter flints); oxidises hot, reacts with water and acids releasing hydrogen.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1068.15f;
	HighTemperatureTransition = PT_LAVA; //@ CERI -> LAVA(CERI);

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
				// CERI + O2 -> 2xASH (CeO2, pyrophoric oxidation)
				if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 20))
				{
					//@ CERI + O2 -> 2xASH (CeO2, pyrophoric oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = std::min(parts[i].temp + 60.0f, 900.0f);
					return 0;
				}
				// CERI + WATR -> ASH + H2 (slow hydrolysis)
				else if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ CERI + WATR -> ASH + H2 (slow hydrolysis)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// CERI + ACID -> SALT + H2
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ CERI + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// CERI + WTRV -> ASH + H2 (steam oxidation)
				else if (rt==PT_WTRV && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ CERI + WTRV -> ASH + H2 (steam oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// CERI + CHLO -> 2xSALT (CeCl3)
				else if (rt==PT_CHLO && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ CERI + CHLO -> 2xSALT (CeCl3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CERI + FLUO -> 2xSALT (CeF3)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ CERI + FLUO -> 2xSALT (CeF3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CERI + SULF -> 2xSOOT (Ce2S3)
				else if (rt==PT_SULF && parts[i].temp > 600.15f && sim->rng.chance(1, 100))
				{
					//@ CERI + SULF -> 2xSOOT (Ce2S3)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
			}
		}
	}
	return 0;
}
