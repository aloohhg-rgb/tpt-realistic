#include "simulation/ElementCommon.h"
// HUMS - humus/compost powder, soil organic matter.
// Bulk density ~0.6 g/cm3, cp ~1.5 J/g/K approx. (soil-
// science references). ITH, pyrolysis gate instead of
// melting. Formed by composting SAWD with AMMO
// (SAWD.cpp). Soil urease in it hydrolyses UREA fast
// (UREA.cpp). Alkali extracts it as soluble humate;
// heat pyrolyses it to biochar (SOOT proxy).
// Reactions:
//     HUMS -> SOOT + CO2 (pyrolysis to biochar); 1/100 above 600 K
//     HUMS + O2 -> CO2 + ASH (smouldering combustion); 1/100 above 450 K
//     HUMS + BASE -> BRIN + WATR (alkali extraction, humate solution); 1/100
//     HUMS + ACID -> ASH + CO2 (slow acid hydrolysis); 1/500
//     HUMS + CALC -> ASH + CO2 (liming accelerates mineralisation); 1/500
//     HUMS + OZON -> CO2 + ASH (ozone oxidation); 1/200
//     HUMS + BLEA -> ASH + SALT (bleach destroys organic matter); 1/50
//     HUMS + SEED -> ASH + PLNT (compost germination); 1/100
//     HUMS + PLNT -> ASH + 2xPLNT (mineralisation feeds plant, sprouts); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_HUMS()
{
	Identifier = "DEFAULT_PT_HUMS";
	Name = "HUMS";
	Colour = 0x4A3520_rgb;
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

	Flammable = 30;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 20;

	HeatConduct = 1;
	Description = "Humus / compost. Mineralises to feed plants, dissolves in alkali as humate, pyrolyses to biochar when hot.";

	Properties = TYPE_PART | PROP_NEUTPASS;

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
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 100))
	{
		//@ HUMS -> SOOT + CO2 (pyrolysis to biochar)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_CO2);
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
				// HUMS + O2 -> CO2 + ASH (smouldering combustion)
				if (rt==PT_O2 && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ HUMS + O2 -> CO2 + ASH (smouldering combustion)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// HUMS + BASE -> BRIN + WATR (alkali extraction, humate solution)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ HUMS + BASE -> BRIN + WATR (alkali extraction, humate solution)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// HUMS + ACID -> ASH + CO2 (slow acid hydrolysis)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ HUMS + ACID -> ASH + CO2 (slow acid hydrolysis)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// HUMS + CALC -> ASH + CO2 (liming accelerates mineralisation)
				else if (rt==PT_CALC && sim->rng.chance(1, 500))
				{
					//@ HUMS + CALC -> ASH + CO2 (liming accelerates mineralisation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// HUMS + OZON -> CO2 + ASH (ozone oxidation)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ HUMS + OZON -> CO2 + ASH (ozone oxidation)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// HUMS + BLEA -> ASH + SALT (bleach destroys organic matter)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ HUMS + BLEA -> ASH + SALT (bleach destroys organic matter)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// HUMS + SEED -> ASH + PLNT (compost germination)
				else if (rt==PT_SEED && sim->rng.chance(1, 100))
				{
					//@ HUMS + SEED -> ASH + PLNT (compost germination)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PLNT);
					return 0;
				}
				// v0.27: soil/gut microbes synthesise folate
			// when fed sugar (bacterial vitamin synthesis
			// compressed); humus parcel becomes folic acid.
			else if (rt==PT_GLUC && sim->rng.chance(1, 500))
			{
				//@ HUMS + GLUC -> FOLA + CO2 (microbial folate synthesis)
				sim->part_change_type(i,x,y,PT_FOLA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
			// v0.28: microbial alanine synthesis; second GLUC branch
			else if (rt==PT_GLUC && sim->rng.chance(1, 500))
			{
				//@ HUMS + GLUC -> ALAN + CO2 (microbial alanine synthesis)
				sim->part_change_type(i,x,y,PT_ALAN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
			// v0.29: microbial serine synthesis; third GLUC branch
			else if (rt==PT_GLUC && sim->rng.chance(1, 500))
			{
				//@ HUMS + GLUC -> SERI + CO2 (microbial serine synthesis)
				sim->part_change_type(i,x,y,PT_SERI);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
			// v0.30: microbial pyrimidine synthesis; fourth GLUC branch
			else if (rt==PT_GLUC && sim->rng.chance(1, 200))
			{
				//@ HUMS + GLUC -> URAC + CO2 (microbial pyrimidine synthesis)
				sim->part_change_type(i,x,y,PT_URAC);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
			// v0.28: ammonia-fed microbial glutamate fermentation
			else if (rt==PT_AMMO && sim->rng.chance(1, 200))
			{
				//@ HUMS + AMMO -> GLUT + WATR (microbial glutamate fermentation, MSG feedstock)
				sim->part_change_type(i,x,y,PT_GLUT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
			// v0.29: ammonia-fed microbial arginine fermentation; second AMMO branch
			else if (rt==PT_AMMO && sim->rng.chance(1, 100))
			{
				//@ HUMS + AMMO -> ARGN + WATR (microbial arginine fermentation)
				sim->part_change_type(i,x,y,PT_ARGN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
			// v0.30: ammonia-fed microbial thymine synthesis; third AMMO branch
			else if (rt==PT_AMMO && sim->rng.chance(1, 100))
			{
				//@ HUMS + AMMO -> THYN + WATR (microbial thymine synthesis)
				sim->part_change_type(i,x,y,PT_THYN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
			// HUMS + PLNT -> ASH + 2xPLNT (mineralisation feeds plant, sprouts)
				else if (rt==PT_PLNT && sim->rng.chance(1, 100))
				{
					//@ HUMS + PLNT -> ASH + 2xPLNT (mineralisation feeds plant, sprouts)
					for (auto gx = -1; gx <= 1; gx++)
					{
						for (auto gy = -1; gy <= 1; gy++)
						{
							if ((gx || gy) && !pmap[y+gy][x+gx])
							{
								auto np = sim->create_part(-1, x+gx, y+gy, PT_PLNT);
								if (np >= 0)
								{
									parts[np].life = 0;
									parts[np].ctype = parts[ID(r)].ctype;
								}
								sim->part_change_type(i,x,y,PT_ASH);
								return 0;
							}
						}
					}
				}
				// v0.30: plant DNA turnover releases cytosine; second PLNT branch
				else if (rt==PT_PLNT && sim->rng.chance(1, 200))
				{
					//@ HUMS + PLNT -> CYTS + ASH (plant DNA turnover, cytosine release)
					sim->part_change_type(i,x,y,PT_CYTS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
