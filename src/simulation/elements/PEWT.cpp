#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PEWT — pewter (Sn-Sb tableware alloy).
//
// Real properties: density ~7.3 g/cm3, cp ~0.21 J/g/K, k ~60
// W/m/K, melts ~230 C (CRC Handbook; MatWeb). Formed in
// ANTM.cpp: ANTM + LAVA(TIN) above 550 K -> 2xPEWT (molten
// tin wets antimony; product then freezes below 503 K).
// Reactions (7):
//     PEWT + ACID -> SALT + H2 (1/20)
//     PEWT + BASE -> SALT + H2 (tin amphoteric) (1/50)
//     PEWT + HNO3 -> SALT + NO2 (metastannic acid proxy)
//     (1/20)
//     PEWT + CHLO -> 2xSALT (1/50)
//     PEWT + H2S -> SOOT + WATR (slow tarnish) (1/200)
//     PEWT + O2 -> 2xASH (oxide dross) (1/100)
//     PEWT + BRIN -> ASH (slow corrosion crust) (1/500)
// Deliberate non-reaction: cold — pure tin crumbles to grey
// tin below 13 C (tin pest), but antimony in pewter
// suppresses it, so no low-temperature transition. Hot gate
// 400 K below 503 K melt.
// No loop risk: products never become PEWT.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PEWT()
{
	Identifier = "DEFAULT_PT_PEWT";
	Name = "PEWT";
	Colour = 0xC8CCD0_rgb;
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

	Weight = 104;

	HeatConduct = 60;
	Description = "Pewter (tin-antimony). Low-melting tableware alloy; antimony stops tin pest crumbling in the cold.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 503.15f;
	HighTemperatureTransition = PT_LAVA; //@ PEWT -> LAVA(PEWT)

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
				// PEWT + ACID -> SALT + H2
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ PEWT + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// PEWT + BASE -> SALT + H2 (tin amphoteric)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ PEWT + BASE -> SALT + H2 (tin amphoteric)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// PEWT + HNO3 -> SALT + NO2 (metastannic acid proxy)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 20))
				{
					//@ PEWT + HNO3 -> SALT + NO2 (metastannic acid proxy)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// PEWT + CHLO -> 2xSALT
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ PEWT + CHLO -> 2xSALT
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PEWT + H2S -> SOOT + WATR (slow tarnish)
				else if (rt==PT_H2S && sim->rng.chance(1, 200))
				{
					//@ PEWT + H2S -> SOOT + WATR (slow tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PEWT + O2 -> 2xASH (oxide dross)
				else if (rt==PT_O2 && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ PEWT + O2 -> 2xASH (oxide dross)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// PEWT + BRIN -> ASH (slow corrosion crust)
				else if (rt==PT_BRIN && sim->rng.chance(1, 500))
				{
					//@ PEWT + BRIN -> ASH (slow corrosion crust)
					sim->part_change_type(i,x,y,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
