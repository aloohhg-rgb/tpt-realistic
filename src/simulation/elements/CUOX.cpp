#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CUOX — copper(II) oxide powder (CuO).
//
// Real properties: density ~6.31 g/cm3, decomposes to
// Cu2O above ~1326 C (1599 K) rather than melting at
// 1 atm, specific heat ~0.535 J/g/K, thermal conductivity
// ~20 W/m/K approx. (CRC Handbook; NIST Chemistry
// WebBook); ITH, the FERO pattern. The classic school
// reduction — black CuO over hot copper-turnings chemistry
// in reverse:
//     CuO + H2 -> Cu + H2O
// (CUOX becomes COPR, H2 becomes WTRV; 1/50 above 500 K).
// Carbon monoxide reduces it in the furnace:
//     CuO + CO -> Cu + CO2
// (CUOX becomes COPR, CMON becomes CO2; 1/50 above 600 K).
// Coke reduces it carbothermically:
//     2 CuO + C -> 2 Cu + CO2
// (CUOX becomes COPR, COAL becomes CO2; 1/100 above 900 K).
// Aluminium reduces it thermite-style, very exothermic:
//     3 CuO + 2 Al -> 3 Cu + Al2O3
// (CUOX becomes COPR left at 1600 K so it melts to
// LAVA(COPR) next tick, ALUM — solid or molten LAVA(ALUM),
// the FERO thermite pattern — becomes ASH at 1600 K;
// 1/20 above 1000 K, gate on the ITH CUOX side). Acid
// dissolves it:
//     CuO + 2 HCl -> CuCl2 + H2O
// (CUOX becomes SALT, ACID becomes WATR; 1/50). No loop
// risk: COPR/WTRV/CO2/ASH/SALT/WATR never become CUOX
// (COPR oxidation gives CUSO/RUST-class products, not CUOX).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CUOX()
{
	Identifier = "DEFAULT_PT_CUOX";
	Name = "CUOX";
	Colour = 0x241E1C_rgb;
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

	Weight = 89;

	HeatConduct = 20;
	Description = "Copper(II) oxide. Black powder; reduced by hydrogen, CO, coke and hot aluminium to copper, dissolves in acid.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes / sublimes rather than melting at 1 atm; ITH
	// keeps the hot gates in update() reachable (v0.7 rule).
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
				// 3 CuO + 2 Al -> 3 Cu + Al2O3 (thermite-style).
				if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 1000.15f && sim->rng.chance(1, 20))
				{
					//@ CUOX + ALUM -> COPR + ASH
					sim->part_change_type(i,x,y,PT_COPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = 1600.0f;
					parts[ID(r)].temp = 1600.0f;
					return 0;
				}
				// CuO + H2 -> Cu + H2O, heated.
				else if (rt==PT_H2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ CUOX + H2 -> COPR + WTRV
					sim->part_change_type(i,x,y,PT_COPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// CuO + CO -> Cu + CO2, heated.
				else if (rt==PT_CMON && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ CUOX + CMON -> COPR + CO2
					sim->part_change_type(i,x,y,PT_COPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// 2 CuO + C -> 2 Cu + CO2, furnace heat.
				else if (rt==PT_COAL && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ CUOX + COAL -> COPR + CO2
					sim->part_change_type(i,x,y,PT_COPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// CuO + 2 HCl -> CuCl2 + H2O.
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ CUOX + ACID -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}

	return 0;
}
