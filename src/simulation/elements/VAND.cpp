#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// VAND — vanadium metal (V).
//
// Real properties: density ~6.11 g/cm3, melting point
// 1910 C (2183 K), specific heat ~0.489 J/g/K, thermal
// conductivity ~30.7 W/m/K (CRC Handbook; NIST Chemistry
// WebBook). Steel-hardening metal; its oxide V2O5 is the
// contact-process catalyst. Heated in oxygen it oxidises:
//     4 V + 5 O2 -> 2 V2O5
// (both become ASH as an oxide proxy; 1/100 above 900 K,
// below the 2183 K melt so the gate is reachable). It is
// corrosion-resistant, so dilute acid attacks only slowly:
//     2 V + 6 HCl -> 2 VCl3 + 3 H2 (compressed 1:1)
// (VAND becomes SALT, ACID becomes H2; 1/100). Chlorine
// chlorinates it:
//     2 V + 5 Cl2 -> 2 VCl5 (compressed)
// (both become SALT; 1/50). Heated with sulfur:
//     V + S -> VS
// (both become SOOT as a dark sulfide proxy; 1/100 above
// 800 K, below the melt). Nitric acid dissolves it:
//     V + HNO3 -> vanadate salts + NO2 (compressed)
// (VAND becomes SALT, HNO3 becomes NO2; 1/100). No loop
// risk: ASH, SALT, H2, SOOT and NO2 never become VAND.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_VAND()
{
	Identifier = "DEFAULT_PT_VAND";
	Name = "VAND";
	Colour = 0x7A8699_rgb;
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

	Weight = 86;

	HeatConduct = 31;
	Description = "Vanadium. Hard steel-alloy metal; oxidises when hot, resists dilute acid, dissolved by nitric acid.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 2183.15f;
	HighTemperatureTransition = PT_LAVA; //@ VAND -> LAVA(VAND)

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
				// Hot oxidation: 4 V + 5 O2 -> 2 V2O5. Gate < melt.
				if (rt==PT_O2 && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ VAND + O2 -> 2xASH (V2O5)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Slow dilute-acid attack (corrosion resistant).
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ VAND + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Chlorination to vanadium chlorides.
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ VAND + CHLO -> 2xSALT (VCl5/VCl4)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// V + S -> VS, heated. Gate < melt.
				else if (rt==PT_SULF && parts[i].temp > 800.15f && sim->rng.chance(1, 100))
				{
					//@ VAND + SULF -> 2xSOOT (VS)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Nitric acid dissolves vanadium, releasing NO2.
				else if (rt==PT_HNO3 && sim->rng.chance(1, 100))
				{
					//@ VAND + HNO3 -> SALT + NO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
			}
		}
	}

	return 0;
}
