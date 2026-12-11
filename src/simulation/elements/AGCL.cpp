#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// AGCL — silver chloride powder (AgCl), the
// original photographic salt (salted paper,
// calotype). Density ~5.56 g/cm3, cp ~0.35 J/g/K,
// melts 455 C, Ksp ~1.8e-10 — famously insoluble
// in water and dilute acid (CRC Handbook). Light
// is its reagent: photolysis darkens it to metallic
// silver (the v0.21 system, HasDaylight proxy —
// open sky or adjacent PHOT, see
// RealisticChemistry.h section 22; in a sealed dark
// box it keeps). Fixer and ammonia dissolve it by
// complexing Ag+; the solubility ladder AGCL >
// AGBR > AGIO runs through every rate below.
// Formed by AGNO + chloride (AGNO.cpp, product
// upgraded from the ASH precipitate proxy) and by
// SILV + CHLO (SILV.cpp):
//     AGCL (daylight) -> SILV (photolysis,
//     halogen escapes untracked — spawning it
//     would let SILV + halogen re-form 2xAGCL
//     and double mass in daylight; 1/200 in daylight)
//     AGCL + THIO -> SALT + SALT (fixer complex;
//     1/20, fastest of the three halides)
//     AGCL + AMMO -> SALT + WATR (diamminesilver
//     dissolution; 1/20)
//     AGCL + BASE -> ASH + SALT (Ag2O proxy; 1/100)
//     AGCL + H2S -> SOOT + ACID (Ag2S tarnish; 1/50)
//     AGCL + ZINC -> SILV + SALT (cementation;
//     1/50, molten ZINC accepted)
//     AGCL + COPR -> SILV + CUSO (cementation,
//     slower; 1/200, molten COPR accepted)
//     AGCL + HQON -> SILV + ASH (developer
//     reduction, quinone proxy; 1/100)
// Deliberate non-reactions: WATR/BRIN/ACID
// (insoluble — the chloride test), OZON.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_AGCL()
{
	Identifier = "DEFAULT_PT_AGCL";
	Name = "AGCL";
	Colour = 0xF2F0E6_rgb;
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

	Weight = 56;

	HeatConduct = 1;
	Description = "Silver chloride. White photographic salt: darkens to silver in daylight, dissolves in fixer (THIO) and ammonia, ignores water and acid.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition/photolysis gates in
	// update() are reachable (no clean melt modelled
	// for photographic salts/proteins; v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;
	// AGCL -> SILV (photolysis in daylight, halogen escapes)
	if (sim->rng.chance(1, 200) && RealisticChemistry::HasDaylight(pmap, sim->photons, sim->bmap, x, y, [&elements](int rt) { return (elements[rt].Properties & TYPE_SOLID) != 0; }))
	{
		//@ AGCL -> SILV (photolysis in daylight, halogen escapes)
		sim->part_change_type(i,x,y,PT_SILV);
		return 0;
	}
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
				// AGCL + THIO -> SALT + SALT (fixer dissolves it)
				if (rt==PT_THIO && sim->rng.chance(1, 20))
				{
					//@ AGCL + THIO -> SALT + SALT (fixer dissolves it)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGCL + AMMO -> SALT + WATR (ammine complex)
				else if (rt==PT_AMMO && sim->rng.chance(1, 20))
				{
					//@ AGCL + AMMO -> SALT + WATR (ammine complex)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// AGCL + BASE -> ASH + SALT (silver oxide proxy)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ AGCL + BASE -> ASH + SALT (silver oxide proxy)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGCL + H2S -> SOOT + ACID (sulfide tarnish)
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ AGCL + H2S -> SOOT + ACID (sulfide tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// AGCL + ZINC -> SILV + SALT (cementation)
				else if ((rt==PT_ZINC || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ZINC)) && sim->rng.chance(1, 50))
				{
					//@ AGCL + ZINC -> SILV + SALT (cementation)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGCL + COPR -> SILV + CUSO (cementation)
				else if ((rt==PT_COPR || (rt==PT_LAVA && parts[ID(r)].ctype==PT_COPR)) && sim->rng.chance(1, 200))
				{
					//@ AGCL + COPR -> SILV + CUSO (cementation)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CUSO);
					return 0;
				}
				// AGCL + HQON -> SILV + ASH (developer reduction)
				else if (rt==PT_HQON && sim->rng.chance(1, 100))
				{
					//@ AGCL + HQON -> SILV + ASH (developer reduction)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
