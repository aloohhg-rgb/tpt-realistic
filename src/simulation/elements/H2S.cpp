#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// H2S — hydrogen sulfide gas (H2S).
//
// Real properties: hydrogen sulfide density ~1.36 kg/m3 at
// STP (heavier than air, relative density 1.19), boiling
// point -60.3 C (212.8 K), specific heat ~1.01 J/g/K,
// thermal conductivity ~0.013 W/m/K, flammable in air
// 4.3-46 % by volume, auto-ignition 260 C (533 K), and
// highly toxic (rotten-egg smell; olfactory fatigue makes it
// treacherous) (CRC Handbook; NIST Chemistry WebBook). It is
// the gas of rotting eggs, hot springs and sour crude oil.
// It burns in oxygen above its auto-ignition temperature:
//     2 H2S + 3 O2 -> 2 SO2 + 2 H2O
// (the H2S particle becomes SO2 and the O2 particle becomes
// WTRV; 1/20 above 533 K — reachable because there is no
// engine high-temperature transition, HighTemperature = ITH,
// the CH4/ETOV pattern; below 533 K the generic Flammable
// path in FIRE.cpp still ignites it from a flame). Chlorine
// oxidises it to elemental sulfur:
//     H2S + Cl2 -> S + 2 HCl
// (the H2S particle becomes SULF and the CHLO particle
// becomes ACID; 1/20). It tarnishes silver black — the
// reason silverware darkens in air with trace H2S:
//     2 Ag + H2S -> Ag2S + H2
// (the H2S particle becomes SOOT as a dark Ag2S proxy, the
// SILV + SULF tarnish precedent, and the SILV particle
// becomes H2; 1/100, slow tarnish). It attacks iron to
// iron(II) sulfide (sour corrosion of steel pipework):
//     Fe + H2S -> FeS + H2
// (the H2S particle becomes SOOT as a dark FeS proxy and the
// IRON particle becomes H2; 1/100). Bases scrub it from gas
// streams (gas sweetening):
//     H2S + NaOH -> NaHS + H2O
// (the H2S particle becomes SALT as a NaHS proxy and the BASE
// particle becomes WATR; 1/20). No loop risk: SO2, WTRV,
// SULF, ACID, SOOT, H2, SALT and WATR never turn back into
// H2S.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_H2S()
{
	Identifier = "DEFAULT_PT_H2S";
	Name = "H2S";
	Colour = 0xD8DCB0_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.1f;
	Diffusion = 1.5f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// Hydrogen sulfide ~1.36 kg/m3 at STP — heavier than air.
	Weight = 2;

	HeatConduct = 1;
	Description = "Hydrogen sulfide. Toxic rotten-egg gas, heavier than air; burns to SO2, tarnishes silver, corrodes iron, scrubbed by bases.";

	Properties = TYPE_GAS | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// No high-temperature transition: the auto-ignition
	// reaction in update() must see a particle above 533 K.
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
				// Combustion above auto-ignition (533 K):
				// 2 H2S + 3 O2 -> 2 SO2 + 2 H2O, compressed
				// to 1:1 per particle.
				if (rt==PT_O2 && parts[i].temp > 533.15f && sim->rng.chance(1, 20))
				{
					//@ H2S + O2 -> SO2 + WTRV
					sim->part_change_type(i,x,y,PT_SO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// H2S + Cl2 -> S + 2 HCl.
				else if (rt==PT_CHLO && sim->rng.chance(1, 20))
				{
					//@ H2S + CHLO -> SULF + ACID
					sim->part_change_type(i,x,y,PT_SULF);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// Silver tarnish: 2 Ag + H2S -> Ag2S + H2.
				else if (rt==PT_SILV && sim->rng.chance(1, 100))
				{
					//@ H2S + SILV -> SOOT + H2 (Ag2S)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Sour corrosion: Fe + H2S -> FeS + H2.
				else if (rt==PT_IRON && sim->rng.chance(1, 100))
				{
					//@ H2S + IRON -> SOOT + H2 (FeS)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Gas sweetening: H2S + NaOH -> NaHS + H2O.
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ H2S + BASE -> SALT + WATR (NaHS)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: H2S corrodes copper to copper sulfide crust (BMTL proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_COPR) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ H2S + COPR -> BMTL + H2
				sim->part_change_type(i,x,y,PT_BMTL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Hydrogen sulfide burns in liquid oxygen to sulfur dioxide and steam.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LO2) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ H2S + LO2 -> SO2 + WTRV
				sim->part_change_type(i,x,y,PT_SO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
				return 0;
			}
		}
	}
	return 0;
}
