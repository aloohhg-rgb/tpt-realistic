#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ALUM — aluminium metal (Al).
//
// Real properties: aluminium density ~2.70 g/cm3, melting point
// 660.32 C (933.47 K), boiling point 2470 C (2743 K), specific
// heat ~0.897 J/g/K, thermal conductivity ~237 W/m/K (CRC
// Handbook). Aluminium sits near the top of the reactivity series
// and reacts with acid, releasing hydrogen:
//     2 Al + 6 HCl -> 2 AlCl3 + 3 H2
// (textbook reaction; the 1/20 rate matches ZINC — aluminium is
// more reactive in principle, but its tough oxide film slows the
// attack, so the two end up equal in game). Its most spectacular
// real reaction is thermite: aluminium powder reduces iron(III)
// oxide, and the reaction is so exothermic it melts the iron it
// makes:
//     2 Al + Fe2O3 -> 2 Fe + Al2O3
// (ignites around 1200 C / 1473 K in bulk; fine aluminium
// powder ignites much lower. The in-game gate is 900 K —
// just below the 933.47 K melt — because a solid ALUM
// particle can never reach 1473 K: it melts first. The v0.5
// gate of 1473 K was therefore unreachable and thermite never
// fired (v0.5 scene: ALUM sat next to RUST unchanged); fixed
// in v0.6 by compressing the gate to just below the melt, the
// same convention as the other hot-metal gates. The RUST
// particle becomes IRON and the ALUM particle becomes ASH as
// an Al2O3 powder proxy, and both are left at 2000 K).
// Aluminium also burns in air at high temperature:
//     4 Al + 3 O2 -> 2 Al2O3
// (same ASH proxy for the white alumina; gate likewise
// compressed from the v0.5 value of 1500 K — also above the
// melt and unreachable — to 900 K). Aluminium does NOT react
// with water at ordinary temperatures — the oxide film protects
// it — so there is deliberately no WATR reaction, unlike MAGN.
// v0.7: liquid gallium embrittles aluminium (liquid-metal
// embrittlement — gallium wets aluminium and penetrates its
// grain boundaries, so the part crumbles; the gallium is not
// consumed). The step lives here, on the ALUM side, because
// the gallium doing the wetting is molten — a LAVA particle
// with ctype GALL — following the LEAD.cpp solder pattern. The
// ALUM particle becomes DUST (crumbled aluminium) at 1/20 when
// next to LAVA(GALL). There is deliberately no temperature gate
// on the ALUM side: liquid-metal embrittlement works at room
// temperature, which is what makes gallium dangerous to
// aircraft structures, and molten gallium at ~310 K cannot melt
// aluminium (933.47 K), so the gate would only hide the effect.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ALUM()
{
	Identifier = "DEFAULT_PT_ALUM";
	Name = "ALUM";
	Colour = 0xD8DCE0_rgb;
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

	// Aluminium ~2700 kg/m3.
	Weight = 38;

	HeatConduct = 237;
	Description = "Aluminium metal. Light and strong; dissolves in acid releasing hydrogen, burns in hot air, and reduces rust in a thermite reaction when very hot.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 933.47f;
	HighTemperatureTransition = PT_LAVA; //@ ALUM -> LAVA(ALUM)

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
				// Liquid-metal embrittlement (v0.7, GALL.cpp):
				// molten gallium (LAVA with ctype GALL) wets
				// aluminium and penetrates its grain
				// boundaries, so the ALUM particle crumbles
				// to DUST. The gallium is not consumed — it
				// is a grain-boundary attack, not a compound
				// — so the LAVA particle is unchanged (it
				// cools back to GALL on its own). No
				// temperature gate: embrittlement works at
				// room temperature, and ~310 K gallium cannot
				// melt aluminium. No loop risk: DUST never
				// becomes ALUM.
				if (TYP(r)==PT_LAVA && parts[ID(r)].ctype==PT_GALL && sim->rng.chance(1, 20))
				{
					//@ ALUM + LAVA(GALL) -> DUST (gallium embrittlement)
					sim->part_change_type(i,x,y,PT_DUST);
					return 0;
				}
				// 2 Al + 6 HCl -> 2 AlCl3 + 3 H2. Rate 1/20:
				// aluminium is very reactive in principle, but
				// the oxide film slows the attack to about the
				// zinc rate. The ALUM particle becomes H2 and
				// the ACID particle becomes SALT (AlCl3 proxy);
				// the real 1:3 stoichiometry is compressed.
				// Alloying (v0.16): aluminium + copper ->
				// duralumin above 800 K, below ALUM melt
				// 933.47 K (reachable); COPR still solid.
				if (TYP(r)==PT_COPR && parts[i].temp > 800.15f && sim->rng.chance(1, 50))
				{
					//@ ALUM + COPR -> 2xDURL (duralumin alloying)
					sim->part_change_type(i,x,y,PT_DURL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DURL);
					return 0;
				}
				else if (TYP(r)==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ ALUM + ACID -> H2 + SALT
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Thermite, gate compressed to 900 K (see header
				// comment — the real 1473 K ignition is above
				// the 933 K melt, so the solid can never reach
				// it): 2 Al + Fe2O3 -> 2 Fe + Al2O3. The RUST
				// particle is reduced back to IRON and the ALUM
				// particle becomes ASH (Al2O3 powder proxy);
				// both are left at 2000 K, hot enough to glow
				// and to keep the reaction going nearby.
				else if (TYP(r)==PT_RUST && parts[i].temp > 900.15f && sim->rng.chance(1, 10))
				{
					//@ ALUM + RUST -> ASH + IRON (thermite, Al2O3)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_IRON);
					parts[i].temp = 2000.0f;
					parts[ID(r)].temp = 2000.0f;
					return 0;
				}
				// Burning in air, gate compressed to 900 K (see
				// header comment): 4 Al + 3 O2 -> 2 Al2O3. Both
				// particles become ASH as a powder proxy for
				// the alumina.
				else if (TYP(r)==PT_O2 && parts[i].temp > 900.15f && sim->rng.chance(1, 10))
				{
					//@ ALUM + O2 -> 2xASH (Al2O3)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Aluminium + alkali -> aluminate solution + hydrogen.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BASE) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ ALUM + BASE -> BRIN + H2
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Aluminium reduces silica aluminothermically to alumina + silicon. Gate below 933 K melt.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_QRTZ) continue;
			if (parts[i].temp > 850.0f && sim->rng.chance(1, 50))
			{
				//@ ALUM + QRTZ -> ALOX + SLCN
				sim->part_change_type(i,x,y,PT_ALOX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SLCN);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Aluminium burns in liquid oxygen to alumina (rocket/explosive pair).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LO2) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ ALUM + LO2 -> ALOX + FIRE
				sim->part_change_type(i,x,y,PT_ALOX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	return 0;
}
