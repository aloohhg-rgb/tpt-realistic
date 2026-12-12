#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SODM — sodium metal (Na).
//
// Real properties: sodium density ~0.97 g/cm3 (it floats on
// water — the only metal in the game lighter than water),
// melting point 97.8 C (370.95 K), boiling point 883 C (1156 K),
// specific heat ~1.23 J/g/K, thermal conductivity ~142 W/m/K
// (CRC Handbook). Sodium is the most reactive metal in the game
// and must be stored under oil in reality. With water it reacts
// violently and exothermically — the classic school-demonstration
// reaction, which is also why sodium must never be dropped in
// water:
//     2 Na + 2 H2O -> 2 NaOH + H2
// (the SODM particle becomes BASE — sodium hydroxide is exactly
// what BASE represents — and the water particle becomes H2; both
// are left at 1200 K, hot enough that the hydrogen can ignite
// through the generic flammable path). With chlorine gas it makes
// ordinary table salt:
//     2 Na + Cl2 -> 2 NaCl
// (both particles become SALT). In air it tarnishes quickly to
// sodium oxide:
//     4 Na + O2 -> 2 Na2O
// (ASH is used as a white-powder proxy for Na2O, as for the other
// metal oxides). Sodium melts barely above the boiling point of
// water, so its HighTemperature is 370.95 K, like LEAD's low melt.
// No loop risk: BASE does not turn back into SODM anywhere, H2
// does not regenerate SODM, and SALT is inert to SODM.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SODM()
{
	Identifier = "DEFAULT_PT_SODM";
	Name = "SODM";
	Colour = 0xE0E4E8_rgb;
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

	// Sodium ~970 kg/m3 — lighter than water.
	Weight = 14;

	HeatConduct = 142;
	Description = "Sodium metal. Extremely reactive: explodes in water making lye and hydrogen, makes table salt with chlorine, tarnishes fast in air. Melts at 98 C.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 370.95f;
	HighTemperatureTransition = PT_LAVA; //@ SODM -> LAVA(SODM)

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
				// 2 Na + 2 H2O -> 2 NaOH + H2. Violent (1/5):
				// the fastest water reaction in the game, as in
				// reality. The SODM particle becomes BASE
				// (NaOH) and the water particle becomes H2; both
				// are left at 1200 K from the exothermic heat,
				// so the hydrogen can ignite through the generic
				// flammable path. SLTW counts as water here —
				// seawater reacts the same way.
				if ((rt==PT_WATR || rt==PT_DSTW || rt==PT_SLTW) && sim->rng.chance(1, 5))
				{
					//@ SODM + WATR -> BASE + H2 (NaOH)
					sim->part_change_type(i,x,y,PT_BASE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					parts[i].temp = 1200.0f;
					parts[ID(r)].temp = 1200.0f;
					return 0;
				}
				// 2 Na + Cl2 -> 2 NaCl (table salt). Both
				// particles become SALT.
				else if (rt==PT_CHLO && sim->rng.chance(1, 10))
				{
					//@ SODM + CHLO -> 2xSALT (NaCl)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 4 Na + O2 -> 2 Na2O. Tarnishes quickly in
				// air (1/50). Both particles become ASH as a
				// white-powder proxy for the oxide.
				else if (rt==PT_O2 && sim->rng.chance(1, 50))
				{
					//@ SODM + O2 -> 2xASH (Na2O)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	// v0.35 cross reaction: Sodium reacts violently even with ice, giving caustic soda solution + hydrogen.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ICEI) continue;
			if (sim->rng.chance(1, 20))
			{
				//@ SODM + ICEI -> BASE + H2
				sim->part_change_type(i,x,y,PT_BASE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Sodium + heavy water gives NaOD solution (BASE proxy) + deuterium (H2 proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DEUT) continue;
			if (sim->rng.chance(1, 20))
			{
				//@ SODM + DEUT -> BASE + H2
				sim->part_change_type(i,x,y,PT_BASE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Sodium reacts with snow meltwater to caustic soda and hydrogen.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SNOW) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ SODM + SNOW -> BASE + H2
				sim->part_change_type(i,x,y,PT_BASE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	return 0;
}
