#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// WOOL — wool fibre solid, keratin protein
// (sulfur-rich: cystine disulfide crosslinks).
//
// Real properties: fibre density ~1.3 g/cm3, cp
// ~1.36 J/g/K, k ~0.04 W/m/K assembly, decomposes
// ~300 C, flame-resistant (high ignition
// temperature, smoulders rather than flames)
// (textile references). ITH solid. Seeded (grown
// on sheep). Fibre identity is the mirror image
// of cotton: wool resists acid (acid dyeing) but
// alkali and chlorine bleach destroy it — the
// classic fibre-identification tests:
//     WOOL (self) -> SOOT + AMMO spawn (protein
//     pyrolysis, nitrogen as ammonia; 1/50 >550 K)
//     WOOL + O2 -> CO2 + SO2 (burning; keratin
//     sulfur leaves as SO2, the burnt-hair smell;
//     1/50 above 600 K)
//     WOOL + BASE -> SALT + WATR (alkaline
//     dissolution; 1/50)
//     WOOL + BLEA -> ASH + SALT (chlorine bleach
//     destroys wool, fastest; 1/20)
//     WOOL + CHLO -> ASH + ACID (chlorination
//     damage; 1/50)
//     WOOL + HSO4 -> SOOT + SO2 (hot concentrated
//     acid charring; 1/200 above 400 K)
//     WOOL + WTRV -> OIL + AMMO (steam hydrolysis
//     of keratin; 1/200 above 400 K)
// Deliberate non-reactions: cold ACID (acid
// dyeing), WATR (felts, does not dissolve), BRIN.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_WOOL()
{
	Identifier = "DEFAULT_PT_WOOL";
	Name = "WOOL";
	Colour = 0xE8DCC0_rgb;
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

	Weight = 17;

	HeatConduct = 1;
	Description = "Wool fibre. Keratin protein: dissolved by alkali and bleach, resists acid, smoulders.";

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
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 50))
	{
		//@ WOOL -> SOOT + AMMO (protein pyrolysis)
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
				// WOOL + O2 -> CO2 + SO2 (burning, keratin sulfur)
				if (rt==PT_O2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ WOOL + O2 -> CO2 + SO2 (burning, keratin sulfur)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// WOOL + BASE -> SALT + WATR (alkaline dissolution)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ WOOL + BASE -> SALT + WATR (alkaline dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.28: keratin is cystine-rich; second BASE branch
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ WOOL + BASE -> CYST + BRIN (keratin alkaline hydrolysis, cysteine)
					sim->part_change_type(i,x,y,PT_CYST);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// v0.29: keratin hydrolysis yields valine; third BASE branch
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ WOOL + BASE -> VALN + BRIN (keratin alkaline hydrolysis, valine)
					sim->part_change_type(i,x,y,PT_VALN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// WOOL + BLEA -> ASH + SALT (bleach destroys wool)
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ WOOL + BLEA -> ASH + SALT (bleach destroys wool)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// WOOL + CHLO -> ASH + ACID (chlorination damage)
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ WOOL + CHLO -> ASH + ACID (chlorination damage)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// WOOL + HSO4 -> SOOT + SO2 (acid charring)
				else if (rt==PT_HSO4 && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ WOOL + HSO4 -> SOOT + SO2 (acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// WOOL + WATR -> LANO + WOOL (lanolin scouring, v0.25; wool kept)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ WOOL + WATR -> LANO + WOOL (lanolin scouring)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_LANO);
					return 0;
				}
				// WOOL + WTRV -> OIL + AMMO (steam hydrolysis)
				else if (rt==PT_WTRV && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ WOOL + WTRV -> OIL + AMMO (steam hydrolysis)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AMMO);
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Permanganate oxidises wool keratin, itself reduced to manganese dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PERM) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ WOOL + PERM -> DYST + MNDX
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MNDX);
				return 0;
			}
		}
	}
	return 0;
}
