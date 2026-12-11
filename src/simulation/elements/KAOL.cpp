#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// KAOL — kaolin clay powder (kaolinite,
// Al2Si2O5(OH)4), the porcelain clay.
//
// Real properties: density ~2.6 g/cm3, cp ~1.0
// J/g/K, k ~0.3 W/m/K dry (CRC Handbook; ceramic
// references). Dehydroxylates ~550 C to metakaolin
// and vitrifies to porcelain above ~1200-1400 C;
// feldspar flux lowers the firing temperature, hot
// alkali hydrothermally converts it to zeolite, and
// metakaolin is a pozzolan that reacts with lime.
// ITH powder so firing gates are reachable:
//     KAOL -> PORC + WTRV (firing, spawn; 1/50
//     above 1400 K)
//     KAOL + FELS -> 2xPORC (fluxed firing; 1/50
//     above 1200 K — feldspar flux at work)
//     KAOL + BASE -> ZEOL + WATR (hydrothermal
//     zeolite synthesis; 1/100 above 350 K)
//     KAOL + ACID -> SALT + ASH (acid activation,
//     alumina leached; 1/200, slow)
//     KAOL + HFAC -> 2xSALT (HF attacks silicate;
//     1/50)
//     KAOL + CAO -> CNCR + ASH (pozzolanic cement
//     reaction; 1/100 above 900 K)
//     KAOL + CALC -> CNCR + CO2 (cement raw meal;
//     1/100 above 1100 K)
// Deliberate non-reactions: WATR/BRIN (clay is
// plastic in water, not dissolved). No loop risk:
// PORC, ZEOL, CNCR never become KAOL (FELS
// weathering is the only KAOL source besides
// seeding, and it runs downhill).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_KAOL()
{
	Identifier = "DEFAULT_PT_KAOL";
	Name = "KAOL";
	Colour = 0xE8DCC8_rgb;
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

	Weight = 35;

	HeatConduct = 1;
	Description = "Kaolin clay. Fires to porcelain, alkali-activates to zeolite, reacts with lime in cement.";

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
	if (parts[i].temp > 1400.15f && sim->rng.chance(1, 50))
	{
		//@ KAOL -> PORC + WTRV (firing)
		sim->part_change_type(i,x,y,PT_PORC);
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
				// KAOL + FELS -> 2xPORC (fluxed firing)
				if (rt==PT_FELS && parts[i].temp > 1200.15f && sim->rng.chance(1, 50))
				{
					//@ KAOL + FELS -> 2xPORC (fluxed firing)
					sim->part_change_type(i,x,y,PT_PORC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PORC);
					return 0;
				}
				// KAOL + BASE -> ZEOL + WATR (hydrothermal zeolite)
				else if (rt==PT_BASE && parts[i].temp > 350.15f && sim->rng.chance(1, 100))
				{
					//@ KAOL + BASE -> ZEOL + WATR (hydrothermal zeolite)
					sim->part_change_type(i,x,y,PT_ZEOL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// KAOL + ACID -> SALT + ASH (acid activation)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ KAOL + ACID -> SALT + ASH (acid activation)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// KAOL + HFAC -> 2xSALT (HF silicate attack)
				else if (rt==PT_HFAC && sim->rng.chance(1, 50))
				{
					//@ KAOL + HFAC -> 2xSALT (HF silicate attack)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// KAOL + CAO -> CNCR + ASH (pozzolanic cement)
				else if (rt==PT_CAO && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ KAOL + CAO -> CNCR + ASH (pozzolanic cement)
					sim->part_change_type(i,x,y,PT_CNCR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// KAOL + SODC -> ULTR + SALT (synthetic ultramarine furnace, sulfur compressed out)
			else if (rt==PT_SODC && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
			{
				//@ KAOL + SODC -> ULTR + SALT (ultramarine furnace)
				sim->part_change_type(i,x,y,PT_ULTR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
			// KAOL + CALC -> CNCR + CO2 (cement raw meal)
				else if (rt==PT_CALC && parts[i].temp > 1100.15f && sim->rng.chance(1, 100))
				{
					//@ KAOL + CALC -> CNCR + CO2 (cement raw meal)
					sim->part_change_type(i,x,y,PT_CNCR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
