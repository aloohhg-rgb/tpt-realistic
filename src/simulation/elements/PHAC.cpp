#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PHAC — phosphoric acid liquid (H3PO4).
//
// Real properties: density ~1.69 g/cm3 (85% solution),
// melting point 42.4 C (pure), decomposes from
// ~158 C (431 K) losing water to pyrophosphoric acid,
// specific heat ~2.1 J/g/K approx. (85% solution),
// pKa1 2.15 / pKa2 7.20 / pKa3 12.35 (CRC Handbook;
// NIST Chemistry WebBook). Fertiliser, cola acidulant
// and rust converter. Above 431 K the engine converts
// it to generic PT_GAS (decomposition proxy, the ACOH
// pattern), so every branch below is reachable. It
// neutralises bases through the pH model (v0.11 system
// deepening): DefaultPH(PHAC) = 1.5 — between the
// strong acids (0-1) and vinegar ACOH (2.4), matching
// a concentrated parcel of a triprotic acid whose
// first proton is moderately strong; same MixPH
// outcome rules as ACID/HNO3/HSO4/ACOH + BASE, giving
// phosphate SALT. Its signature reaction converts rust
// to a protective iron-phosphate coating:
//     Fe2O3 + 2 H3PO4 -> 2 FePO4 + 3 H2O
// (PHAC becomes SALT as an iron-phosphate proxy, RUST
// becomes WATR; 1/50). Carbonates fizz:
//     2 H3PO4 + 3 CaCO3 -> Ca3(PO4)2 + 3 CO2 + 3 H2O
// (PHAC becomes CO2, CALC becomes SALT; 1/50)
//     H3PO4 + NaHCO3 -> NaH2PO4 + CO2 + H2O
// (PHAC becomes CO2, SODA becomes SALT; 1/20). Quicklime
// gives calcium phosphate (fertiliser chemistry):
//     2 H3PO4 + 3 CaO -> Ca3(PO4)2 + 3 H2O
// (PHAC becomes SALT, CAO becomes WATR; 1/20). Zinc
// reacts only slowly (weak-ish acid, phosphate film):
//     3 Zn + 2 H3PO4 -> Zn3(PO4)2 + 3 H2
// (PHAC becomes SALT, ZINC becomes H2; 1/100). No loop
// risk: SALT, WATR, CO2 and H2 never become PHAC.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PHAC()
{
	Identifier = "DEFAULT_PT_PHAC";
	Name = "PHAC";
	Colour = 0xE4EFE8_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	Weight = 24;

	HeatConduct = 1;
	Description = "Phosphoric acid. Triprotic weak-ish acid (pH 1.5 parcel); rust converter to iron phosphate, fizzes with carbonates, slow on zinc.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 431.15f;
	HighTemperatureTransition = PT_GAS; //@ PHAC -> GAS (decomposition proxy);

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
				// Neutralisation via pH model (see header).
				if (rt==PT_BASE)
				{
					//@ PHAC + BASE -> SALT + WATR (pH model)
					float phAcid = RealisticChemistry::GetPH(PT_PHAC, parts[i].tmp2);
					float phBase = RealisticChemistry::GetPH(PT_BASE, parts[ID(r)].tmp2);
					if (sim->rng.uniform01() < RealisticChemistry::NeutralisationChancePerTick(phAcid, phBase))
					{
						float mixed = RealisticChemistry::MixPH(phAcid, phBase);
						if (mixed < 6.5f)
						{
							sim->part_change_type(ID(r), x + rx, y + ry, PT_SALT);
							parts[ID(r)].tmp2 = 0;
							parts[i].tmp2 = RealisticChemistry::StorePH(mixed);
						}
						else if (mixed > 7.5f)
						{
							sim->part_change_type(i, x, y, PT_SALT);
							parts[i].tmp2 = 0;
							parts[ID(r)].tmp2 = RealisticChemistry::StorePH(mixed);
						}
						else
						{
							sim->part_change_type(i, x, y, PT_SALT);
							parts[i].tmp2 = 0;
							sim->part_change_type(ID(r), x + rx, y + ry, PT_WATR);
							parts[ID(r)].tmp2 = 0;
						}
					}
					return 0;
				}
				// v0.22: fluorination to LiPF6 electrolyte salt
				// (lithium compressed out); ungated, HFAC boils low.
				else if (rt==PT_HFAC && sim->rng.chance(1, 100))
				{
					//@ PHAC + HFAC -> LIPF + WATR (electrolyte salt)
					sim->part_change_type(i,x,y,PT_LIPF);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.23: H3PO4 + NH3 -> NH4H2PO4 (MAP fertiliser);
				// ungated, PHAC transition 431 K is the ceiling.
				else if (rt==PT_AMMO && sim->rng.chance(1, 20))
				{
					//@ PHAC + AMMO -> MAPH + WATR (MAP fertiliser)
					sim->part_change_type(i,x,y,PT_MAPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Rust converter: Fe2O3 + 2 H3PO4 -> 2 FePO4 + 3 H2O.
				else if (rt==PT_RUST && sim->rng.chance(1, 50))
				{
					//@ PHAC + RUST -> SALT + WATR (iron phosphate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// H3PO4 + NaHCO3 -> NaH2PO4 + CO2 + H2O.
				else if (rt==PT_SODA && sim->rng.chance(1, 20))
				{
					//@ PHAC + SODA -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.23 product upgrade: 2 H3PO4 + CaCO3 ->
				// Ca(H2PO4)2 + CO2 + H2O (superphosphate, was SALT).
				else if (rt==PT_CALC && sim->rng.chance(1, 50))
				{
					//@ PHAC + CALC -> CO2 + SSPH
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SSPH);
					return 0;
				}
				// 2 H3PO4 + 3 CaO -> Ca3(PO4)2 + 3 H2O.
				else if (rt==PT_CAO && sim->rng.chance(1, 20))
				{
					//@ PHAC + CAO -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// 3 Zn + 2 H3PO4 -> Zn3(PO4)2 + 3 H2, slow.
				else if (rt==PT_ZINC && sim->rng.chance(1, 100))
				{
					//@ PHAC + ZINC -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
			}
		}
	}

	return 0;
}
