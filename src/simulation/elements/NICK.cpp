#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// NICK — nickel metal (Ni).
//
// Real properties: nickel density ~8.91 g/cm3, melting point
// 1455 C (1728 K), boiling point 2913 C (3186 K), specific heat
// ~0.44 J/g/K, thermal conductivity ~91 W/m/K (CRC Handbook).
// Nickel is above hydrogen in the reactivity series but well below
// magnesium and zinc, so it dissolves in acid slowly:
//     Ni + 2 HCl -> NiCl2 + H2
// (textbook single-displacement reaction; the 1/50 rate matches
// LEAD's, keeping the cross-element order MAGN 1/10 > ZINC 1/20 >
// NICK 1/50 — see RealisticChemistry.h section 25). At high
// temperature it oxidises in air:
//     2 Ni + O2 -> 2 NiO
// (nickel(II) oxide, a green powder; ASH is used as a powder proxy
// since no NiO element exists, as for the other metal oxides).
// Nickel is ferromagnetic in reality, like iron, but the engine
// has no magnetism model for any metal (IRON included), so that is
// not modelled. Nickel is very corrosion-resistant in salt water
// (it is the key alloying element in marine stainless steels), so
// there is deliberately no BRIN reaction.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_NICK()
{
	Identifier = "DEFAULT_PT_NICK";
	Name = "NICK";
	Colour = 0xC0C8D0_rgb;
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
	Hardness = 1;

	// Nickel ~8910 kg/m3.
	Weight = 125;

	HeatConduct = 91;
	Description = "Nickel metal. Corrosion-resistant; dissolves slowly in acid releasing hydrogen and oxidises in hot air.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1728.0f;
	HighTemperatureTransition = PT_LAVA; //@ NICK -> LAVA(NICK)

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
				// Ni + 2 HCl -> NiCl2 + H2. Slow (1/50):
				// nickel sits above hydrogen but well below
				// magnesium and zinc in the reactivity series.
				// The NICK particle becomes H2 and the ACID
				// particle becomes SALT (NiCl2 proxy); the real
				// 1:2 stoichiometry is compressed to 1:1.
				// Alloying (v0.16): nickel + chromium ->
				// nichrome above 1400 K (both solid: NICK
				// melts 1728 K, CHRM far higher); nickel +
				// copper/molten copper -> monel above
				// 1300 K (COPR melts 1357.77 K, so molten
				// LAVA(COPR) accepted).
				if (TYP(r)==PT_CHRM && parts[i].temp > 1400.15f && sim->rng.chance(1, 50))
				{
					//@ NICK + CHRM -> 2xNICH (nichrome alloying)
					sim->part_change_type(i,x,y,PT_NICH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NICH);
					return 0;
				}
				else if ((TYP(r)==PT_COPR || (TYP(r)==PT_LAVA && parts[ID(r)].ctype==PT_COPR)) && parts[i].temp > 1300.15f && sim->rng.chance(1, 50))
				{
					//@ NICK + COPR -> 2xMONL (monel alloying)
					sim->part_change_type(i,x,y,PT_MONL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_MONL);
					return 0;
				}
				else if (TYP(r)==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ NICK + ACID -> H2 + SALT
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.22: slow alkaline corrosion to Ni(OH)2, the
				// NiMH cathode material; BASE is ITH, ungated.
				else if (TYP(r)==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ NICK + BASE -> NIOH + H2 (alkaline corrosion)
					sim->part_change_type(i,x,y,PT_NIOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// High-temperature oxidation in air:
				// 2 Ni + O2 -> 2 NiO. Both particles become
				// ASH as a powder proxy for the oxide.
				else if (TYP(r)==PT_O2 && parts[i].temp > 1073.15f && sim->rng.chance(1, 20))
				{
					//@ NICK + O2 -> 2xASH (NiO)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
