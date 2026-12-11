#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// COTT — cotton fibre solid, ~90% cellulose.
//
// Real properties: fibre density ~1.54 g/cm3
// (bulk cloth far lower), cp ~1.3 J/g/K, k ~0.04
// W/m/K for the fibre assembly, decomposes
// ~300 C, ignites readily (textile references).
// ITH solid. Seeded: cotton is grown, not
// synthesised (RUBR/FELS precedent). Its fibre
// identity is the classic textile test: cotton
// survives alkali (mercerisation even strengthens
// it) but acid tenders it and bleach over-oxidises
// it back toward pulp:
//     COTT (self) -> SOOT + WTRV spawn (pyrolysis;
//     1/50 above 600 K)
//     COTT + O2 -> CO2 + WTRV (burning; 1/50 >550 K)
//     COTT + ACID -> GLUC + WATR (acid tendering/
//     hydrolysis; 1/50)
//     COTT + HNO3 -> SOOT + NO2 (hot oxidising-acid
//     degradation; 1/200 above 400 K — nitration
//     to nitrocellulose is deliberately NOT
//     modelled, GLYC-nitration precedent)
//     COTT + BLEA -> CELL + WATR (over-bleaching
//     damage to pulp; 1/100)
//     COTT + CHLO -> CELL + ACID (chlorine-bleach
//     damage, slower; 1/200)
//     COTT + PERM -> ASH + SALT (permanganate
//     oxidation; 1/100)
// Deliberate non-reactions: BASE (alkali-proof —
// the point of mercerisation), WATR (absorbs and
// swells, does not dissolve), BRIN.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_COTT()
{
	Identifier = "DEFAULT_PT_COTT";
	Name = "COTT";
	Colour = 0xFAF6EE_rgb;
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

	Flammable = 25;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 16;

	HeatConduct = 1;
	Description = "Cotton fibre. Nearly pure cellulose: alkali-proof, acid-tendered, bleach-damaged.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition gates in update() are
	// reachable (no clean melt for natural polymers).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 50))
	{
		//@ COTT -> SOOT + WTRV (pyrolysis)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_WTRV);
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
				// COTT + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 50))
				{
					//@ COTT + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// COTT + ACID -> GLUC + WATR (acid tendering)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ COTT + ACID -> GLUC + WATR (acid tendering)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// COTT + HNO3 -> SOOT + NO2 (oxidising acid)
				else if (rt==PT_HNO3 && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ COTT + HNO3 -> SOOT + NO2 (oxidising acid)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// COTT + BLEA -> CELL + WATR (over-bleaching)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ COTT + BLEA -> CELL + WATR (over-bleaching)
					sim->part_change_type(i,x,y,PT_CELL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// COTT + CHLO -> CELL + ACID (chlorine damage)
				else if (rt==PT_CHLO && sim->rng.chance(1, 200))
				{
					//@ COTT + CHLO -> CELL + ACID (chlorine damage)
					sim->part_change_type(i,x,y,PT_CELL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// COTT + PERM -> ASH + SALT (permanganate oxidation)
				else if (rt==PT_PERM && sim->rng.chance(1, 100))
				{
					//@ COTT + PERM -> ASH + SALT (permanganate oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
