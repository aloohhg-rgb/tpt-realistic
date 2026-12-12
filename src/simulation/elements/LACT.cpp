#include "simulation/ElementCommon.h"
// LACT - lactose powder, milk sugar (C12H22O11), also the
// milk-solids proxy. Density 1.52 g/cm3, cp ~1.2 J/g/K,
// decomposes ~202 C, least soluble common sugar ~216 g/L (CRC
// Handbook; food-science references). Reducing sugar; ordinary
// yeast cannot ferment it (no lactase, deliberate non-reaction).
// Formed from CASE + FATT milk-solids drying (CASE.cpp,
// compressed proxy). ITH so hot gates are reachable.
// Reactions:
//     LACT -> SOOT + WTRV (caramelisation, highest of the sugars); 1/100 above 476 K
//     LACT + WATR -> BRIN + BRIN (dissolution, slowest of the sugars); 1/500
//     LACT + ACID -> CASE + BRIN (acid curdling of milk proxy, curd + whey); 1/100
//     LACT + CITR -> GLUC + BRIN (hydrolysis to glucose + galactose solution proxy); 1/200
//     LACT + CASE -> SOOT + SOOT (Maillard browning, dulce de leche); 1/100 [parts[i].temp > 420.15f]
//     LACT + BASE -> BRIN + SALT (alkaline degradation / lactulose isomerisation proxy); 1/200
//     LACT + AMMO -> SOOT + WATR (ammonium caramel colour E150c); 1/100 [parts[i].temp > 400.15f]
//     LACT + HSO4 -> SOOT + SO2 (concentrated-acid charring); 1/50

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LACT()
{
	Identifier = "DEFAULT_PT_LACT";
	Name = "LACT";
	Colour = 0xF2EAD8_rgb;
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

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 22;

	HeatConduct = 1;
	Description = "Lactose (milk sugar). Least soluble sugar, curdles to casein with acid, browns with protein (dulce de leche), yeast cannot ferment it.";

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
	if (parts[i].temp > 476.15f && sim->rng.chance(1, 100))
	{
		//@ LACT -> SOOT + WTRV (caramelisation, highest of the sugars)
		sim->part_change_type(i,x,y,PT_SOOT);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_WTRV);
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
				// LACT + WATR -> BRIN + BRIN (dissolution, slowest of the sugars)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ LACT + WATR -> BRIN + BRIN (dissolution, slowest of the sugars)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LACT + ACID -> CASE + BRIN (acid curdling of milk proxy, curd + whey)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ LACT + ACID -> CASE + BRIN (acid curdling of milk proxy, curd + whey)
					sim->part_change_type(i,x,y,PT_CASE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LACT + CITR -> GLUC + BRIN (hydrolysis to glucose + galactose solution proxy)
				else if (rt==PT_CITR && sim->rng.chance(1, 200))
				{
					//@ LACT + CITR -> GLUC + BRIN (hydrolysis to glucose + galactose solution proxy)
					sim->part_change_type(i,x,y,PT_GLUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LACT + CASE -> SOOT + SOOT (Maillard browning, dulce de leche)
				else if (rt==PT_CASE && parts[i].temp > 420.15f && sim->rng.chance(1, 100))
				{
					//@ LACT + CASE -> SOOT + SOOT (Maillard browning, dulce de leche)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// LACT + BASE -> BRIN + SALT (alkaline degradation / lactulose isomerisation proxy)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ LACT + BASE -> BRIN + SALT (alkaline degradation / lactulose isomerisation proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LACT + AMMO -> SOOT + WATR (ammonium caramel colour E150c)
				else if (rt==PT_AMMO && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ LACT + AMMO -> SOOT + WATR (ammonium caramel colour E150c)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LACT + FATT -> CHOL + BRIN (milk-fat cholesterol extraction, v0.25; LACT is milk-solids proxy)
				else if (rt==PT_FATT && sim->rng.chance(1, 500))
				{
					//@ LACT + FATT -> CHOL + BRIN (milk-fat cholesterol extraction)
					sim->part_change_type(i,x,y,PT_CHOL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// LACT + HSO4 -> SOOT + SO2 (concentrated-acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ LACT + HSO4 -> SOOT + SO2 (concentrated-acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
