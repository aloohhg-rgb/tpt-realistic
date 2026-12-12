#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// GLUC — glucose powder (C6H12O6).
//
// Real properties: glucose density ~1.54 g/cm3, melting
// point 146 C (419 K) with decomposition, specific heat
// ~1.2 J/g/K, thermal conductivity low (~0.3 W/m/K approx.)
// (CRC Handbook; NIST Chemistry WebBook). Because it
// decomposes as it melts there is no melt transition
// (HighTemperature = ITH, the UREA pattern). Glucose is the
// cell's fuel and the product of photosynthesis; yeast
// ferments it anaerobically:
//     C6H12O6 -> 2 C2H5OH + 2 CO2
// (the GLUC particle becomes ETOH or CO2 with equal
// probability — the ensemble is the 1:1 ethanol:CO2 product
// ratio — and the YEST particle is unchanged, yeast being
// the living catalyst; 1/200, fermentation is slow). It is
// very soluble in water (~909 g/L at 25 C):
//     C6H12O6(s) -> C6H12O6(aq)
// (the GLUC particle becomes WATR — sugar water, not SLTW,
// the UREA convention — and the water is unchanged; 1/100).
// Concentrated acid dehydrates it to carbon — the black
// column demonstration:
//     C6H12O6 -> 6 C + 6 H2O
// (GLUC becomes SOOT as a carbon proxy and ACID becomes
// WATR; 1/100). Hydrogen peroxide oxidises it fully:
//     C6H12O6 + 12 H2O2 -> 6 CO2 + 18 H2O
// (GLUC becomes CO2 and HPOX becomes WATR; 1/100). Heated
// alone it caramelises then chars:
//     C6H12O6 -> C (char) + volatiles
// (GLUC becomes SOOT; 1/200 above 450 K — reachable via
// ITH, above the 419 K decompose-on-melting point).
// No loop risk: ETOH, CO2, WATR and SOOT never turn back
// into GLUC (photosynthesis is not modelled; PLNT does not
// make GLUC).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GLUC()
{
	Identifier = "DEFAULT_PT_GLUC";
	Name = "GLUC";
	Colour = 0xF8F4E8_rgb;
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

	Flammable = 10;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// Glucose ~1540 kg/m3.
	Weight = 22;

	HeatConduct = 1;
	Description = "Glucose. Sugar powder; fermented by yeast to ethanol and CO2, dissolves in water, charred by acid and heat, oxidised by peroxide.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes as it melts (419 K); ITH keeps the charring
	// gate in update() reachable.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Caramelisation/charring above 450 K: GLUC -> SOOT
	// (carbon char; volatiles not tracked). Reachable via ITH.
	if (parts[i].temp > 450.15f && sim->rng.chance(1, 200))
	{
		//@ GLUC -> SOOT (charring)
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
				// v0.19: plants polymerise glucose to starch
				// for storage; PLNT is kept (living tissue).
				if (rt==PT_PLNT && sim->rng.chance(1, 200))
				{
					//@ GLUC + PLNT -> STAR + PLNT (starch storage)
					sim->part_change_type(i,x,y,PT_STAR);
					return 0;
				}
				// Fermentation: C6H12O6 -> 2 C2H5OH + 2 CO2.
				// GLUC becomes ETOH or CO2 (ensemble 1:1);
				// YEST is the unchanged catalyst.
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ GLUC + YEST -> ETOH or CO2 + YEST (fermentation)
					sim->part_change_type(i,x,y,sim->rng.chance(1, 2) ? PT_ETOH : PT_CO2);
					return 0;
				}
				// v0.30: glycolysis ATP yield proxy; second YEST branch, yeast kept
				else if (rt==PT_YEST && sim->rng.chance(1, 100))
				{
					//@ GLUC + YEST -> ATPS + YEST (glycolysis ATP yield proxy; yeast kept)
					sim->part_change_type(i,x,y,PT_ATPS);
					return 0;
				}
				// v0.32: glycolysis end product; third YEST branch, yeast kept
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ GLUC + YEST -> PYRU + YEST (glycolysis to pyruvate proxy; yeast kept)
					sim->part_change_type(i,x,y,PT_PYRU);
					return 0;
				}
				// Dissolves: GLUC becomes WATR (sugar water,
				// not SLTW); the water is unchanged.
				else if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ GLUC + WATR -> 2xWATR (dissolved)
					sim->part_change_type(i,x,y,PT_WATR);
					return 0;
				}
				// Acid dehydration: C6H12O6 -> 6 C + 6 H2O.
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ GLUC + ACID -> SOOT + WATR (carbon)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.24: alkaline isomerisation of glucose
				// to fructose (Lobry de Bruyn / HFCS proxy);
				// alkali is consumed to salt here, unlike
				// the FRUC-side branch, so no free cycle.
				else if (rt==PT_BASE && sim->rng.chance(1, 500))
				{
					//@ GLUC + BASE -> FRUC + SALT (alkaline isomerisation)
					sim->part_change_type(i,x,y,PT_FRUC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Peroxide oxidation to CO2 + H2O.
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ GLUC + HPOX -> CO2 + WATR
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// v0.30: oxidative pentose-phosphate proxy; second HPOX branch
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ GLUC + HPOX -> RIBO + WATR (oxidative pentose-phosphate proxy)
					sim->part_change_type(i,x,y,PT_RIBO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
