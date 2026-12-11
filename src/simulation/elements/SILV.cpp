#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SILV — silver metal (Ag).
//
// Real properties: silver density ~10.49 g/cm3, melting point
// 961.78 C (1234.93 K), boiling point 2162 C (2435 K), specific
// heat ~0.235 J/g/K, thermal conductivity ~429 W/m/K — the best
// of any pure metal (CRC Handbook). Silver is a noble metal: it
// does not react with water or dilute acid and does not rust, so
// it has no WATR/BRIN reaction and no plain ACID -> H2 branch.
// Its two real reactions here are tarnishing and hot concentrated
// acid attack. Tarnish is silver sulfide, formed with sulfur
// (in reality usually from trace H2S in air; there is no H2S
// element, so SULF stands in for the sulfur source):
//     2 Ag + S -> Ag2S
// (black silver sulfide; SOOT is used as the black-powder proxy —
// the same "black powder" convention as the ETHN soot reaction).
// Hot concentrated sulfuric acid dissolves silver:
//     2 Ag + 2 H2SO4 -> Ag2SO4 + SO2 + 2 H2O
// (textbook reaction; it needs hot concentrated acid, so the
// branch is gated on temperature > 373 K and is the slowest acid
// rate in the game, 1/300 — silver sits below hydrogen in the
// reactivity series). Silver sulfate has no element of its own,
// so SALT is used as the soluble-salt proxy, as for COPR.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SILV()
{
	Identifier = "DEFAULT_PT_SILV";
	Name = "SILV";
	Colour = 0xE8E8F0_rgb;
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

	// Silver ~10490 kg/m3.
	Weight = 147;

	// Real 429 W/m/K, clamped to 255: HeatConduct is unsigned
	// char (max 255). Still the joint-highest in the game, with
	// COPR, above IRON/GOLD at 251.
	HeatConduct = 255;
	Description = "Silver metal. Best thermal conductor in the game; noble — ignores water and dilute acid, tarnishes black with sulfur, dissolves only in hot concentrated acid.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1234.93f;
	HighTemperatureTransition = PT_LAVA; //@ SILV -> LAVA(SILV)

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
				// Tarnish: 2 Ag + S -> Ag2S (black silver
				// sulfide). Slow (1/200), as in reality. Both
				// particles become SOOT as a black-powder proxy
				// for Ag2S.
				if (TYP(r)==PT_SULF && sim->rng.chance(1, 200))
				{
					//@ SILV + SULF -> 2xSOOT (Ag2S tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// 2 Ag + 2 H2SO4 -> Ag2SO4 + SO2 + 2 H2O.
				// Only hot concentrated acid attacks silver
				// (gated on temp > 373 K) and it is the slowest
				// acid rate in the game (1/300). The SILV
				// particle becomes SALT (Ag2SO4 proxy) and the
				// ACID particle becomes SO2; the real 1:1
				// stoichiometry is compressed to 1:1 per
				// particle and the water is not tracked.
				// v0.21: 2 Ag + Cl2 -> 2 AgCl (chlorine tarnish
				// to the photographic salt AGCL; 1/100).
				else if (TYP(r)==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ SILV + CHLO -> AGCL + AGCL (silver chloride tarnish)
					sim->part_change_type(i,x,y,PT_AGCL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AGCL);
					return 0;
				}
				else if (TYP(r)==PT_ACID && parts[i].temp > 373.15f && sim->rng.chance(1, 300))
				{
					//@ SILV + ACID -> SALT + SO2 (Ag2SO4, hot conc. acid only)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
