#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CACA — calcium carbide powder (CaC2).
//
// Real properties: density ~2.22 g/cm3, melting point
// ~2160 C, specific heat ~0.9 J/g/K approx. (CRC
// Handbook; NIST Chemistry WebBook). Made from lime
// and coke in an arc furnace; the old acetylene-lamp
// and welding-gas feedstock. ITH, so the hot gate is
// reachable. Its signature reaction is violently
// exothermic hydrolysis:
//     CaC2 + 2 H2O -> C2H2 + Ca(OH)2
// (CACA becomes CALH, the water parcel becomes
// flammable GAS as the acetylene proxy — ACET in this
// fork is acetone, so no dedicated acetylene element
// exists; both parcels are heated +40 K, capped, for
// the exotherm; 1/5, fast). Acids do the same:
//     CaC2 + 2 HCl -> C2H2 + CaCl2
// (CACA becomes SALT, ACID becomes GAS; 1/10)
//     CaC2 + H2SO4 -> C2H2 + CaSO4
// (CACA becomes GYPS, HSO4 becomes GAS; 1/10).
// Ethanol reacts much more slowly (alkoxide proxy):
//     CaC2 + 2 C2H5OH -> C2H2 + Ca(OC2H5)2
// (CACA becomes CALH, ETOH becomes GAS; 1/100).
// Hot carbide burns in oxygen and chlorine:
//     CaC2 + 5/2 O2 -> CaCO3 + CO2
// (CACA becomes CALC, O2 becomes CO2; 1/20 above
// 800 K)
//     CaC2 + Cl2 -> CaCl2 + 2 C
// (CACA becomes SALT, CHLO becomes SOOT, heated
// +100 K capped; 1/20). No loop risk: CALH, GAS,
// SALT, GYPS, CALC, CO2 and SOOT never become CACA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CACA()
{
	Identifier = "DEFAULT_PT_CACA";
	Name = "CACA";
	Colour = 0x5A564E_rgb;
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
	Hardness = 2;

	Weight = 22;

	HeatConduct = 1;
	Description = "Calcium carbide. Water gives flammable acetylene gas and slaked lime, exothermically; keep dry.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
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
				// CaC2 + 2 H2O -> C2H2 + Ca(OH)2, exothermic.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 5))
				{
					//@ CACA + WATR -> CALH + GAS (acetylene proxy)
					sim->part_change_type(i,x,y,PT_CALH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
					parts[i].temp = std::min(parts[i].temp + 40.0f, 400.0f);
					parts[ID(r)].temp = std::min(parts[ID(r)].temp + 40.0f, 400.0f);
					return 0;
				}
				// CaC2 + 2 HCl -> C2H2 + CaCl2.
				else if (rt==PT_ACID && sim->rng.chance(1, 10))
				{
					//@ CACA + ACID -> SALT + GAS
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
					return 0;
				}
				// CaC2 + H2SO4 -> C2H2 + CaSO4.
				else if (rt==PT_HSO4 && sim->rng.chance(1, 10))
				{
					//@ CACA + HSO4 -> GYPS + GAS
					sim->part_change_type(i,x,y,PT_GYPS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
					return 0;
				}
				// Slow alcoholysis to acetylene.
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ CACA + ETOH -> CALH + GAS
					sim->part_change_type(i,x,y,PT_CALH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
					return 0;
				}
				// Hot carbide burns to carbonate + CO2.
				else if (rt==PT_O2 && parts[i].temp > 800.15f && sim->rng.chance(1, 20))
				{
					//@ CACA + O2 -> CALC + CO2
					sim->part_change_type(i,x,y,PT_CALC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// CaC2 + Cl2 -> CaCl2 + 2 C, violent.
				else if (rt==PT_CHLO && sim->rng.chance(1, 20))
				{
					//@ CACA + CHLO -> SALT + SOOT
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					parts[i].temp = std::min(parts[i].temp + 100.0f, 600.0f);
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Calcium carbide with heavy water gives deuterated acetylene gas and slaked lime.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DEUT) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ CACA + DEUT -> CALH + GAS
				sim->part_change_type(i,x,y,PT_CALH);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
				return 0;
			}
		}
	}
	return 0;
}
