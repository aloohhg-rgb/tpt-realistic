#include "simulation/ElementCommon.h"
// TRYP - tryptophan powder (C11H12N2O2), indole
// amino acid. Density 1.34 g/cm3, decomposes
// ~289 C, cp ~1.4 J/g/K, soluble ~1.1 g/100 mL
// (CRC Handbook; amino-acid refs). Acid-labile:
// destroyed by acid hydrolysis of protein. Formed
// by ETOH + SEED seed-protein extraction (ETOH.cpp).
// ITH powder, gates reachable.
// Reactions:
//     TRYP -> GAS + CO2 (thermal decarboxylation, tryptamine proxy); 1/100 above 520 K
//     TRYP + WATR -> BRIN + WATR (sparingly soluble; water kept); 1/200
//     TRYP + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field); 1/200
//     TRYP + HSO4 -> SOOT + SO2 (strong acid destroys indole ring); 1/50
//     TRYP + OZON -> ACOH + O2 (indole ozonolysis); 1/100
//     TRYP + ETOH -> BRIN + BRIN (dissolves in ethanol); 1/200
//     TRYP + GLUC -> SOOT + SOOT (Maillard browning); 1/200; above 430 K
//     TRYP + BLEA -> CO2 + SALT (oxidative destruction); 1/100

static int update(UPDATE_FUNC_ARGS);

void Element::Element_TRYP()
{
	Identifier = "DEFAULT_PT_TRYP";
	Name = "TRYP";
	Colour = 0xE8DCC8_rgb;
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

	Flammable = 5;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 34;

	HeatConduct = 1;
	Description = "Tryptophan, indole amino acid. Destroyed by strong acid and light, decarboxylates to tryptamine proxy.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable (v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 520.15f && sim->rng.chance(1, 100))
	{
		//@ TRYP -> GAS + CO2 (thermal decarboxylation, tryptamine proxy)
		sim->part_change_type(i,x,y,PT_GAS);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_CO2);
				break;
			}
		}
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
					r = sim->photons[y+ry][x+rx]; // PHOT lives in photons map
				if (!r)
					continue;
				auto rt = TYP(r);
				// TRYP + WATR -> BRIN + WATR (sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ TRYP + WATR -> BRIN + WATR (sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// TRYP + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field)
				else if (rt==PT_PHOT && sim->rng.chance(1, 200))
				{
					//@ TRYP + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field)
					sim->part_change_type(i,x,y,PT_ACOH);
					return 0;
				}
				// TRYP + HSO4 -> SOOT + SO2 (strong acid destroys indole ring)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ TRYP + HSO4 -> SOOT + SO2 (strong acid destroys indole ring)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// TRYP + OZON -> ACOH + O2 (indole ozonolysis)
				else if (rt==PT_OZON && sim->rng.chance(1, 100))
				{
					//@ TRYP + OZON -> ACOH + O2 (indole ozonolysis)
					sim->part_change_type(i,x,y,PT_ACOH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// TRYP + ETOH -> BRIN + BRIN (dissolves in ethanol)
				else if (rt==PT_ETOH && sim->rng.chance(1, 200))
				{
					//@ TRYP + ETOH -> BRIN + BRIN (dissolves in ethanol)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// TRYP + GLUC -> SOOT + SOOT (Maillard browning)
				else if (rt==PT_GLUC && parts[i].temp > 430.15f && sim->rng.chance(1, 200))
				{
					//@ TRYP + GLUC -> SOOT + SOOT (Maillard browning)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// TRYP + YEST -> SERO + DYST (tryptophan hydroxylase and decarboxylase proxy to serotonin)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ TRYP + YEST -> SERO + DYST (tryptophan hydroxylase and decarboxylase proxy to serotonin)
					sim->part_change_type(i,x,y,PT_SERO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// TRYP + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ TRYP + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
