#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// GALL — gallium metal (Ga).
//
// Real properties: gallium density ~5.91 g/cm3, melting point
// 29.76 C (302.91 K) — it melts in the hand — boiling point
// 2204 C (2477 K), specific heat ~0.371 J/g/K, thermal
// conductivity ~40.6 W/m/K (CRC Handbook; NIST Chemistry
// WebBook). Gallium is the low-melting metal that is solid on a
// cool day and liquid on a warm one: at the engine's room
// temperature (295.15 K) it is solid, and only ~8 K of warming
// melts it to LAVA(GALL). Its signature reaction is liquid-metal
// embrittlement of aluminium: liquid gallium wets aluminium and
// penetrates its grain boundaries, so a solid aluminium part
// crumbles under finger pressure after contact with gallium
// (the gallium itself is not consumed — it is a grain-boundary
// attack, not a compound-forming reaction). That step lives in
// ALUM.cpp, not here: the gallium doing the wetting is molten,
// i.e. a LAVA particle with ctype GALL, so the check must run on
// the ALUM side (the LEAD.cpp solder pattern, and the v0.6
// lesson — a gate on solid GALL above its own melting point
// would be unreachable). Gallium dissolves in acid, releasing
// hydrogen:
//     2 Ga + 6 HCl -> 2 GaCl3 + 3 H2
// (the GALL particle becomes H2 and the ACID particle becomes
// SALT as a GaCl3 proxy; 1/20, the aluminium rate — gallium
// sits near aluminium in the reactivity series). In air it
// tarnishes slowly to gallium(III) oxide:
//     4 Ga + 3 O2 -> 2 Ga2O3
// (ASH is used as a pale-powder proxy for Ga2O3, as for the
// other metal oxides; 1/200 with no temperature gate — the
// oxide skin is thin and protective, so the tarnish is slow
// even though it starts at room temperature). Gallium does NOT
// react with water (unlike SODM/POTA), so there is deliberately
// no WATR reaction. No loop risk: SALT, H2 and ASH never turn
// back into GALL, and DUST never becomes ALUM.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GALL()
{
	Identifier = "DEFAULT_PT_GALL";
	Name = "GALL";
	Colour = 0xC4CBD2_rgb;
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

	// Gallium ~5910 kg/m3.
	Weight = 83;

	HeatConduct = 41;
	Description = "Gallium metal. Melts in the hand (29.8 C); liquid gallium embrittles aluminium, dissolves in acid releasing hydrogen, tarnishes slowly in air.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 302.91f;
	HighTemperatureTransition = PT_LAVA; //@ GALL -> LAVA(GALL)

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
				// 2 Ga + 6 HCl -> 2 GaCl3 + 3 H2. The GALL
				// particle becomes H2 and the ACID particle
				// becomes SALT (GaCl3 proxy); 1:1 per particle,
				// the real 1:3 stoichiometry is compressed.
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ GALL + ACID -> H2 + SALT (GaCl3)
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Slow room-temperature tarnish: 4 Ga + 3 O2
				// -> 2 Ga2O3. Both particles become ASH as a
				// pale-powder proxy for the oxide. No
				// temperature gate: gallium oxidises in air at
				// room temperature, and a gate above the
				// 302.91 K melt would be unreachable for solid
				// GALL (the same trap as the first v0.6
				// solder gate). The 1/200 rate is the slow
				// end of the tarnish scale (SODM is 1/50):
				// the Ga2O3 skin protects the metal.
				else if (rt==PT_O2 && sim->rng.chance(1, 200))
				{
					//@ GALL + O2 -> 2xASH (Ga2O3)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
