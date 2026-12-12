#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// KOH — potassium hydroxide, caustic potash (KOH).
//
// Real properties: potassium hydroxide density ~2.04 g/cm3,
// melting point 360 C (633.15 K), boiling point 1327 C
// (1600 K), specific heat ~1.16 J/g/K, thermal conductivity
// ~0.5 W/m/K (CRC Handbook; NIST Chemistry WebBook). KOH is a
// deliquescent white solid and one of the strongest common
// bases — the electrolyte of alkaline batteries and the
// traditional lye for liquid soaps. It dissolves readily in
// water to a caustic solution:
//     KOH(s) -> KOH(aq)
// (the KOH particle becomes BASE — the fork's aqueous-hydroxide
// element — with a life of 25–74 modelling the concentration,
// the POTA lye-leach pattern; the water particle is unchanged.
// Rate 1/50). As a base it neutralises acid:
//     KOH + HCl -> KCl + H2O
// (the KOH particle becomes SALT as a KCl proxy and the ACID
// particle becomes WATR; 1/20). Left in air it absorbs carbon
// dioxide (the reason solid KOH goes crusty in an open jar):
//     2 KOH + CO2 -> K2CO3 + H2O
// (the KOH particle becomes SALT as a K2CO3 proxy and the CO2
// particle becomes WATR; 1/100). It also scrubs sulfur dioxide
// from flue gas, the same chemistry as the CALC + SO2 scrubber:
//     2 KOH + SO2 -> K2SO3 + H2O
// (the KOH particle becomes SALT as a K2SO3 proxy and the SO2
// particle becomes WATR; 1/100). No loop risk: BASE, SALT and
// WATR never turn back into KOH (BASE + ACID neutralisation in
// BASE.cpp consumes BASE to SALT, it does not regenerate KOH).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_KOH()
{
	Identifier = "DEFAULT_PT_KOH";
	Name = "KOH";
	Colour = 0xF0F0F0_rgb;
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
	Meltable = 1;
	Hardness = 1;

	// Potassium hydroxide ~2040 kg/m3.
	Weight = 29;

	HeatConduct = 1;
	Description = "Potassium hydroxide (caustic potash). Strong base; dissolves in water to caustic lye, neutralises acid, absorbs CO2 and scrubs SO2 from air.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 633.15f;
	HighTemperatureTransition = PT_LAVA; //@ KOH -> LAVA(KOH)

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
				// KOH(s) -> KOH(aq). The KOH particle becomes
				// BASE (aqueous hydroxide) with a life of
				// 25–74 modelling the concentration — the
				// POTA lye-leach pattern — and the water
				// particle is unchanged.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 50))
				{
					//@ KOH + WATR -> BASE + WATR (caustic lye)
					sim->part_change_type(i,x,y,PT_BASE);
					parts[i].life = sim->rng.between(25, 74);
					return 0;
				}
				// Neutralisation: KOH + HCl -> KCl + H2O. The
				// KOH particle becomes POTC (v0.23; was SALT
				// proxy) and the ACID particle becomes WATR.
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ KOH + ACID -> POTC + WATR (KCl potash)
					sim->part_change_type(i,x,y,PT_POTC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Carbonation in air: 2 KOH + CO2 -> K2CO3 +
				// H2O. The KOH particle becomes SALT (K2CO3
				// proxy) and the CO2 particle becomes WATR;
				// 1:1 per particle, the real 2:1 stoichiometry
				// is compressed.
				else if (rt==PT_CO2 && sim->rng.chance(1, 100))
				{
					//@ KOH + CO2 -> SALT + WATR (K2CO3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Flue-gas scrubbing: 2 KOH + SO2 -> K2SO3 +
				// H2O. The KOH particle becomes SALT (K2SO3
				// proxy) and the SO2 particle becomes WATR.
				else if (rt==PT_SO2 && sim->rng.chance(1, 100))
				{
					//@ KOH + SO2 -> SALT + WATR (K2SO3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Aluminium + KOH -> potassium aluminate + hydrogen.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ALUM) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ KOH + ALUM -> BRIN + H2
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	return 0;
}
