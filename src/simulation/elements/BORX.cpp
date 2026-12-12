#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BORX — borax, sodium tetraborate decahydrate
// (Na2B4O7·10H2O).
//
// Real properties: borax density ~1.73 g/cm3, dehydrates from
// ~75 C (348 K) and loses its water of crystallisation by
// ~320 C (593 K); anhydrous sodium tetraborate melts at 743 C
// (1016 K) (CRC Handbook; NIST Chemistry WebBook). Borax is
// the classic flame retardant: on heating it swells, gives off
// its water of crystallisation, and melts into a glassy borate
// coating that seals the surface from oxygen — which is why a
// borax particle next to FIRE quenches the flame to SMKE, and
// why a hot borax particle vitrifies into GLAS (borate glass,
// the same glass family BORX fluxes in real glass-making).
// Borax is also a mild antiseptic and a laundry alkali; it
// does not burn. No loop risk: SMKE and GLAS never turn back
// into BORX.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BORX()
{
	Identifier = "DEFAULT_PT_BORX";
	Name = "BORX";
	Colour = 0xEEF0E4_rgb;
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

	// Borax ~1730 kg/m3.
	Weight = 24;

	HeatConduct = 1;
	Description = "Borax. Flame retardant: quenches adjacent fire and melts into a glassy borate coating when hot.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1016.15f;
	HighTemperatureTransition = PT_LAVA; //@ BORX -> LAVA(BORX)

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Vitrification: hot borax melts into a glassy borate
	// coating (the flame-retardant mechanism, and the reason
	// borax is a glass flux). Slow (1/200) above 950 K, just
	// below the 1016 K anhydrous melt: borax dehydrates and
	// softens on the way to melting, and a gate at or above
	// the melt would be unreachable for solid BORX (the same
	// trap as the first v0.6 solder gate — the v6b test showed
	// hot BORX melting to LAVA instead of vitrifying).
	if (parts[i].temp > 950.15f && sim->rng.chance(1, 200))
	{
		//@ BORX -> GLAS (borate glass)
		sim->part_change_type(i,x,y,PT_GLAS);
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
				// Flame retardant: borax gives off its water
				// of crystallisation and seals the surface from
				// oxygen, quenching an adjacent flame to smoke.
				// The BORX particle is consumed in the process
				// (it dehydrates to a borate residue, modelled
				// as ASH — a pale powder proxy — at 1/5 the
				// quench rate the fire itself is put out, so a
				// single particle can quench several flames
				// before it is spent).
				// v0.17: borax + ammonia -> boron nitride
				// (BN synthesis route; gate 850 K below BORX's
				// 1016 K melt and below the 950 K vitrification
				// check above, so the branch is reachable).
				if (TYP(r)==PT_AMMO && parts[i].temp > 850.15f && sim->rng.chance(1, 50))
				{
					//@ BORX + AMMO -> BNIT + WATR (boron nitride synthesis)
					sim->part_change_type(i,x,y,PT_BNIT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				if (TYP(r)==PT_FIRE && sim->rng.chance(1, 5))
				{
					//@ BORX + FIRE -> ASH + SMKE (flame retardant)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SMKE);
					if (sim->rng.chance(1, 5))
						sim->part_change_type(i,x,y,PT_ASH);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Borax + sand -> borosilicate glass melt.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAND) continue;
			if (parts[i].temp > 950.0f && sim->rng.chance(1, 50))
			{
				//@ BORX + SAND -> MGLS + MGLS
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MGLS);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Borax + quartz melts to borosilicate glass. Gate below 1016 K melt.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_QRTZ) continue;
			if (parts[i].temp > 900.0f && sim->rng.chance(1, 50))
			{
				//@ BORX + QRTZ -> MGLS + MGLS
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MGLS);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Borax crosslinks gel polymer to solid slime.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GEL) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ BORX + GEL -> PSTE + PSTE
				sim->part_change_type(i,x,y,PT_PSTE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_PSTE);
				return 0;
			}
		}
	}
	return 0;
}
