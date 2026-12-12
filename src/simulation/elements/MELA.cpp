#include "simulation/ElementCommon.h"
// melatonin powder (C13H16N2O2), sleep hormone. Density ~1.3
//  g/cm3, mp ~117 C, cp ~1.3 J/g/K, sparingly soluble in wat
// er, soluble in ethanol, potent antioxidant, light-sensitiv
// e (biochemistry references). Formed by SERO + YEST proxy (
// SERO.cpp).
// ITH powder, gates reachable.
// Reactions:
//     MELA -> SOOT + CO2 (thermal decomposition); 1/100 above 500 K
//     MELA + WATR -> BRIN + WATR (sparingly soluble, water kept); 1/1000
//     MELA + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/100
//     MELA + ACID -> BRIN + WATR (slow acid hydrolysis of amide); 1/500
//     MELA + PHOT -> BRIN + PHOT (photodegradation; photon kept as light field); 1/200
//     MELA + HPOX -> BRIN + WATR (antioxidant radical scavenging, fastest peroxide quench); 1/50
//     MELA + O2 -> BRIN + WATR (very slow air oxidation, antioxidant protected); 1/1000
//     MELA + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MELA()
{
	Identifier = "DEFAULT_PT_MELA";
	Name = "MELA";
	Colour = 0xF0EEE6_rgb;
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

	Flammable = 5;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 34;

	HeatConduct = 1;
	Description = "Melatonin, sleep hormone. Antioxidant scavenger, photodegrades, ethanol-soluble.";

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
	if (parts[i].temp > 500.15f && sim->rng.chance(1, 100))
	{
		//@ MELA -> SOOT + CO2 (thermal decomposition)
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
					r = sim->photons[y+ry][x+rx]; // PHOT lives in photons map
				if (!r)
					continue;
				auto rt = TYP(r);
				// MELA + WATR -> BRIN + WATR (sparingly soluble, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ MELA + WATR -> BRIN + WATR (sparingly soluble, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MELA + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ MELA + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// MELA + ACID -> BRIN + WATR (slow acid hydrolysis of amide)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ MELA + ACID -> BRIN + WATR (slow acid hydrolysis of amide)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MELA + PHOT -> BRIN + PHOT (photodegradation; photon kept as light field)
				else if (rt==PT_PHOT && sim->rng.chance(1, 200))
				{
					//@ MELA + PHOT -> BRIN + PHOT (photodegradation; photon kept as light field)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// MELA + HPOX -> BRIN + WATR (antioxidant radical scavenging, fastest peroxide quench)
				else if (rt==PT_HPOX && sim->rng.chance(1, 50))
				{
					//@ MELA + HPOX -> BRIN + WATR (antioxidant radical scavenging, fastest peroxide quench)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MELA + O2 -> BRIN + WATR (very slow air oxidation, antioxidant protected)
				else if (rt==PT_O2 && sim->rng.chance(1, 1000))
				{
					//@ MELA + O2 -> BRIN + WATR (very slow air oxidation, antioxidant protected)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MELA + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ MELA + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
