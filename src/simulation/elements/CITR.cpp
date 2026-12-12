#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CITR — citric acid powder (C6H8O7).
//
// Real properties: density ~1.665 g/cm3, melting point
// 153 C (426 K), decomposes ~175 C (448 K), specific heat
// ~1.2 J/g/K approx., very soluble (~592 g/L at 20 C);
// a weak triprotic acid, pKa1 3.13, a ~0.1 M solution has
// pH ~2.1 (CRC Handbook; NIST Chemistry WebBook). Because
// it decomposes near its melting point there is no melt
// transition (ITH, the GLUC pattern). Dissolving gives a
// genuinely weak acid parcel (v0.9 pH wiring):
//     C6H8O7(s) -> C6H8O7(aq), pH ~2
// (CITR becomes ACID with tmp2 = StorePH(2.0), so ACID.cpp
// dissolves targets ~10x slower and at higher life cost
// than pH 1 acid; the water is unchanged; 1/100). With
// baking soda it fizzes — the bath-bomb reaction:
//     C6H8O7 + 3 NaHCO3 -> Na3C6H5O7 + 3 CO2 + 3 H2O
// (CITR becomes CO2, SODA becomes SALT; 1/20). It descales
// limescale:
//     2 C6H8O7 + 3 CaCO3 -> Ca3(C6H5O7)2 + 3 CO2 + 3 H2O
// (CITR becomes CO2, CALC becomes SALT; 1/50). Bases
// neutralise it to citrate salts:
//     C6H8O7 + 3 NaOH -> Na3C6H5O7 + 3 H2O
// (CITR becomes SALT, BASE becomes WATR; 1/20). Heated
// alone it decomposes and chars (CITR becomes SOOT;
// 1/200 above 450 K, reachable via ITH). No loop risk:
// ACID/CO2/SALT/WATR/SOOT never turn back into CITR.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CITR()
{
	Identifier = "DEFAULT_PT_CITR";
	Name = "CITR";
	Colour = 0xF6F2E6_rgb;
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

	Flammable = 5;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 23;

	HeatConduct = 1;
	Description = "Citric acid. Weak food acid powder; dissolves to a pH 2 solution, fizzes with baking soda and limescale, chars when heated.";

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
	// Thermal decomposition/charring above 450 K (ITH).
	if (parts[i].temp > 450.15f && sim->rng.chance(1, 200))
	{
		//@ CITR -> SOOT (decomposition)
		sim->part_change_type(i,x,y,PT_SOOT);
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
				// Dissolves to weak acid, pH 2 stored in tmp2.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ CITR + WATR -> ACID (pH 2)
					sim->part_change_type(i,x,y,PT_ACID);
					parts[i].tmp2 = RealisticChemistry::StorePH(2.0f);
					return 0;
				}
				// Citric + baking soda fizz (bath bomb).
				else if (rt==PT_SODA && sim->rng.chance(1, 20))
				{
					//@ CITR + SODA -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Descaling: citric acid + CaCO3 -> citrate + CO2.
				else if (rt==PT_CALC && sim->rng.chance(1, 50))
				{
					//@ CITR + CALC -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.24: hot acid extraction of pectin from
				// citrus peel (plant proxy), residue is sawdust.
				else if (rt==PT_PLNT && sim->rng.chance(1, 200))
				{
					//@ CITR + PLNT -> PECT + SAWD (citrus-peel pectin extraction)
					sim->part_change_type(i,x,y,PT_PECT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
					return 0;
				}
				// Neutralisation to citrate salt.
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ CITR + BASE -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.32: aconitase isomerisation, Krebs cycle
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ CITR + YEST -> ISOC + DYST (aconitase proxy to isocitrate)
					sim->part_change_type(i,x,y,PT_ISOC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
			}
		}
	}

	// v0.34 cross reaction: Citric acid dissolves rust (rust remover; iron citrate solution).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RUST) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ CITR + RUST -> BRIN + WATR
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Citric acid descales limestone-type stone, calcium citrate solution (BRIN proxy) + CO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_STNE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ CITR + STNE -> BRIN + CO2
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	return 0;
}
