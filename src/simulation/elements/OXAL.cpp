#include "simulation/ElementCommon.h"
// OXAL - oxalic acid dihydrate powder (C2H2O4.2H2O), rhubarb acid.
// Density 1.90 g/cm3, decomposes ~189 C to CO + CO2 + H2O,
// cp ~1.1 J/g/K, soluble ~37 g/L, strongish organic acid
// pKa1 1.25 (CRC Handbook). Formed by ASCO + O2 ascorbate
// catabolism proxy. ITH powder, gates reachable.
// Reactions:
//     OXAL -> CO2 + CMON (thermal decomposition); 1/100 above 460 K
//     OXAL + WATR -> BRIN + WATR (dissolves, water kept); 1/100
//     OXAL + BASE -> BRIN + WATR (sodium oxalate, fast); 1/20
//     OXAL + CACL -> CALC + BRIN (calcium oxalate precipitate, CALC insoluble calcium salt proxy); 1/50
//     OXAL + FERO -> BRIN + BRIN (ferrioxalate chelate, rust remover); 1/100
//     OXAL + PHOT -> CO2 + PHOT (photodecarboxylation proxy; photon kept as light field); 1/200
//     OXAL + HPOX -> BRIN + WATR (peroxide oxidation); 1/200
//     OXAL + BLEA -> CO2 + SALT (hypochlorite oxidation, fast); 1/50
static int update(UPDATE_FUNC_ARGS);

void Element::Element_OXAL()
{
	Identifier = "DEFAULT_PT_OXAL";
	Name = "OXAL";
	Colour = 0xF6F6F0_rgb;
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

	Weight = 40;

	HeatConduct = 1;
	Description = "Oxalic acid, rhubarb acid. Precipitates calcium oxalate, chelates iron, decomposes to CO and CO2.";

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
	if (parts[i].temp > 460.15f && sim->rng.chance(1, 100))
	{
		//@ OXAL -> CO2 + CMON (thermal decomposition)
		sim->part_change_type(i,x,y,PT_CO2);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_CMON);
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
				if (!r && true)
					r = sim->photons[y+ry][x+rx]; // PHOT lives in photons map
				if (!r)
					continue;
				auto rt = TYP(r);
				// OXAL + WATR -> BRIN + WATR (dissolves, water kept)
				if (rt==PT_WATR && sim->rng.chance(1, 100))
				{
					//@ OXAL + WATR -> BRIN + WATR (dissolves, water kept)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// OXAL + BASE -> BRIN + WATR (sodium oxalate, fast)
				else if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ OXAL + BASE -> BRIN + WATR (sodium oxalate, fast)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// OXAL + CACL -> CALC + BRIN (calcium oxalate precipitate, CALC insoluble calcium salt proxy)
				else if (rt==PT_CACL && sim->rng.chance(1, 50))
				{
					//@ OXAL + CACL -> CALC + BRIN (calcium oxalate precipitate, CALC insoluble calcium salt proxy)
					sim->part_change_type(i,x,y,PT_CALC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// OXAL + FERO -> BRIN + BRIN (ferrioxalate chelate, rust remover)
				else if (rt==PT_FERO && sim->rng.chance(1, 100))
				{
					//@ OXAL + FERO -> BRIN + BRIN (ferrioxalate chelate, rust remover)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
					return 0;
				}
				// OXAL + PHOT -> CO2 + PHOT (photodecarboxylation proxy; photon kept as light field)
				else if (rt==PT_PHOT && sim->rng.chance(1, 200))
				{
					//@ OXAL + PHOT -> CO2 + PHOT (photodecarboxylation proxy; photon kept as light field)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PHOT);
					return 0;
				}
				// OXAL + HPOX -> BRIN + WATR (peroxide oxidation)
				else if (rt==PT_HPOX && sim->rng.chance(1, 200))
				{
					//@ OXAL + HPOX -> BRIN + WATR (peroxide oxidation)
					sim->part_change_type(i,x,y,PT_BRIN);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// OXAL + BLEA -> CO2 + SALT (hypochlorite oxidation, fast)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ OXAL + BLEA -> CO2 + SALT (hypochlorite oxidation, fast)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Oxalic acid dissolves rust (wood/rust cleaner).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RUST) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ OXAL + RUST -> BRIN + WATR
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	return 0;
}
