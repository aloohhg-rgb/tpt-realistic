#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// POTA — potash, potassium carbonate (K2CO3).
//
// Real properties: potassium carbonate density ~2.43 g/cm3,
// melting point 891 C (1164 K), specific heat ~0.82 J/g/K
// (CRC Handbook; NIST Chemistry WebBook). Potash is the salt
// leached from wood ash — the historical source of lye and of
// soap-making, and the reason ASH already leaches to BASE.
// A pure K2CO3 particle is the concentrated form of that
// leachate: it dissolves in water to a strongly alkaline
// solution (pH ~11.6 for a 1 M solution), and it fizzes in
// acid, the carbonate test:
//     K2CO3 + 2 HCl -> 2 KCl + CO2 + H2O
// (the POTA particle becomes SALT — KCl proxy — and the ACID
// particle becomes CO2; the real 1:2 stoichiometry is
// compressed to 1:1 per particle and the water is not
// tracked). K2CO3 is also a flux in glass-making and a
// fertiliser salt; it does not burn. No loop risk: SALT and
// CO2 never turn back into POTA, and BASE never regenerates
// POTA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_POTA()
{
	Identifier = "DEFAULT_PT_POTA";
	Name = "POTA";
	Colour = 0xE8E8E0_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	// Potassium carbonate ~2430 kg/m3.
	Weight = 34;

	HeatConduct = 1;
	Description = "Potash (potassium carbonate). The salt leached from wood ash; dissolves in water to strong lye, fizzes in acid releasing CO2.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1164.15f;
	HighTemperatureTransition = PT_LAVA; //@ POTA -> LAVA(POTA)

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
				// K2CO3 + 2 HCl -> 2 KCl + CO2 + H2O. The POTA
				// particle becomes SALT (KCl proxy) and the
				// ACID particle becomes CO2.
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ POTA + ACID -> SALT + CO2 (KCl)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// Potash dissolves in water to alkaline lye
				// (pH ~11.6 at 1 M). The POTA particle becomes
				// BASE; the water is the solvent, not a
				// reagent, so it is unchanged — the same
				// convention as the ASH lye leach.
				else if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ POTA + WATR -> BASE + WATR (potash lye)
					sim->part_change_type(i,x,y,PT_BASE);
					parts[i].life = sim->rng.between(25, 74);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Potash + sand -> potash glass melt, CO2 vented.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAND) continue;
			if (parts[i].temp > 1100.0f && sim->rng.chance(1, 30))
			{
				//@ POTA + SAND -> MGLS + CO2
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	return 0;
}
