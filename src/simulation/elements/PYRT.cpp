#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// PYRT — pyrite powder (FeS2, fool's gold).
//
// Real properties: density ~5.01 g/cm3, specific heat
// ~0.52 J/g/K approx., decomposes from ~600 C (873 K)
// (CRC Handbook; NIST Chemistry WebBook). The most
// common sulfide mineral; roasting it was a historical
// source of SO2 for sulfuric acid, and its weathering
// drives acid mine drainage. ITH (the THIO pattern):
// roasting and hot-acid gates live in update().
//     4 FeS2 + 11 O2 -> 2 Fe2O3 + 8 SO2 (compressed 1:1;
//     PYRT becomes FERO, O2 becomes SO2; 1/20 above
//     700 K — roasting)
//     Oxidising acids dissolve it releasing SO2:
//     HNO3 1/50 and hot HSO4 1/100 above 450 K
//     (both SALT + SO2, iron sulfate/nitrate proxy).
//     Weathering oxidisers attack it at ambient
//     temperature (acid mine drainage): PERM 1/50
//     (RUST + SALT), HPOX 1/50 (RUST + ACID — the
//     Fenton-like step that generates acid), BLEA 1/50
//     (RUST + SALT). Deliberate non-reaction: cold
//     dilute ACID barely touches pyrite (unlike FESU —
//     the contrast is the lesson). No loop risk: FERO,
//     SO2, SALT, RUST and ACID never become PYRT.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PYRT()
{
	Identifier = "DEFAULT_PT_PYRT";
	Name = "PYRT";
	Colour = 0xCFC08A_rgb;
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

	Weight = 50;

	HeatConduct = 1;
	Description = "Pyrite (fool's gold, FeS2). Roasts to iron oxide and SO2; weathering drives acid mine drainage.";

	Properties = TYPE_PART | PROP_NEUTPASS;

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
				// PYRT + O2 -> FERO + SO2 (roasting)
				if (rt==PT_O2 && parts[i].temp > 700.15f && sim->rng.chance(1, 20))
				{
					//@ PYRT + O2 -> FERO + SO2 (roasting)
					sim->part_change_type(i,x,y,PT_FERO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// PYRT + HNO3 -> SALT + SO2 (oxidative dissolution)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ PYRT + HNO3 -> SALT + SO2 (oxidative dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// PYRT + FLUO -> SALT + SO2
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ PYRT + FLUO -> SALT + SO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					parts[i].temp = std::min(parts[i].temp + 60.0f, 500.0f);
					return 0;
				}
				// PYRT + HSO4 -> SALT + SO2 (hot acid)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ PYRT + HSO4 -> SALT + SO2 (hot acid)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// PYRT + PERM -> RUST + SALT (weathering oxidation)
				else if (rt==PT_PERM && sim->rng.chance(1, 50))
				{
					//@ PYRT + PERM -> RUST + SALT (weathering oxidation)
					sim->part_change_type(i,x,y,PT_RUST);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PYRT + HPOX -> RUST + ACID (acid mine drainage)
				else if (rt==PT_HPOX && sim->rng.chance(1, 50))
				{
					//@ PYRT + HPOX -> RUST + ACID (acid mine drainage)
					sim->part_change_type(i,x,y,PT_RUST);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// PYRT + BLEA -> RUST + SALT
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ PYRT + BLEA -> RUST + SALT
					sim->part_change_type(i,x,y,PT_RUST);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
