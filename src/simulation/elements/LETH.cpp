#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// LETH — leather solid, tanned collagen protein.
//
// Real properties: density ~0.9 g/cm3, cp ~1.5
// J/g/K, k ~0.15 W/m/K, chars above ~300 C,
// smoulders rather than flames (materials
// references). ITH solid. Seeded (tanning of hides
// compressed out; no hide element). Tanning slows
// but does not stop decay: wet leather rots, acid
// gives red rot, ozone cracks it (as with rubber):
//     LETH (self) -> SOOT + AMMO spawn (protein
//     pyrolysis; 1/50 above 600 K)
//     LETH + O2 -> CO2 + NO2 (smouldering burn;
//     1/50 above 600 K)
//     LETH + ACID -> SALT + WATR (acid red rot;
//     1/200)
//     LETH + BASE -> SALT + WATR (hot alkaline
//     hydrolysis; 1/200 above 400 K)
//     LETH + WATR -> ASH + WATR (wet rot, water
//     unchanged, very slow; 1/500)
//     LETH + BLEA -> ASH + SALT (bleach damage;
//     1/100)
//     LETH + OZON -> ASH + O2 (ozone cracking, very
//     slow; 1/500)
// Deliberate non-reactions: BRIN (salt-curing
// preserves hides), TOLU/ACET cold (surface
// finishes aside, bulk resists brief contact).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LETH()
{
	Identifier = "DEFAULT_PT_LETH";
	Name = "LETH";
	Colour = 0x8A5A30_rgb;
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

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 20;

	HeatConduct = 1;
	Description = "Leather. Tanned collagen: rots when wet, red-rots in acid, cracks in ozone.";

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
		//@ LETH -> SOOT + AMMO (protein pyrolysis)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_AMMO);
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
				// LETH + O2 -> CO2 + NO2 (burning)
				if (rt==PT_O2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ LETH + O2 -> CO2 + NO2 (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// LETH + ACID -> SALT + WATR (acid red rot)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ LETH + ACID -> SALT + WATR (acid red rot)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LETH + BASE -> SALT + WATR (alkaline hydrolysis)
				else if (rt==PT_BASE && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ LETH + BASE -> SALT + WATR (alkaline hydrolysis)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.21: hot-water extraction of gelatin GELT
				// (collagen hydrolysis; 1/100 above 340 K —
				// below the 373 K boil, so liquid WATR can
				// reach the gate; cold water only rots, below).
				else if (rt==PT_WATR && parts[i].temp > 340.15f && sim->rng.chance(1, 100))
				{
					//@ LETH + WATR -> GELT + WATR (gelatin extraction)
					sim->part_change_type(i,x,y,PT_GELT);
					return 0;
				}
				// LETH + WATR -> ASH + WATR (wet rot)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ LETH + WATR -> ASH + WATR (wet rot)
					sim->part_change_type(i,x,y,PT_ASH);
					return 0;
				}
				// LETH + BLEA -> ASH + SALT (bleach damage)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ LETH + BLEA -> ASH + SALT (bleach damage)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LETH + OZON -> ASH + O2 (ozone cracking)
				else if (rt==PT_OZON && sim->rng.chance(1, 500))
				{
					//@ LETH + OZON -> ASH + O2 (ozone cracking)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// v0.21: historical Prussian-blue route —
				// protein calcined with potash gives
				// ferrocyanide, iron salt gives PRUS (both
				// intermediates compressed out; 1/100 above
				// 500 K — a deliberate window below LETH
				// pyrolysis (600 K) and PRUS decomposition
				// (600 K), since the real calcination product
				// is ferrocyanide and PRUS itself precipitates
				// cold; POTA melts at 1164 K, solid here).
				else if (rt==PT_POTA && parts[i].temp > 500.15f && sim->rng.chance(1, 100))
				{
					//@ LETH + POTA -> PRUS + SALT (Prussian blue route)
					sim->part_change_type(i,x,y,PT_PRUS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
