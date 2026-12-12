#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ZINC — zinc metal (Zn).
//
// Real properties: zinc density ~7.14 g/cm3, melting point
// 419.5 C (692.7 K), boiling point 907 C (1180 K), specific heat
// ~0.388 J/g/K, thermal conductivity ~116 W/m/K (CRC Handbook).
// It reacts with acid, releasing hydrogen:
//     Zn + 2 HCl -> ZnCl2 + H2
// (textbook single-displacement reaction; zinc is above hydrogen
// in the reactivity series). Its most important real-world job
// here is galvanic / sacrificial protection: zinc is more
// reactive than iron, so when zinc and iron are in electrical
// contact in water, the zinc corrodes instead of the iron — this
// is why steel is galvanised (zinc-coated). In game that is
// modelled two ways: (a) ZINC in brine corrodes preferentially,
// turning into ASH as a proxy for the white zinc corrosion
// product ("white rust", ZnO / Zn(OH)2), while neighbouring iron
// is left alone; (b) ZINC in contact with RUST restores the rust
// to IRON while the zinc itself is consumed to ASH (same proxy),
// mirroring the GOLD + BMTL -> IRON pattern in GOLD.cpp. The
// ASH proxy is documented: there is no Zn(OH)2 element, and
// ASH is the closest existing pale powder. Zinc also burns in
// air at high temperature (2 Zn + O2 -> 2 ZnO, bright white
// flame); since v0.6 that is modelled here as ZINC + O2 ->
// 2xASH at high temperature, ASH being the pale powder proxy
// for ZnO — the same proxy convention as the other metal
// oxides without an element of their own. The gate is 650 K,
// just below the 692.7 K melt: zinc oxidises in hot air, and
// the real white-flame vapour burn is above the melt, so a
// gate above it would be unreachable for solid ZINC (the same
// trap as the first v0.6 solder gate).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ZINC()
{
	Identifier = "DEFAULT_PT_ZINC";
	Name = "ZINC";
	Colour = 0xA8B8C8_rgb;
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
	Hardness = 0;

	// Zinc ~7140 kg/m3.
	Weight = 100;

	HeatConduct = 120;
	Description = "Zinc metal. Dissolves in acid releasing hydrogen; corrodes sacrificially to protect iron from rusting.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 692.7f;
	HighTemperatureTransition = PT_LAVA; //@ ZINC -> LAVA(ZINC)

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
				// Zn + 2 HCl -> ZnCl2 + H2. The ZINC particle
				// becomes H2 and the ACID particle becomes ZNCL
				// (proxy for zinc chloride); 1:1 per particle,
				// the real 1:2 stoichiometry is compressed.
				if (TYP(r)==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ ZINC + ACID -> H2 + ZNCL
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ZNCL);
					return 0;
				}
				// v0.22: Zn + Cl2 -> ZnCl2 (dry-cell electrolyte salt).
				else if (TYP(r)==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ ZINC + CHLO -> 2xZNCL
					sim->part_change_type(i,x,y,PT_ZNCL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ZNCL);
					return 0;
				}
				// Sacrificial protection: zinc restores rusted
				// iron (cathodic protection) and is itself
				// consumed to white rust (ASH proxy). 1:1.
				else if (TYP(r)==PT_RUST && sim->rng.chance(1, 100))
				{
					//@ ZINC + RUST -> ASH + IRON
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_IRON);
					return 0;
				}
				// Zinc corrodes in brine instead of iron (the
				// galvanising effect): the zinc is consumed to
				// white rust (ASH proxy). Neighbouring IRON is
				// not touched by this step — that is the point.
				else if (TYP(r)==PT_BRIN && sim->rng.chance(1, 500))
				{
					//@ ZINC + BRIN -> ASH (sacrificial corrosion)
					sim->part_change_type(i,x,y,PT_ASH);
					return 0;
				}
				// Burning in air at high temperature:
				// 2 Zn + O2 -> 2 ZnO. Both particles become
				// ASH as a pale-powder proxy for ZnO, which has
				// no element of its own. Gate 650 K, just below
				// the 692.7 K melt (see header comment).
				else if (TYP(r)==PT_O2 && parts[i].temp > 650.15f && sim->rng.chance(1, 20))
				{
					//@ ZINC + O2 -> 2xASH (ZnO)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Zinc + alkali -> zincate solution + hydrogen.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BASE) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ ZINC + BASE -> BRIN + H2
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	return 0;
}
