#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// HPOX — hydrogen peroxide liquid (H2O2).
//
// Real properties: pure H2O2 density ~1.45 g/cm3, melting point
// -0.43 C (272.7 K), boiling point 150.2 C (423 K, decomposes on
// heating rather than boiling cleanly), specific heat ~2.6 J/g/K
// (approx., CRC Handbook / NIST). It is a strong oxidiser, not a
// fuel. It decomposes slowly on its own:
//     2 H2O2 -> 2 H2O + O2
// and far faster in contact with a catalyst — manganese dioxide
// is the textbook catalyst, but iron(III) oxide / rust and other
// transition-metal oxides catalyse it too (Fenton-type chemistry),
// and alkali also accelerates it. That is why v0.2 deliberately
// left H2O2 out until a catalyst family existed: v0.3 adds it now
// with MIRON (molten iron oxide scale), RUST (Fe2O3.nH2O) and CAO
// (alkaline quicklime) as the in-game catalysts. The catalyst
// particle is unchanged (a catalyst by definition is not
// consumed). Without a catalyst the decomposition is very slow
// (1/5000 per tick). H2O2 also bleaches/oxidises organic matter —
// it attacks lignin in wood and kills plant tissue — which is why
// it is used as a bleach and disinfectant (CRC Handbook; standard
// textbooks). Household peroxide is ~3 % in water; the game
// models the concentrated liquid as one element.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_HPOX()
{
	Identifier = "DEFAULT_PT_HPOX";
	Name = "HPOX";
	Colour = 0xE2EEF2_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.94f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	// Pure H2O2 ~1450 kg/m3.
	Weight = 45;

	HeatConduct = 50;
	Description = "Hydrogen peroxide. Decomposes to water and oxygen, fast with rust, molten iron or quicklime as catalyst; bleaches wood and plants.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Decomposes on heating rather than boiling cleanly (bp
	// 150.2 C); decomposition is handled in update(), so no
	// high-temperature transition here.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Catalytic decomposition: 2 H2O2 -> 2 H2O + O2. The HPOX
	// particle becomes WATR; the O2 is spawned into a random
	// empty neighbouring cell when one is free, else it is lost
	// (same documented simplification as LIME calcination).
	// Catalysts: MIRON / RUST (iron oxides, Fenton-type) and CAO
	// (alkaline). The catalyst is not consumed.
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				if ((TYP(r)==PT_MIRON || TYP(r)==PT_RUST || TYP(r)==PT_CAO) && sim->rng.chance(1, 50))
				{
					//@ HPOX + catalyst -> WATR + O2 (catalyst unchanged)
					sim->part_change_type(i,x,y,PT_WATR);
					for (auto tries = 0; tries < 4; tries++)
					{
						auto gx = sim->rng.between(-1, 1);
						auto gy = sim->rng.between(-1, 1);
						if ((gx || gy) && !pmap[y+gy][x+gx])
						{
							sim->create_part(-1, x+gx, y+gy, PT_O2);
							break;
						}
					}
					return 0;
				}
				// Bleaching / oxidation of wood: H2O2 attacks
				// lignin; the wood breaks down to sawdust and
				// the peroxide is spent as water. 1:1 per particle.
				else if (TYP(r)==PT_WOOD && sim->rng.chance(1, 1000))
				{
					//@ HPOX + WOOD -> WATR + SAWD
					sim->part_change_type(i,x,y,PT_WATR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
					return 0;
				}
				// Bleaching kills plant tissue outright.
				else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 500))
				{
					//@ HPOX + PLNT -> WATR (plant oxidised away)
					sim->part_change_type(i,x,y,PT_WATR);
					sim->kill_part(ID(r));
					return 0;
				}
			}
		}
	}
	// Uncatalysed decomposition is very slow (real H2O2 keeps for
	// months in a dark bottle): 1/5000 per tick. The O2 is not
	// spawned on this slow path (1 particle in, 1 out).
	if (sim->rng.chance(1, 5000))
	{
		//@ HPOX -> WATR (slow, uncatalysed)
		sim->part_change_type(i,x,y,PT_WATR);
		return 0;
	}
	// v0.36 cross reaction: Concentrated peroxide spontaneously ignites organic dust.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DUST) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ HPOX + DUST -> FIRE + FIRE
				sim->part_change_type(i,x,y,PT_FIRE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Hydrogen peroxide disinfectant kills yeast.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_YEST) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ HPOX + YEST -> WATR + DYST
				sim->part_change_type(i,x,y,PT_WATR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Platinum catalyses peroxide decomposition to water/oxygen; platinum remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PTNM) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ HPOX + PTNM -> WATR/O2 + PTNM
				sim->part_change_type(i,x,y,sim->rng.chance(1, 3) ? PT_O2 : PT_WATR);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Hydrogen peroxide etches/dissolves tungsten (peroxide tungsten etch).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_TUNG) continue;
			if (sim->rng.chance(1, 120))
			{
				//@ HPOX + TUNG -> WATR + DYST
				sim->part_change_type(i,x,y,PT_WATR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Concentrated peroxide ignites black powder, itself reduced to water.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GUNP) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ HPOX + GUNP -> WATR + FIRE
				sim->part_change_type(i,x,y,PT_WATR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Peroxide seed sterilisation/priming triggers germination to plant.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SEED) continue;
			if (sim->rng.chance(1, 120))
			{
				//@ HPOX + SEED -> WATR + PLNT
				sim->part_change_type(i,x,y,PT_WATR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_PLNT);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Hydrogen peroxide bleaches and degrades sponge, itself reduced to water.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SPNG) continue;
			if (sim->rng.chance(1, 120))
			{
				//@ HPOX + SPNG -> WATR + DYST
				sim->part_change_type(i,x,y,PT_WATR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Concentrated peroxide ignites ignition cord, itself reduced to water.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_IGNT) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ HPOX + IGNT -> WATR + FIRE
				sim->part_change_type(i,x,y,PT_WATR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	return 0;
}
