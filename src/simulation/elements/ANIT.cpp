#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ANIT — ammonium nitrate powder (NH4NO3).
//
// Real properties: density ~1.725 g/cm3, melting point
// 169.6 C (442.8 K), specific heat ~1.74 J/g/K approx.,
// very soluble in water with strong endothermic
// dissolution (instant cold packs) (CRC Handbook; NIST
// Chemistry WebBook). Fertiliser and oxidiser: the same
// parcel carries fuel (NH4+) and oxidiser (NO3-), so
// heated strongly it decomposes. ITH (the NH4C pattern)
// so both thermal gates are reachable in update():
// gentle heating gives nitrous oxide and steam,
//     NH4NO3 -> N2O + 2 H2O
// (ANIT becomes WTRV; N2O is not tracked; 1/100 above
// 483 K). Strong heating gives the oxidising
// decomposition (the firework/fertiliser-fire hazard):
//     2 NH4NO3 -> 2 N2 + O2 + 4 H2O (compressed)
// (ANIT becomes O2 left at 900 K; 1/50 above 700 K).
// With fuel oil when hot it burns as an oxidiser-fuel
// mixture (compressed, no proportions modelled):
//     NH4NO3 + fuel -> N2 + CO2 + H2O
// (ANIT becomes FIRE at 1200 K, OIL becomes CO2; 1/100
// above 500 K). Bases release ammonia:
//     NH4NO3 + NaOH -> NaNO3 + NH3 + H2O
// (ANIT becomes AMMO, BASE becomes SALT; 1/20)
//     2 NH4NO3 + CaO -> Ca(NO3)2 + 2 NH3 + H2O
// (ANIT becomes AMMO, CAO becomes SALT; 1/50). Dissolving
// in water absorbs heat (cold-pack effect): ANIT becomes
// SLTW (nitrate solution proxy) and both parcels cool by
// 15 K, floored near 260 K (1/100). No loop risk: WTRV,
// O2, FIRE, CO2, AMMO, SALT and SLTW never become ANIT.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ANIT()
{
	Identifier = "DEFAULT_PT_ANIT";
	Name = "ANIT";
	Colour = 0xF4F2EC_rgb;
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

	Weight = 24;

	HeatConduct = 1;
	Description = "Ammonium nitrate. Fertiliser oxidiser; dissolves endothermically (cold packs), releases ammonia with bases, decomposes when strongly heated.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Melts then decomposes; ITH keeps the decomposition
	// gates in update() reachable (v0.7 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Strong-heating oxidising decomposition above 700 K.
	if (parts[i].temp > 700.15f && sim->rng.chance(1, 50))
	{
		//@ ANIT -> O2 (hot decomposition, N2/H2O untracked)
		sim->part_change_type(i,x,y,PT_O2);
		parts[i].temp = 900.0f;
		return 0;
	}
	// Gentle decomposition to N2O + steam above 483 K.
	if (parts[i].temp > 483.15f && sim->rng.chance(1, 100))
	{
		//@ ANIT -> WTRV (decomposition, N2O untracked)
		sim->part_change_type(i,x,y,PT_WTRV);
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
				// Hot oxidiser + fuel oil burns (compressed).
				if (rt==PT_OIL && parts[i].temp > 500.15f && sim->rng.chance(1, 100))
				{
					//@ ANIT + OIL -> FIRE + CO2 (hot oxidiser/fuel)
					sim->part_change_type(i,x,y,PT_FIRE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					parts[i].temp = 1200.0f;
					return 0;
				}
				// NH4NO3 + NaOH -> NaNO3 + NH3 + H2O.
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ ANIT + BASE -> AMMO + SALT
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 NH4NO3 + CaO -> Ca(NO3)2 + 2 NH3 + H2O.
				else if (rt==PT_CAO && sim->rng.chance(1, 50))
				{
					//@ ANIT + CAO -> AMMO + SALT
					sim->part_change_type(i,x,y,PT_AMMO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Endothermic dissolution (cold-pack effect).
				else if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ ANIT + WATR -> SLTW + cooling (endothermic)
					sim->part_change_type(i,x,y,PT_SLTW);
					if (parts[i].temp > 275.0f)
						parts[i].temp -= 15.0f;
					if (parts[ID(r)].temp > 275.0f)
						parts[ID(r)].temp -= 15.0f;
					return 0;
				}
			}
		}
	}

	// v0.34 cross reaction: Ammonium nitrate + fuel (ANFO-type) decomposes to CO2 + steam when hot.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAWD) continue;
			if (parts[i].temp > 520.0f && sim->rng.chance(1, 20))
			{
				//@ ANIT + SAWD -> CO2 + WTRV
				sim->part_change_type(i,x,y,PT_CO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Hot ammonium nitrate with diesel fuel is ANFO explosive oxidiser/fuel mixture.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DESL) continue;
			if (parts[i].temp > 500.0f && sim->rng.chance(1, 80))
			{
				//@ ANIT + DESL -> SALT + FIRE
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	return 0;
}
