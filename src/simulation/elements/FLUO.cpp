#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// FLUO — fluorine gas (F2).
//
// Real properties: density ~1.70 kg/m3 at 25 C (heavier
// than air), boiling point -188 C (85 K), specific heat
// ~0.82 J/g/K (CRC Handbook; NIST Chemistry WebBook).
// The most electronegative and reactive element: it
// oxidises even water and glass. ITH (the CHLO/PROP gas
// pattern) so every branch is reachable. With water:
//     2 F2 + 2 H2O -> 4 HF + O2
// (FLUO becomes ACID as an HF proxy, WATR becomes O2;
// 1/5, fast). With hydrogen it explodes even in the
// dark (unlike the photochemical H2 + Cl2):
//     F2 + H2 -> 2 HF
// (both become ACID, left hot at 800 K; 1/10). It burns
// methane to carbon fluorides / HF (compressed):
//     CH4 + 4 F2 -> CF4 + 4 HF
// (FLUO becomes ACID, CH4 becomes SOOT as a carbon-
// residue proxy; 1/20). It etches silicon and glass to
// volatile SiF4 (the reason fluorine is kept from
// glassware):
//     Si + 2 F2 -> SiF4 / SiO2 + 2 F2 -> SiF4 + O2
// (FLUO and SLCN both become generic GAS; with GLAS,
// FLUO becomes O2 and GLAS becomes GAS; 1/20, 1/100).
// Copper fluorinates to a CuF2 layer:
//     Cu + F2 -> CuF2
// (both become SALT; 1/50 — a passivating film, hence
// slower than the water reaction). No loop risk: ACID,
// O2, SOOT, GAS and SALT never become FLUO.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_FLUO()
{
	Identifier = "DEFAULT_PT_FLUO";
	Name = "FLUO";
	Colour = 0xD8E06A_rgb;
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
	Description = "Fluorine gas. The most reactive element; burns water to HF and oxygen, etches silicon and glass, fluorinates metals.";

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
				// 2 F2 + 2 H2O -> 4 HF + O2.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 5))
				{
					//@ FLUO + WATR -> ACID + O2 (HF)
					sim->part_change_type(i,x,y,PT_ACID);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// F2 + H2 -> 2 HF, explosive even in the dark.
				else if (rt==PT_H2 && sim->rng.chance(1, 10))
				{
					//@ FLUO + H2 -> 2xACID (HF)
					sim->part_change_type(i,x,y,PT_ACID);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					parts[i].temp = 800.0f;
					parts[ID(r)].temp = 800.0f;
					return 0;
				}
				// CH4 + 4 F2 -> CF4 + 4 HF (compressed).
				else if (rt==PT_CH4 && sim->rng.chance(1, 20))
				{
					//@ FLUO + CH4 -> ACID + SOOT
					sim->part_change_type(i,x,y,PT_ACID);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Si + 2 F2 -> SiF4 (volatile, generic GAS).
				else if (rt==PT_SLCN && sim->rng.chance(1, 20))
				{
					//@ FLUO + SLCN -> 2xGAS (SiF4)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
					return 0;
				}
				// SiO2 + 2 F2 -> SiF4 + O2 (glass etching).
				else if (rt==PT_GLAS && sim->rng.chance(1, 100))
				{
					//@ FLUO + GLAS -> O2 + GAS (SiF4)
					sim->part_change_type(i,x,y,PT_O2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
					return 0;
				}
				// Cu + F2 -> CuF2 passivating layer.
				else if (rt==PT_COPR && sim->rng.chance(1, 50))
				{
					//@ FLUO + COPR -> 2xSALT (CuF2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}

	// v0.34 cross reaction: Fluorine attacks silica: SiO2 + 2F2 -> SiF4 (GAS proxy) + O2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAND) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ FLUO + SAND -> GAS + O2
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Fluorine + xenon (noble-gas proxy) gives XeF2 (GAS proxy), the classic noble-gas compound.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_NBLE) continue;
			if (parts[i].temp > 400.0f && sim->rng.chance(1, 100))
			{
				//@ FLUO + NBLE -> GAS + GAS
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Fluorine reacts with rubidium to rubidium fluoride (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RBDM) continue;
			if (sim->rng.chance(1, 20))
			{
				//@ FLUO + RBDM -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Fluorine attacks tungsten to volatile tungsten hexafluoride (gas proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_TUNG) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ FLUO + TUNG -> SALT + GAS
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
				return 0;
			}
		}
	}
	return 0;
}
