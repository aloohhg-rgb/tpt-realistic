#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CADM — cadmium metal (Cd).
//
// Real properties: density ~8.65 g/cm3, melting point
// 321.1 C (594.22 K), boiling point 767 C, specific heat
// ~0.231 J/g/K, thermal conductivity ~96.6 W/m/K
// (CRC Handbook; NIST Chemistry WebBook). Toxic soft
// metal of Ni-Cd batteries and yellow CdS pigment; its
// low melting point bounds every hot gate below. Acid:
//     Cd + 2 HCl -> CdCl2 + H2
// (CADM becomes SALT, ACID becomes H2; 1/20). Hot
// oxidation (gate 500 K < 594 K melt, reachable):
//     2 Cd + O2 -> 2 CdO
// (both become ASH; 1/100). Chlorine:
//     Cd + Cl2 -> CdCl2
// (both become SALT; 1/50). Heated sulfur gives the
// yellow pigment sulfide (gate 450 K < melt):
//     Cd + S -> CdS
// (both become SOOT, the sulfide proxy used throughout
// the fork; 1/100). Hydrogen sulfide tarnishes it:
//     Cd + H2S -> CdS + H2
// (CADM becomes SOOT, H2S becomes H2; 1/100). No loop
// risk: SALT, H2, ASH and SOOT never become CADM.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CADM()
{
	Identifier = "DEFAULT_PT_CADM";
	Name = "CADM";
	Colour = 0xBCC8D4_rgb;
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

	Weight = 121;

	HeatConduct = 97;
	Description = "Cadmium. Toxic low-melting metal of Ni-Cd batteries; dissolves in acid, forms yellow CdS pigment with sulfur.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_DEADLY | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 594.22f;
	HighTemperatureTransition = PT_LAVA; //@ CADM -> LAVA(CADM)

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
				// Cd + 2 HCl -> CdCl2 + H2.
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ CADM + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// 2 Cd + O2 -> 2 CdO. Gate 500 K < 594 K melt.
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 100))
				{
					//@ CADM + O2 -> 2xASH (CdO)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Cd + Cl2 -> CdCl2.
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ CADM + CHLO -> 2xSALT (CdCl2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Cd + S -> CdS pigment, heated. Gate < melt.
				else if (rt==PT_SULF && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ CADM + SULF -> 2xSOOT (CdS)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Cd + H2S -> CdS + H2 (tarnish).
				else if (rt==PT_H2S && sim->rng.chance(1, 100))
				{
					//@ CADM + H2S -> SOOT + H2 (CdS)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
			}
		}
	}

	return 0;
}
