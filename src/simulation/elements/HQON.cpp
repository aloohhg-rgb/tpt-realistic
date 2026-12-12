#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// HQON — hydroquinone powder (C6H4(OH)2), the
// classic photographic developer. Density
// ~1.33 g/cm3, cp ~1.2 J/g/K approx., melts
// 172 C, sublimes/decomposes above ~285 C (CRC
// Handbook). A reducing agent: it develops exposed
// silver halide to metallic silver (branches in
// AGCL/AGBR/AGIO/FILM.cpp) and is itself oxidised
// to benzoquinone (ASH proxy) by alkali/air,
// bleach and permanganate. Formed by hydroxylation
// of BENZ with HPOX (BENZ.cpp, phenol intermediate
// compressed out):
//     HQON (self) -> SOOT + CO2 spawn (pyrolysis;
//     1/50 above 550 K)
//     HQON + BASE -> ASH + WATR (alkaline air
//     oxidation, spent developer; 1/50)
//     HQON + BLEA -> ASH + SALT (bleach oxidation;
//     1/20)
//     HQON + OZON -> ASH + O2 (ozone oxidation;
//     1/50)
//     HQON + AGNO -> ASH + SILV (silver mirror
//     reduction; 1/50)
//     HQON + PERM -> ASH + ASH (permanganate
//     oxidation; 1/50)
//     HQON + PDIC -> ASH + ASH (dichromate redox;
//     1/50)
// Deliberate non-reactions: WATR (dissolves, parcel
// kept), ACID (developer keeps in acid stop bath).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_HQON()
{
	Identifier = "DEFAULT_PT_HQON";
	Name = "HQON";
	Colour = 0xEFE8D8_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 24;

	HeatConduct = 1;
	Description = "Hydroquinone. Photographic developer: reduces silver halides and silver nitrate to metal, oxidised by air/alkali and bleach.";

	Properties = TYPE_PART | PROP_NEUTPASS;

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
	// HQON -> SOOT + CO2 (pyrolysis)
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 50))
	{
		//@ HQON -> SOOT + CO2 (pyrolysis)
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
				// HQON + BASE -> ASH + WATR (alkaline oxidation)
				if (rt==PT_BASE && sim->rng.chance(1, 50))
				{
					//@ HQON + BASE -> ASH + WATR (alkaline oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// HQON + BLEA -> ASH + SALT (bleach oxidation)
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ HQON + BLEA -> ASH + SALT (bleach oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// HQON + OZON -> ASH + O2 (ozone oxidation)
				else if (rt==PT_OZON && sim->rng.chance(1, 50))
				{
					//@ HQON + OZON -> ASH + O2 (ozone oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// HQON + AGNO -> ASH + SILV (silver reduction)
				else if (rt==PT_AGNO && sim->rng.chance(1, 50))
				{
					//@ HQON + AGNO -> ASH + SILV (silver reduction)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SILV);
					return 0;
				}
				// HQON + PERM -> ASH + ASH (oxidation)
				else if (rt==PT_PERM && sim->rng.chance(1, 50))
				{
					//@ HQON + PERM -> ASH + ASH (oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// HQON + PDIC -> ASH + ASH (dichromate redox)
				else if (rt==PT_PDIC && sim->rng.chance(1, 50))
				{
					//@ HQON + PDIC -> ASH + ASH (dichromate redox)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
