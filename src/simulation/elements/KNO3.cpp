#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// KNO3 — potassium nitrate, saltpetre (KNO3).
//
// Real properties: potassium nitrate density ~2.11 g/cm3,
// melting point 334 C (607 K), specific heat ~0.95 J/g/K,
// thermal conductivity ~0.5 W/m/K (CRC Handbook; NIST
// Chemistry WebBook). KNO3 is a fertiliser salt and a strong
// oxidiser: it supplies its own oxygen to a fire, which is
// why it is the oxidiser in traditional pyrotechnics. Heated
// past ~400 C (673 K) it decomposes, releasing oxygen gas:
//     2 KNO3 -> 2 KNO2 + O2
// (the KNO3 particle becomes O2 at 1/200 above 673 K; the
// KNO2 residue is not tracked — the same 1:1 compression as
// the CALC calcination). KNO3 is also very soluble in water
// (~316 g/L at 20 C, much more when hot), so it dissolves to
// SLTW (salt-water proxy). This element is deliberately kept
// as a salt with an oxidiser/decomposition behaviour only: no
// fuel-mixing or explosive-recipe steps are implemented here.
// No loop risk: O2 and SLTW never turn back into KNO3.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_KNO3()
{
	Identifier = "DEFAULT_PT_KNO3";
	Name = "KNO3";
	Colour = 0xEDEEE6_rgb;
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

	// Potassium nitrate ~2110 kg/m3.
	Weight = 29;

	HeatConduct = 1;
	Description = "Potassium nitrate (saltpetre). Fertiliser salt and oxidiser; decomposes above ~400 C releasing oxygen; very soluble in water.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 607.15f;
	HighTemperatureTransition = PT_LAVA; //@ KNO3 -> LAVA(KNO3)

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition: 2 KNO3 -> 2 KNO2 + O2. The KNO3
	// particle becomes O2 (the KNO2 residue is not tracked);
	// slow (1/200) so a hot pile vents oxygen gradually rather
	// than all at once. Gate 600 K, just below the 607.15 K
	// melt: the real decomposition sets in around 673 K, in
	// the melt, so a gate above the melt would be unreachable
	// for solid KNO3 (the same trap as the first v0.6 solder
	// gate); the gate is compressed to just below the melting
	// point so the solid can vent oxygen before melting.
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 200))
	{
		//@ KNO3 -> O2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_O2);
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
				// KNO3 dissolves readily in water. Both
				// particles become SLTW (salt-water proxy).
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 50))
				{
					//@ KNO3 + WATR -> 2xSLTW
					sim->part_change_type(i,x,y,PT_SLTW);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SLTW);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Saltpetre + charcoal: black-powder oxidiser step to potassium carbonate.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_COAL) continue;
			if (parts[i].temp > 560.0f && sim->rng.chance(1, 20))
			{
				//@ KNO3 + COAL -> POTC + CO2
				sim->part_change_type(i,x,y,PT_POTC);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.34 cross reaction: Saltpetre oxidises hot sawdust.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAWD) continue;
			if (parts[i].temp > 550.0f && sim->rng.chance(1, 30))
			{
				//@ KNO3 + SAWD -> POTC + CO2
				sim->part_change_type(i,x,y,PT_POTC);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Saltpetre oxidises hot coal (black-powder chemistry); carbonate/salt proxy + CO2. Gate below 607 K melt.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BCOL) continue;
			if (parts[i].temp > 520.0f && sim->rng.chance(1, 50))
			{
				//@ KNO3 + BCOL -> SALT + CO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Saltpetre seed priming triggers germination.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SEED) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ KNO3 + SEED -> POTA + PLNT
				sim->part_change_type(i,x,y,PT_POTA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_PLNT);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Potassium nitrate fertiliser feeds vine growth into plant tissue, leaving potash.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_VINE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ KNO3 + VINE -> POTA + PLNT
				sim->part_change_type(i,x,y,PT_POTA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_PLNT);
				return 0;
			}
		}
	}
	return 0;
}
