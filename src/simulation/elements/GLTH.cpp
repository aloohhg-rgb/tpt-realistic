#include "simulation/ElementCommon.h"
// glutathione powder (C10H17N3O6S), thiol
// antioxidant tripeptide. Density ~1.4 g/cm3,
// decomposes ~195 C, cp ~1.3 J/g/K, soluble
// (biochemistry references). Formed by GLUT + CYST.
// ITH powder, gates reachable.
// Reactions:
//     GLTH -> H2S + SOOT (thermal decomposition, sulfur volatiles); 1/100 above 500 K
//     GLTH + WATR -> BRIN + WATR (dissolves readily, water kept); 1/50
//     GLTH + ACID -> BRIN + WATR (peptide salt in acid); 1/100
//     GLTH + BASE -> BRIN + WATR (peptide salt in alkali); 1/100
//     GLTH + HPOX -> BRIN + WATR (glutathione peroxidase proxy, fastest peroxide scavenger); 1/20
//     GLTH + O2 -> BRIN + WATR (slow air oxidation to oxidised glutathione proxy); 1/500
//     GLTH + COPR -> BRIN + BRIN (copper-thiol binding solution proxy); 1/100
//     GLTH + BLEA -> CO2 + SALT (thiol oxidative destruction, fast); 1/20
static int update(UPDATE_FUNC_ARGS);

void Element::Element_GLTH()
{
	Identifier = "DEFAULT_PT_GLTH";
	Name = "GLTH";
	Colour = 0xEAF5E8_rgb;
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

	Weight = 40;

	HeatConduct = 1;
	Description = "Glutathione, thiol antioxidant. Fastest peroxide scavenger, binds copper, from glutamate plus cysteine.";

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
		//@ GLTH -> H2S + SOOT (thermal decomposition, sulfur volatiles)
		sim->part_change_type(i,x,y,PT_H2S);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_SOOT);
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
				// GLTH + WATR -> BRIN + WATR (dissolves readily, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 50))
				{
					//@ GLTH + WATR -> BRIN + WATR (dissolves readily, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLTH + ACID -> BRIN + WATR (peptide salt in acid)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ GLTH + ACID -> BRIN + WATR (peptide salt in acid)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLTH + BASE -> BRIN + WATR (peptide salt in alkali)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ GLTH + BASE -> BRIN + WATR (peptide salt in alkali)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLTH + HPOX -> BRIN + WATR (glutathione peroxidase proxy, fastest peroxide scavenger)
				else if (rt==PT_HPOX && sim->rng.chance(1, 20))
				{
					//@ GLTH + HPOX -> BRIN + WATR (glutathione peroxidase proxy, fastest peroxide scavenger)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLTH + O2 -> BRIN + WATR (slow air oxidation to oxidised glutathione proxy)
				else if (rt==PT_O2 && sim->rng.chance(1, 500))
				{
					//@ GLTH + O2 -> BRIN + WATR (slow air oxidation to oxidised glutathione proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GLTH + COPR -> BRIN + BRIN (copper-thiol binding solution proxy)
				else if (rt==PT_COPR && sim->rng.chance(1, 100))
				{
					//@ GLTH + COPR -> BRIN + BRIN (copper-thiol binding solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// GLTH + BLEA -> CO2 + SALT (thiol oxidative destruction, fast)
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ GLTH + BLEA -> CO2 + SALT (thiol oxidative destruction, fast)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
