#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// INDI — indium metal (In).
//
// Real properties: density ~7.31 g/cm3, melting point
// 156.6 C (430 K) — a soft metal that melts below
// solder temperatures, specific heat ~0.233 J/g/K,
// thermal conductivity ~82 W/m/K (CRC Handbook; NIST
// Chemistry WebBook). ITO transparent conductors and
// low-melting alloys. The low melt means every hot
// gate sits below 430 K (the SELN pattern); above it
// the engine gives LAVA(INDI). Hot oxidation:
//     4 In + 3 O2 -> 2 In2O3
// (both become ASH as the oxide proxy; 1/100 above
// 380 K, below the melt). Acids dissolve it:
//     2 In + 6 HCl -> 2 InCl3 + 3 H2
// (INDI becomes SALT, ACID becomes H2; 1/50)
//     In + 4 HNO3 -> In(NO3)3 + NO + 2 H2O
// (compressed to NO2: INDI becomes SALT, HNO3 becomes
// NO2; 1/50). Halogens and sulfur attack it:
//     2 In + 3 Cl2 -> 2 InCl3
// (both become SALT; 1/50)
//     2 In + 3 F2 -> 2 InF3
// (both become SALT; 1/20)
//     2 In + 3 S -> In2S3
// (both become SOOT as the dark sulfide proxy; 1/100
// above 380 K, below the melt). Hot strong alkali
// attacks it slowly (amphoteric, compressed):
//     2 In + 2 NaOH + 6 H2O -> 2 Na[In(OH)4] + 3 H2
// (INDI becomes SALT, BASE becomes H2; 1/200 above
// 350 K). No loop risk: ASH, SALT, H2, NO2 and SOOT
// never become INDI.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_INDI()
{
	Identifier = "DEFAULT_PT_INDI";
	Name = "INDI";
	Colour = 0xC8CCD4_rgb;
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
	Hardness = 0;

	Weight = 73;

	HeatConduct = 1;
	Description = "Indium. Soft low-melting metal (157 C) for ITO coatings; oxidises hot, dissolves in acids, attacked by halogens.";

	Properties = TYPE_SOLID | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 429.75f;
	HighTemperatureTransition = PT_LAVA; //@ INDI -> LAVA(INDI);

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
				// 4 In + 3 O2 -> 2 In2O3. Gate < melt 430 K.
				if (rt==PT_O2 && parts[i].temp > 380.15f && sim->rng.chance(1, 100))
				{
					//@ INDI + O2 -> 2xASH (In2O3)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// 2 In + 6 HCl -> 2 InCl3 + 3 H2.
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ INDI + ACID -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Nitric acid dissolves indium, NO2 released.
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ INDI + HNO3 -> SALT + NO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// 2 In + 3 Cl2 -> 2 InCl3.
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ INDI + CHLO -> 2xSALT (InCl3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 In + 3 F2 -> 2 InF3.
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ INDI + FLUO -> 2xSALT (InF3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 In + 3 S -> In2S3. Gate < melt.
				else if (rt==PT_SULF && parts[i].temp > 380.15f && sim->rng.chance(1, 100))
				{
					//@ INDI + SULF -> 2xSOOT (In2S3)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Hot alkali, slow (amphoteric). Gate < melt.
				else if (rt==PT_BASE && parts[i].temp > 350.15f && sim->rng.chance(1, 200))
				{
					//@ INDI + BASE -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
			}
		}
	}
	return 0;
}
