#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BORC — boric acid powder (H3BO3).
//
// Real properties: density ~1.44 g/cm3, decomposes from
// ~171 C (444 K) losing water (to metaboric acid, then
// B2O3 glass), specific heat ~1.35 J/g/K approx., pKa
// 9.24 — a very weak Lewis acid; a saturated solution
// has pH ~5.1 (CRC Handbook; NIST Chemistry WebBook).
// Antiseptic, insecticide, flame retardant, borax
// feedstock. Above 444 K the engine converts it to ASH
// (B2O3 proxy), so every branch below is reachable.
// v0.12 pH deepening: BORC is the weakest acid parcel
// in the model — dissolving stamps pH 5.1 into the ACID
// parcel it becomes (DefaultPH(BORC) = 5.1), so the
// pH-scaled dissolve rate in ACID.cpp is ~1e-4 of a
// strong acid's: genuinely feeble, as in reality.
//     H3BO3(s) -> H3BO3(aq), pH ~5.1
// (BORC becomes ACID with tmp2 = StorePH(5.1), the
// water parcel is unchanged; 1/50). Bases give borates:
//     H3BO3 + NaOH -> NaB(OH)4
// (BORC becomes SALT, BASE becomes WATR; 1/50, slow
// because the acid is weak)
//     2 H3BO3 + Ca(OH)2 -> Ca(BO2)2 + 4 H2O (compressed)
// (BORC becomes SALT, CALH becomes WATR; 1/50)
//     H3BO3 + NH3 -> ammonium borate
// (BORC becomes SALT, AMMO becomes WATR; 1/100).
// With methanol it forms volatile trimethyl borate
// (the green-flame test; acid catalyst compressed out):
//     H3BO3 + 3 CH3OH -> B(OCH3)3 + 3 H2O
// (BORC becomes flammable GAS as the borate-ester
// proxy, MTOH becomes WATR; 1/50). With glycerol it
// forms borate esters (the PVA-slime crosslink
// chemistry): BORC becomes SALT, GLYC becomes WATR
// (1/50). Deliberate non-reaction: SODA — boric acid
// (pKa 9.24) is weaker than carbonic acid (pKa1 6.35),
// so it does not fizz with bicarbonate in reality.
// No loop risk: ACID, SALT, WATR and GAS never become
// BORC.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BORC()
{
	Identifier = "DEFAULT_PT_BORC";
	Name = "BORC";
	Colour = 0xF4F4EE_rgb;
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

	Weight = 14;

	HeatConduct = 1;
	Description = "Boric acid. Very weak acid (pH 5.1 parcel), antiseptic; dissolves feebly, forms borates and volatile methyl borate with methanol.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 444.15f;
	HighTemperatureTransition = PT_ASH; //@ BORC -> ASH (B2O3, decomposition);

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
				// Dissolves to a very weak acid parcel, pH 5.1.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 50))
				{
					//@ BORC + WATR -> ACID pH 5.1 (weakest parcel)
					sim->part_change_type(i,x,y,PT_ACID);
					parts[i].tmp2 = RealisticChemistry::StorePH(5.1f);
					return 0;
				}
				// H3BO3 + NaOH -> sodium borate, slow (weak acid).
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ BORC + BASE -> SALT + WATR (borate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Calcium borate from slaked lime.
				else if (rt==PT_CALH && sim->rng.chance(1, 50))
				{
					//@ BORC + CALH -> SALT + WATR (calcium borate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Ammonium borate.
				else if (rt==PT_AMMO && sim->rng.chance(1, 100))
				{
					//@ BORC + AMMO -> SALT + WATR (ammonium borate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Trimethyl borate, volatile (green-flame test).
				else if (rt==PT_MTOH && sim->rng.chance(1, 50))
				{
					//@ BORC + MTOH -> GAS + WATR (methyl borate)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Borate ester crosslink chemistry.
				else if (rt==PT_GLYC && sim->rng.chance(1, 50))
				{
					//@ BORC + GLYC -> SALT + WATR (borate ester)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
