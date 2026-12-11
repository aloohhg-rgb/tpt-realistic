#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// FORA — formic acid liquid (HCOOH, methanoic acid).
//
// Real properties: density ~1.22 g/cm3, boiling point
// 100.8 C (374 K), specific heat ~2.15 J/g/K approx.,
// pKa 3.75; a concentrated parcel has pH ~2.2
// (DefaultPH(FORA) = 2.2, between PHAC 1.5 and ACOH
// 2.4) (CRC Handbook; NIST Chemistry WebBook). Ant
// sting, nettle sting, silage preservative, leather
// tanning. Unlike the other weak acids it is also a
// reducing agent — it has an aldehyde group — which
// is what most branches below show. Every branch is
// ungated and reachable under the 374 K transition.
// Neutralisation uses the pH model (HFAC pattern).
// Carbonates fizz:
//     2 HCOOH + Na2CO3 -> 2 HCOONa + CO2 + H2O
// compressed via SODA (FORA becomes CO2, SODA becomes
// SALT; 1/20) and limestone (FORA becomes CO2, CALC
// becomes SALT; 1/50). Concentrated sulfuric acid
// dehydrates it — the laboratory preparation of CO:
//     HCOOH --H2SO4--> CO + H2O
// (FORA becomes CMON, HSO4 becomes WATR as it takes
// up the water; 1/50). Oxidants burn it to CO2:
// permanganate (FORA becomes CO2, PERM becomes ASH;
// 1/50) and bleach (FORA becomes CO2, BLEA becomes
// SALT; 1/20). With ethanol it esterifies slowly to
// volatile ethyl formate (rum flavouring): FORA
// becomes GAS, ETOH becomes WATR (1/100). No loop
// risk: SALT, CO2, CMON, WATR, ASH and GAS never
// become FORA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FORA()
{
	Identifier = "DEFAULT_PT_FORA";
	Name = "FORA";
	Colour = 0xF0E8D8_rgb;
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

	Weight = 12;

	HeatConduct = 1;
	Description = "Formic acid. Weak but reducing acid (pH 2.2 parcel); dehydrated by sulfuric acid to carbon monoxide, oxidised to CO2.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 373.95f;
	HighTemperatureTransition = PT_GAS; //@ FORA -> GAS (boiling);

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
					//@ FORA + BASE -> SALT + WATR (pH model)
					float phAcid = RealisticChemistry::GetPH(PT_FORA, parts[i].tmp2);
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
				// 2 HCOOH + NaHCO3 -> formate + CO2 (compressed).
				else if (rt==PT_SODA && sim->rng.chance(1, 20))
				{
					//@ FORA + SODA -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Limestone fizz, slower.
				else if (rt==PT_CALC && sim->rng.chance(1, 50))
				{
					//@ FORA + CALC -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// HCOOH --conc. H2SO4--> CO + H2O (lab CO prep).
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ FORA + HSO4 -> CMON + WATR (dehydration)
					sim->part_change_type(i,x,y,PT_CMON);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Reducing agent: oxidised by permanganate.
				else if (rt==PT_PERM && sim->rng.chance(1, 50))
				{
					//@ FORA + PERM -> CO2 + ASH
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Reducing agent: oxidised by bleach.
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ FORA + BLEA -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Esterification to volatile ethyl formate, slow.
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ FORA + ETOH -> GAS + WATR (ethyl formate)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
