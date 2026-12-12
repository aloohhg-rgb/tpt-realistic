#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// AGNO — silver nitrate powder (AgNO3).
//
// Real properties: density ~4.35 g/cm3, melting point
// 209.7 C (483 K), decomposes above ~440 C (713 K),
// specific heat ~0.55 J/g/K approx., very soluble
// (CRC Handbook; NIST Chemistry WebBook). v0.14 system
// deepening (precipitation / qualitative analysis):
// insoluble products become ASH (the white/pale
// precipitate proxy) while soluble salts stay SALT, so
// the classic test-tube tests read directly off the
// scene. The powder parcel stands for the solution
// (dissolving to SALT would erase its identity, so it
// is compressed out — the BACL convention).
//     AgNO3 + NaCl -> AgCl(s) + NaNO3 (AGNO becomes ASH,
//     the SALT parcel is the soluble nitrate and is
//     unchanged; 1/10 — the chloride test)
//     2 AgNO3 + CaCl2 -> 2 AgCl(s) + Ca(NO3)2
//     (ASH + SALT; 1/10)
//     Displacement (reactivity series): Cu, Zn (solid
//     or molten LAVA forms accepted) reduce Ag+ to
//     silver metal — COPR 1/20 gives SILV + CUSO (the
//     blue solution), ZINC 1/20 gives SILV + SALT.
//     2 AgNO3 + 2 NaOH -> Ag2O(s) + 2 NaNO3 + H2O
//     (ASH + SALT, brown oxide compressed to ASH; 1/20)
//     Tollens' test compressed (the ammonia complex is
//     omitted): glucose reduces Ag+ to a silver mirror
//     (SILV + CO2; 1/50).
//     2 AgNO3 + H2S -> Ag2S(s) + 2 HNO3 (SOOT + ACID —
//     black sulfide, tarnish chemistry; 1/20).
// No loop risk: ASH, SALT, SILV, CUSO, CO2, SOOT and
// ACID never become AGNO.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_AGNO()
{
	Identifier = "DEFAULT_PT_AGNO";
	Name = "AGNO";
	Colour = 0xF0F0F4_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.08f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.2f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 44;

	HeatConduct = 1;
	Description = "Silver nitrate. Precipitates white silver chloride with chlorides; copper and zinc displace silver metal.";

	Properties = TYPE_PART | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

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
				// AGNO + SALT -> AGCL + SALT (AgCl precipitate, chloride test; v0.21 product upgrade from ASH proxy)
				if (rt==PT_SALT && sim->rng.chance(1, 10))
				{
					//@ AGNO + SALT -> AGCL + SALT (AgCl precipitate, chloride test)
					sim->part_change_type(i,x,y,PT_AGCL);
					return 0;
				}
				// AGNO + CACL -> AGCL + SALT (AgCl precipitate; v0.21 product upgrade)
				else if (rt==PT_CACL && sim->rng.chance(1, 10))
				{
					//@ AGNO + CACL -> AGCL + SALT (AgCl precipitate)
					sim->part_change_type(i,x,y,PT_AGCL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGNO + COPR -> SILV + CUSO (displacement)
				else if ((rt==PT_COPR || (rt==PT_LAVA && parts[ID(r)].ctype==PT_COPR)) && sim->rng.chance(1, 20))
				{
					//@ AGNO + COPR -> SILV + CUSO (displacement)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CUSO);
					return 0;
				}
				// AGNO + ZINC -> SILV + SALT (displacement)
				else if ((rt==PT_ZINC || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ZINC)) && sim->rng.chance(1, 20))
				{
					//@ AGNO + ZINC -> SILV + SALT (displacement)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGNO + BASE -> ASH + SALT (silver oxide precipitate)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ AGNO + BASE -> ASH + SALT (silver oxide precipitate)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGNO + GLUC -> SILV + CO2 (Tollens silver mirror)
				else if (rt==PT_GLUC && sim->rng.chance(1, 50))
				{
					//@ AGNO + GLUC -> SILV + CO2 (Tollens silver mirror)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// AGNO + H2S -> SOOT + ACID (black silver sulfide)
				else if (rt==PT_H2S && sim->rng.chance(1, 20))
				{
					//@ AGNO + H2S -> SOOT + ACID (black silver sulfide)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
			}
		}
	}
	// v0.35 cross reaction: Mercury reduces silver nitrate to metallic silver; mercury nitrate solution (BRIN proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MERC) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ AGNO + MERC -> SILV + BRIN
				sim->part_change_type(i,x,y,PT_SILV);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Silver nitrate precipitates white silver chloride from saltwater, leaving brine.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SLTW) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ AGNO + SLTW -> AGCL + BRIN
				sim->part_change_type(i,x,y,PT_AGCL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
				return 0;
			}
		}
	}
	return 0;
}
