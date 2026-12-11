#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MANG — manganese metal (Mn).
//
// Real properties: density ~7.21 g/cm3, melting point
// 1246 C (1519 K), boiling point 2061 C (2334 K), specific
// heat ~0.479 J/g/K, thermal conductivity ~7.8 W/m/K —
// unusually low for a metal (CRC Handbook; NIST Chemistry
// WebBook). Most manganese goes into steel; it sits well
// above hydrogen in the reactivity series. Acid dissolves
// it briskly:
//     Mn + 2 HCl -> MnCl2 + H2
// (MANG becomes SALT, ACID becomes H2; 1/20, faster than
// COBT/IRON). Hot water attacks it slowly:
//     Mn + 2 H2O -> Mn(OH)2 + H2
// (MANG becomes ASH as a hydroxide proxy, WATR becomes
// H2; 1/200 above 360 K — the gate is on the solid, whose
// melt is 1519 K, so it is reachable; cold water is
// near-inert, hence the gate). Heated in air it oxidises:
//     3 Mn + 2 O2 -> Mn3O4
// (both become ASH; 1/100 above 800 K, below the melt).
// Chlorine gives manganese(II) chloride:
//     Mn + Cl2 -> MnCl2
// (both become SALT; 1/50). No loop risk: SALT, H2, ASH
// never turn back into MANG.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MANG()
{
	Identifier = "DEFAULT_PT_MANG";
	Name = "MANG";
	Colour = 0x9A8F8A_rgb;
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

	Weight = 101;

	HeatConduct = 8;
	Description = "Manganese. Brittle steel-hardening metal; reactive with acid, slowly attacked by hot water, oxidises when heated.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1519.15f;
	HighTemperatureTransition = PT_LAVA; //@ MANG -> LAVA(MANG)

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
				// Mn + 2 HCl -> MnCl2 + H2, brisk.
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ MANG + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Mn + 2 H2O -> Mn(OH)2 + H2, hot water only.
				else if ((rt==PT_WATR || rt==PT_DSTW) && parts[i].temp > 360.15f && sim->rng.chance(1, 200))
				{
					//@ MANG + WATR -> ASH + H2
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// 3 Mn + 2 O2 -> Mn3O4. Gate < melt.
				else if (rt==PT_O2 && parts[i].temp > 800.15f && sim->rng.chance(1, 100))
				{
					//@ MANG + O2 -> 2xASH (Mn3O4)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Mn + Cl2 -> MnCl2.
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ MANG + CHLO -> 2xSALT (MnCl2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}

	return 0;
}
