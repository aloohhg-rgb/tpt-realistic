#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// TEFL — PTFE solid, (CF2CF2)n, Teflon (non-stick
// coatings, seals, labware).
//
// Real properties: density ~2.2 g/cm3, cp ~1.0
// J/g/K, k ~0.25 W/m/K, melts ~327 C, decomposes
// above ~500 C to toxic fluorocarbon vapour
// (polymer references). ITH solid (POLY precedent),
// Flammable 0. Formed by the compressed ETHN +
// FLUO fluorination/polymerisation chain (ETHN.cpp,
// violent in reality). The C-F sheath makes it the
// inert end member of the polymer family: acid,
// alkali, solvents, ozone and even FLUO leave it
// alone; only alkali metals (sodium etching, the
// industrial surface treatment), molten alkali,
// hot reducing metals and decomposition heat work:
//     TEFL (self) -> GAS + ACID spawn (thermal
//     decomposition, toxic vapour proxy; 1/100
//     above 800 K)
//     TEFL + SODM -> SALT + ASH (sodium etching
//     defluorination; 1/20)
//     TEFL + POTA -> SALT + ASH (potassium etching;
//     1/20)
//     TEFL + MAGN -> SALT + ASH (hot Mg reduction;
//     1/50 above 700 K)
//     TEFL + ALUM/LAVA(ALUM) -> SALT + ALOX (hot Al
//     reduction; 1/50 above 900 K, molten accepted)
//     TEFL + BASE -> SALT + ASH (molten alkali, very
//     slow; 1/500 above 700 K)
//     TEFL + H2 -> ASH + ACID (hot hydro-
//     defluorination, very slow; 1/500 above 800 K)
// Deliberate non-reactions: ACID/HSO4/HNO3/BASE
// cold, TOLU/ACET, OZON, FLUO, O2 below 800 K —
// the point of PTFE. No loop risk.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_TEFL()
{
	Identifier = "DEFAULT_PT_TEFL";
	Name = "TEFL";
	Colour = 0xF8F8F8_rgb;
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
	Meltable = 0;
	Hardness = 1;

	Weight = 44;

	HeatConduct = 1;
	Description = "PTFE (Teflon). The inert plastic: only alkali metals, molten alkali and extreme heat attack it.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition gates in update() are
	// reachable (softening/melting not modelled).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 800.15f && sim->rng.chance(1, 100))
	{
		//@ TEFL -> GAS + ACID (decomposition)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_ACID);
				break;
			}
		}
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
				// TEFL + SODM -> SALT + ASH (sodium etching)
				if (rt==PT_SODM && sim->rng.chance(1, 20))
				{
					//@ TEFL + SODM -> SALT + ASH (sodium etching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// TEFL + POTA -> SALT + ASH (potassium etching)
				else if (rt==PT_POTA && sim->rng.chance(1, 20))
				{
					//@ TEFL + POTA -> SALT + ASH (potassium etching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// TEFL + MAGN -> SALT + ASH (Mg reduction)
				else if (rt==PT_MAGN && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ TEFL + MAGN -> SALT + ASH (Mg reduction)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// TEFL + ALUM -> SALT + ALOX (Al reduction)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ TEFL + ALUM -> SALT + ALOX (Al reduction)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ALOX);
					return 0;
				}
				// TEFL + BASE -> SALT + ASH (molten alkali)
				else if (rt==PT_BASE && parts[i].temp > 700.15f && sim->rng.chance(1, 500))
				{
					//@ TEFL + BASE -> SALT + ASH (molten alkali)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// TEFL + H2 -> ASH + ACID (hydrodefluorination)
				else if (rt==PT_H2 && parts[i].temp > 800.15f && sim->rng.chance(1, 500))
				{
					//@ TEFL + H2 -> ASH + ACID (hydrodefluorination)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
			}
		}
	}
	return 0;
}
