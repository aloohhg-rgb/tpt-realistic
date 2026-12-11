#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MOLY — molybdenum metal (Mo).
//
// Real properties: density ~10.28 g/cm3, melting point
// 2623 C (2896 K), specific heat ~0.251 J/g/K, thermal
// conductivity ~138 W/m/K (CRC Handbook; NIST Chemistry
// WebBook). High-temperature steel-alloy metal; MoS2 is
// a solid lubricant. Heated in oxygen it oxidises (the
// oxide is volatile at high temperature):
//     2 Mo + 3 O2 -> 2 MoO3
// (both become ASH as an oxide proxy; 1/100 above
// 1000 K, far below the 2896 K melt). It resists dilute
// acid, so attack is very slow:
//     Mo + 6 HCl -> MoCl6 + 3 H2 (compressed 1:1)
// (MOLY becomes SALT, ACID becomes H2; 1/200). Chlorine
// and fluorine halogenate it:
//     Mo + 3 Cl2 -> MoCl6 /  Mo + 3 F2 -> MoF6
// (both become SALT; 1/50 and 1/20 — fluorine faster).
// Heated with sulfur it gives the lubricant disulfide:
//     Mo + 2 S -> MoS2
// (both become SOOT as a dark sulfide proxy; 1/100 above
// 900 K). Hydrogen peroxide oxidatively dissolves it to
// molybdate (peroxide dissolution used in analysis):
//     Mo + 3 H2O2 -> H2MoO4 + 2 H2O (compressed)
// (MOLY becomes SALT, HPOX becomes WATR; 1/100). No loop
// risk: ASH, SALT, H2, SOOT and WATR never become MOLY.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MOLY()
{
	Identifier = "DEFAULT_PT_MOLY";
	Name = "MOLY";
	Colour = 0x9AA3AD_rgb;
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

	Weight = 90;

	HeatConduct = 138;
	Description = "Molybdenum. Very high-melting steel-alloy metal; oxidises hot to MoO3, chlorinated and sulfided when heated, resists dilute acid.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 2896.15f;
	HighTemperatureTransition = PT_LAVA; //@ MOLY -> LAVA(MOLY)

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
				// 2 Mo + 3 O2 -> 2 MoO3, heated. Gate < melt.
				if (rt==PT_O2 && parts[i].temp > 1000.15f && sim->rng.chance(1, 100))
				{
					//@ MOLY + O2 -> 2xASH (MoO3)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Mo + 3 F2 -> MoF6 (fluorination).
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ MOLY + FLUO -> 2xSALT (MoF6)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Mo + 3 Cl2 -> MoCl6 (chlorination).
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ MOLY + CHLO -> 2xSALT (MoCl6)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Mo + 2 S -> MoS2, heated. Gate < melt.
				else if (rt==PT_SULF && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ MOLY + SULF -> 2xSOOT (MoS2)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Peroxide dissolves Mo to molybdate.
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ MOLY + HPOX -> SALT + WATR (molybdate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Slow dilute-acid attack (resistant metal).
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ MOLY + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
			}
		}
	}

	return 0;
}
