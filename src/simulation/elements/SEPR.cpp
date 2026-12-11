#include "simulation/ElementCommon.h"
// SEPR - polyolefin battery separator solid, microporous
// PE/PP membrane. Bulk density ~0.9 g/cm3, cp ~1.9 J/g/K
// approx.; PE layer melts ~135 C closing the pores
// (thermal shutdown), PP scaffold holds to ~165 C
// (battery-materials references). ITH, shutdown modelled
// by the 430 K gate to POLY. Formed by laminating/
// stretching PPRO + POLY (PPRO.cpp, PP/PE trilayer).
// Hydrophobic: WATR/BRIN do nothing, ELYT wets it.
// Reactions:
//     SEPR -> POLY (thermal shutdown, pores melt shut); 1/50 above 430 K
//     SEPR + O2 -> CO2 + WTRV (burning); 1/50 above 550 K
//     SEPR + OZON -> ASH + O2 (ozone ageing); 1/500
//     SEPR + TOLU -> 2xOIL (hot solvent swelling); 1/200 above 350 K
//     SEPR + FLUO -> ASH + ACID (fluorination); 1/50
//     SEPR + HSO4 -> SOOT + SO2 (hot acid charring); 1/200 above 450 K
//     SEPR + PERM -> OIL + ASH (oxidative ageing); 1/200 above 350 K
//     SEPR + ACET -> OIL (solvent swelling, acetone kept); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SEPR()
{
	Identifier = "DEFAULT_PT_SEPR";
	Name = "SEPR";
	Colour = 0xF0EDE4_rgb;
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

	Flammable = 20;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 18;

	HeatConduct = 1;
	Description = "Polyolefin battery separator. Melts shut when hot (thermal shutdown), hydrophobic, burns and ages like polypropylene.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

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
	if (parts[i].temp > 430.15f && sim->rng.chance(1, 50))
	{
		//@ SEPR -> POLY (thermal shutdown, pores melt shut)
		sim->part_change_type(i,x,y,PT_POLY);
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
				// SEPR + O2 -> CO2 + WTRV (burning)
				if (rt==PT_O2 && parts[i].temp > 550.15f && sim->rng.chance(1, 50))
				{
					//@ SEPR + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// SEPR + OZON -> ASH + O2 (ozone ageing)
				else if (rt==PT_OZON && sim->rng.chance(1, 500))
				{
					//@ SEPR + OZON -> ASH + O2 (ozone ageing)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// SEPR + TOLU -> 2xOIL (hot solvent swelling)
				else if (rt==PT_TOLU && parts[i].temp > 350.15f && sim->rng.chance(1, 200))
				{
					//@ SEPR + TOLU -> 2xOIL (hot solvent swelling)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// SEPR + FLUO -> ASH + ACID (fluorination)
				else if (rt==PT_FLUO && sim->rng.chance(1, 50))
				{
					//@ SEPR + FLUO -> ASH + ACID (fluorination)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// SEPR + HSO4 -> SOOT + SO2 (hot acid charring)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ SEPR + HSO4 -> SOOT + SO2 (hot acid charring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// SEPR + PERM -> OIL + ASH (oxidative ageing)
				else if (rt==PT_PERM && parts[i].temp > 350.15f && sim->rng.chance(1, 200))
				{
					//@ SEPR + PERM -> OIL + ASH (oxidative ageing)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// SEPR + ACET -> OIL (solvent swelling, acetone kept)
				else if (rt==PT_ACET && sim->rng.chance(1, 500))
				{
					//@ SEPR + ACET -> OIL (solvent swelling, acetone kept)
					sim->part_change_type(i,x,y,PT_OIL);
					return 0;
				}
			}
		}
	}
	return 0;
}
