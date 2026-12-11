#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PORC — porcelain (vitrified kaolin-feldspar-
// quartz ceramic).
//
// Real properties: density ~2.4 g/cm3, cp ~0.8
// J/g/K, k ~1.5 W/m/K, softens/melts ~1600 C
// (ceramic references). Formed by firing KAOL
// (1400 K, or 1200 K fluxed with FELS). The
// vitrified body is chemically inert to ordinary
// acid, brine and water — laboratory porcelain —
// and fails only to HF, fluorine, molten alkali,
// hot slag, hot chlorine, and thermal shock:
//     PORC + HFAC -> SALT + ASH (1/50)
//     PORC + FLUO -> 2xSALT (1/20)
//     PORC + BASE -> ASH + SALT (hot alkali attack;
//     1/200 above 600 K, below the 1873 K melt)
//     PORC + HSO4 -> ASH + SO2 (hot conc. acid,
//     very slow; 1/500 above 500 K)
//     PORC + WATR -> BGLA + WTRV (thermal shock:
//     hot porcelain quenched in water cracks;
//     1/20 above 800 K)
//     PORC + CAO -> CNCR + ASH (lime slag attack;
//     1/100 above 1300 K)
//     PORC + CHLO -> SALT + ASH (hot chlorination;
//     1/200 above 1000 K)
// Deliberate non-reactions: cold ACID/BRIN/WATR/
// O2 (already fired oxide). No loop risk.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PORC()
{
	Identifier = "DEFAULT_PT_PORC";
	Name = "PORC";
	Colour = 0xF4F6F8_rgb;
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
	Hardness = 1;

	Weight = 60;

	HeatConduct = 2;
	Description = "Porcelain. Vitrified ceramic: resists acid and brine, only HF, hot alkali and thermal shock harm it.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1873.15f;
	HighTemperatureTransition = PT_LAVA; //@ PORC -> LAVA(PORC)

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
				// PORC + HFAC -> SALT + ASH (HF attack)
				if (rt==PT_HFAC && sim->rng.chance(1, 50))
				{
					//@ PORC + HFAC -> SALT + ASH (HF attack)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// PORC + FLUO -> 2xSALT (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ PORC + FLUO -> 2xSALT (fluorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PORC + BASE -> ASH + SALT (hot alkali attack)
				else if (rt==PT_BASE && parts[i].temp > 600.15f && sim->rng.chance(1, 200))
				{
					//@ PORC + BASE -> ASH + SALT (hot alkali attack)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PORC + HSO4 -> ASH + SO2 (hot acid, very slow)
				else if (rt==PT_HSO4 && parts[i].temp > 500.15f && sim->rng.chance(1, 500))
				{
					//@ PORC + HSO4 -> ASH + SO2 (hot acid, very slow)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// PORC + WATR -> BGLA + WTRV (thermal shock)
				else if (rt==PT_WATR && parts[i].temp > 800.15f && sim->rng.chance(1, 20))
				{
					//@ PORC + WATR -> BGLA + WTRV (thermal shock)
					sim->part_change_type(i,x,y,PT_BGLA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// PORC + CAO -> CNCR + ASH (lime slag attack)
				else if (rt==PT_CAO && parts[i].temp > 1300.15f && sim->rng.chance(1, 100))
				{
					//@ PORC + CAO -> CNCR + ASH (lime slag attack)
					sim->part_change_type(i,x,y,PT_CNCR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// PORC + CHLO -> SALT + ASH (hot chlorination)
				else if (rt==PT_CHLO && parts[i].temp > 1000.15f && sim->rng.chance(1, 200))
				{
					//@ PORC + CHLO -> SALT + ASH (hot chlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
