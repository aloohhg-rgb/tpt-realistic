#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BLEA — sodium hypochlorite bleach liquid (NaOCl, aq).
//
// Real properties: household bleach is ~3-8% NaOCl,
// density ~1.08 g/cm3, solution pH ~11-13 (parcel
// pH 12.0 here, DefaultPH(BLEA)); it decomposes on
// heating and in light, and boils off as the water
// does, so the engine transition to generic GAS sits
// at 373 K (CRC Handbook; NIST Chemistry WebBook).
// Every branch below is ungated and reachable under
// that transition. The two famous dangerous mixings:
//     NaOCl + 2 HCl -> Cl2 + NaCl + H2O
// (BLEA becomes CHLO, ACID becomes SALT; 1/10)
//     NaOCl + NH3 -> NH2Cl + NaOH (chloramine)
// (BLEA becomes GAS as the chloramine proxy, AMMO
// becomes SALT; 1/20). Peroxide destroys it with
// oxygen release (the singlet-oxygen demonstration):
//     NaOCl + H2O2 -> NaCl + H2O + O2
// (BLEA becomes O2, HPOX becomes SALT; 1/10).
// Thiosulfate dechlorinates it (aquarium practice):
// BLEA and THIO both become SALT (1/20). It bleaches
// and kills plant matter (PLNT becomes ASH, BLEA
// becomes SALT; 1/50), oxidises hydrogen sulfide to
// sulfur (BLEA becomes SALT, H2S becomes SULF; 1/20),
// and corrodes iron to rust (BLEA becomes SALT, IRON
// becomes RUST; 1/100). Deliberate non-reaction: BASE
// — bleach is stabilised by alkali, so alkali does
// nothing to it in reality. No loop risk: CHLO, GAS,
// O2, SALT, ASH, SULF and RUST never become BLEA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BLEA()
{
	Identifier = "DEFAULT_PT_BLEA";
	Name = "BLEA";
	Colour = 0xE8E4B8_rgb;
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

	Weight = 11;

	HeatConduct = 1;
	Description = "Bleach (sodium hypochlorite). Releases chlorine with acid and chloramine with ammonia; destroyed by peroxide and thiosulfate.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 373.15f;
	HighTemperatureTransition = PT_GAS; //@ BLEA -> GAS (boiling/decomposition proxy);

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
				// NaOCl + 2 HCl -> Cl2 + NaCl + H2O. Dangerous.
				if (rt==PT_ACID && sim->rng.chance(1, 10))
				{
					//@ BLEA + ACID -> CHLO + SALT (chlorine release)
					sim->part_change_type(i,x,y,PT_CHLO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// NaOCl + NH3 -> NH2Cl + NaOH (chloramine).
				else if (rt==PT_AMMO && sim->rng.chance(1, 20))
				{
					//@ BLEA + AMMO -> GAS + SALT (chloramine)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// NaOCl + H2O2 -> NaCl + H2O + O2.
				else if (rt==PT_HPOX && sim->rng.chance(1, 10))
				{
					//@ BLEA + HPOX -> O2 + SALT
					sim->part_change_type(i,x,y,PT_O2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Thiosulfate dechlorination.
				else if (rt==PT_THIO && sim->rng.chance(1, 20))
				{
					//@ BLEA + THIO -> 2xSALT (dechlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Bleaches and kills plant matter.
				else if (rt==PT_PLNT && sim->rng.chance(1, 50))
				{
					//@ BLEA + PLNT -> SALT + ASH (bleaching)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Oxidises hydrogen sulfide to sulfur.
				else if (rt==PT_H2S && sim->rng.chance(1, 20))
				{
					//@ BLEA + H2S -> SALT + SULF
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
				// Corrodes iron to rust.
				else if (rt==PT_IRON && sim->rng.chance(1, 100))
				{
					//@ BLEA + IRON -> SALT + RUST (corrosion)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_RUST);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Hypochlorite bleaches wood pulp to paper.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_WOOD) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ BLEA + WOOD -> SALT + PAPR
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_PAPR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Hypochlorite bleaches wax; bleach spent to chloride (SALT proxy), wax remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_WAX) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ BLEA + WAX -> SALT + WAX
				sim->part_change_type(i,x,y,PT_SALT);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Bleach disinfects but degrades sponge material to dead residue (DYST proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SPNG) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ BLEA + SPNG -> SALT + DYST
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Hypochlorite oxidatively degrades RDX in C-4 (demilitarisation chemistry), slow.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLEX) continue;
			if (sim->rng.chance(1, 500))
			{
				//@ BLEA + PLEX -> SALT + CO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Bleach oxidises organic dust to salt and carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DUST) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ BLEA + DUST -> SALT + CO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Bleach herbicide kills vine growth.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_VINE) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ BLEA + VINE -> SALT + DYST
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
