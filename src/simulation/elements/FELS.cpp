#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// FELS — feldspar powder (KAlSi3O8 family), the
// commonest crustal mineral and the ceramic flux.
//
// Real properties: density ~2.56 g/cm3, cp ~0.8
// J/g/K, k ~2 W/m/K, melts ~1150 C (CRC Handbook).
// Its two real roles: flux (melts to glass, lowers
// porcelain firing and glass-batch temperatures)
// and weathering (carbonic/acid water converts it
// to kaolin — where clay comes from). ITH powder
// so melt gates are reachable:
//     FELS -> MGLS (flux melting; 1/100 above
//     1400 K)
//     FELS + CO2 -> KAOL + SALT (carbonic
//     weathering, water compressed in; 1/500)
//     FELS + ACID -> KAOL + SALT (acid weathering;
//     1/500)
//     FELS + HFAC -> SALT + ASH (HF etching; 1/50)
//     FELS + SAND -> 2xMGLS (feldspar-quartz
//     eutectic melt; 1/50 above 1400 K)
//     FELS + SODC -> MGLS + CO2 (glass batch;
//     1/100 above 1300 K)
//     FELS + BASE -> ZEOL + WATR (alkali activation
//     / geopolymer proxy; 1/200)
// Deliberate non-reactions: WATR alone and BRIN
// (weathering needs acid/CO2 and geological time,
// hence 1/500). Weathering runs downhill to KAOL;
// nothing regenerates FELS.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FELS()
{
	Identifier = "DEFAULT_PT_FELS";
	Name = "FELS";
	Colour = 0xD9B8A3_rgb;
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

	Weight = 40;

	HeatConduct = 2;
	Description = "Feldspar. Ceramic flux and glass batch mineral; weathers slowly to kaolin clay.";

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
	if (parts[i].temp > 1400.15f && sim->rng.chance(1, 100))
	{
		//@ FELS -> MGLS (flux melting)
		sim->part_change_type(i,x,y,PT_MGLS);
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
				// FELS + CO2 -> KAOL + SALT (carbonic weathering)
				if (rt==PT_CO2 && sim->rng.chance(1, 500))
				{
					//@ FELS + CO2 -> KAOL + SALT (carbonic weathering)
					sim->part_change_type(i,x,y,PT_KAOL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// FELS + ACID -> KAOL + SALT (acid weathering)
				else if (rt==PT_ACID && sim->rng.chance(1, 500))
				{
					//@ FELS + ACID -> KAOL + SALT (acid weathering)
					sim->part_change_type(i,x,y,PT_KAOL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// FELS + HFAC -> SALT + ASH (HF etching)
				else if (rt==PT_HFAC && sim->rng.chance(1, 50))
				{
					//@ FELS + HFAC -> SALT + ASH (HF etching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// FELS + SAND -> 2xMGLS (eutectic flux melt)
				else if (rt==PT_SAND && parts[i].temp > 1400.15f && sim->rng.chance(1, 50))
				{
					//@ FELS + SAND -> 2xMGLS (eutectic flux melt)
					sim->part_change_type(i,x,y,PT_MGLS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_MGLS);
					return 0;
				}
				// FELS + SODC -> MGLS + CO2 (glass batch)
				else if (rt==PT_SODC && parts[i].temp > 1300.15f && sim->rng.chance(1, 100))
				{
					//@ FELS + SODC -> MGLS + CO2 (glass batch)
					sim->part_change_type(i,x,y,PT_MGLS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// FELS + BASE -> ZEOL + WATR (alkali activation)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ FELS + BASE -> ZEOL + WATR (alkali activation)
					sim->part_change_type(i,x,y,PT_ZEOL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
