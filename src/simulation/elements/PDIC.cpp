#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// PDIC — potassium dichromate powder (K2Cr2O7),
// orange oxidiser of gum/dichromate printing and
// the classic breathalyser. Density ~2.68 g/cm3,
// cp ~0.77 J/g/K, melts 398 C, decomposes from
// ~500 C (CRC Handbook). Cr(VI) is reduced to
// green Cr(III) (ASH proxy) by organics and
// reducing gases; alkali converts it to yellow
// chromate (SALT proxy). Formed by alkaline
// oxidative roasting of CHRM with KOH (CHRM.cpp,
// air O2 compressed out):
//     PDIC (self) -> ASH + O2 spawn (thermal
//     decomposition; 1/100 above 700 K)
//     PDIC + ETOH -> ASH + ACOH (breathalyser
//     oxidation to acetic acid; 1/20, ETOH boils
//     at 351 K so ungated)
//     PDIC + GLUC -> ASH + CO2 (sugar oxidation;
//     1/50)
//     PDIC + H2S -> ASH + SULF (reduction; 1/50)
//     PDIC + SO2 -> ASH + SALT (reduction; 1/50)
//     PDIC + THIO -> ASH + SALT (reduction; 1/50)
//     PDIC + BASE -> SALT + WATR (chromate
//     conversion; 1/20)
//     PDIC + GELT -> FILM + ASH (gum-dichromate
//     hardening; 1/100, the light exposure of the
//     real process compressed out — documented)
// Deliberate non-reactions: WATR (dissolves, parcel
// kept), BRIN, cold ACID alone (needs a reductant).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PDIC()
{
	Identifier = "DEFAULT_PT_PDIC";
	Name = "PDIC";
	Colour = 0xE07020_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.08f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.2f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 38;

	HeatConduct = 1;
	Description = "Potassium dichromate. Orange oxidiser: breathalyser reagent, gum-print hardener, turns green (ASH proxy) when reduced.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition/photolysis gates in
	// update() are reachable (no clean melt modelled
	// for photographic salts/proteins; v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// PDIC -> ASH + O2 (thermal decomposition)
	if (parts[i].temp > 700.15f && sim->rng.chance(1, 100))
	{
		//@ PDIC -> ASH + O2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_ASH);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_O2);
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
				// PDIC + ETOH -> ASH + ACOH (breathalyser oxidation)
				if (rt==PT_ETOH && sim->rng.chance(1, 20))
				{
					//@ PDIC + ETOH -> ASH + ACOH (breathalyser oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACOH);
					return 0;
				}
				// PDIC + GLUC -> ASH + CO2 (sugar oxidation)
				else if (rt==PT_GLUC && sim->rng.chance(1, 50))
				{
					//@ PDIC + GLUC -> ASH + CO2 (sugar oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// PDIC + H2S -> ASH + SULF (reduction)
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ PDIC + H2S -> ASH + SULF (reduction)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
				// PDIC + SO2 -> ASH + SALT (reduction)
				else if (rt==PT_SO2 && sim->rng.chance(1, 50))
				{
					//@ PDIC + SO2 -> ASH + SALT (reduction)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PDIC + THIO -> ASH + SALT (reduction)
				else if (rt==PT_THIO && sim->rng.chance(1, 50))
				{
					//@ PDIC + THIO -> ASH + SALT (reduction)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PDIC + BASE -> SALT + WATR (chromate conversion)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ PDIC + BASE -> SALT + WATR (chromate conversion)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PDIC + GELT -> FILM + ASH (gum hardening)
				else if (rt==PT_GELT && sim->rng.chance(1, 100))
				{
					//@ PDIC + GELT -> FILM + ASH (gum hardening)
					sim->part_change_type(i,x,y,PT_FILM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
