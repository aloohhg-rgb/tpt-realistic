#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// FILM — photographic film solid, gelatin
// silver-bromide emulsion on a PET base (PETE).
// Bulk density ~1.35 g/cm3, cp ~1.3 J/g/K approx.
// (materials references). The v0.21 chain in one
// particle: daylight fogs it to a black silver
// image (SOOT proxy for developed silver grains,
// HasDaylight proxy — store it in the dark),
// developer HQON develops it, fixer THIO clears
// the unexposed halide leaving the PETE base, and
// bleach strips the silver image back to base.
// Formed by coating GELT with AGBR/AGCL
// (GELT.cpp) or dichromate-hardening GELT
// (PDIC.cpp):
//     FILM (daylight) -> SOOT (fogging/exposure;
//     1/100 in daylight)
//     FILM + HQON -> SOOT + ASH (development;
//     1/50)
//     FILM + THIO -> PETE + SALT (fixing clears
//     emulsion to base; 1/50)
//     FILM + BLEA -> PETE + SALT (bleach strips
//     silver image; 1/100)
//     FILM + BASE -> ASH + SALT (alkali strips
//     emulsion; 1/200)
//     FILM + WATR -> GELT + WATR (soaking strips
//     emulsion, water kept; 1/500)
//     FILM + OZON -> ASH + O2 (ozone ageing; 1/500)
//     FILM (self) -> SOOT + CO2 spawn (burning
//     base; 1/50 above 600 K)
// Deliberate non-reactions: ACID (stop bath),
// BRIN. Loop: THIO/BLEA return PETE base, but
// re-coating spends GELT + halide.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FILM()
{
	Identifier = "DEFAULT_PT_FILM";
	Name = "FILM";
	Colour = 0x4A4038_rgb;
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

	Flammable = 20;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 26;

	HeatConduct = 1;
	Description = "Photographic film. Gelatin silver-bromide emulsion on a base: daylight fogs it black, developer develops it, fixer clears it to base.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition/photolysis gates in
	// update() are reachable (no clean melt modelled
	// for photographic salts/proteins; v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;
	// FILM -> SOOT (daylight fogging)
	if (sim->rng.chance(1, 100) && RealisticChemistry::HasDaylight(pmap, sim->photons, sim->bmap, x, y, [&elements](int rt) { return (elements[rt].Properties & TYPE_SOLID) != 0; }))
	{
		//@ FILM -> SOOT (daylight fogging)
		sim->part_change_type(i,x,y,PT_SOOT);
		return 0;
	}
	// FILM -> SOOT + CO2 (burning base)
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 50))
	{
		//@ FILM -> SOOT + CO2 (burning base)
		sim->part_change_type(i,x,y,PT_SOOT);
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
					continue;
				auto rt = TYP(r);
				// FILM + HQON -> SOOT + ASH (development)
				if (rt==PT_HQON && sim->rng.chance(1, 50))
				{
					//@ FILM + HQON -> SOOT + ASH (development)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// FILM + THIO -> PETE + SALT (fixing to base)
				else if (rt==PT_THIO && sim->rng.chance(1, 50))
				{
					//@ FILM + THIO -> PETE + SALT (fixing to base)
					sim->part_change_type(i,x,y,PT_PETE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// FILM + BLEA -> PETE + SALT (bleach strips image)
				else if (rt==PT_BLEA && sim->rng.chance(1, 100))
				{
					//@ FILM + BLEA -> PETE + SALT (bleach strips image)
					sim->part_change_type(i,x,y,PT_PETE);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// FILM + BASE -> ASH + SALT (alkali strips emulsion)
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ FILM + BASE -> ASH + SALT (alkali strips emulsion)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// FILM + WATR -> GELT + WATR (soaking strips emulsion)
				else if (rt==PT_WATR && sim->rng.chance(1, 500))
				{
					//@ FILM + WATR -> GELT + WATR (soaking strips emulsion)
					sim->part_change_type(i,x,y,PT_GELT);
					return 0;
				}
				// FILM + OZON -> ASH + O2 (ozone ageing)
				else if (rt==PT_OZON && sim->rng.chance(1, 500))
				{
					//@ FILM + OZON -> ASH + O2 (ozone ageing)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
