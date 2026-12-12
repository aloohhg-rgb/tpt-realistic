#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// DURL — duralumin (Al-Cu age-hardening alloy).
//
// Real properties: density ~2.78 g/cm3, cp ~0.88 J/g/K, k
// ~130 W/m/K, melting range 500-640 C (CRC Handbook;
// MatWeb). Formed in ALUM.cpp: ALUM + COPR above 800 K ->
// 2xDURL (below ALUM melt 933 K; product solid below 913 K).
// Reactions (7):
//     DURL + ACID -> SALT + H2 (1/20)
//     DURL + BASE -> SALT + H2 (aluminium amphoteric) (1/20)
//     DURL + BRIN -> ASH (chloride pitting) (1/100)
//     DURL + O2 -> ALOX + ASH (protective alumina) (1/200)
//     DURL + CHLO -> 2xSALT (1/50)
//     DURL + H2S -> SOOT + WATR (copper-phase tarnish) (1/200)
//     DURL + FLUO -> 2xSALT (1/50)
// Deliberate non-reaction: HNO3 passivates aluminium alloys
// (nitric-acid tankers). BRIN pitting is its real weakness,
// unlike MONL.
// No loop risk: products never become DURL.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_DURL()
{
	Identifier = "DEFAULT_PT_DURL";
	Name = "DURL";
	Colour = 0xBFC7CE_rgb;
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

	Weight = 40;

	HeatConduct = 130;
	Description = "Duralumin (aluminium-copper). Aircraft alloy; light and strong, but pits in salt water.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 913.15f;
	HighTemperatureTransition = PT_LAVA; //@ DURL -> LAVA(DURL)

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
				// DURL + ACID -> SALT + H2
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ DURL + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// DURL + BASE -> SALT + H2 (aluminium amphoteric)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ DURL + BASE -> SALT + H2 (aluminium amphoteric)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// DURL + BRIN -> ASH (chloride pitting)
				else if (rt==PT_BRIN && sim->rng.chance(1, 100))
				{
					//@ DURL + BRIN -> ASH (chloride pitting)
					sim->part_change_type(i,x,y,PT_ASH);
					return 0;
				}
				// DURL + O2 -> ALOX + ASH (protective alumina)
				else if (rt==PT_O2 && parts[i].temp > 700.15f && sim->rng.chance(1, 200))
				{
					//@ DURL + O2 -> ALOX + ASH (protective alumina)
					sim->part_change_type(i,x,y,PT_ALOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// DURL + CHLO -> 2xSALT
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ DURL + CHLO -> 2xSALT
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// DURL + H2S -> SOOT + WATR (copper-phase tarnish)
				else if (rt==PT_H2S && sim->rng.chance(1, 200))
				{
					//@ DURL + H2S -> SOOT + WATR (copper-phase tarnish)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// DURL + FLUO -> 2xSALT
				else if (rt==PT_FLUO && sim->rng.chance(1, 50))
				{
					//@ DURL + FLUO -> 2xSALT
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
