#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// FESU — iron(II) sulfide powder (FeS).
//
// Real properties: density ~4.84 g/cm3, specific heat
// ~0.57 J/g/K approx., melting point 1194 C (1467 K)
// (CRC Handbook; NIST Chemistry WebBook). The school
// laboratory preparation of hydrogen sulfide — and the
// contrast with PYRT, which cold dilute acid barely
// touches. ITH so the roasting gate is reachable.
//     FeS + 2 HCl -> FeCl2 + H2S (SALT + H2S; 1/10)
//     FeS + H2SO4 -> FeSO4 + H2S (SALT + H2S; 1/20 —
//     the parcel is concentrated acid, compressed)
//     4 FeS + 7 O2 -> 2 Fe2O3 + 4 SO2 (compressed;
//     FERO + SO2; 1/20 above 600 K — roasting)
//     HNO3 oxidises it (SALT + SULF; 1/50), hot CHLO
//     chlorinates it (SALT + SULF; 1/50 above 400 K),
//     FLUO burns it (SALT + SO2; 1/20), HPOX weathers
//     it (RUST + ACID; 1/50). No loop risk: SALT, H2S,
//     FERO, SO2, SULF, RUST and ACID never become FESU
//     (SULF + IRON makes BMTL, the v0.3 proxy, not
//     FESU).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FESU()
{
	Identifier = "DEFAULT_PT_FESU";
	Name = "FESU";
	Colour = 0x8A6A42_rgb;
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

	Weight = 48;

	HeatConduct = 1;
	Description = "Iron(II) sulfide. The laboratory preparation of hydrogen sulfide with dilute acid; roasts to SO2.";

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
				// FESU + ACID -> SALT + H2S (lab H2S preparation)
				if (rt==PT_ACID && sim->rng.chance(1, 10))
				{
					//@ FESU + ACID -> SALT + H2S (lab H2S preparation)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// FESU + HSO4 -> SALT + H2S
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ FESU + HSO4 -> SALT + H2S
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// FESU + O2 -> FERO + SO2 (roasting)
				else if (rt==PT_O2 && parts[i].temp > 600.15f && sim->rng.chance(1, 20))
				{
					//@ FESU + O2 -> FERO + SO2 (roasting)
					sim->part_change_type(i,x,y,PT_FERO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// FESU + HNO3 -> SALT + SULF
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ FESU + HNO3 -> SALT + SULF
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
				// FESU + CHLO -> SALT + SULF (chlorination)
				else if (rt==PT_CHLO && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ FESU + CHLO -> SALT + SULF (chlorination)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
				// FESU + FLUO -> SALT + SO2
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ FESU + FLUO -> SALT + SO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// FESU + HPOX -> RUST + ACID (weathering)
				else if (rt==PT_HPOX && sim->rng.chance(1, 50))
				{
					//@ FESU + HPOX -> RUST + ACID (weathering)
					sim->part_change_type(i,x,y,PT_RUST);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
			}
		}
	}
	return 0;
}
