#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// BENZ — benzene liquid (C6H6).
//
// Real properties: density ~0.877 g/cm3 (floats on
// water, immiscible), boiling point 80.1 C (353 K),
// specific heat ~1.74 J/g/K, thermal conductivity
// ~0.14 W/m/K, flash point -11 C, auto-ignition
// ~498 C (CRC Handbook; NIST Chemistry WebBook).
// Aromatic feedstock; a known carcinogen. It burns
// with a sooty flame through the generic Flammable
// path; there is deliberately NO auto-ignition branch
// (771 K is unreachable for a liquid boiling at
// 353 K — the ACET/PENT precedent). Electrophilic
// substitution is its signature chemistry (catalysts
// compressed out, products as OIL proxies):
//     C6H6 + HNO3 -> C6H5NO2 + H2O   (nitration;
//     BENZ becomes OIL, HNO3 becomes WATR; 1/100)
//     C6H6 + Br2 -> C6H5Br + HBr     (bromination;
//     BENZ becomes OIL, BROM becomes ACID; 1/100)
//     C6H6 + Cl2 -> C6H5Cl + HCl     (chlorination,
//     slower; BENZ becomes OIL, CHLO becomes ACID;
//     1/200)
//     C6H6 + H2SO4 -> C6H5SO3H + H2O (sulfonation, hot;
//     BENZ becomes OIL, HSO4 becomes WATR; 1/200 above
//     330 K, below the 353 K boil).
// Fluorine destroys the ring violently (BENZ becomes
// SOOT, FLUO becomes ACID, +80 K capped; 1/20) and
// ozone cleaves it (BENZ becomes CO2, OZON becomes
// WATR; 1/50). As a solvent it dissolves wax (both
// become OIL; 1/50). Deliberate non-reactions: PERM —
// benzene resists permanganate oxidation, the classic
// test distinguishing it from toluene/alkenes; WATR —
// immiscible, modelled by Weight. No loop risk: OIL,
// WATR, ACID, SOOT and CO2 never become BENZ.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BENZ()
{
	Identifier = "DEFAULT_PT_BENZ";
	Name = "BENZ";
	Colour = 0xE6EBE8_rgb;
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

	Weight = 9;

	HeatConduct = 1;
	Description = "Benzene. Aromatic solvent, carcinogenic; nitrated, brominated and sulfonated, but resists permanganate.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 353.25f;
	HighTemperatureTransition = PT_GAS; //@ BENZ -> GAS (boiling);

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
				// v0.21: hydroxylation to hydroquinone HQON
				// (phenol intermediate compressed out; 1/200,
				// ungated — BENZ boils at 353 K).
				if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ BENZ + HPOX -> HQON + WATR (hydroquinone)
					sim->part_change_type(i,x,y,PT_HQON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Nitration: C6H6 + HNO3 -> nitrobenzene + H2O.
				else if (rt==PT_HNO3 && sim->rng.chance(1, 100))
				{
					//@ BENZ + HNO3 -> OIL + WATR (nitrobenzene)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Bromination: C6H6 + Br2 -> bromobenzene + HBr.
				else if (rt==PT_BROM && sim->rng.chance(1, 100))
				{
					//@ BENZ + BROM -> OIL + ACID (bromobenzene)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// Chlorination, slower.
				else if (rt==PT_CHLO && sim->rng.chance(1, 200))
				{
					//@ BENZ + CHLO -> OIL + ACID (chlorobenzene)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// Sulfonation, hot. Gate < boil 353 K.
				else if (rt==PT_HSO4 && parts[i].temp > 330.15f && sim->rng.chance(1, 200))
				{
					//@ BENZ + HSO4 -> OIL + WATR (sulfonation)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Fluorine destroys the ring, exothermic.
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ BENZ + FLUO -> SOOT + ACID
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					parts[i].temp = std::min(parts[i].temp + 80.0f, 500.0f);
					return 0;
				}
				// Ozonolysis cleaves the ring.
				else if (rt==PT_OZON && sim->rng.chance(1, 50))
				{
					//@ BENZ + OZON -> CO2 + WATR
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Solvent: dissolves wax.
				else if (rt==PT_WAX && sim->rng.chance(1, 50))
				{
					//@ BENZ + WAX -> 2xOIL (dissolving)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_OIL);
					return 0;
				}
				// BENZ + ETHN -> PSTE + H2 (ethylbenzene/styrene/polymer chain, compressed)
				else if (rt==PT_ETHN && sim->rng.chance(1, 200))
				{
					//@ BENZ + ETHN -> PSTE + H2 (ethylbenzene/styrene/polymer chain, compressed)
					sim->part_change_type(i,x,y,PT_PLST);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
			}
		}
	}
	// v0.38 cross reaction: Benzene burns in liquid oxygen to carbon dioxide and steam.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LO2) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ BENZ + LO2 -> CO2 + WTRV
				sim->part_change_type(i,x,y,PT_CO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
				return 0;
			}
		}
	}
	return 0;
}
