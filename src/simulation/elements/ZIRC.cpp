#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ZIRC — zirconium metal (Zr).
//
// Real properties: density ~6.52 g/cm3, melting point
// 1855 C (2128 K), specific heat ~0.278 J/g/K, thermal
// conductivity ~23 W/m/K (CRC Handbook; NIST Chemistry
// WebBook). Nuclear fuel cladding (low neutron
// absorption) and corrosion-resistant chemical plant.
// A tenacious ZrO2 film makes it resist most acids and
// alkalis; hydrofluoric acid is the famous exception.
// Every hot gate sits far below the 2128 K melt; above
// it the engine gives LAVA(ZIRC).
//     Zr + O2 -> ZrO2   (ZROC + ASH since v0.17; 1/50 above
//     800 K — slow, the film is protective)
//     Zr + 2 H2O(steam) -> ZrO2 + 2 H2  (the cladding
//     reaction in a loss-of-coolant accident; ZIRC
//     becomes ZROC since v0.17, WTRV becomes H2;
//     1/20 above 900 K)
//     Zr + 6 HF -> H2ZrF6 + 2 H2  (compressed: ZIRC
//     becomes SALT, HFAC becomes H2; 1/20 — fast, in
//     contrast to every other acid)
//     Zr + 2 Cl2 -> ZrCl4  (both SALT; 1/50 above
//     600 K; ZrCl4 is volatile, the Kroll-process
//     intermediate)
//     Zr + 2 F2 -> ZrF4    (both SALT; 1/20)
//     Zr + 2 S -> ZrS2     (both SOOT; 1/100 above
//     700 K)
// Hot concentrated sulfuric acid attacks it slowly
// (ZIRC becomes SALT, HSO4 becomes SO2; 1/200 above
// 500 K). Deliberate non-reactions: ACID, BASE and
// cold WATR — the oxide film resists all three, which
// is the whole point of zirconium. No loop risk: ZROC, ASH,
// H2, SALT, SOOT and SO2 never become ZIRC.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ZIRC()
{
	Identifier = "DEFAULT_PT_ZIRC";
	Name = "ZIRC";
	Colour = 0xB8BCC4_rgb;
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
	Hardness = 0;

	Weight = 65;

	HeatConduct = 1;
	Description = "Zirconium. Nuclear cladding metal; resists most acids but is attacked by hydrofluoric acid, reacts with hot steam releasing hydrogen.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 2128.15f;
	HighTemperatureTransition = PT_LAVA; //@ ZIRC -> LAVA(ZIRC);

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
				// Zr + O2 -> ZrO2, hot, slow (protective film).
				if (rt==PT_O2 && parts[i].temp > 800.15f && sim->rng.chance(1, 50))
				{
					//@ ZIRC + O2 -> ZROC + ASH (ZrO2 scale, v0.17 real product)
					sim->part_change_type(i,x,y,PT_ZROC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Zr + 2 H2O(steam) -> ZrO2 + 2 H2, hot.
				else if (rt==PT_WTRV && parts[i].temp > 900.15f && sim->rng.chance(1, 20))
				{
					//@ ZIRC + WTRV -> ZROC + H2 (steam oxidation, v0.17 real product)
					sim->part_change_type(i,x,y,PT_ZROC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// HF is the exception: fast attack.
				else if (rt==PT_HFAC && sim->rng.chance(1, 20))
				{
					//@ ZIRC + HFAC -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Zr + 2 Cl2 -> ZrCl4, hot. Gate < melt.
				else if (rt==PT_CHLO && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ ZIRC + CHLO -> 2xSALT (ZrCl4)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Zr + 2 F2 -> ZrF4.
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ ZIRC + FLUO -> 2xSALT (ZrF4)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Zr + 2 S -> ZrS2, hot. Gate < melt.
				else if (rt==PT_SULF && parts[i].temp > 700.15f && sim->rng.chance(1, 100))
				{
					//@ ZIRC + SULF -> 2xSOOT (ZrS2)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Hot concentrated sulfuric acid, slow.
				else if (rt==PT_HSO4 && parts[i].temp > 500.15f && sim->rng.chance(1, 200))
				{
					//@ ZIRC + HSO4 -> SALT + SO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
