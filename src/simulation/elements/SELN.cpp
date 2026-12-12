#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SELN — selenium solid (Se).
//
// Real properties: density ~4.81 g/cm3 (grey Se),
// melting point 221 C (494 K), specific heat
// ~0.321 J/g/K, thermal conductivity ~0.52 W/m/K
// approx. for amorphous Se (grey Se higher) (CRC
// Handbook; NIST Chemistry WebBook). Photoconductor
// (photocopier drums, light meters) and glass
// decolouriser; toxic in excess. Its low melting point
// means every hot gate sits below 494 K. Heated in
// oxygen it oxidises to white SeO2:
//     Se + O2 -> SeO2
// (both become ASH as an oxide proxy; 1/100 above
// 450 K, below the melt). Nitric acid dissolves it to
// selenous acid, releasing NO2:
//     Se + 4 HNO3 -> H2SeO3 + 4 NO2 + H2O (compressed)
// (SELN becomes SALT as a selenite proxy, HNO3 becomes
// NO2; 1/100). Chlorine chlorinates it:
//     Se + 2 Cl2 -> SeCl4
// (both become SALT; 1/50). Hot hydrogen gives the
// very toxic hydride (H2S is the hydride-gas proxy):
//     Se + H2 -> H2Se
// (both become H2S as an H2Se proxy; 1/100 above
// 400 K, below the melt). Hot copper forms copper
// selenide (semiconductor chemistry):
//     2 Cu + Se -> Cu2Se (compressed)
// (both become SOOT as a dark selenide proxy; 1/100
// above 400 K). In strong alkali it disproportionates
// to selenide + selenite:
//     3 Se + 6 NaOH -> 2 Na2Se + Na2SeO3 + 3 H2O
// (SELN becomes SALT, BASE becomes WATR; 1/200, slow).
// No loop risk: ASH, SALT, NO2, H2S, SOOT and WATR
// never become SELN.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SELN()
{
	Identifier = "DEFAULT_PT_SELN";
	Name = "SELN";
	Colour = 0x76726E_rgb;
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
	Hardness = 0;

	Weight = 48;

	HeatConduct = 1;
	Description = "Selenium. Photoconductor metalloid, low melting point; oxidises hot, chlorinated, forms copper selenide and toxic H2Se proxy.";

	Properties = TYPE_SOLID | PROP_DEADLY | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 494.15f;
	HighTemperatureTransition = PT_LAVA; //@ SELN -> LAVA(SELN)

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
				// Se + O2 -> SeO2, heated. Gate < melt 494 K.
				if (rt==PT_O2 && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ SELN + O2 -> 2xASH (SeO2)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// Se + H2 -> H2Se, heated. Gate < melt.
				else if (rt==PT_H2 && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ SELN + H2 -> 2xH2S (H2Se proxy)
					sim->part_change_type(i,x,y,PT_H2S);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// 2 Cu + Se -> Cu2Se, heated. Gate < melt.
				else if (rt==PT_COPR && parts[i].temp > 400.15f && sim->rng.chance(1, 100))
				{
					//@ SELN + COPR -> 2xSOOT (Cu2Se)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Se + 2 Cl2 -> SeCl4.
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ SELN + CHLO -> 2xSALT (SeCl4)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Nitric acid dissolves Se to selenous acid + NO2.
				else if (rt==PT_HNO3 && sim->rng.chance(1, 100))
				{
					//@ SELN + HNO3 -> SALT + NO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
					return 0;
				}
				// Disproportionation in strong alkali, slow.
				else if (rt==PT_BASE && sim->rng.chance(1, 200))
				{
					//@ SELN + BASE -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}

	return 0;
}
