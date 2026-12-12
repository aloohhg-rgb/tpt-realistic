#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// CASS — cassiterite powder (SnO2, tinstone).
//
// Real properties: density ~6.95 g/cm3 (heavy for
// an ore — panning works), specific heat
// ~0.35 J/g/K, melts 1630 C (CRC Handbook; NIST
// Chemistry WebBook). Bronze-age tin source:
//     Smelting: SnO2 + C -> Sn + CO2 (TIN + CO2;
//     1/20 above 900 K; COAL is ITH. The TIN parcel
//     is above tin's 505 K melt and liquefies to
//     LAVA(TIN) next frame — molten tin run-off)
//     CASS + CMON -> TIN + CO2 (1/50 above 800 K)
//     CASS + H2 -> TIN + WTRV (1/50 above 600 K)
//     Aluminothermic: CASS + ALUM -> TIN + ASH
//     (+60 K capped at 1200 K; 1/50 above 900 K,
//     ALUM solid or molten LAVA(ALUM) accepted)
//     Alkali fusion compressed: CASS + BASE ->
//     SALT + WATR (stannate; 1/100)
//     CASS + HFAC -> SALT + WATR (fluorostannate;
//     1/50)
//     Hot concentrated acid only: CASS + HSO4 ->
//     SALT + WATR (1/200 above 450 K)
// Deliberate non-reaction: cold dilute ACID
// (cassiterite famously resists it — that is why
// it survives in stream gravels). No loop risk:
// TIN, SALT and ASH never become CASS.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CASS()
{
	Identifier = "DEFAULT_PT_CASS";
	Name = "CASS";
	Colour = 0x55453A_rgb;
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

	Weight = 70;

	HeatConduct = 1;
	Description = "Cassiterite. Tin ore SnO2; coal, carbon monoxide, hydrogen or aluminium reduce it to tin. Resists cold acid.";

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
				// CASS + COAL -> TIN + CO2 (smelting)
				if (rt==PT_COAL && parts[i].temp > 900.15f && sim->rng.chance(1, 20))
				{
					//@ CASS + COAL -> TIN + CO2 (smelting)
					sim->part_change_type(i,x,y,PT_TIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// CASS + CMON -> TIN + CO2 (reduction)
				else if (rt==PT_CMON && parts[i].temp > 800.15f && sim->rng.chance(1, 50))
				{
					//@ CASS + CMON -> TIN + CO2 (reduction)
					sim->part_change_type(i,x,y,PT_TIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// CASS + H2 -> TIN + WTRV (hydrogen reduction)
				else if (rt==PT_H2 && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ CASS + H2 -> TIN + WTRV (hydrogen reduction)
					sim->part_change_type(i,x,y,PT_TIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// CASS + ALUM -> TIN + ASH (aluminothermic)
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ CASS + ALUM -> TIN + ASH (aluminothermic)
					sim->part_change_type(i,x,y,PT_TIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = std::min(parts[i].temp + 60.0f, 1200.0f);
					return 0;
				}
				// CASS + BASE -> SALT + WATR (stannate fusion)
				else if (rt==PT_BASE && sim->rng.chance(1, 100))
				{
					//@ CASS + BASE -> SALT + WATR (stannate fusion)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CASS + HFAC -> SALT + WATR (fluorostannate)
				else if (rt==PT_HFAC && sim->rng.chance(1, 50))
				{
					//@ CASS + HFAC -> SALT + WATR (fluorostannate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CASS + HSO4 -> SALT + WATR (hot acid only)
				else if (rt==PT_HSO4 && parts[i].temp > 450.15f && sim->rng.chance(1, 200))
				{
					//@ CASS + HSO4 -> SALT + WATR (hot acid only)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
