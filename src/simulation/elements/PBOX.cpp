#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PBOX — lead(II) oxide powder (PbO, litharge).
//
// Real properties: density ~9.53 g/cm3, melting point
// 888 C (1161 K), specific heat ~0.20 J/g/K approx.,
// thermal conductivity ~2 W/m/K approx. (CRC Handbook;
// NIST Chemistry WebBook). Yellow-red pigment and
// lead-acid battery / lead smelting intermediate; toxic.
// ITH (the CUOX pattern) so the hot gates are reachable.
// Smelting reductions to lead metal (left hot, so LEAD
// melts to LAVA(LEAD) next tick, mp 600 K):
//     PbO + C -> Pb + CO (game: CO2, coke excess)
// (PBOX becomes LEAD, COAL becomes CO2; 1/50 above
// 800 K)
//     PbO + CO -> Pb + CO2
// (PBOX becomes LEAD, CMON becomes CO2; 1/50 above
// 600 K)
//     PbO + H2 -> Pb + H2O
// (PBOX becomes LEAD, H2 becomes WTRV; 1/100 above
// 500 K). Aluminium reduces it thermite-style:
//     3 PbO + 2 Al -> 3 Pb + Al2O3
// (PBOX becomes LEAD, ALUM — solid or molten LAVA(ALUM),
// the FERO/CUOX pattern — becomes ASH, both left at
// 1400 K; 1/20 above 1000 K, gate on the ITH side).
// Acids dissolve it:
//     PbO + 2 HCl -> PbCl2 + H2O
// (PBOX becomes SALT, ACID becomes WATR; 1/50)
//     PbO + H2SO4 -> PbSO4 + H2O
// (PBOX becomes SALT as a lead-sulfate proxy, HSO4
// becomes WATR; 1/20 — the battery-plate reaction).
// No loop risk: LEAD, CO2, WTRV, ASH, SALT and WATR
// never become PBOX (LEAD oxidation gives ASH).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PBOX()
{
	Identifier = "DEFAULT_PT_PBOX";
	Name = "PBOX";
	Colour = 0xD8A03C_rgb;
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

	Weight = 95;

	HeatConduct = 2;
	Description = "Lead(II) oxide (litharge). Toxic yellow powder; smelted by coke, CO or hydrogen to lead, thermite-reduced by aluminium.";

	Properties = TYPE_PART | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH keeps the hot gates in update() reachable.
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
				// 3 PbO + 2 Al -> 3 Pb + Al2O3 (thermite-style).
				if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 1000.15f && sim->rng.chance(1, 20))
				{
					//@ PBOX + ALUM -> LEAD + ASH
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = 1400.0f;
					parts[ID(r)].temp = 1400.0f;
					return 0;
				}
				// PbO + C -> Pb + CO2, smelting heat.
				else if (rt==PT_COAL && parts[i].temp > 800.15f && sim->rng.chance(1, 50))
				{
					//@ PBOX + COAL -> LEAD + CO2
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// PbO + CO -> Pb + CO2, heated.
				else if (rt==PT_CMON && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ PBOX + CMON -> LEAD + CO2
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// PbO + H2 -> Pb + H2O, heated.
				else if (rt==PT_H2 && parts[i].temp > 500.15f && sim->rng.chance(1, 100))
				{
					//@ PBOX + H2 -> LEAD + WTRV
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// PbO + H2SO4 -> PbSO4 + H2O (battery plate).
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ PBOX + HSO4 -> SALT + WATR (PbSO4)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// PbO + 2 HCl -> PbCl2 + H2O.
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ PBOX + ACID -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}

	return 0;
}
