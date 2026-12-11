#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// AZUR — azurite, Cu3(CO3)2(OH)2, basic copper
// carbonate; the blue copper mineral pigment
// (mountain blue), sister mineral of MALA.
//
// Real properties: density ~3.77 g/cm3, cp ~0.8
// J/g/K, k ~0.8 W/m/K powder-effective (mineral
// references; CRC Handbook). A carbonate, so acid
// fizzes CO2 out of it; damp slowly alters it to
// green MALA (why old azurite skies turn green);
// heat decomposes it to black CUOX. Formed by
// patina growth on COPR in CO2 (COPR.cpp, moisture
// and oxygen compressed in) or seeded as mineral:
//     AZUR (self) -> CUOX + CO2 spawn (thermal
//     decomposition; 1/50 above 600 K)
//     AZUR + ACID -> SALT + CO2 (acid fizz; 1/20)
//     AZUR + HSO4 -> CUSO + CO2 (to copper sulfate;
//     1/20)
//     AZUR + ACOH -> SALT + CO2 (vinegar attack;
//     1/100)
//     AZUR + WATR -> MALA + WATR (damp alteration
//     to malachite, water unchanged; 1/500)
//     AZUR + BASE -> CUOX + SALT (alkali to copper
//     hydroxide/oxide proxy; 1/200)
//     AZUR + AMMO -> SALT + WATR (ammonia dissolves
//     it as deep-blue tetraammine, SALT proxy; 1/50)
//     AZUR + FATT -> MALA + FATT (oil darkening/
//     greening, binder unchanged; 1/500)
// Deliberate non-reactions: BRIN/OZON/BLEA (slow
// surface tarnish only, not modelled).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_AZUR()
{
	Identifier = "DEFAULT_PT_AZUR";
	Name = "AZUR";
	Colour = 0x1F5FA8_rgb;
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

	Weight = 45;

	HeatConduct = 1;
	Description = "Azurite blue pigment, basic copper carbonate. Fizzes in acid, alters to malachite in damp, calcines to copper oxide.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH powder so decomposition gates in update()
	// are reachable (pigments/dyes decompose or
	// sublime rather than melting cleanly).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 50))
	{
		//@ AZUR -> CUOX + CO2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_CUOX);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_CO2);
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
				// AZUR + ACID -> SALT + CO2 (acid fizz)
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ AZUR + ACID -> SALT + CO2 (acid fizz)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// AZUR + HSO4 -> CUSO + CO2 (to copper sulfate)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ AZUR + HSO4 -> CUSO + CO2 (to copper sulfate)
					sim->part_change_type(i,x,y,PT_CUSO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// AZUR + ACOH -> SALT + CO2 (vinegar attack)
				else if (rt==PT_ACOH && sim->rng.chance(1, 100))
				{
					//@ AZUR + ACOH -> SALT + CO2 (vinegar attack)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// AZUR + WATR -> MALA + WATR (damp alteration to malachite)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ AZUR + WATR -> MALA + WATR (damp alteration to malachite)
					sim->part_change_type(i,x,y,PT_MALA);
					return 0;
				}
				// AZUR + BASE -> CUOX + SALT (alkali conversion)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ AZUR + BASE -> CUOX + SALT (alkali conversion)
					sim->part_change_type(i,x,y,PT_CUOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// AZUR + AMMO -> SALT + WATR (ammonia dissolution)
				else if (rt==PT_AMMO && sim->rng.chance(1, 50))
				{
					//@ AZUR + AMMO -> SALT + WATR (ammonia dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// AZUR + FATT -> MALA + FATT (oil greening)
				else if (rt==PT_FATT && sim->rng.chance(1, 500))
				{
					//@ AZUR + FATT -> MALA + FATT (oil greening)
					sim->part_change_type(i,x,y,PT_MALA);
					return 0;
				}
			}
		}
	}
	return 0;
}
