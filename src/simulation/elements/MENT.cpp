#include "simulation/ElementCommon.h"
// MENT - menthol powder (C10H20O), mint
// monoterpene alcohol. Density 0.89 g/cm3,
// mp 42 C, bp 212 C, cp ~1.9 J/g/K (CRC
// Handbook; terpene references). Formed by THYM
// hydrogenation (industrial route). Hot O2
// dehydrogenates it back to THYM; acid
// dehydrates it toward LIMN. Non-phenolic: BASE
// does nothing. ITH powder, gates reachable.
// Reactions:
//     MENT -> GAS + ACOH (thermal decomposition, menthone proxy); 1/100 above 470 K
//     MENT + O2 -> THYM + WTRV (oxidative dehydrogenation to thymol); 1/200; above 430 K
//     MENT + ACID -> LIMN + WATR (acid dehydration to menthadiene/limonene proxy); 1/200
//     MENT + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/50
//     MENT + FATT -> BRIN + FATT (dissolves in fat, ointment; fat kept); 1/100
//     MENT + WATR -> BRIN + WATR (sparingly soluble in water; water kept); 1/500
//     MENT + BLEA -> ACOH + SALT (oxidation to menthone proxy); 1/200
//     MENT + HSO4 -> SOOT + SO2 (hot acid charring); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MENT()
{
	Identifier = "DEFAULT_PT_MENT";
	Name = "MENT";
	Colour = 0xEEF4EE_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 27;

	HeatConduct = 1;
	Description = "Menthol, mint alcohol. Dehydrogenates hot in oxygen to thymol, dehydrates in acid toward limonene.";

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
		//@ MENT -> GAS + ACOH (thermal decomposition, menthone proxy)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_ACOH);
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
				// MENT + O2 -> THYM + WTRV (oxidative dehydrogenation to thymol)
				if (rt==PT_O2 && parts[i].temp > 430.15f && sim->rng.chance(1, 200))
				{
					//@ MENT + O2 -> THYM + WTRV (oxidative dehydrogenation to thymol)
					sim->part_change_type(i,x,y,PT_THYM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// MENT + ACID -> LIMN + WATR (acid dehydration to menthadiene/limonene proxy)
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ MENT + ACID -> LIMN + WATR (acid dehydration to menthadiene/limonene proxy)
					sim->part_change_type(i,x,y,PT_LIMN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// MENT + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 50))
				{
					//@ MENT + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// MENT + FATT -> BRIN + FATT (dissolves in fat, ointment; fat kept)
				else if (rt==PT_FATT && sim->rng.chance(1, 100))
				{
					//@ MENT + FATT -> BRIN + FATT (dissolves in fat, ointment; fat kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// MENT + WATR -> BRIN + WATR (sparingly soluble in water; water kept)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ MENT + WATR -> BRIN + WATR (sparingly soluble in water; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// MENT + BLEA -> ACOH + SALT (oxidation to menthone proxy)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ MENT + BLEA -> ACOH + SALT (oxidation to menthone proxy)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// MENT + HSO4 -> SOOT + SO2 (hot acid charring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 100))
				{
					//@ MENT + HSO4 -> SOOT + SO2 (hot acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
