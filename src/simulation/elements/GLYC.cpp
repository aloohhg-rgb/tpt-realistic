#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// GLYC — glycerol liquid (C3H8O3, glycerine).
//
// Real properties: glycerol density ~1.26 g/cm3, melting point
// 17.8 C (291 K), boiling point 290 C (563 K, decomposes on
// boiling), dynamic viscosity ~1.5 Pa*s at 20 C (about 1500x
// water — it pours like thick syrup), specific heat ~2.43 J/g/K,
// thermal conductivity ~0.29 W/m/K (CRC Handbook). It is
// hygroscopic (absorbs water vapour from the air), fully miscible
// with water, and sweet-tasting. It burns, but slowly — flash
// point 160 C, auto-ignition 370 C (643 K):
//     2 C3H8O3 + 7 O2 -> 6 CO2 + 8 H2O
// (compressed to 1:1 per particle: GLYC + O2 -> CO2 + WTRV).
// The auto-ignition itself is NOT modelled as a branch here:
// the auto-ignition temperature (643 K) is above the boiling
// point (563 K), and the engine converts a liquid GLYC
// particle to GAS (TransitionPhase runs before update())
// before it can ever reach 643 K, so such a branch could
// never fire — the pre-v0.7 branch was dead code and was
// removed, the same trap as the old ETOH branch (see
// ACET.cpp, which documents the same decision). Hot glycerol
// vapour still burns: it boils to generic GAS, which has
// Flammable 600 and an engine transition to FIRE at 573 K,
// so the vapour ignites through the generic path. No
// dedicated glycerol-vapour element was added in v0.7: unlike
// ethanol, glycerol decomposes on boiling and its vapour is
// a minor, short-lived mixture in reality, so the generic
// GAS model is the proportionate one here.
// Deliberately NOT modelled: nitration to nitroglycerin. That is
// an explosive synthesis and is out of scope for this fork (see
// RealisticReactionsV03.h); ACID next to GLYC does nothing here.
// Glycerol also supercools readily and rarely crystallises, so no
// freezing transition is modelled despite the 17.8 C melting
// point. Glycerol is a humectant in real soap; the soap
// emulsification itself is implemented in ETOH.cpp (with SOAP as
// the required partner), not duplicated here.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GLYC()
{
	Identifier = "DEFAULT_PT_GLYC";
	Name = "GLYC";
	Colour = 0xEAF0E4_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.1f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	// Very viscous (~1.5 Pa*s real, ~1500x water): strong damping,
	// like GOO (Loss 0.50).
	Loss = 0.50f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 5;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	// Glycerol ~1260 kg/m3.
	Weight = 42;

	HeatConduct = 15;
	Description = "Glycerol. Thick, sweet, hygroscopic liquid; miscible with water, burns slowly when hot.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Boiling point 290 C (563 K, decomposes on boiling); vapour
	// is PT_GAS, the generic vapour, as for OIL (no dedicated
	// glycerol vapour element exists; ETOH gained one, ETOV,
	// in v0.7, but glycerol vapour is modelled generically —
	// see the header comment).
	HighTemperature = 563.0f;
	HighTemperatureTransition = PT_GAS; //@ GLYC -> GAS

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// No combustion branch here: the pre-v0.7 auto-ignition
	// branch above 643 K was dead code — a liquid GLYC particle
	// boils at 563 K (TransitionPhase converts it to GAS before
	// update() runs), so it can never be at 643 K as a liquid.
	// Hot glycerol vapour burns through the generic path: it
	// boils to GAS, which ignites via its Flammable value and
	// its 573 K engine transition to FIRE (see header comment).
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				// Miscible with water: a glycerol parcel dilutes
				// away into surrounding water (no mixture element
				// exists), 1:1 per particle.
				if (TYP(r)==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ GLYC + WATR -> 2xWATR (dilution)
					sim->part_change_type(i,x,y,PT_WATR);
					return 0;
				}
				// Hygroscopic: glycerol absorbs water vapour from
				// the air. The WTRV particle is consumed and the
				// glycerol is unchanged (documented
				// simplification: one glycerol parcel can absorb
				// many steam parcels, as a desiccant does).
				else if (TYP(r)==PT_WTRV && sim->rng.chance(1, 100))
				{
					//@ GLYC + WTRV -> GLYC (water absorbed)
					sim->kill_part(ID(r));
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Glycerol antifreeze depresses freezing point and melts ice; glycerol remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ICEI) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ GLYC + ICEI -> GLYC + DSTW
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DSTW);
				return 0;
			}
		}
	}
	return 0;
}
