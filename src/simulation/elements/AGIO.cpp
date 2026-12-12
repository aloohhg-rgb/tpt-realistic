#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// AGIO — silver iodide powder (AgI), daguerreotype
// sensitiser and cloud-seeding salt. Density
// ~5.68 g/cm3, cp ~0.24 J/g/K, melts 558 C,
// Ksp ~8e-17 — the least soluble silver halide by
// orders of magnitude (CRC Handbook), so fixer
// crawls and ammonia does nothing at all. Formed
// by SILV + IODN (IODN.cpp, iodine tarnish):
//     AGIO (daylight) -> SILV (photolysis,
//     halogen escapes untracked — spawning it
//     would let SILV + halogen re-form 2xAGIO
//     and double mass in daylight; 1/500 in daylight, slowest)
//     AGIO + THIO -> SALT + SALT (fixer, barely;
//     1/500)
//     AGIO + H2S -> SOOT + ACID (Ag2S tarnish; 1/50)
//     AGIO + ZINC -> SILV + SALT (cementation;
//     1/100, molten ZINC accepted)
//     AGIO + HQON -> SILV + ASH (developer
//     reduction, slow; 1/200)
//     AGIO + BLEA -> SALT + SALT (oxidising bleach
//     solubilises it; 1/200)
//     AGIO (self) -> SILV (thermal decomposition,
//     iodine escapes untracked; 1/100 above 1100 K)
// Deliberate non-reactions: AMMO (the textbook
// distinction from AGCL), WATR/BRIN/ACID, BASE.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_AGIO()
{
	Identifier = "DEFAULT_PT_AGIO";
	Name = "AGIO";
	Colour = 0xE8D878_rgb;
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

	Weight = 57;

	HeatConduct = 1;
	Description = "Silver iodide. Least soluble, least light-sensitive halide: fixer and ammonia almost fail on it; cloud-seeding salt.";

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
	// AGIO -> SILV (photolysis in daylight, halogen escapes)
	if (sim->rng.chance(1, 500) && RealisticChemistry::HasDaylight(pmap, sim->photons, sim->bmap, x, y, [&elements](int rt) { return (elements[rt].Properties & TYPE_SOLID) != 0; }))
	{
		//@ AGIO -> SILV (photolysis in daylight, halogen escapes)
		sim->part_change_type(i,x,y,PT_SILV);
		return 0;
	}
	// AGIO -> SILV (thermal decomposition, iodine escapes)
	if (parts[i].temp > 1100.15f && sim->rng.chance(1, 100))
	{
		//@ AGIO -> SILV (thermal decomposition, iodine escapes)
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
				// AGIO + THIO -> SALT + SALT (fixer barely works)
				if (rt==PT_THIO && sim->rng.chance(1, 500))
				{
					//@ AGIO + THIO -> SALT + SALT (fixer barely works)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGIO + H2S -> SOOT + ACID (sulfide tarnish)
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ AGIO + H2S -> SOOT + ACID (sulfide tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// AGIO + ZINC -> SILV + SALT (cementation)
				else if ((rt==PT_ZINC || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ZINC)) && sim->rng.chance(1, 100))
				{
					//@ AGIO + ZINC -> SILV + SALT (cementation)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AGIO + HQON -> SILV + ASH (developer reduction)
				else if (rt==PT_HQON && sim->rng.chance(1, 200))
				{
					//@ AGIO + HQON -> SILV + ASH (developer reduction)
					sim->part_change_type(i,x,y,PT_SILV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// AGIO + BLEA -> SALT + SALT (bleach solubilises it)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ AGIO + BLEA -> SALT + SALT (bleach solubilises it)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Silver iodide cloud-seeding nuclei freeze fog droplets to snow; AgI remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_FOG) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ AGIO + FOG -> AGIO + SNOW
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SNOW);
				return 0;
			}
		}
	}
	return 0;
}
