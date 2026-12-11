#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ZNOX — zinc oxide powder (ZnO).
//
// Real properties: density ~5.606 g/cm3, melting point
// 1975 C (2248 K, sublimes/decomposes in practice),
// specific heat ~0.494 J/g/K, thermal conductivity
// ~50 W/m/K for the crystal, far less as powder — 20 used
// (CRC Handbook; NIST Chemistry WebBook); ITH. White
// pigment and sunscreen; amphoteric, so it dissolves in
// BOTH acid and strong alkali:
//     ZnO + 2 HCl -> ZnCl2 + H2O
// (ZNOX becomes SALT, ACID becomes WATR; 1/50)
//     ZnO + 2 KOH + H2O -> K2[Zn(OH)4]
// (ZNOX becomes SALT as a zincate proxy, KOH/BASE becomes
// WATR; 1/100 — slower, needs concentrated alkali).
// It desulfurises gas streams:
//     ZnO + H2S -> ZnS + H2O
// (ZNOX becomes ASH as a pale ZnS proxy — ZnS is white,
// unlike the dark sulfides SOOT stands for — and H2S
// becomes WTRV; 1/50). Coke smelts it (zinc retort
// process; zinc boils at 907 C, so the product is left
// hot and melts/volatilises as LAVA(ZINC)):
//     ZnO + C -> Zn + CO
// (ZNOX becomes ZINC at 1300 K, COAL becomes CO2 with the
// CO compressed as in FERO + COAL; 1/100 above 1200 K,
// gate on the ITH ZNOX side). No loop risk: SALT, WATR,
// ASH, WTRV, ZINC and CO2 never turn back into ZNOX.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ZNOX()
{
	Identifier = "DEFAULT_PT_ZNOX";
	Name = "ZNOX";
	Colour = 0xF8F8F4_rgb;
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

	Weight = 79;

	HeatConduct = 20;
	Description = "Zinc oxide. White amphoteric powder of sunscreen and paint; dissolves in both acid and alkali, desulfurises gas, smelted by coke.";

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
				// ZnO + 2 HCl -> ZnCl2 + H2O (amphoteric, acid side).
				if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ ZNOX + ACID -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ZnO + 2 KOH -> zincate (amphoteric, alkali side).
				else if ((rt==PT_KOH || rt==PT_BASE) && sim->rng.chance(1, 100))
				{
					//@ ZNOX + KOH -> SALT + WATR (zincate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// ZnO + H2S -> ZnS + H2O (desulfurisation).
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ ZNOX + H2S -> ASH + WTRV (ZnS)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// ZnO + C -> Zn + CO, retort heat. Gate on ITH side.
				else if (rt==PT_COAL && parts[i].temp > 1200.15f && sim->rng.chance(1, 100))
				{
					//@ ZNOX + COAL -> ZINC + CO2
					sim->part_change_type(i,x,y,PT_ZINC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					parts[i].temp = 1300.0f;
					return 0;
				}
			}
		}
	}

	return 0;
}
