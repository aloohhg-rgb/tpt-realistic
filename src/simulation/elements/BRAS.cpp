#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BRAS — brass, a copper-zinc alloy (typically ~67% Cu, ~33% Zn).
//
// Real properties: brass density ~8.4-8.7 g/cm3, melting range
// ~900-940 C (1173-1213 K), specific heat ~0.38 J/g/K, thermal
// conductivity ~109-125 W/m/K (CRC Handbook / MatWeb). Brass is
// an alloy, not a pure metal: it is made by mixing copper and
// zinc. The game has no copper element (COPR does not exist in
// this fork), so brass cannot be made from COPP + ZINC; instead
// alloying is modelled as seeded diffusion — hot ZINC in contact
// with existing BRAS dissolves into it and becomes BRAS (the
// copper is treated as already present in the seed). Brass is
// much more corrosion-resistant than pure zinc, but it is not
// immune: in acid it suffers dezincification, where zinc is
// selectively leached out leaving a porous copper sponge:
//     Zn (in brass) + 2 HCl -> ZnCl2 + H2
// (modelled as BRAS -> METL, a copper-coloured metal proxy, and
// ACID -> SALT, a zinc-chloride proxy). In salt water it slowly
// tarnishes to a dull crust; the real patina is green basic
// copper carbonate, for which no element exists, so ASH is used
// as a pale-crust proxy and the change is very slow (1/1000).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BRAS()
{
	Identifier = "DEFAULT_PT_BRAS";
	Name = "BRAS";
	Colour = 0xD8A840_rgb;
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
	Hardness = 1;

	// Brass ~8500 kg/m3.
	Weight = 120;

	HeatConduct = 120;
	Description = "Brass (copper-zinc alloy). Hot zinc alloys into it; dezincifies in acid, tarnishes slowly in brine.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1200.0f;
	HighTemperatureTransition = PT_LAVA; //@ BRAS -> LAVA(BRAS)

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
				// Seeded alloying: hot zinc diffuses into the
				// brass and becomes brass. 1:1 per particle;
				// the copper half of the alloy is treated as
				// already present in the BRAS seed (no copper
				// element exists in this fork).
				if (TYP(r)==PT_ZINC && parts[i].temp > 700.15f && sim->rng.chance(1, 20))
				{
					//@ BRAS + ZINC -> 2xBRAS (alloying)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRAS);
					return 0;
				}
				// Dezincification in acid: the zinc is leached
				// out as zinc chloride (SALT proxy), leaving a
				// porous copper sponge (METL proxy). Slow.
				else if (TYP(r)==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ BRAS + ACID -> METL + SALT
					sim->part_change_type(i,x,y,PT_METL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Slow tarnishing in salt water: the surface
				// crusts over (ASH proxy for the patina; the
				// real patina is green basic copper carbonate
				// and has no element). Very slow, 1/1000.
				else if (TYP(r)==PT_BRIN && sim->rng.chance(1, 1000))
				{
					//@ BRAS + BRIN -> ASH (tarnish)
					sim->part_change_type(i,x,y,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
