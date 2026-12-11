#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PENT — pentane liquid (C5H12, n-pentane).
//
// Real properties: density ~0.626 g/cm3 (floats on
// water), boiling point 36.1 C (309 K) — it boils on
// a hot day, specific heat ~2.32 J/g/K, thermal
// conductivity ~0.11 W/m/K, flash point -49 C,
// auto-ignition ~260 C (533 K) (CRC Handbook; NIST
// Chemistry WebBook). Blowing agent and solvent; the
// next alkane after BUTN, carried as a liquid.
// Above 309 K the engine converts it to generic
// flammable GAS (the ACET pattern), so there is
// deliberately NO auto-ignition branch: a liquid PENT
// particle can never reach 533 K (the v0.7 dead-gate
// rule). It burns through the generic Flammable path
// in FIRE.cpp and as GAS vapour. Every branch below
// is ungated and reachable under the boiling point.
// Chlorination (free-radical substitution):
//     C5H12 + Cl2 -> C5H11Cl + HCl
// (PENT becomes OIL as the chloropentane proxy, CHLO
// becomes ACID; 1/100). Fluorine attacks violently:
//     C5H12 + F2 -> HF + carbon residue (compressed)
// (PENT becomes SOOT, FLUO becomes ACID, heated
// +80 K capped; 1/20). Strong oxidisers burn it:
//     C5H12 + O3 -> CO2 + H2O (compressed)
// (PENT becomes CO2, OZON becomes WATR; 1/50)
//     C5H12 + KMnO4 -> CO2 + MnO2 (compressed, slow)
// (PENT becomes CO2, PERM becomes ASH; 1/200).
// Solvent action: it dissolves wax and is miscible
// with oil (both parcels become OIL; 1/50 and 1/100).
// Deliberate non-reaction: water — pentane is
// immiscible and floats, which the Weight already
// models. No loop risk: OIL, ACID, SOOT, CO2, WATR
// and ASH never become PENT.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PENT()
{
	Identifier = "DEFAULT_PT_PENT";
	Name = "PENT";
	Colour = 0xE8E0C0_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 100;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 6;

	HeatConduct = 1;
	Description = "Pentane. Very volatile flammable solvent, boils at 36 C; dissolves wax, miscible with oil, chlorinated by chlorine.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 309.25f;
	HighTemperatureTransition = PT_GAS; //@ PENT -> GAS (boiling);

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
				// C5H12 + Cl2 -> C5H11Cl + HCl.
				if (rt==PT_CHLO && sim->rng.chance(1, 100))
				{
					//@ PENT + CHLO -> OIL + ACID
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// Fluorine attacks pentane violently.
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ PENT + FLUO -> SOOT + ACID
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					parts[i].temp = std::min(parts[i].temp + 80.0f, 500.0f);
					return 0;
				}
				// Ozone oxidises pentane (compressed).
				else if (rt==PT_OZON && sim->rng.chance(1, 50))
				{
					//@ PENT + OZON -> CO2 + WATR
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Permanganate oxidises pentane, slow.
				else if (rt==PT_PERM && sim->rng.chance(1, 200))
				{
					//@ PENT + PERM -> CO2 + ASH
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Solvent: dissolves wax.
				else if (rt==PT_WAX && sim->rng.chance(1, 50))
				{
					//@ PENT + WAX -> 2xOIL (dissolving)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// Miscible with oil.
				else if (rt==PT_OIL && sim->rng.chance(1, 100))
				{
					//@ PENT + OIL -> 2xOIL (miscible)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
			}
		}
	}
	return 0;
}
