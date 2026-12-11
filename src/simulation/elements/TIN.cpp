#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// TIN — tin metal (Sn).
//
// Real properties: tin density ~7.31 g/cm3, melting point
// 231.93 C (505.08 K), boiling point 2602 C (2875 K), specific
// heat ~0.227 J/g/K, thermal conductivity ~67 W/m/K (CRC
// Handbook). Tin is the low-melting metal of the solder trade:
// with lead it forms the classic eutectic solder, 63 % Sn /
// 37 % Pb, melting at 183 C (456 K) — well below either pure
// metal. Soldering happens when MOLTEN tin wets solid lead,
// so the alloying step lives in LEAD.cpp: a LEAD particle
// next to molten tin (LAVA with ctype TIN) that is itself hot
// joins the solder and becomes TIN. (v0.6 as first written had
// the step here instead, gated on solid TIN above 600.6 K —
// unreachable, because solid TIN melts at 505.08 K; the v6b
// headless test caught it: LEAD 265 -> 7 and TIN 567 -> 139
// with no solder formed, both metals just melting into LAVA.
// That branch was removed and replaced by the LEAD.cpp one.)
// Tin resists corrosion in air at room temperature
// (the tinplate on food cans) but oxidises when hot:
//     Sn + O2 -> SnO2
// (ASH is used as a pale-powder proxy for SnO2, as for the
// other metal oxides). With acid it dissolves, releasing
// hydrogen:
//     Sn + 2 HCl -> SnCl2 + H2
// (tin is above hydrogen in the reactivity series, below zinc
// and magnesium, so the 1/20 rate sits between ZINC's 1/20 and
// LEAD's slower rate). No loop risk: SALT, H2 and ASH never
// turn back into TIN, and TIN never regenerates LEAD.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_TIN()
{
	Identifier = "DEFAULT_PT_TIN";
	Name = "TIN";
	Colour = 0xC8D0D8_rgb;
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

	// Tin ~7310 kg/m3.
	Weight = 102;

	HeatConduct = 67;
	Description = "Tin metal. Low melting point; molten tin solders to hot lead, dissolves in acid releasing hydrogen, oxidises in hot air.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 505.08f;
	HighTemperatureTransition = PT_LAVA; //@ TIN -> LAVA(TIN)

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
				// Sn + 2 HCl -> SnCl2 + H2. The TIN particle
				// becomes H2 and the ACID particle becomes SALT
				// (SnCl2 proxy); 1:1 per particle, the real 1:2
				// stoichiometry is compressed.
				// Alloying (v0.16): tin + lead -> solder.
				// Gate 450 K below TIN melt 505.08 K; LEAD
				// solid or molten accepted. Product SOLD
				// melts at 456 K and flows as LAVA(SOLD).
				if ((rt==PT_LEAD || (rt==PT_LAVA && parts[ID(r)].ctype==PT_LEAD)) && parts[i].temp > 450.15f && sim->rng.chance(1, 20))
				{
					//@ TIN + LEAD -> 2xSOLD (solder alloying)
					sim->part_change_type(i,x,y,PT_SOLD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOLD);
					return 0;
				}
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ TIN + ACID -> H2 + SALT (SnCl2)
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Hot oxidation: Sn + O2 -> SnO2. Both
				// particles become ASH as a pale-powder proxy
				// for the oxide. Gate 480 K, just below the
				// 505.08 K melt: tin oxidises in hot air, and a
				// gate above the melt would be unreachable for
				// solid TIN (the same trap as the first v0.6
				// solder gate — see the LEAD.cpp comment).
				else if (rt==PT_O2 && parts[i].temp > 480.15f && sim->rng.chance(1, 50))
				{
					//@ TIN + O2 -> 2xASH (SnO2)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
