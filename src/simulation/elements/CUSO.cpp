#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CUSO — copper(II) sulfate (CuSO4).
//
// Real properties: anhydrous copper sulfate density ~3.60
// g/cm3; it decomposes at ~650 C (923 K) rather than melting,
// specific heat ~0.64 J/g/K (CRC Handbook; NIST Chemistry
// WebBook). The familiar form is the blue pentahydrate,
// CuSO4·5H2O (blue vitriol), which is what the colour here
// shows; it dehydrates stepwise from ~63 C and is anhydrous
// (white) by ~250 C. Copper sulfate is very soluble in water
// (~320 g/L at 20 C), giving a blue solution. It is what
// copper really becomes in concentrated sulfuric acid, so
// COPR + ACID now produces CUSO instead of the SALT proxy:
//     Cu + 2 H2SO4 -> CuSO4 + SO2 + 2 H2O
// And it is the textbook displacement reaction: iron is above
// copper in the reactivity series, so iron displaces copper
// from its sulfate:
//     Fe + CuSO4 -> FeSO4 + Cu
// (the CUSO particle becomes COPR and the IRON particle
// becomes SALT — FeSO4 proxy — at 1/20). No loop risk: COPR
// never turns back into CUSO except through ACID, which is
// consumed there, and SALT never regenerates CUSO.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CUSO()
{
	Identifier = "DEFAULT_PT_CUSO";
	Name = "CUSO";
	Colour = 0x2E6FD8_rgb;
	MenuVisible = 1;
	MenuSection = SC_SOLIDS;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.90f;
	Loss = 0.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// Copper sulfate ~3600 kg/m3.
	Weight = 50;

	HeatConduct = 1;
	Description = "Copper sulfate (blue vitriol). Dissolves in water to a blue solution; iron displaces the copper from it.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// No melt transition: CuSO4 decomposes at ~923 K before
	// it can melt (see header comment); the engine transition
	// is therefore left off and decomposition is not modelled
	// per-particle.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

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
				// Fe + CuSO4 -> FeSO4 + Cu. Iron displaces
				// copper (reactivity series Fe > Cu). The CUSO
				// particle becomes COPR and the IRON particle
				// becomes SALT (FeSO4 proxy).
				if (rt==PT_IRON && sim->rng.chance(1, 20))
				{
					//@ CUSO + IRON -> COPR + SALT (FeSO4)
					sim->part_change_type(i,x,y,PT_COPR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CuSO4 dissolves in water to a blue solution.
				// Both particles become SLTW (salt-water
				// proxy); the real solution keeps its blue
				// colour, which the proxy does not track.
				else if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 50))
				{
					//@ CUSO + WATR -> 2xSLTW (blue solution)
					sim->part_change_type(i,x,y,PT_SLTW);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SLTW);
					return 0;
				}
			}
		}
	}
	// v0.36 cross reaction: Warm glucose reduces copper sulfate (Fehling/Benedict test) to red copper(I) oxide (FERO proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GLUC) continue;
			if (parts[i].temp > 340.0f && sim->rng.chance(1, 60))
			{
				//@ CUSO + GLUC -> FERO + DYST
				sim->part_change_type(i,x,y,PT_FERO);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Copper sulfate fungicide (Bordeaux mixture) kills vine growth.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_VINE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ CUSO + VINE -> DYST + DYST
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Excess copper sulfate is phytotoxic and kills plant tissue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLNT) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ CUSO + PLNT -> DYST + DYST
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
