#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SOLD — solder (Sn-Pb eutectic, 63/37).
//
// Real properties: density ~8.5 g/cm3, cp ~0.18 J/g/K, k ~50
// W/m/K, eutectic melt 183 C (CRC Handbook). Formed in
// TIN.cpp: TIN + LEAD/LAVA(LEAD) above 450 K -> 2xSOLD,
// which then melts at 456 K to LAVA(SOLD) and flows (molten
// solder, intended).
// Reactions (7):
//     SOLD + ACID -> SALT + H2 (1/20)
//     SOLD + HNO3 -> SALT + NO2 (1/20)
//     SOLD + BASE -> SALT + H2 (tin amphoteric) (1/50)
//     SOLD + O2 -> PBOX + ASH (oxide dross) (1/50)
//     SOLD + CHLO -> 2xSALT (1/50)
//     SOLD + H2S -> SOOT + WATR (PbS blackening) (1/100)
//     SOLD + FLUO -> 2xSALT (1/20)
// Deliberate non-reaction: WATR (solder joints survive rain;
// corrosion needs acid/alkali/halogen). Hot gate 400 K sits
// below the 456 K melt.
// No loop risk: products never become SOLD.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SOLD()
{
	Identifier = "DEFAULT_PT_SOLD";
	Name = "SOLD";
	Colour = 0xA8ACB0_rgb;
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

	Weight = 120;

	HeatConduct = 50;
	Description = "Solder (tin-lead eutectic). Melts at only 183 C; dissolves in acid and alkali, oxidises to dross when hot.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 456.15f;
	HighTemperatureTransition = PT_LAVA; //@ SOLD -> LAVA(SOLD)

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
				// SOLD + ACID -> SALT + H2
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ SOLD + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// SOLD + HNO3 -> SALT + NO2
				else if (rt==PT_HNO3 && sim->rng.chance(1, 20))
				{
					//@ SOLD + HNO3 -> SALT + NO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// SOLD + BASE -> SALT + H2 (tin amphoteric)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ SOLD + BASE -> SALT + H2 (tin amphoteric)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// SOLD + O2 -> PBOX + ASH (oxide dross)
				else if (rt==PT_O2 && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ SOLD + O2 -> PBOX + ASH (oxide dross)
					sim->part_change_type(i,x,y,PT_PBOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// SOLD + CHLO -> 2xSALT
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ SOLD + CHLO -> 2xSALT
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// SOLD + H2S -> SOOT + WATR (PbS blackening)
				else if (rt==PT_H2S && sim->rng.chance(1, 100))
				{
					//@ SOLD + H2S -> SOOT + WATR (PbS blackening)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// SOLD + FLUO -> 2xSALT
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ SOLD + FLUO -> 2xSALT
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
