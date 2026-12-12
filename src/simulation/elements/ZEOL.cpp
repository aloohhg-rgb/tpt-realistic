#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ZEOL — zeolite powder (microporous
// aluminosilicate, molecular sieve).
//
// Real properties: framework density ~1.9-2.1
// g/cm3, cp ~0.9 J/g/K approx., k ~0.3 W/m/K;
// dehydrates on heating and the framework
// collapses at high temperature (zeolite
// references). Formed hydrothermally from KAOL or
// FELS + BASE. Its chemistry is ion exchange and
// adsorption: it softens brine, strips ammonia
// (aquarium/aquaculture filter) and H2S, takes up
// chlorine, and is destroyed by acid (dealumin-
// ation) and HF. Alkali-stable (it is synthesised
// in alkali) and water only fills its pores
// reversibly — deliberate non-reactions with BASE
// and WATR. ITH powder:
//     ZEOL -> ASH + WTRV (dehydration collapse,
//     spawn; 1/100 above 900 K)
//     ZEOL + AMMO -> SALT + WATR (ammonium
//     exchange; 1/50)
//     ZEOL + BRIN -> SALT + WATR (water softening:
//     brine in, fresh water out; 1/100)
//     ZEOL + ACID -> ASH + SALT (dealumination
//     collapse; 1/50)
//     ZEOL + HFAC -> SALT + ASH (HF dissolution;
//     1/20)
//     ZEOL + H2S -> SOOT + WATR (desulfurisation
//     adsorption; 1/50)
//     ZEOL + CHLO -> SALT + ASH (chlorine uptake;
//     1/100)
// Exchanged/loaded zeolite is spent (SALT/ASH
// proxy): no regeneration loop is modelled.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ZEOL()
{
	Identifier = "DEFAULT_PT_ZEOL";
	Name = "ZEOL";
	Colour = 0xCFC4B0_rgb;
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

	Weight = 30;

	HeatConduct = 1;
	Description = "Zeolite. Molecular sieve: exchanges ions, strips ammonia and H2S, collapses in acid or heat.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 900.15f && sim->rng.chance(1, 100))
	{
		//@ ZEOL -> ASH + WTRV (dehydration collapse)
		sim->part_change_type(i,x,y,PT_ASH);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_WTRV);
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
				// ZEOL + AMMO -> SALT + WATR (ammonium exchange)
				if (rt==PT_AMMO && sim->rng.chance(1, 50))
				{
					//@ ZEOL + AMMO -> SALT + WATR (ammonium exchange)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ZEOL + BRIN -> SALT + WATR (water softening)
				else if (rt==PT_BRIN && sim->rng.chance(1, 100))
				{
					//@ ZEOL + BRIN -> SALT + WATR (water softening)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ZEOL + ACID -> ASH + SALT (dealumination)
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ ZEOL + ACID -> ASH + SALT (dealumination)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ZEOL + HFAC -> SALT + ASH (HF dissolution)
				else if (rt==PT_HFAC && sim->rng.chance(1, 20))
				{
					//@ ZEOL + HFAC -> SALT + ASH (HF dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// ZEOL + H2S -> SOOT + WATR (desulfurisation)
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ ZEOL + H2S -> SOOT + WATR (desulfurisation)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ZEOL + CHLO -> SALT + ASH (chlorine uptake)
				else if (rt==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ ZEOL + CHLO -> SALT + ASH (chlorine uptake)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Zeolite ion-exchange softening exhausts into brine (compressed).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SLTW) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ ZEOL + SLTW -> BRIN + BRIN
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Zeolite filter adsorbs smoke; loaded residue (DYST proxy), zeolite remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SMKE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ ZEOL + SMKE -> ZEOL + DYST
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Zeolite desiccant adsorbs fog moisture as water; zeolite remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_FOG) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ ZEOL + FOG -> ZEOL + WATR
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	return 0;
}
