#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// STRN — strontium metal (Sr).
//
// Real properties: strontium density ~2.63 g/cm3, melting point
// 777 C (1050 K), boiling point 1382 C (1655 K), specific heat
// ~0.30 J/g/K, thermal conductivity ~35.4 W/m/K (CRC Handbook;
// NIST Chemistry WebBook). Strontium is the alkaline-earth metal
// of the crimson firework flame (its salts colour flames red —
// the flame-colour effect itself is not modelled by the engine,
// and is stated here rather than faked). Like the other group-2
// metals it reacts with water, more vigorously than magnesium
// (reactivity increases down the group: Mg < Ca < Sr < Ba) but
// far less violently than sodium:
//     Sr + 2 H2O -> Sr(OH)2 + H2
// (the STRN particle becomes BASE — aqueous strontium hydroxide
// is a strong base, and BASE is the fork's aqueous-hydroxide
// element, the same convention as SODM + WATR -> BASE + H2 —
// and the water particle becomes H2; both are left at 400 K,
// warm from the exothermic reaction but well below hydrogen
// ignition, unlike SODM's 1200 K. Rate 1/20: between MAGN's
// 1/100 cold-water rate and SODM's 1/5). With acid it fizzes:
//     Sr + 2 HCl -> SrCl2 + H2
// (the STRN particle becomes H2 and the ACID particle becomes
// SALT as an SrCl2 proxy; 1/10, the MAGN acid rate — strontium
// is well above hydrogen in the reactivity series). In air it
// tarnishes to strontium oxide:
//     2 Sr + O2 -> 2 SrO
// (ASH is used as a pale-powder proxy for SrO, as for the other
// metal oxides; 1/50 with no temperature gate — strontium
// tarnishes at room temperature). With chlorine it makes
// strontium chloride:
//     Sr + Cl2 -> SrCl2
// (both particles become SALT; 1/20, the SODM + CHLO family
// rate). No loop risk: BASE, H2, SALT and ASH never turn back
// into STRN.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_STRN()
{
	Identifier = "DEFAULT_PT_STRN";
	Name = "STRN";
	Colour = 0xD8D8C8_rgb;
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

	// Strontium ~2630 kg/m3.
	Weight = 37;

	HeatConduct = 35;
	Description = "Strontium metal. Alkaline-earth metal (crimson firework flame); reacts with water making lye and hydrogen, fizzes in acid, tarnishes in air.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1050.15f;
	HighTemperatureTransition = PT_LAVA; //@ STRN -> LAVA(STRN)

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
				// Sr + 2 H2O -> Sr(OH)2 + H2. The STRN
				// particle becomes BASE (aqueous Sr(OH)2 —
				// the SODM convention) and the water particle
				// becomes H2; both are left at 400 K from the
				// exothermic heat. 1:1 per particle, the real
				// 1:2 stoichiometry is compressed.
				if ((rt==PT_WATR || rt==PT_DSTW || rt==PT_SLTW) && sim->rng.chance(1, 20))
				{
					//@ STRN + WATR -> BASE + H2 (Sr(OH)2)
					sim->part_change_type(i,x,y,PT_BASE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					parts[i].temp = 400.0f;
					parts[ID(r)].temp = 400.0f;
					return 0;
				}
				// Sr + 2 HCl -> SrCl2 + H2. The STRN particle
				// becomes H2 and the ACID particle becomes
				// SALT (SrCl2 proxy).
				else if (rt==PT_ACID && sim->rng.chance(1, 10))
				{
					//@ STRN + ACID -> H2 + SALT (SrCl2)
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Room-temperature tarnish: 2 Sr + O2 -> 2
				// SrO. Both particles become ASH as a
				// pale-powder proxy for the oxide. No
				// temperature gate — strontium tarnishes in
				// air at room temperature.
				else if (rt==PT_O2 && sim->rng.chance(1, 50))
				{
					//@ STRN + O2 -> 2xASH (SrO)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Sr + Cl2 -> SrCl2. Both particles become
				// SALT (SrCl2 proxy).
				else if (rt==PT_CHLO && sim->rng.chance(1, 20))
				{
					//@ STRN + CHLO -> 2xSALT (SrCl2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
