#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// AGBR — silver bromide powder (AgBr), the
// gelatin-emulsion salt of photographic film.
// Density ~6.47 g/cm3, cp ~0.27 J/g/K, melts
// 432 C, Ksp ~5e-13 — ~30x less soluble than AGCL
// (CRC Handbook), and the most light-sensitive of
// the three halides here, which is why film uses
// it. Formed by SILV + BROM (BROM.cpp) or coated
// into FILM with GELT (GELT.cpp):
//     AGBR (daylight) -> SILV (photolysis,
//     halogen escapes untracked — spawning it
//     would let SILV + halogen re-form 2xAGBR
//     and double mass in daylight; 1/100 in daylight, fastest)
//     AGBR + THIO -> SALT + SALT (fixer; 1/50)
//     AGBR + AMMO -> SALT + WATR (ammine attack
//     barely works; 1/500)
//     AGBR + BASE -> ASH + SALT (Ag2O proxy; 1/200)
//     AGBR + H2S -> SOOT + ACID (Ag2S tarnish; 1/50)
//     AGBR + ZINC -> SILV + SALT (cementation;
//     1/50, molten ZINC accepted)
//     AGBR + HQON -> SILV + ASH (developer
//     reduction; 1/50, the film-developing step)
//     AGBR + SULF -> SOOT + SO2 (sulfur
//     sensitisation overshoot / tarnish; 1/200
//     above 400 K, SULF is ITH)
// Deliberate non-reactions: WATR/BRIN/ACID
// (insoluble), OZON. Dark storage keeps it: the
// daylight branch needs open sky or adjacent PHOT.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_AGBR()
{
	Identifier = "DEFAULT_PT_AGBR";
	Name = "AGBR";
	Colour = 0xE8D9A0_rgb;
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

	Weight = 65;

	HeatConduct = 1;
	Description = "Silver bromide. The film emulsion salt: most light-sensitive halide here, fixed by THIO, barely touched by ammonia.";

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
	// AGBR -> SILV (photolysis in daylight, halogen escapes)
	if (sim->rng.chance(1, 100) && RealisticChemistry::HasDaylight(pmap, sim->photons, sim->bmap, x, y, [&elements](int rt) { return (elements[rt].Properties & TYPE_SOLID) != 0; }))
	{
		//@ AGBR -> SILV (photolysis in daylight, halogen escapes)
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
				// AGBR + THIO -> SALT + SALT (fixer dissolves it)
				if (rt==PT_THIO && sim->rng.chance(1, 50))
				{
					//@ AGBR + THIO -> SALT + SALT (fixer dissolves it)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGBR + AMMO -> SALT + WATR (ammine barely works)
				else if (rt==PT_AMMO && sim->rng.chance(1, 500))
				{
					//@ AGBR + AMMO -> SALT + WATR (ammine barely works)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// AGBR + BASE -> ASH + SALT (silver oxide proxy)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ AGBR + BASE -> ASH + SALT (silver oxide proxy)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGBR + H2S -> SOOT + ACID (sulfide tarnish)
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ AGBR + H2S -> SOOT + ACID (sulfide tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// AGBR + ZINC -> SILV + SALT (cementation)
				else if ((rt==PT_ZINC || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ZINC)) && sim->rng.chance(1, 50))
				{
					//@ AGBR + ZINC -> SILV + SALT (cementation)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGBR + HQON -> SILV + ASH (developer reduction)
				else if (rt==PT_HQON && sim->rng.chance(1, 50))
				{
					//@ AGBR + HQON -> SILV + ASH (developer reduction)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// AGBR + SULF -> SOOT + SO2 (sulfur tarnish)
				else if (rt==PT_SULF && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ AGBR + SULF -> SOOT + SO2 (sulfur tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
