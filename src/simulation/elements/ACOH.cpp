#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ACOH — acetic acid liquid (CH3COOH).
//
// Real properties: density ~1.05 g/cm3, melting point
// 16.6 C (glacial), boiling point 118.1 C (391.25 K),
// specific heat ~2.04 J/g/K, thermal conductivity
// ~0.18 W/m/K, flash point 39 C, pKa 4.76 (CRC
// Handbook; NIST Chemistry WebBook). The acid of
// vinegar; a parcel here is vinegar-strength, so the
// pH model gives it DefaultPH(ACOH) = 2.4 (v0.10 system
// deepening: the first weak acid carried as its own
// liquid, so MixPH against pH 13 BASE is asymmetric —
// the acid is spent to acetate SALT and the base
// survives weakened, unlike matched strong pairs).
// Above 391 K it boils to generic PT_GAS (ACET/MTOH
// precedent, no vapour element), so every branch below
// is under that transition. Baking soda fizz:
//     CH3COOH + NaHCO3 -> CH3COONa + CO2 + H2O
// (ACOH becomes CO2, SODA becomes SALT; 1/20). It
// descales limescale:
//     2 CH3COOH + CaCO3 -> Ca(CH3COO)2 + CO2 + H2O
// (ACOH becomes CO2, CALC becomes SALT; 1/50). Zinc:
//     Zn + 2 CH3COOH -> Zn(CH3COO)2 + H2
// (ACOH becomes SALT, ZINC becomes H2; 1/50, slower
// than strong acid). With ethanol it esterifies
// (Fischer esterification, acid catalyst not tracked):
//     CH3COOH + C2H5OH -> CH3COOC2H5 + H2O
// (ACOH becomes OIL as an ethyl-acetate proxy, ETOH
// becomes WATR; 1/200, slow equilibrium reaction). It
// is fully miscible with water and dilutes away
// (ETOH/MTOH pattern; 1/200). No loop risk: CO2, SALT,
// H2, OIL and WATR never turn back into ACOH.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ACOH()
{
	Identifier = "DEFAULT_PT_ACOH";
	Name = "ACOH";
	Colour = 0xECF2EE_rgb;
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

	Flammable = 30;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	Weight = 15;

	HeatConduct = 1;
	Description = "Acetic acid. Vinegar acid, weak (pH 2.4 parcel); fizzes with baking soda, descales limestone, esterifies with ethanol.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 391.25f;
	HighTemperatureTransition = PT_GAS; //@ ACOH -> GAS;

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
					//@ ACOH + BASE -> SALT + WATR (pH model)
					float phAcid = RealisticChemistry::GetPH(PT_ACOH, parts[i].tmp2);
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
				// Vinegar + baking soda fizz.
				else if (rt==PT_SODA && sim->rng.chance(1, 20))
				{
					//@ ACOH + SODA -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Descaling: acetic acid + CaCO3 -> acetate + CO2.
				else if (rt==PT_CALC && sim->rng.chance(1, 50))
				{
					//@ ACOH + CALC -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Zn + 2 CH3COOH -> zinc acetate + H2.
				else if (rt==PT_ZINC && sim->rng.chance(1, 50))
				{
					//@ ACOH + ZINC -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Fischer esterification with ethanol (slow).
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ ACOH + ETOH -> OIL + WATR (ethyl acetate)
					sim->part_change_type(i,x,y,PT_OIL);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Miscible: dilutes away into water.
				else if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 200))
				{
					//@ ACOH + WATR -> 2xWATR (dilution)
					sim->part_change_type(i,x,y,PT_WATR);
					return 0;
				}
			}
		}
	}

	// v0.35 cross reaction: Acetic acid attacks concrete, calcium acetate solution (BRIN proxy) + CO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CNCT) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ ACOH + CNCT -> BRIN + CO2
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Acetic acid curdles soap, precipitating fatty acid.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SOAP) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ ACOH + SOAP -> FATT + SALT
				sim->part_change_type(i,x,y,PT_FATT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Vinegar acid attacks carbonate stone, fizzing carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_STNE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ ACOH + STNE -> SALT + CO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	return 0;
}
