#include "simulation/ElementCommon.h"
// CAMP - camphor powder (C10H16O), bicyclic
// ketone. Density 0.99 g/cm3, mp 179 C, sublimes
// readily (~204 C), cp ~1.6 J/g/K (CRC Handbook;
// terpene references). Formed by PINN acid
// isomerisation (industrial route compressed).
// Oxygenated but non-phenolic: BASE does nothing
// (deliberate non-reaction). ITH powder so the
// 430-470 K gates are reachable.
// Reactions:
//     CAMP -> GAS + GAS (sublimation to vapour); 1/100 above 470 K
//     CAMP + O2 -> CO2 + WTRV (burning); 1/50; above 430 K
//     CAMP + ETOH -> BRIN + BRIN (dissolves, camphorated spirit); 1/50
//     CAMP + OIL -> BRIN + OIL (dissolves in oil, liniment; oil kept); 1/100
//     CAMP + PLST -> GEL + PLST (plasticises celluloid-type plastic; plastic kept); 1/200
//     CAMP + H2 -> BRIN + H2 (reduction to borneol proxy solution, H2 kept); 1/500
//     CAMP + WATR -> BRIN + WATR (sparingly soluble in water; water kept); 1/500
//     CAMP + BLEA -> ACOH + SALT (slow oxidative destruction); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CAMP()
{
	Identifier = "DEFAULT_PT_CAMP";
	Name = "CAMP";
	Colour = 0xF4F4EC_rgb;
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

	Flammable = 20;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 28;

	HeatConduct = 1;
	Description = "Camphor, waxy subliming ketone. Dissolves in ethanol and oil, plasticises celluloid-type plastic.";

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
	if (parts[i].temp > 470.15f && sim->rng.chance(1, 100))
	{
		//@ CAMP -> GAS + GAS (sublimation to vapour)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_GAS);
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
				// CAMP + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 430.15f && sim->rng.chance(1, 50))
				{
					//@ CAMP + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// CAMP + ETOH -> BRIN + BRIN (dissolves, camphorated spirit)
				else if (rt==PT_ETOH && sim->rng.chance(1, 50))
				{
					//@ CAMP + ETOH -> BRIN + BRIN (dissolves, camphorated spirit)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CAMP + OIL -> BRIN + OIL (dissolves in oil, liniment; oil kept)
				else if (rt==PT_OIL && sim->rng.chance(1, 100))
				{
					//@ CAMP + OIL -> BRIN + OIL (dissolves in oil, liniment; oil kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CAMP + PLST -> GEL + PLST (plasticises celluloid-type plastic; plastic kept)
				else if (rt==PT_PLST && sim->rng.chance(1, 200))
				{
					//@ CAMP + PLST -> GEL + PLST (plasticises celluloid-type plastic; plastic kept)
					sim->part_change_type(i,x,y,PT_GEL);
					return 0;
				}
				// CAMP + H2 -> BRIN + H2 (reduction to borneol proxy solution, H2 kept)
				else if (rt==PT_H2 && sim->rng.chance(1, 500))
				{
					//@ CAMP + H2 -> BRIN + H2 (reduction to borneol proxy solution, H2 kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CAMP + WATR -> BRIN + WATR (sparingly soluble in water; water kept)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ CAMP + WATR -> BRIN + WATR (sparingly soluble in water; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CAMP + BLEA -> ACOH + SALT (slow oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 500))
				{
					//@ CAMP + BLEA -> ACOH + SALT (slow oxidative destruction)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
