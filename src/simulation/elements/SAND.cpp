#include "simulation/ElementCommon.h"

// SAND — silica sand (SiO2), original element. v0.15
// integration (extractive metallurgy): sand is the
// silicon ore, so it joins the ore -> metal chains:
//     Carbothermal: SiO2 + 2 C -> Si + 2 CO, here
//     SAND + COAL -> SLCN + CO2 (1/100 above 1700 K,
//     below SAND's own 1973 K melt to LAVA(GLAS), so
//     the gate is reachable; COAL is ITH)
//     Magnesiothermic: SiO2 + 2 Mg -> Si + 2 MgO,
//     SAND + MAGN -> SLCN + MGOX (1/50 above 900 K,
//     MAGN solid or molten LAVA(MAGN) accepted —
//     MAGN melts at 923 K; the classic thermite-style
//     demonstration, sand plus magnesium ribbon)
// v0.17: SAND + GRPH -> SICB + CMON above 1800 K
// (Acheson process). No loop risk: SLCN, CO2, MGOX
// and SICB never become SAND in update() except
// SICB oxidation, which needs 1200 K+ O2/steam
// (the 1973 K melt to glass is unchanged).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SAND()
{
	Identifier = "DEFAULT_PT_SAND";
	Name = "SAND";
	Colour = 0xFFD090_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.3f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 5;
	Hardness = 1;

	Weight = 90;

	HeatConduct = 150;
	Description = "Sand, Heavy particles. Melts into glass. Reduced by coal or magnesium to silicon at furnace heat.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1973.0f;
	HighTemperatureTransition = PT_LAVA; //@ SAND -> LAVA(GLAS)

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
				// SAND + COAL -> SLCN + CO2 (carbothermal silicon)
				if (rt==PT_COAL && parts[i].temp > 1700.15f && sim->rng.chance(1, 100))
				{
					//@ SAND + COAL -> SLCN + CO2 (carbothermal silicon)
					sim->part_change_type(i,x,y,PT_SLCN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// SAND + GRPH -> SICB + CMON (Acheson process, v0.17:
				// SiO2 + 3 C -> SiC + 2 CO above ~1800 K, below SAND's
				// 1973 K melt; excess-carbon route distinct from the
				// COAL -> SLCN branch above)
				else if (rt==PT_GRPH && parts[i].temp > 1800.15f && sim->rng.chance(1, 50))
				{
					//@ SAND + GRPH -> SICB + CMON (Acheson silicon carbide)
					sim->part_change_type(i,x,y,PT_SICB);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CMON);
					return 0;
				}
				// SAND + MAGN -> SLCN + MGOX (magnesiothermic silicon)
				else if ((rt==PT_MAGN || (rt==PT_LAVA && parts[ID(r)].ctype==PT_MAGN)) && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ SAND + MAGN -> SLCN + MGOX (magnesiothermic silicon)
					sim->part_change_type(i,x,y,PT_SLCN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_MGOX);
					return 0;
				}
			}
		}
	}
	return 0;
}
