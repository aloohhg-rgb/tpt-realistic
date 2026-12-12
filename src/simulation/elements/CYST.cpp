#include "simulation/ElementCommon.h"
// CYST - cysteine powder (C3H7NO2S), thiol amino
// acid, keratin disulfide source. Density ~1.3
// g/cm3, decomposes ~240 C, cp ~1.3 J/g/K, sparingly
// soluble (CRC Handbook; amino-acid refs). Formed
// by WOOL + BASE keratin hydrolysis (WOOL.cpp).
// ITH powder, gates reachable.
// Reactions:
//     CYST -> H2S + SOOT (thermal decomposition, sulfur volatiles); 1/100 above 480 K
//     CYST + WATR -> BRIN + WATR (sparingly soluble; water kept); 1/500
//     CYST + IODN -> BRIN + SALT (iodine oxidises thiol to disulfide, cystine proxy); 1/50
//     CYST + HPOX -> BRIN + WATR (oxidation to cysteic acid solution proxy); 1/100
//     CYST + COPR -> BRIN + BRIN (copper-thiol binding solution proxy); 1/100
//     CYST + AGNO -> BRIN + BRIN (silver thiolate solution proxy); 1/100
//     CYST + GLUC -> SOOT + H2S (Maillard browning, sulfur volatiles); 1/100; above 420 K
//     CYST + BLEA -> CO2 + SALT (oxidative destruction); 1/50
//     CYST + O2 -> TAUR + WATR (cysteine dioxygenase plus decarboxylase compressed, taurine synthesis); 1/200

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CYST()
{
	Identifier = "DEFAULT_PT_CYST";
	Name = "CYST";
	Colour = 0xF2EEE4_rgb;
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

	Weight = 32;

	HeatConduct = 1;
	Description = "Cysteine, thiol amino acid from keratin. Iodine oxidises it to disulfide, binds copper and silver, releases H2S when heated.";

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
	if (parts[i].temp > 480.15f && sim->rng.chance(1, 100))
	{
		//@ CYST -> H2S + SOOT (thermal decomposition, sulfur volatiles)
		sim->part_change_type(i,x,y,PT_H2S);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_SOOT);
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
					continue;
				auto rt = TYP(r);
				// CYST + WATR -> BRIN + WATR (sparingly soluble; water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ CYST + WATR -> BRIN + WATR (sparingly soluble; water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					return 0;
				}
				// CYST + IODN -> BRIN + SALT (iodine oxidises thiol to disulfide, cystine proxy)
				else if (rt==PT_IODN && sim->rng.chance(1, 50))
				{
					//@ CYST + IODN -> BRIN + SALT (iodine oxidises thiol to disulfide, cystine proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CYST + HPOX -> BRIN + WATR (oxidation to cysteic acid solution proxy)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ CYST + HPOX -> BRIN + WATR (oxidation to cysteic acid solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CYST + COPR -> BRIN + BRIN (copper-thiol binding solution proxy)
				else if (rt==PT_COPR && sim->rng.chance(1, 100))
				{
					//@ CYST + COPR -> BRIN + BRIN (copper-thiol binding solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CYST + AGNO -> BRIN + BRIN (silver thiolate solution proxy)
				else if (rt==PT_AGNO && sim->rng.chance(1, 100))
				{
					//@ CYST + AGNO -> BRIN + BRIN (silver thiolate solution proxy)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// CYST + GLUC -> SOOT + H2S (Maillard browning, sulfur volatiles)
				else if (rt==PT_GLUC && parts[i].temp > 420.15f && sim->rng.chance(1, 100))
				{
					//@ CYST + GLUC -> SOOT + H2S (Maillard browning, sulfur volatiles)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// CYST + BLEA -> CO2 + SALT (oxidative destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ CYST + BLEA -> CO2 + SALT (oxidative destruction)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CYST + O2 -> TAUR + WATR (cysteine dioxygenase plus decarboxylase compressed, taurine synthesis)
				else if (rt==PT_O2 && sim->rng.chance(1, 200))
				{
					//@ CYST + O2 -> TAUR + WATR (cysteine dioxygenase plus decarboxylase compressed, taurine synthesis)
					sim->part_change_type(i,x,y,PT_TAUR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
