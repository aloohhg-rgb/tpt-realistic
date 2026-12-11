#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// MNDX — manganese dioxide powder (MnO2, pyrolusite).
//
// Real properties: density ~5.03 g/cm3, decomposes
// from ~535 C (808 K) to Mn2O3 + O2, specific heat
// ~0.66 J/g/K, thermal conductivity ~1 W/m/K approx.
// for the mineral (CRC Handbook; NIST Chemistry
// WebBook). Battery cathode, pigment, and the classic
// catalyst for peroxide decomposition. ITH with a
// decomposition branch above 808 K; hot gates below
// sit under it or on the ITH side, all reachable.
// Catalysis (MNDX unconsumed, the YEST pattern):
//     2 H2O2 --MnO2--> 2 H2O + O2
// (the HPOX neighbour becomes O2, water compressed
// out; 1/5, fast — a catalyst, so one parcel can
// decompose many peroxide parcels, bounded by contact).
// Laboratory chlorine preparation (hot conc. HCl):
//     MnO2 + 4 HCl -> MnCl2 + Cl2 + 2 H2O
// (MNDX becomes SALT, ACID becomes CHLO; 1/50 above
// 350 K). Hot sulfuric acid releases oxygen:
//     2 MnO2 + 2 H2SO4 -> 2 MnSO4 + 2 H2O + O2
// (MNDX becomes SALT, HSO4 becomes O2; 1/50 above
// 400 K). Thermite-style reduction (accepts solid or
// molten LAVA(ALUM) aluminium, the FERO pattern):
//     3 MnO2 + 4 Al -> 2 Al2O3 + 3 Mn
// (MNDX becomes ASH as the alumina proxy, aluminium
// becomes MANG metal; 1/20 above 900 K). It oxidises
// sugar and scrubs hydrogen sulfide (compressed):
//     MnO2 + glucose -> Mn(II) + CO2
// (MNDX becomes ASH, GLUC becomes CO2; 1/100)
//     MnO2 + H2S -> MnS + S + H2O
// (both become SOOT as the dark sulfide/sulfur proxy;
// 1/50). No loop risk: ASH, O2, SALT, CHLO, MANG,
// CO2 and SOOT never become MNDX.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_MNDX()
{
	Identifier = "DEFAULT_PT_MNDX";
	Name = "MNDX";
	Colour = 0x3A3436_rgb;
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
	Hardness = 2;

	Weight = 50;

	HeatConduct = 1;
	Description = "Manganese dioxide. Peroxide-decomposition catalyst, battery cathode; hot acid releases chlorine, thermite gives manganese.";

	Properties = TYPE_PART | PROP_NEUTPASS;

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
	// Thermal decomposition above 808 K:
//	// 4 MnO2 -> 2 Mn2O3 + O2 (O2 untracked, PERM pattern).
	if (parts[i].temp > 808.15f && sim->rng.chance(1, 100))
	{
		//@ MNDX -> ASH (thermal decomposition, Mn2O3)
		sim->part_change_type(i,x,y,PT_ASH);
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
				// Catalysis: peroxide -> oxygen, MNDX unconsumed.
				if (rt==PT_HPOX && sim->rng.chance(1, 5))
				{
					//@ MNDX + HPOX -> MNDX + O2 (catalyst)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// MnO2 + 4 HCl -> MnCl2 + Cl2 + 2 H2O, hot.
				else if (rt==PT_ACID && parts[i].temp > 350.15f && sim->rng.chance(1, 50))
				{
					//@ MNDX + ACID -> SALT + CHLO
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CHLO);
					return 0;
				}
				// Hot sulfuric acid releases O2.
				else if (rt==PT_HSO4 && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ MNDX + HSO4 -> SALT + O2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// Thermite: 3 MnO2 + 4 Al -> 2 Al2O3 + 3 Mn.
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 900.15f && sim->rng.chance(1, 20))
				{
					//@ MNDX + ALUM -> ASH + MANG (thermite)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_MANG);
					return 0;
				}
				// Oxidises glucose (compressed).
				else if (rt==PT_GLUC && sim->rng.chance(1, 100))
				{
					//@ MNDX + GLUC -> ASH + CO2
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// MnO2 + H2S -> MnS + S + H2O.
				else if (rt==PT_H2S && sim->rng.chance(1, 50))
				{
					//@ MNDX + H2S -> 2xSOOT
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
			}
		}
	}
	return 0;
}
