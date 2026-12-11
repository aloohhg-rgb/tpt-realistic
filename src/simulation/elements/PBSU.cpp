#include "simulation/ElementCommon.h"
// PBSU - lead(II) sulfate powder (PbSO4), the discharged
// lead-acid battery plate material. Density ~6.29 g/cm3,
// cp ~0.36 J/g/K, decomposes ~1000 C, famously insoluble
// in dilute acid - which is why it stays on the plate
// (CRC Handbook). ITH. Formed at both plates: PBOX +
// HSO4 (PBOX.cpp, product upgraded from SALT proxy) and
// LEAD + HSO4 discharge (LEAD.cpp).
// Reactions:
//     PBSU -> PBOX + SO2 (thermal decomposition); 1/100 above 1000 K
//     PBSU + COAL -> LEAD + SO2 (smelting reduction); 1/50 above 800 K
//     PBSU + BASE -> PBOX + SALT (alkali conversion); 1/50
//     PBSU + SODC -> ASH + SALT (desulfurisation, PbCO3 proxy); 1/100
//     PBSU + ZINC -> LEAD + SALT (cementation); 1/100
//     PBSU + IRON -> LEAD + FERO (galvanic displacement); 1/200
//     PBSU + H2 -> LEAD + WTRV (hydrogen reduction); 1/200 above 600 K
//     PBSU + CMON -> LEAD + CO2 (CO reduction); 1/100 above 600 K

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PBSU()
{
	Identifier = "DEFAULT_PT_PBSU";
	Name = "PBSU";
	Colour = 0xEDEAE2_rgb;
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

	Weight = 63;

	HeatConduct = 1;
	Description = "Lead sulfate, the discharged lead-acid plate material. Insoluble in acid; smelts back to lead with carbon.";

	Properties = TYPE_PART | PROP_DEADLY | PROP_NEUTPASS;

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
	if (parts[i].temp > 1000.15f && sim->rng.chance(1, 100))
	{
		//@ PBSU -> PBOX + SO2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_PBOX);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_SO2);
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
				// PBSU + COAL -> LEAD + SO2 (smelting reduction)
				if (rt==PT_COAL && parts[i].temp > 800.15f && sim->rng.chance(1, 50))
				{
					//@ PBSU + COAL -> LEAD + SO2 (smelting reduction)
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// PBSU + BASE -> PBOX + SALT (alkali conversion)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ PBSU + BASE -> PBOX + SALT (alkali conversion)
					sim->part_change_type(i,x,y,PT_PBOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PBSU + SODC -> ASH + SALT (desulfurisation, PbCO3 proxy)
				else if (rt==PT_SODC && sim->rng.chance(1, 100))
				{
					//@ PBSU + SODC -> ASH + SALT (desulfurisation, PbCO3 proxy)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PBSU + ZINC -> LEAD + SALT (cementation)
				else if ((rt==PT_ZINC || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ZINC)) && sim->rng.chance(1, 100))
				{
					//@ PBSU + ZINC -> LEAD + SALT (cementation)
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PBSU + IRON -> LEAD + FERO (galvanic displacement)
				else if (rt==PT_IRON && sim->rng.chance(1, 200))
				{
					//@ PBSU + IRON -> LEAD + FERO (galvanic displacement)
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_FERO);
					return 0;
				}
				// PBSU + H2 -> LEAD + WTRV (hydrogen reduction)
				else if (rt==PT_H2 && parts[i].temp > 600.15f && sim->rng.chance(1, 200))
				{
					//@ PBSU + H2 -> LEAD + WTRV (hydrogen reduction)
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// PBSU + CMON -> LEAD + CO2 (CO reduction)
				else if (rt==PT_CMON && parts[i].temp > 600.15f && sim->rng.chance(1, 100))
				{
					//@ PBSU + CMON -> LEAD + CO2 (CO reduction)
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
