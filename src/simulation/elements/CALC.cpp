#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CALC — calcite / limestone (CaCO3).
//
// Real properties: calcite density ~2.71 g/cm3, specific heat
// ~0.84 J/g/K, thermal conductivity ~1.3-2 W/m/K (CRC Handbook;
// Deer, Howie & Zussman, Rock-Forming Minerals). Limestone is
// the rock form of the same mineral. Calcium carbonate does not
// melt at atmospheric pressure: heated past ~825 C (1098 K) it
// decomposes instead (calcination, the lime-kiln reaction):
//     CaCO3 -> CaO + CO2
// so this element has no engine melt transition (HighTemperature
// is ITH) and the decomposition is handled in update() below,
// spawning a CO2 particle into an empty neighbouring cell. With
// acid it fizzes vigorously — the classic limestone test:
//     CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O
// and it scrubs sulfur dioxide from flue gas (the wet-limestone
// scrubbers in power stations):
//     CaCO3 + SO2 -> CaSO3 + CO2
// Calcium chloride now has an element of its own (CACL, v0.6),
// so the acid reaction produces CACL; calcium sulfite still
// has none, so SALT is used as the soluble-salt proxy for it,
// as in the metal-acid reactions. Limestone is barely soluble
// in pure water, so there is deliberately no WATR reaction.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CALC()
{
	Identifier = "DEFAULT_PT_CALC";
	Name = "CALC";
	Colour = 0xE2D8BC_rgb;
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
	Meltable = 0;
	Hardness = 1;

	// Calcite ~2710 kg/m3.
	Weight = 38;

	HeatConduct = 2;
	Description = "Calcite / limestone. Decomposes to quicklime and CO2 when heated past ~825 C; fizzes in acid and scrubs sulfur dioxide.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// No melt transition: CaCO3 decomposes before it can melt
	// at atmospheric pressure (see update()).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition (calcination) above ~1098 K:
	// CaCO3 -> CaO + CO2. The CO2 needs an empty neighbouring
	// cell; if the neighbourhood is full the particle waits
	// instead of losing the gas — no mass is created or lost.
	if (parts[i].temp > 1098.15f && sim->rng.chance(1, 20))
	{
		for (auto rx = -1; rx <= 1; rx++)
		{
			for (auto ry = -1; ry <= 1; ry++)
			{
				if ((rx || ry) && !pmap[y+ry][x+rx])
				{
					auto np = sim->create_part(-1, x+rx, y+ry, PT_CO2);
					if (np >= 0)
					{
						// Hot gas straight out of the kiln.
						parts[np].temp = parts[i].temp;
						//@ CALC -> CAO + CO2 (thermal decomposition)
						sim->part_change_type(i,x,y,PT_CAO);
					}
					return 0;
				}
			}
		}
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
				// CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O. Vigorous
				// (1/20) — the classic fizz test for limestone.
				// The CALC particle becomes CACL (calcium
				// chloride, added v0.6) and the ACID particle
				// becomes CO2; the real 1:2 stoichiometry is
				// compressed to 1:1 per particle and the water
				// is not tracked.
				if (TYP(r)==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ CALC + ACID -> CACL + CO2 (CaCl2)
					sim->part_change_type(i,x,y,PT_CACL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// Flue-gas desulfurisation:
				// CaCO3 + SO2 -> CaSO3 + CO2. The CALC particle
				// becomes SALT (CaSO3 proxy) and the SO2
				// particle becomes CO2.
				else if (TYP(r)==PT_SO2 && sim->rng.chance(1, 100))
				{
					//@ CALC + SO2 -> SALT + CO2 (CaSO3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Limestone + sand at kiln heat -> calcium silicate + CO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAND) continue;
			if (parts[i].temp > 1100.0f && sim->rng.chance(1, 50))
			{
				//@ CALC + SAND -> CNCR + CO2
				sim->part_change_type(i,x,y,PT_CNCR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Calcite dissolves in carbonated water as calcium bicarbonate solution (BRIN proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CBNW) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ CALC + CBNW -> BRIN + BRIN
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
				return 0;
			}
		}
	}
	return 0;
}
