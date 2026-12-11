#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ZROC — zirconia (ZrO2), refractory ceramic and
// the oxide scale on zirconium cladding.
//
// Real properties: density ~5.68 g/cm3, cp ~0.46
// J/g/K, k ~2 W/m/K (why it is a thermal-barrier
// coating), melts 2715 C (CRC Handbook). Formed
// in ZIRC.cpp: ZIRC + O2 / WTRV hot now yield real
// ZROC instead of the old ASH proxy. Already fully
// oxidised, so O2/WATR/cold ACID do nothing; it
// yields only to HF, hot concentrated acid/alkali,
// chlorination and carbothermal/aluminothermic
// reduction back to ZIRC:
//     ZROC + HFAC -> SALT + WATR (1/50)
//     ZROC + HSO4 -> SALT + SO2 (1/100 above 600 K)
//     ZROC + CAO -> ZROC + ASH (calcia-stabilised
//     zirconia: lime incorporated, ZROC unchanged;
//     1/100 above 1400 K)
//     ZROC + GRPH/COAL -> ZIRC + CMON (carbothermal
//     reduction; 1/100 above 1800 K)
//     ZROC + CHLO -> SALT + O2 (chlorination,
//     carbon compressed in; 1/100 above 900 K)
//     ZROC + BASE -> ASH + SALT (alkali fusion;
//     1/200 above 700 K)
//     ZROC + ALUM/LAVA(ALUM) -> ZIRC + ALOX
//     (aluminothermic; 1/100 above 1800 K, molten
//     aluminium accepted — ALUM melts at 933 K)
// All gates below the 2988 K melt. ZIRC re-oxidises
// to ZROC only hot and in O2/steam: a real,
// energy-costly cycle, not a free loop.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ZROC()
{
	Identifier = "DEFAULT_PT_ZROC";
	Name = "ZROC";
	Colour = 0xEDE6DA_rgb;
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

	Weight = 90;

	HeatConduct = 3;
	Description = "Zirconia refractory. Melts at 2715 C; inert except to HF, hot acid/alkali and reduction.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 2988.15f;
	HighTemperatureTransition = PT_LAVA; //@ ZROC -> LAVA(ZROC)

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
				// ZROC + HFAC -> SALT + WATR (HF dissolution)
				if (rt==PT_HFAC && sim->rng.chance(1, 50))
				{
					//@ ZROC + HFAC -> SALT + WATR (HF dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ZROC + HSO4 -> SALT + SO2 (hot conc. acid)
				else if (rt==PT_HSO4 && parts[i].temp > 600.15f && sim->rng.chance(1, 100))
				{
					//@ ZROC + HSO4 -> SALT + SO2 (hot conc. acid)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// ZROC + CAO -> ZROC + ASH (calcia stabilisation)
				else if (rt==PT_CAO && parts[i].temp > 1400.15f && sim->rng.chance(1, 100))
				{
					//@ ZROC + CAO -> ZROC + ASH (calcia stabilisation)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// ZROC + GRPH -> ZIRC + CMON (carbothermal reduction)
				else if ((rt==PT_GRPH || rt==PT_COAL) && parts[i].temp > 1800.15f && sim->rng.chance(1, 100))
				{
					//@ ZROC + GRPH -> ZIRC + CMON (carbothermal reduction)
					sim->part_change_type(i,x,y,PT_ZIRC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CMON);
					return 0;
				}
				// ZROC + CHLO -> SALT + O2 (chlorination)
				else if (rt==PT_CHLO && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ ZROC + CHLO -> SALT + O2 (chlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// ZROC + BASE -> ASH + SALT (alkali fusion)
				else if (rt==PT_BASE && parts[i].temp > 700.15f && sim->rng.chance(1, 200))
				{
					//@ ZROC + BASE -> ASH + SALT (alkali fusion)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ZROC + ALUM -> ZIRC + ALOX (aluminothermic)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 1800.15f && sim->rng.chance(1, 100))
				{
					//@ ZROC + ALUM -> ZIRC + ALOX (aluminothermic)
					sim->part_change_type(i,x,y,PT_ZIRC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ALOX);
					return 0;
				}
			}
		}
	}
	return 0;
}
