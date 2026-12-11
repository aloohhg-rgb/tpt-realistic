#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// LEAD — lead metal (Pb).
//
// Real properties: lead density ~11.34 g/cm3, melting point
// 327.5 C (600.6 K), boiling point 1749 C (2022 K), specific
// heat ~0.129 J/g/K, thermal conductivity ~35.3 W/m/K (CRC
// Handbook). It is the densest common structural metal in the
// game (Weight 160, the highest of the v0.4 metals) and melts
// at a low temperature, which is why it is easy to cast. LEAD
// IS TOXIC: lead and its compounds damage the nervous system,
// especially in children — there is no safe exposure level
// (WHO). The game models no health effects, but the description
// and this comment say so explicitly. Lead reacts with acid,
// releasing hydrogen:
//     Pb + 2 HCl -> PbCl2 + H2
// (textbook reaction; in reality it is slow because insoluble
// PbCl2 coats the surface, so the in-game chance is low, 1/50).
// Lead also alloys into solder: with tin it forms the classic
// 63 % Sn / 37 % Pb eutectic, melting at 183 C (456 K). In
// game the step is molten tin wetting hot solid lead — a LEAD
// particle next to LAVA with ctype TIN, itself above 500 K,
// becomes TIN (the solder proxy; the real eutectic composition
// is not tracked per particle, and the alloy never separates
// again, so there is no loop). At high temperature it oxidises
// in air to lead(II) oxide:
//     2 Pb + O2 -> 2 PbO
// (litharge, the yellow oxide; ASH is used as a pale-powder
// proxy since no PbO element exists). Lead does not rust like
// iron: in BRIN it only dulls, so there is deliberately no
// brine reaction.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LEAD()
{
	Identifier = "DEFAULT_PT_LEAD";
	Name = "LEAD";
	Colour = 0x6E7680_rgb;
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

	// Lead ~11340 kg/m3, the densest v0.4 metal.
	Weight = 160;

	HeatConduct = 35;
	Description = "Lead metal. Very dense, low melting point, toxic. Dissolves slowly in acid releasing hydrogen; oxidises in hot air.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 600.6f;
	HighTemperatureTransition = PT_LAVA; //@ LEAD -> LAVA(LEAD)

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
				// Soldering: molten tin (LAVA with ctype TIN)
				// wets hot solid lead. The LEAD particle
				// becomes TIN (solder proxy) at 1/30 when it
				// is itself above 500 K — hot enough to be
				// wetted, below its 600.6 K melt. The molten
				// tin particle is unchanged (it cools back to
				// TIN, i.e. solder, on its own).
				if (TYP(r)==PT_LAVA && parts[ID(r)].ctype==PT_TIN && parts[i].temp > 500.15f && sim->rng.chance(1, 30))
				{
					//@ LEAD + LAVA(TIN) -> TIN (solder alloy)
					sim->part_change_type(i,x,y,PT_TIN);
					return 0;
				}
				// Pb + 2 HCl -> PbCl2 + H2. Slow (1/50) because
				// the insoluble PbCl2 coating passivates the
				// surface in reality. The LEAD particle becomes
				// H2 and the ACID particle becomes SALT (proxy
				// for lead chloride); the real 1:2 stoichiometry
				// is compressed to 1:1 per particle.
				if (TYP(r)==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ LEAD + ACID -> H2 + SALT
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.22: lead-acid discharge at the negative plate:
				// Pb + H2SO4 -> PbSO4 + H2 (PBSU). Ungated, LEAD
				// melts at 600 K so no hot gate.
				else if (TYP(r)==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ LEAD + HSO4 -> PBSU + H2 (battery discharge)
					sim->part_change_type(i,x,y,PT_PBSU);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// High-temperature oxidation in air:
				// 2 Pb + O2 -> 2 PbO (litharge). Both particles
				// become ASH as a pale-powder proxy for PbO.
				// Gate 550 K, just below the 600.6 K melt: the
				// v0.4 gate of 800 K was above the melt and
				// therefore unreachable for solid LEAD (fixed
				// in v0.6, same convention as the other
				// hot-metal gates — lead oxidises readily when
				// heated, litharge forming from ~550 K).
				else if (TYP(r)==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 20))
				{
					//@ LEAD + O2 -> 2xASH (PbO)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
