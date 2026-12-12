#include "simulation/ElementCommon.h"
// TYRO - tyrosine powder (C9H11NO3), phenolic
// amino acid. Density 1.46 g/cm3, decomposes
// ~343 C, cp ~1.3 J/g/K, least soluble protein
// amino acid ~0.045 g/100 mL (CRC Handbook;
// amino-acid refs). Formed by CASE + BASE casein
// alkaline hydrolysis (CASE.cpp). ITH powder,
// gates reachable.
// Reactions:
//     TYRO -> GAS + CO2 (thermal decarboxylation, tyramine proxy); 1/100 above 540 K
//     TYRO + WATR -> BRIN + WATR (least soluble amino acid; water kept); 1/1000
//     TYRO + BASE -> BRIN + WATR (phenolate formation, alkali-soluble); 1/50
//     TYRO + HNO3 -> BRIN + WATR (xanthoproteic nitration solution proxy); 1/100
//     TYRO + IODN -> BRIN + SALT (iodotyrosine, thyroid-hormone precursor proxy); 1/100
//     TYRO + O2 -> SOOT + WATR (slow oxidation to melanin proxy); 1/1000
//     TYRO + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field); 1/500
//     TYRO + GLUC -> SOOT + SOOT (Maillard browning); 1/200; above 440 K

static int update(UPDATE_FUNC_ARGS);

void Element::Element_TYRO()
{
	Identifier = "DEFAULT_PT_TYRO";
	Name = "TYRO";
	Colour = 0xF2F0EA_rgb;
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

	Weight = 35;

	HeatConduct = 1;
	Description = "Tyrosine, phenolic amino acid, least soluble. Alkali dissolves it, iodine gives iodotyrosine, slow oxidation to melanin proxy.";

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
	if (parts[i].temp > 540.15f && sim->rng.chance(1, 100))
	{
		//@ TYRO -> GAS + CO2 (thermal decarboxylation, tyramine proxy)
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
				// TYRO + WATR -> BRIN + WATR (least soluble amino acid; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 1000))
				{
					//@ TYRO + WATR -> BRIN + WATR (least soluble amino acid; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// TYRO + BASE -> BRIN + WATR (phenolate formation, alkali-soluble)
				else if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ TYRO + BASE -> BRIN + WATR (phenolate formation, alkali-soluble)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TYRO + HNO3 -> BRIN + WATR (xanthoproteic nitration solution proxy)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 100))
				{
					//@ TYRO + HNO3 -> BRIN + WATR (xanthoproteic nitration solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TYRO + IODN -> BRIN + SALT (iodotyrosine, thyroid-hormone precursor proxy)
				else if (rt==PT_IODN && sim->rng.chance(1, 100))
				{
					//@ TYRO + IODN -> BRIN + SALT (iodotyrosine, thyroid-hormone precursor proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// TYRO + IODN -> THYR + SALT (iodination and coupling to thyroxine proxy; second IODN branch)
				else if (rt==PT_IODN && sim->rng.chance(1, 500))
				{
					//@ TYRO + IODN -> THYR + SALT (iodination and coupling to thyroxine proxy; second IODN branch)
					sim->part_change_type(i,x,y,PT_THYR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// TYRO + YEST -> DOPA + DYST (tyrosine hydroxylase and decarboxylase proxy to dopamine)
				else if (rt==PT_YEST && sim->rng.chance(1, 200))
				{
					//@ TYRO + YEST -> DOPA + DYST (tyrosine hydroxylase and decarboxylase proxy to dopamine)
					sim->part_change_type(i,x,y,PT_DOPA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
					return 0;
				}
				// TYRO + O2 -> SOOT + WATR (slow oxidation to melanin proxy)
				else if (rt==PT_O2 && sim->rng.chance(1, 1000))
				{
					//@ TYRO + O2 -> SOOT + WATR (slow oxidation to melanin proxy)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// TYRO + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field)
				else if (rt==PT_PHOT && sim->rng.chance(1, 500))
				{
					//@ TYRO + PHOT -> ACOH + PHOT (photodegradation; photon kept as light field)
					sim->part_change_type(i,x,y,PT_ACOH);
					return 0;
				}
				// TYRO + GLUC -> SOOT + SOOT (Maillard browning)
				else if (rt==PT_GLUC && parts[i].temp > 440.15f && sim->rng.chance(1, 200))
				{
					//@ TYRO + GLUC -> SOOT + SOOT (Maillard browning)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
			}
		}
	}
	return 0;
}
