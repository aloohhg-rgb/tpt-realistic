#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BACL — barium chloride powder (BaCl2).
//
// Real properties: density ~3.86 g/cm3, melting point
// 962 C (1235 K), specific heat ~0.36 J/g/K approx.,
// soluble and toxic (soluble barium salts) (CRC
// Handbook; NIST Chemistry WebBook). The other half of
// the v0.14 precipitation system (see AGNO.cpp):
// insoluble barium salts become ASH, soluble products
// stay SALT; the powder parcel stands for the solution.
//     BaCl2 + H2SO4 -> BaSO4(s) + 2 HCl (ASH + ACID;
//     1/10 — the sulfate test, white precipitate)
//     BaCl2 + CuSO4 -> BaSO4(s) + CuCl2 (ASH + SALT; 1/10)
//     BaCl2 + Na2CO3 -> BaCO3(s) + 2 NaCl (ASH + SALT; 1/20)
//     Barium phosphate precipitates with PHAC
//     (ASH + ACID; 1/20).
//     BaCl2 + 2 AgNO3 -> 2 AgCl(s) + Ba(NO3)2
//     (ASH + SALT; 1/10 — the two test reagents
//     precipitate each other)
//     BaCl2 + CaSO4 -> BaSO4(s) + CaCl2 (ASH + CACL;
//     1/100 — even sparingly soluble gypsum is stripped
//     of sulfate, Ksp ordering made visible)
//     F2 displaces chlorine: BaCl2 + F2 -> BaF2 + Cl2
//     (SALT + CHLO; 1/20). Deliberate non-reaction:
//     CALC (two insoluble solids, no ion exchange).
// No loop risk: ASH, SALT, ACID, CACL and CHLO never
// become BACL.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BACL()
{
	Identifier = "DEFAULT_PT_BACL";
	Name = "BACL";
	Colour = 0xE8ECE8_rgb;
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

	Weight = 39;

	HeatConduct = 1;
	Description = "Barium chloride. Precipitates white barium sulfate with sulfates (the sulfate test); toxic.";

	Properties = TYPE_PART | PROP_DEADLY | PROP_NEUTPASS;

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
				// BACL + HSO4 -> ASH + ACID (BaSO4 precipitate, sulfate test)
				if (rt==PT_HSO4 && sim->rng.chance(1, 10))
				{
					//@ BACL + HSO4 -> ASH + ACID (BaSO4 precipitate, sulfate test)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// BACL + CUSO -> ASH + SALT (BaSO4 precipitate)
				else if (rt==PT_CUSO && sim->rng.chance(1, 10))
				{
					//@ BACL + CUSO -> ASH + SALT (BaSO4 precipitate)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// BACL + SODC -> ASH + SALT (BaCO3 precipitate)
				else if (rt==PT_SODC && sim->rng.chance(1, 20))
				{
					//@ BACL + SODC -> ASH + SALT (BaCO3 precipitate)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// BACL + PHAC -> ASH + ACID (barium phosphate precipitate)
				else if (rt==PT_PHAC && sim->rng.chance(1, 20))
				{
					//@ BACL + PHAC -> ASH + ACID (barium phosphate precipitate)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// BACL + AGNO -> ASH + SALT (AgCl precipitate)
				else if (rt==PT_AGNO && sim->rng.chance(1, 10))
				{
					//@ BACL + AGNO -> ASH + SALT (AgCl precipitate)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// BACL + GYPS -> ASH + CACL (sulfate stripped from gypsum)
				else if (rt==PT_GYPS && sim->rng.chance(1, 100))
				{
					//@ BACL + GYPS -> ASH + CACL (sulfate stripped from gypsum)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CACL);
					return 0;
				}
				// BACL + FLUO -> SALT + CHLO (fluorine displaces chlorine)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ BACL + FLUO -> SALT + CHLO (fluorine displaces chlorine)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CHLO);
					return 0;
				}
			}
		}
	}
	return 0;
}
