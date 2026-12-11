#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// COBT — cobalt metal (Co).
//
// Real properties: density ~8.90 g/cm3, melting point
// 1495 C (1768 K), boiling point 2927 C (3200 K), specific
// heat ~0.42 J/g/K, thermal conductivity ~100 W/m/K
// (CRC Handbook; NIST Chemistry WebBook). Ferromagnetic
// (Curie point 1115 C, not modelled), basis of superalloys
// and cobalt-blue pigment. It oxidises when heated:
//     3 Co + 2 O2 -> Co3O4
// (both become ASH as an oxide proxy; 1/100 above 1000 K,
// below the 1768 K melt so the gate is reachable). Dilute
// acid dissolves it to pink Co(II) salts:
//     Co + 2 HCl -> CoCl2 + H2
// (COBT becomes SALT, ACID becomes H2; 1/50). Chlorine
// gives the same salt directly:
//     Co + Cl2 -> CoCl2
// (both become SALT; 1/50). Heated with sulfur it forms
// cobalt sulfide:
//     Co + S -> CoS
// (both become SOOT as a dark sulfide proxy; 1/100 above
// 700 K, below the melt). Nitric acid also attacks it;
// that branch lives in HNO3.cpp. No loop risk: ASH, SALT,
// H2 and SOOT never turn back into COBT.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_COBT()
{
	Identifier = "DEFAULT_PT_COBT";
	Name = "COBT";
	Colour = 0x8A94A6_rgb;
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

	Weight = 125;

	HeatConduct = 100;
	Description = "Cobalt. Hard ferromagnetic metal of superalloys and blue pigments; oxidises when hot, dissolves in acid to pink salts.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1768.15f;
	HighTemperatureTransition = PT_LAVA; //@ COBT -> LAVA(COBT)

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
				// Hot oxidation: 3 Co + 2 O2 -> Co3O4. Gate < melt.
				if (rt==PT_O2 && parts[i].temp > 1000.15f && sim->rng.chance(1, 100))
				{
					//@ COBT + O2 -> 2xASH (Co3O4)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Co + 2 HCl -> CoCl2 + H2 (pink salt).
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ COBT + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Co + Cl2 -> CoCl2.
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ COBT + CHLO -> 2xSALT (CoCl2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.22: calcination with lithium (air O2 compressed
				// out) -> LiCoO2 cathode. Gate 420 K: below LICO's
				// 480 K runaway gate; molten LAVA(LITH) accepted.
				else if ((rt==PT_LITH || (rt==PT_LAVA && parts[ID(r)].ctype==PT_LITH)) && parts[i].temp > 420.15f && sim->rng.chance(1, 20))
				{
					//@ COBT + LITH -> LICO + ASH (cathode calcination)
					sim->part_change_type(i,x,y,PT_LICO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Co + S -> CoS, heated. Gate < melt.
				else if (rt==PT_SULF && parts[i].temp > 700.15f && sim->rng.chance(1, 100))
				{
					//@ COBT + SULF -> 2xSOOT (CoS)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
			}
		}
	}

	return 0;
}
