#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BRON — bronze (Cu-Sn alloy, ~88% Cu 12% Sn).
//
// Real properties: density ~8.8 g/cm3, cp ~0.38 J/g/K, k ~60
// W/m/K, melts ~950 C (CRC Handbook; MatWeb). Formed in
// COPR.cpp: solid COPR + molten LAVA(TIN) above 1100 K ->
// 2xBRON (tin dissolves into hot copper; bronze melts below
// copper).
// Reactions (7):
//     BRON + HNO3 -> SALT + NO2 (dissolution) (1/20)
//     BRON + HSO4 -> CUSO + SO2 (hot conc. acid) (1/100)
//     BRON + CHLO -> 2xSALT (bronze disease chloride) (1/100)
//     BRON + H2S -> SOOT + WATR (black sulfide tarnish)
//     (1/100)
//     BRON + O2 -> CUOX + ASH (hot oxidation scale) (1/50)
//     BRON + BRIN -> MALA (green malachite patina) (1/500)
//     BRON + AMMO -> SALT + WATR (ammine complex) (1/100)
// Deliberate non-reactions: dilute ACID (bronze below
// hydrogen, like COPR) and BASE. BRIN patina is corrosion,
// not a free loop: MALA smelts back to COPR, never BRON.
// No loop risk: products never become BRON.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BRON()
{
	Identifier = "DEFAULT_PT_BRON";
	Name = "BRON";
	Colour = 0xA67C44_rgb;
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

	Weight = 125;

	HeatConduct = 60;
	Description = "Bronze (copper-tin alloy). Ancient alloy; resists dilute acid, grows green malachite patina in brine, dissolves in nitric acid.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1223.15f;
	HighTemperatureTransition = PT_LAVA; //@ BRON -> LAVA(BRON)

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
				// BRON + HNO3 -> SALT + NO2 (dissolution)
				if (rt==PT_HNO3 && sim->rng.chance(1, 20))
				{
					//@ BRON + HNO3 -> SALT + NO2 (dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// BRON + HSO4 -> CUSO + SO2 (hot conc. acid)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ BRON + HSO4 -> CUSO + SO2 (hot conc. acid)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// BRON + CHLO -> 2xSALT (bronze disease chloride)
				else if (rt==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ BRON + CHLO -> 2xSALT (bronze disease chloride)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// BRON + H2S -> SOOT + WATR (black sulfide tarnish)
				else if (rt==PT_H2S && sim->rng.chance(1, 100))
				{
					//@ BRON + H2S -> SOOT + WATR (black sulfide tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// BRON + O2 -> CUOX + ASH (hot oxidation scale)
				else if (rt==PT_O2 && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ BRON + O2 -> CUOX + ASH (hot oxidation scale)
					sim->part_change_type(i,x,y,PT_CUOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// BRON + BRIN -> MALA (green malachite patina)
				else if (rt==PT_BRIN && sim->rng.chance(1, 500))
				{
					//@ BRON + BRIN -> MALA (green malachite patina)
					sim->part_change_type(i,x,y,PT_MALA);
					return 0;
				}
				// BRON + AMMO -> SALT + WATR (ammine complex)
				else if (rt==PT_AMMO && sim->rng.chance(1, 100))
				{
					//@ BRON + AMMO -> SALT + WATR (ammine complex)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
