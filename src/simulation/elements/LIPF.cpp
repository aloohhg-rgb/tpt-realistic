#include "simulation/ElementCommon.h"
// LIPF - lithium hexafluorophosphate powder (LiPF6), the
// standard lithium-ion electrolyte salt. Density ~2.84
// g/cm3, cp ~1.0 J/g/K approx., decomposes ~200 C to LiF +
// PF5 and hydrolyses with trace moisture to HF - why cells
// are filled in dry rooms (battery-materials references;
// CRC Handbook). ITH. Formed by fluorinating PHAC with
// HFAC (PHAC.cpp, lithium compressed out).
// Reactions:
//     LIPF -> SALT + FLUO (decomposition LiF + PF5 proxy); 1/50 above 450 K
//     LIPF + WATR -> HFAC + PHAC (hydrolysis to HF); 1/20
//     LIPF + BASE -> SALT + WATR (alkali neutralises it); 1/20
//     LIPF + ACET -> 2xELYT (dissolves in carbonate solvent proxy); 1/50
//     LIPF + ETOH -> HFAC + ACOH (alcoholysis); 1/100
//     LIPF + GRPH -> SALT + ASH (SEI film formation); 1/200
//     LIPF + H2S -> SALT + ACID (sulfide attack); 1/200
//     LIPF + AMMO -> SALT + WATR (ammonia neutralises HF); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LIPF()
{
	Identifier = "DEFAULT_PT_LIPF";
	Name = "LIPF";
	Colour = 0xE8E4D8_rgb;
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

	Weight = 28;

	HeatConduct = 1;
	Description = "Lithium hexafluorophosphate electrolyte salt. Hydrolyses with moisture to HF; dissolves in solvent to make ELYT.";

	Properties = TYPE_PART | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable (v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 450.15f && sim->rng.chance(1, 50))
	{
		//@ LIPF -> SALT + FLUO (decomposition LiF + PF5 proxy)
		sim->part_change_type(i,x,y,PT_SALT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_FLUO);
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
				// LIPF + WATR -> HFAC + PHAC (hydrolysis to HF)
				if (rt==PT_WATR && sim->rng.chance(1, 20))
				{
					//@ LIPF + WATR -> HFAC + PHAC (hydrolysis to HF)
					sim->part_change_type(i,x,y,PT_HFAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PHAC);
					return 0;
				}
				// LIPF + BASE -> SALT + WATR (alkali neutralises it)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ LIPF + BASE -> SALT + WATR (alkali neutralises it)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LIPF + ACET -> 2xELYT (dissolves in carbonate solvent proxy)
				else if (rt==PT_ACET && sim->rng.chance(1, 50))
				{
					//@ LIPF + ACET -> 2xELYT (dissolves in carbonate solvent proxy)
					sim->part_change_type(i,x,y,PT_ELYT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ELYT);
					return 0;
				}
				// LIPF + ETOH -> HFAC + ACOH (alcoholysis)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ LIPF + ETOH -> HFAC + ACOH (alcoholysis)
					sim->part_change_type(i,x,y,PT_HFAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACOH);
					return 0;
				}
				// LIPF + GRPH -> SALT + ASH (SEI film formation)
				else if (rt==PT_GRPH && sim->rng.chance(1, 200))
				{
					//@ LIPF + GRPH -> SALT + ASH (SEI film formation)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// LIPF + H2S -> SALT + ACID (sulfide attack)
				else if (rt==PT_H2S && sim->rng.chance(1, 200))
				{
					//@ LIPF + H2S -> SALT + ACID (sulfide attack)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// LIPF + AMMO -> SALT + WATR (ammonia neutralises HF)
				else if (rt==PT_AMMO && sim->rng.chance(1, 100))
				{
					//@ LIPF + AMMO -> SALT + WATR (ammonia neutralises HF)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
