#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SULF — sulfur powder (S).
//
// Real properties: sulfur density ~2.07 g/cm3, melting point
// 115.2 C (388 K), boiling point 444.6 C (718 K), specific heat
// ~0.71 J/g/K, thermal conductivity ~0.27 W/m/K (CRC Handbook).
// It burns in air with a blue flame (auto-ignition ~232 C /
// 505 K) to sulfur dioxide:
//     S + O2 -> SO2
// (the choking gas that makes burning sulfur smell; SO2 is a new
// v0.3 element). Sulfur also reacts directly with hot iron:
//     Fe + S -> FeS   (iron(II) sulfide; ignites ~150-200 C in
//     finely divided mixtures)
// In game the FeS product has no element of its own, so the iron
// particle becomes BMTL (brittle, breakable metal) as a proxy for
// the brittle sulfide crust, and the sulfur particle is consumed.
// Sulfur is also the classic gunpowder ingredient (KNO3 + S + C),
// but GUNP already models black powder and is left unchanged.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SULF()
{
	Identifier = "DEFAULT_PT_SULF";
	Name = "SULF";
	Colour = 0xE5D020_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.3f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 60;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// Sulfur ~2070 kg/m3.
	Weight = 55;

	HeatConduct = 5;
	Description = "Sulfur powder. Burns in air to sulfur dioxide; reacts with hot iron to iron sulfide.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Sulfur combustion needs heat (auto-ignition ~505 K) and an
	// oxygen neighbour: S + O2 -> SO2, 1:1 per particle, both
	// particles become SO2 (particle-conserving).
	if (parts[i].temp > 505.15f)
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
					if (TYP(r)==PT_O2 && sim->rng.chance(1, 10))
					{
						//@ SULF + O2 -> 2xSO2
						sim->part_change_type(i,x,y,PT_SO2);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
						return 0;
					}
					// Fe + S -> FeS (hot iron only, > ~500 K).
					// The iron becomes BMTL as a proxy for the
					// brittle iron-sulfide crust; the sulfur is
					// consumed. 2 particles -> 1 (documented).
					else if (TYP(r)==PT_IRON && sim->rng.chance(1, 50))
					{
						//@ SULF + IRON -> FeS (as BMTL)
						sim->part_change_type(ID(r),x+rx,y+ry,PT_BMTL);
						sim->kill_part(i);
						return 1;
					}
					// Hg + S -> HgS (vermilion dry process:
					// mercury and sulfur heated together; the
					// >505 K gate of this scan is the furnace).
					else if (TYP(r)==PT_MERC && sim->rng.chance(1, 50))
					{
						//@ SULF + MERC -> 2xVERM (vermilion dry process)
						sim->part_change_type(i,x,y,PT_VERM);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_VERM);
						return 0;
					}
				}
			}
		}
	}
	// v0.34 cross reaction: Hot copper + sulfur -> copper sulfide crust (BMTL proxy), sulfur consumed.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_COPR) continue;
			if (parts[i].temp > 500.0f && sim->rng.chance(1, 50))
			{
				//@ SULF + COPR -> (consumed) + BMTL
				sim->kill_part(i);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_BMTL);
				return 1;
			}
		}
	}
	// v0.34 cross reaction: Zn + S -> ZnS (sphalerite) when hot.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ZINC) continue;
			if (parts[i].temp > 600.0f && sim->rng.chance(1, 30))
			{
				//@ SULF + ZINC -> SPHA + SPHA
				sim->part_change_type(i,x,y,PT_SPHA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SPHA);
				return 0;
			}
		}
	}
	// v0.34 cross reaction: Pb + S -> PbS (galena) when hot.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LEAD) continue;
			if (parts[i].temp > 600.0f && sim->rng.chance(1, 30))
			{
				//@ SULF + LEAD -> GALN + GALN
				sim->part_change_type(i,x,y,PT_GALN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GALN);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Hot sulfur combines with iron-like metal to iron sulfide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_METL) continue;
			if (parts[i].temp > 500.0f && sim->rng.chance(1, 60))
			{
				//@ SULF + METL -> FESU + FESU
				sim->part_change_type(i,x,y,PT_FESU);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FESU);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Sulfur tarnishes silver to black silver sulfide (soot-dark proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SILV) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ SULF + SILV -> SOOT + SOOT
				sim->part_change_type(i,x,y,PT_SOOT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Sulfur reacts with lithium to lithium sulfide (salt proxy), the Li-S battery reaction.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LITH) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ SULF + LITH -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	return 0;
}
