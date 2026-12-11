#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// GRPH — graphite (layered carbon), electrode,
// lubricant and metallurgical reductant.
//
// Real properties: density ~2.26 g/cm3, cp ~0.71
// J/g/K, k ~100 W/m/K in-plane approx., sublimes
// ~3650 C — ITH, electrically conducting (CRC
// Handbook). Formed by graphitising COAL above
// 1600 K (COAL.cpp) and as the carbon left by
// SICB chlorination. Inert to cold ACID/BASE/BRIN
// (why graphite electrodes survive); reacts as a
// fuel and reductant when hot:
//     GRPH + O2 -> 2xCO2 (combustion; 1/50 above
//     900 K)
//     GRPH + WTRV -> CMON + H2 (water-gas; 1/50
//     above 1100 K)
//     GRPH + HSO4 -> ASH + SO2 (intercalation /
//     oxidation, slow; 1/200 above 400 K)
//     GRPH + FLUO -> SALT + ASH (fluorination; 1/20)
//     GRPH + HEMA -> IRON + CO2 (carbothermal
//     reduction; 1/50 above 1000 K)
//     GRPH + CUOX -> COPR + CO2 (reduction; 1/50
//     above 900 K)
//     GRPH + KCLO -> SALT + CO2 (oxidiser burn;
//     1/20 above 700 K)
// No loop risk: CO2/CMON never become GRPH.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GRPH()
{
	Identifier = "DEFAULT_PT_GRPH";
	Name = "GRPH";
	Colour = 0x3A3A42_rgb;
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

	Weight = 50;

	HeatConduct = 100;
	Description = "Graphite. Conducting carbon: electrode and reductant; burns hot, ignores cold acid and alkali.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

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
				// GRPH + O2 -> 2xCO2 (combustion)
				if (rt==PT_O2 && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ GRPH + O2 -> 2xCO2 (combustion)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// GRPH + WTRV -> CMON + H2 (water-gas)
				else if (rt==PT_WTRV && parts[i].temp > 1100.15f && sim->rng.chance(1, 50))
				{
					//@ GRPH + WTRV -> CMON + H2 (water-gas)
					sim->part_change_type(i,x,y,PT_CMON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// GRPH + HSO4 -> ASH + SO2 (intercalation oxidation)
				else if (rt==PT_HSO4 && parts[i].temp > 400.15f && sim->rng.chance(1, 200))
				{
					//@ GRPH + HSO4 -> ASH + SO2 (intercalation oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// GRPH + FLUO -> SALT + ASH (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ GRPH + FLUO -> SALT + ASH (fluorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// GRPH + HEMA -> IRON + CO2 (carbothermal reduction)
				else if (rt==PT_HEMA && parts[i].temp > 1000.15f && sim->rng.chance(1, 50))
				{
					//@ GRPH + HEMA -> IRON + CO2 (carbothermal reduction)
					sim->part_change_type(i,x,y,PT_IRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// GRPH + CUOX -> COPR + CO2 (reduction)
				else if (rt==PT_CUOX && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ GRPH + CUOX -> COPR + CO2 (reduction)
					sim->part_change_type(i,x,y,PT_COPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// GRPH + KCLO -> SALT + CO2 (oxidiser burn)
				else if (rt==PT_KCLO && parts[i].temp > 700.15f && sim->rng.chance(1, 20))
				{
					//@ GRPH + KCLO -> SALT + CO2 (oxidiser burn)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
