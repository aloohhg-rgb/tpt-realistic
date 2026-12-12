#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// OZON — ozone gas (O3).
//
// Real properties: density ~2.14 kg/m3 at 0 C (heavier
// than air), boiling point -112 C (161 K), specific
// heat ~0.82 J/g/K approx. (CRC Handbook; NIST
// Chemistry WebBook). Pale-blue strong oxidiser: water
// disinfection, bleaching, and the stratospheric UV
// shield. ITH so the decomposition gate is reachable:
//     2 O3 -> 3 O2
// (OZON becomes O2; 1/50 above 400 K — ozone is
// thermodynamically unstable at any temperature, heat
// just speeds it up). It oxidises hydrogen sulfide
// (odour control in water treatment):
//     H2S + O3 -> SO2 + H2O
// (OZON becomes WATR, H2S becomes SO2; 1/20). Copper
// tarnishes/oxidises in ozone:
//     Cu + O3 -> CuO + O2 (compressed)
// (OZON becomes O2, COPR becomes CUOX; 1/100). Sulfur
// burns to sulfur dioxide:
//     S + O3 -> SO2 + 1/2 O2 (compressed)
// (OZON becomes O2, SULF becomes SO2; 1/50). Iodine is
// oxidised to iodic acid (ozone test with KI/starch
// chemistry, compressed):
//     I2 + O3 + H2O -> 2 HIO3 (compressed)
// (both become ACID as an iodate-acid proxy; 1/100).
// Hot methane burns in ozone (ozone ignites fuels more
// readily than O2):
//     CH4 + O3 -> CO2 + H2O (compressed)
// (OZON becomes WTRV, CH4 becomes CO2; 1/20 above
// 500 K). It bleaches/oxidises sugar slowly:
//     C6H12O6 + O3 -> CO2 + H2O (compressed)
// (OZON becomes WATR, GLUC becomes CO2; 1/200). No loop
// risk: O2, WATR, SO2, CUOX, ACID, WTRV and CO2 never
// become OZON.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_OZON()
{
	Identifier = "DEFAULT_PT_OZON";
	Name = "OZON";
	Colour = 0xA8CCE8_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.1f;
	Diffusion = 2.0f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 2;

	HeatConduct = 1;
	Description = "Ozone gas. Strong oxidiser and bleach; decomposes to oxygen when hot, oxidises copper, sulfur, iodine and fuels.";

	Properties = TYPE_GAS | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH keeps the hot gates in update() reachable.
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition 2 O3 -> 3 O2 above 400 K.
	if (parts[i].temp > 400.15f && sim->rng.chance(1, 50))
	{
		//@ OZON -> O2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_O2);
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
				// H2S + O3 -> SO2 + H2O (odour control).
				if (rt==PT_H2S && sim->rng.chance(1, 20))
				{
					//@ OZON + H2S -> WATR + SO2
					sim->part_change_type(i,x,y,PT_WATR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// Hot methane burns in ozone.
				else if (rt==PT_CH4 && parts[i].temp > 500.15f && sim->rng.chance(1, 20))
				{
					//@ OZON + CH4 -> WTRV + CO2
					sim->part_change_type(i,x,y,PT_WTRV);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// S + O3 -> SO2 + O2 (compressed).
				else if (rt==PT_SULF && sim->rng.chance(1, 50))
				{
					//@ OZON + SULF -> O2 + SO2
					sim->part_change_type(i,x,y,PT_O2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// Cu + O3 -> CuO + O2 (compressed).
				else if (rt==PT_COPR && sim->rng.chance(1, 100))
				{
					//@ OZON + COPR -> O2 + CUOX
					sim->part_change_type(i,x,y,PT_O2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CUOX);
					return 0;
				}
				// I2 oxidised to iodic acid (compressed).
				else if (rt==PT_IODN && sim->rng.chance(1, 100))
				{
					//@ OZON + IODN -> 2xACID (HIO3)
					sim->part_change_type(i,x,y,PT_ACID);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// Slow bleaching oxidation of sugar.
				else if (rt==PT_GLUC && sim->rng.chance(1, 200))
				{
					//@ OZON + GLUC -> WATR + CO2
					sim->part_change_type(i,x,y,PT_WATR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}

	// v0.34 cross reaction: Ozone damages plant tissue, decomposing to O2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLNT) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ OZON + PLNT -> DYST + O2
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Ozone damages vine leaves (ozone leaf injury), itself decaying to oxygen.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_VINE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ OZON + VINE -> O2 + DYST
				sim->part_change_type(i,x,y,PT_O2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Ozone cracks diesel hydrocarbons to lighter gas and carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DESL) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ OZON + DESL -> GAS + CO2
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Ozone ozonolyses oil hydrocarbons to lighter gas and carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_OIL) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ OZON + OIL -> GAS + CO2
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Ozone ozonolyses goo hydrocarbons to lighter gas and carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GOO) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ OZON + GOO -> GAS + CO2
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Ozone oxidises smoke organics to oxygen and carbon dioxide (deodorising).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SMKE) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ OZON + SMKE -> O2 + CO2
				sim->part_change_type(i,x,y,PT_O2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	return 0;
}
