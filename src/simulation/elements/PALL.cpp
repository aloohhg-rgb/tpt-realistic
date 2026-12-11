#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PALL — palladium metal (Pd).
//
// Real properties: density ~12.02 g/cm3, melting point
// 1555 C (1828 K), specific heat ~0.244 J/g/K, thermal
// conductivity ~72 W/m/K (CRC Handbook; NIST Chemistry
// WebBook). Catalytic converters, hydrogen purification
// (it absorbs ~900x its volume of hydrogen), electronics.
// Every hot gate sits far below the 1828 K melt; above
// it the engine gives LAVA(PALL). Two catalytic branches
// leave the palladium unconsumed (the MNDX/YEST pattern,
// bounded by contact):
//     2 H2O2 --Pd--> 2 H2O + O2
// (HPOX becomes O2, PALL unchanged; 1/20)
//     2 CO + O2 --Pd--> 2 CO2   (catalytic converter;
//     the oxygen is the implicit ambient air, compressed
//     out — see the O2 model notes in RealisticChemistry.h)
// (CMON becomes CO2 above 400 K, PALL unchanged; 1/100).
// Unlike platinum it dissolves in nitric acid, slowly:
//     3 Pd + 8 HNO3 -> 3 Pd(NO3)2 + 2 NO + 4 H2O
// (compressed to NO2: PALL becomes SALT, HNO3 becomes
// NO2; 1/100). Halogens and sulfur poison/attack it:
//     Pd + Cl2 -> PdCl2   (both SALT; 1/100 above 500 K)
//     Pd + F2 -> PdF2     (both SALT; 1/50)
//     Pd + S -> PdS       (both SOOT; 1/100 above 600 K;
//     sulfur is the classic catalyst poison).
// Ozone oxidises the surface to PdO (PALL becomes ASH,
// OZON becomes O2; 1/100). Deliberate non-reactions:
// dilute ACID and WATR — palladium is noble in both,
// which is why it survives exhaust condensate. No loop
// risk: O2, CO2, SALT, NO2, SOOT and ASH never become
// PALL.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PALL()
{
	Identifier = "DEFAULT_PT_PALL";
	Name = "PALL";
	Colour = 0xD8D8DC_rgb;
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

	Weight = 100;

	HeatConduct = 1;
	Description = "Palladium. Catalyst metal: decomposes peroxide, oxidises carbon monoxide; dissolves slowly in nitric acid, poisoned by sulfur.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1828.15f;
	HighTemperatureTransition = PT_LAVA; //@ PALL -> LAVA(PALL);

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
				// Catalysis: 2 H2O2 --Pd--> 2 H2O + O2, Pd kept.
				if (rt==PT_HPOX && sim->rng.chance(1, 20))
				{
					//@ PALL + HPOX -> PALL + O2 (catalyst)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// Catalytic converter: 2 CO + O2 --Pd--> 2 CO2.
				// Gate < melt 1828 K; Pd kept.
				else if (rt==PT_CMON && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ PALL + CMON -> PALL + CO2 (catalyst)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// Dissolves slowly in nitric acid, NO2 released.
				else if (rt==PT_HNO3 && sim->rng.chance(1, 100))
				{
					//@ PALL + HNO3 -> SALT + NO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// Pd + Cl2 -> PdCl2, hot. Gate < melt.
				else if (rt==PT_CHLO && parts[i].temp > 500.15f && sim->rng.chance(1, 100))
				{
					//@ PALL + CHLO -> 2xSALT (PdCl2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Pd + F2 -> PdF2.
				else if (rt==PT_FLUO && sim->rng.chance(1, 50))
				{
					//@ PALL + FLUO -> 2xSALT (PdF2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Pd + S -> PdS, hot (catalyst poison). Gate < melt.
				else if (rt==PT_SULF && parts[i].temp > 600.15f && sim->rng.chance(1, 100))
				{
					//@ PALL + SULF -> 2xSOOT (PdS)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Ozone oxidises the surface to PdO.
				else if (rt==PT_OZON && sim->rng.chance(1, 100))
				{
					//@ PALL + OZON -> ASH + O2 (PdO)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
			}
		}
	}
	return 0;
}
