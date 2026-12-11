#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// FERO — iron(III) oxide, hematite powder (Fe2O3).
//
// Real properties: hematite density ~5.24 g/cm3, specific
// heat ~0.65 J/g/K, thermal conductivity ~12 W/m/K; it
// decomposes above ~1565 C (1838 K) rather than melting at
// 1 atm (CRC Handbook; NIST Chemistry WebBook), so there is
// no melt transition (HighTemperature = ITH). FERO is the
// refined oxide powder — the iron ore and red pigment —
// distinct from RUST (weathered, hydrated corrosion scale).
// Its signature reaction is the aluminothermic (thermite)
// reduction, ignited once hot enough:
//     Fe2O3 + 2 Al -> Al2O3 + 2 Fe
// (the FERO particle becomes MIRON — the reaction is so
// exothermic, ~ -852 kJ/mol, that the iron product is
// molten, left at 2400 K — and the ALUM particle becomes
// ASH as an Al2O3 proxy, also left at 2400 K; 1/20 above
// 1000 K. The gate sits on the FERO side: FERO has ITH so
// update() sees it hot, and the aluminium neighbour is
// accepted either solid (PT_ALUM, below its 933.47 K melt
// if the FERO alone was heated) or molten (LAVA with ctype
// ALUM, the LEAD solder pattern) — a gate requiring solid
// ALUM above 1000 K would be dead code). Hydrogen reduces
// it — the basis of hydrogen-based green steelmaking:
//     Fe2O3 + 3 H2 -> 2 Fe + 3 H2O
// (FERO becomes IRON and H2 becomes WTRV; 1/100 above
// 700 K). Coke reduces it in the blast furnace
// (carbothermic reduction; the CO product is compressed to
// CO2, no CO element being used here — see CMON for the
// CO-mediated step):
//     Fe2O3 + 3 C -> 2 Fe + 3 CO
// (FERO becomes MIRON, molten at furnace temperature, and
// COAL becomes CO2; 1/100 above 1100 K). It dissolves only
// slowly in acid:
//     Fe2O3 + 6 HCl -> 2 FeCl3 + 3 H2O
// (FERO becomes SALT as an FeCl3 proxy and ACID becomes
// WATR; 1/200 — hematite is notoriously slow to dissolve).
// Carbon monoxide also reduces it; that step lives in
// CMON.cpp. No loop risk: MIRON, ASH, IRON, WTRV, CO2, SALT
// and WATR never turn back into FERO (IRON rusting gives
// RUST, not FERO).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FERO()
{
	Identifier = "DEFAULT_PT_FERO";
	Name = "FERO";
	Colour = 0x8A2A1A_rgb;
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
	Hardness = 3;

	// Hematite ~5240 kg/m3.
	Weight = 73;

	HeatConduct = 12;
	Description = "Iron(III) oxide (hematite). Iron ore and red pigment; thermite reaction with hot aluminium, reduced by hydrogen, coke and CO to iron.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes ~1838 K instead of melting; ITH keeps the
	// hot reduction gates in update() reachable.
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
				// Thermite: Fe2O3 + 2 Al -> Al2O3 + 2 Fe.
				// Gate 1000 K on FERO (ITH, reachable); the
				// aluminium may be solid or molten LAVA(ALUM).
				if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM))
					&& parts[i].temp > 1000.15f && sim->rng.chance(1, 20))
				{
					//@ FERO + ALUM -> MIRON + ASH (thermite)
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = 2400.0f;
					parts[ID(r)].temp = 2400.0f;
					return 0;
				}
				// Hydrogen reduction (green steel):
				// Fe2O3 + 3 H2 -> 2 Fe + 3 H2O, above 700 K.
				else if (rt==PT_H2 && parts[i].temp > 700.15f && sim->rng.chance(1, 100))
				{
					//@ FERO + H2 -> IRON + WTRV
					sim->part_change_type(i,x,y,PT_IRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// Carbothermic reduction (blast furnace):
				// Fe2O3 + 3 C -> 2 Fe + 3 CO, above 1100 K;
				// CO compressed to CO2.
				else if (rt==PT_COAL && parts[i].temp > 1100.15f && sim->rng.chance(1, 100))
				{
					//@ FERO + COAL -> MIRON + CO2
					sim->part_change_type(i,x,y,PT_MIRON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// v0.22: hydrothermal LiFePO4 synthesis (lithium
				// source compressed out). Gate 380 K below PHAC's
				// 431 K transition and LIFP's 700 K gate.
				else if (rt==PT_PHAC && parts[i].temp > 380.15f && sim->rng.chance(1, 100))
				{
					//@ FERO + PHAC -> LIFP + WATR (cathode synthesis)
					sim->part_change_type(i,x,y,PT_LIFP);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Slow acid dissolution:
				// Fe2O3 + 6 HCl -> 2 FeCl3 + 3 H2O.
				else if (rt==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ FERO + ACID -> SALT + WATR (FeCl3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
