#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BISM — bismuth metal (Bi).
//
// Real properties: bismuth density ~9.78 g/cm3, melting point
// 271.4 C (544.59 K), boiling point 1564 C (1837 K), specific
// heat ~0.122 J/g/K, thermal conductivity ~7.97 W/m/K (CRC
// Handbook; NIST Chemistry WebBook). Bismuth is the heavy metal
// that breaks the pattern: dense, brittle, pink-tinged, and
// unusually non-toxic for its neighbours in the periodic table
// (the active ingredient of the pink stomach remedy). It is one
// of the few elements that expands on freezing, like water —
// the engine has no per-element freezing-expansion model, so
// that trait is documented here rather than modelled. Bismuth
// burns in chlorine:
//     2 Bi + 3 Cl2 -> 2 BiCl3
// (both particles become SALT as a BiCl3 proxy; 1/50 — the
// real 2:3 stoichiometry is compressed to 1:1 per particle).
// With sulfur it makes bismuth(III) sulfide:
//     2 Bi + 3 S -> Bi2S3
// (both particles become SOOT as a dark-sulfide proxy — the
// SILV + SULF -> 2xSOOT tarnish precedent, Bi2S3 being a
// brown-black solid; 1/100). Hot bismuth oxidises in air:
//     4 Bi + 3 O2 -> 2 Bi2O3
// (both particles become ASH as a pale-powder proxy for Bi2O3;
// gate 500.15 K, just below the 544.59 K melt — a gate above
// the melt would be unreachable for solid BISM, the v0.6
// lesson; 1/50). Deliberate non-reactions, both real: bismuth
// does NOT react with water, and it does NOT dissolve in dilute
// acid — it sits below hydrogen in the reactivity series, like
// COPR (it needs oxidising nitric acid, for which no element
// exists), so there is deliberately no WATR or ACID reaction.
// No loop risk: SALT, SOOT and ASH never turn back into BISM.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BISM()
{
	Identifier = "DEFAULT_PT_BISM";
	Name = "BISM";
	Colour = 0xE0C8C8_rgb;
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

	// Bismuth ~9780 kg/m3.
	Weight = 137;

	HeatConduct = 8;
	Description = "Bismuth metal. Dense, brittle, pink-tinged heavy metal; burns in chlorine, forms black sulfide with sulfur, oxidises when hot; inert to water and dilute acid.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 544.59f;
	HighTemperatureTransition = PT_LAVA; //@ BISM -> LAVA(BISM)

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
				// 2 Bi + 3 Cl2 -> 2 BiCl3. Both particles
				// become SALT (BiCl3 proxy).
				if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ BISM + CHLO -> 2xSALT (BiCl3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 Bi + 3 S -> Bi2S3. Both particles become
				// SOOT as a dark-sulfide proxy (the SILV
				// tarnish precedent).
				else if (rt==PT_SULF && sim->rng.chance(1, 100))
				{
					//@ BISM + SULF -> 2xSOOT (Bi2S3)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Hot oxidation: 4 Bi + 3 O2 -> 2 Bi2O3. Both
				// particles become ASH as a pale-powder proxy
				// for the oxide. Gate 500.15 K, just below the
				// 544.59 K melt: a gate above the melt would be
				// unreachable for solid BISM.
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ BISM + O2 -> 2xASH (Bi2O3)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
