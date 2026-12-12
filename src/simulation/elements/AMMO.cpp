#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// AMMO — ammonia gas (NH3).
//
// Real properties: ammonia is a colourless, pungent gas, density
// 0.73 kg/m3 at STP (lighter than air), boiling point -33 C
// (240 K), very soluble in water (~30 % by mass at 20 C, forming
// ammonium hydroxide). It is a base, so it neutralises acids:
//     NH3 + HCl -> NH4Cl   (ammonium chloride, a solid salt)
// which is why AMMO next to ACID becomes SALT and the acid is
// spent. Ammonia is also the main nitrogen fertiliser: plants take
// up NH3/NH4+ as a nitrogen source, so AMMO next to PLNT promotes
// growth (the game compresses uptake + growth into a chance for a
// new PLNT sprout in an empty neighbouring cell).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_AMMO()
{
	Identifier = "DEFAULT_PT_AMMO";
	Name = "AMMO";
	Colour = 0xD8E6F0_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	// NH3 0.73 kg/m3: lighter than air, rises slowly.
	Gravity = -0.05f;
	Diffusion = 2.0f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 1;

	HeatConduct = 60;
	Description = "Ammonia gas. Neutralises acid to salt, fertilises plants. Lighter than air.";

	Properties = TYPE_GAS;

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
				// v0.23: 2 NH3 + H2SO4 -> (NH4)2SO4 fertiliser.
				if (TYP(r)==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ AMMO + HSO4 -> AMSU + WATR (ammonium sulfate fertiliser)
					sim->part_change_type(i,x,y,PT_AMSU);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				else if (TYP(r)==PT_ACID && sim->rng.chance(1, 20))
				{
					// NH3 + HCl -> NH4Cl (solid). The ammonia
					// particle becomes SALT and the acid particle
					// is consumed; 2 particles -> 1 (the gas
					// volume is lost, as the product is a solid).
					//@ AMMO + ACID -> SALT
					sim->part_change_type(i,x,y,PT_SALT);
					sim->kill_part(ID(r));
					return 0;
				}
				else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 100))
				{
					// Nitrogen fertiliser: a nearby plant grows a
					// new sprout into an empty neighbouring cell.
					//@ AMMO + PLNT -> AMMO + 2xPLNT
					for (auto gx = -1; gx <= 1; gx++)
					{
						for (auto gy = -1; gy <= 1; gy++)
						{
							if ((gx || gy) && !pmap[y+gy][x+gx])
							{
								auto np = sim->create_part(-1, x+gx, y+gy, PT_PLNT);
								if (np >= 0)
								{
									parts[np].life = 0;
									parts[np].ctype = parts[ID(r)].ctype;
								}
								return 0;
							}
						}
					}
				}
				// AMMO + ACOH -> NYLN + WATR (amide condensation, compressed)
				else if (TYP(r)==PT_ACOH && sim->rng.chance(1, 100))
				{
					//@ AMMO + ACOH -> NYLN + WATR (amide condensation, compressed)
					sim->part_change_type(i,x,y,PT_NYLN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Industrial urea synthesis: 2NH3 + CO2 -> urea + H2O (compressed, hot).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CO2) continue;
			if (parts[i].temp > 400.0f && sim->rng.chance(1, 100))
			{
				//@ AMMO + CO2 -> UREA + WATR
				sim->part_change_type(i,x,y,PT_UREA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Ammonia neutralises caustic (acidic) gas to salt and water.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CAUS) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ AMMO + CAUS -> SALT + WATR
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Platinum catalyses ammonia oxidation (Ostwald process) to nitrogen dioxide; platinum remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PTNM) continue;
			if (parts[i].temp > 800.0f && sim->rng.chance(1, 60))
			{
				//@ AMMO + PTNM -> NO2 + PTNM
				sim->part_change_type(i,x,y,PT_NO2);
				return 0;
			}
		}
	}
	return 0;
}
