#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MAGN — magnesium metal (Mg).
//
// Real properties: magnesium density ~1.74 g/cm3, melting point
// 650 C (923 K), boiling point 1090 C (1363 K), specific heat
// ~1.02 J/g/K, thermal conductivity ~156 W/m/K (CRC Handbook).
// It is the lightest structural metal in the game (Weight 24)
// and one of the most reactive: it reacts with cold water,
// slowly, and vigorously with steam:
//     Mg + 2 H2O -> Mg(OH)2 + H2
// (the magnesium hydroxide product has no element of its own,
// so it becomes ASH as a white-powder proxy; the reaction is
// faster when hot, which the two in-game rates model). It burns
// in air with a blinding white flame:
//     2 Mg + O2 -> 2 MgO
// (ignition ~610 C / 883 K; the flame is ~3100 K and cannot be
// put out with water — water feeds it via the reaction above —
// so the in-game fire is modelled as converting both particles
// to MGOX, the magnesium-oxide element added in v0.6; before
// that, ASH was used as a white-powder proxy). It also
// dissolves vigorously in acid:
//     Mg + 2 HCl -> MgCl2 + H2
// (much faster than zinc: 1/10 versus ZINC's 1/20, matching the
// reactivity series Mg > Zn > Pb). Never use water on a
// magnesium fire in reality; the game does not punish it, but
// the water reaction above is the reason.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MAGN()
{
	Identifier = "DEFAULT_PT_MAGN";
	Name = "MAGN";
	Colour = 0xC9CDD2_rgb;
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
	Hardness = 0;

	// Magnesium ~1740 kg/m3, lightest structural metal here.
	Weight = 24;

	HeatConduct = 156;
	Description = "Magnesium metal. Burns blinding white in air, reacts with water releasing hydrogen, dissolves fast in acid.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 923.0f;
	HighTemperatureTransition = PT_LAVA; //@ MAGN -> LAVA(MAGN)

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
				// Mg + 2 H2O -> Mg(OH)2 + H2. Slow in cold water
				// (1/100), fast in hot water / steam (1/10).
				// The MAGN particle becomes H2 and the WATR
				// particle becomes ASH (white Mg(OH)2 proxy);
				// the real 1:2 stoichiometry is compressed.
				if (TYP(r)==PT_WATR)
				{
					int rate = parts[i].temp > 373.15f ? 10 : 100;
					if (sim->rng.chance(1, rate))
					{
						//@ MAGN + WATR -> H2 + ASH (Mg(OH)2)
						sim->part_change_type(i,x,y,PT_H2);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
						return 0;
					}
				}
				// Burning in air, ignition ~883 K:
				// 2 Mg + O2 -> 2 MgO. Both particles become
				// MGOX (magnesium oxide, added v0.6) and are
				// left very hot, so the white-hot glow persists
				// briefly.
				else if (TYP(r)==PT_O2 && parts[i].temp > 883.15f && sim->rng.chance(1, 5))
				{
					//@ MAGN + O2 -> 2xMGOX (MgO)
					sim->part_change_type(i,x,y,PT_MGOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_MGOX);
					parts[i].temp = 2500.0f;
					return 0;
				}
				// Mg + 2 HCl -> MgCl2 + H2. Vigorous (1/10):
				// magnesium sits above zinc and lead in the
				// reactivity series. Same 1:1 compression as
				// ZINC/LEAD: MAGN -> H2, ACID -> SALT (MgCl2
				// proxy).
				else if (TYP(r)==PT_ACID && sim->rng.chance(1, 10))
				{
					//@ MAGN + ACID -> H2 + SALT
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	// v0.35 cross reaction: Magnesium reduces silica to magnesia + silicon. Gate below 923 K melt.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_QRTZ) continue;
			if (parts[i].temp > 820.0f && sim->rng.chance(1, 50))
			{
				//@ MAGN + QRTZ -> MGOX + SLCN
				sim->part_change_type(i,x,y,PT_MGOX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SLCN);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Burning magnesium keeps burning in carbon dioxide (dry ice), giving magnesia and carbon.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DRIC) continue;
			if (parts[i].temp > 850.0f && sim->rng.chance(1, 10))
			{
				//@ MAGN + DRIC -> MGOX + COAL
				sim->part_change_type(i,x,y,PT_MGOX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_COAL);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Magnesium burns in liquid oxygen to magnesia.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LO2) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ MAGN + LO2 -> MGOX + FIRE
				sim->part_change_type(i,x,y,PT_MGOX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	return 0;
}
