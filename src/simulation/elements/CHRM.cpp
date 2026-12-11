#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CHRM — chromium metal (Cr).
//
// Real properties: chromium density ~7.19 g/cm3, melting point
// 1907 C (2180 K), boiling point 2671 C (2944 K), specific heat
// ~0.45 J/g/K, thermal conductivity ~94 W/m/K (CRC Handbook).
// Chromium's defining trait is passivation: a thin, self-healing
// Cr2O3 film protects it from acids and salt water at ordinary
// temperatures — the same idea as TITN's TiO2 film, and the reason
// chromium is the alloying element that makes stainless steel
// stainless. So, like TITN, CHRM has no BRIN reaction, and its
// acid attack is very slow (1/200: the film usually holds, and
// only occasional attack gets through):
//     Cr + 2 HCl -> CrCl2 + H2
// At very high temperature the protection fails and chromium
// oxidises in air:
//     4 Cr + 3 O2 -> 2 Cr2O3
// (chromium(III) oxide, a green powder; ASH is used as a powder
// proxy since no Cr2O3 element exists, as for the other metal
// oxides). The 1500 K threshold is a tuning choice: real
// chromium oxidises noticeably above ~1000 C, and the film
// breaks down well before the metal melts at 2180 K.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CHRM()
{
	Identifier = "DEFAULT_PT_CHRM";
	Name = "CHRM";
	Colour = 0xD0D8E0_rgb;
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
	Meltable = 1;
	Hardness = 2;

	// Chromium ~7190 kg/m3.
	Weight = 101;

	HeatConduct = 94;
	Description = "Chromium metal. Passivated like titanium: ignores brine and resists acid; oxidises in air only at very high temperature.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 2180.0f;
	HighTemperatureTransition = PT_LAVA; //@ CHRM -> LAVA(CHRM)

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
				// Cr + 2 HCl -> CrCl2 + H2. Very slow (1/200):
				// the passive Cr2O3 film usually holds and
				// only occasional attack gets through. The CHRM
				// particle becomes H2 and the ACID particle
				// becomes SALT (CrCl2 proxy); the real 1:2
				// stoichiometry is compressed to 1:1.
				if (TYP(r)==PT_ACID && sim->rng.chance(1, 200))
				{
					//@ CHRM + ACID -> H2 + SALT
					sim->part_change_type(i,x,y,PT_H2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// High-temperature oxidation in air:
				// 4 Cr + 3 O2 -> 2 Cr2O3. Both particles become
				// ASH as a powder proxy for the oxide.
				// v0.21: alkaline oxidative roast to potassium
				// dichromate PDIC (air O2 compressed out;
				// 1/50 above 600 K — below PDIC's own 700 K
				// decomposition gate so the product survives;
				// KOH is ITH, CHRM melts at 2180 K).
				else if (TYP(r)==PT_KOH && parts[i].temp > 600.15f && sim->rng.chance(1, 50))
				{
					//@ CHRM + KOH -> PDIC + SALT (dichromate roast)
					sim->part_change_type(i,x,y,PT_PDIC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				else if (TYP(r)==PT_O2 && parts[i].temp > 1500.15f && sim->rng.chance(1, 20))
				{
					//@ CHRM + O2 -> 2xASH (Cr2O3)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
