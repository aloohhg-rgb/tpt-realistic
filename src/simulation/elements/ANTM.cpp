#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ANTM — antimony metal (Sb).
//
// Real properties: antimony density ~6.70 g/cm3, melting
// point 630.6 C (903.78 K), boiling point 1587 C (1860 K),
// specific heat ~0.207 J/g/K, thermal conductivity
// ~24.4 W/m/K (CRC Handbook; NIST Chemistry WebBook).
// Antimony is a brittle metalloid known since antiquity
// (kohl eyeliner was stibnite, Sb2S3); today it hardens lead
// alloys and its oxide is a flame-retardant synergist. It
// sits below hydrogen in the reactivity series, so — like
// COPR and BISM — it deliberately has NO dilute-acid and NO
// water reaction. Heated in air it oxidises to antimony(III)
// oxide:
//     4 Sb + 3 O2 -> 2 Sb2O3
// (both particles become ASH as a pale Sb2O3 proxy; 1/100
// above 800 K, below the 903.78 K melt so the gate is
// reachable for solid ANTM). With chlorine it makes
// antimony(III) chloride (butter of antimony):
//     2 Sb + 3 Cl2 -> 2 SbCl3
// (both become SALT; 1/50, the BISM + CHLO rate). With
// bromine, antimony(III) bromide:
//     2 Sb + 3 Br2 -> 2 SbBr3
// (both become SALT; 1/50). Heated with sulfur it recombines
// to its ore, stibnite:
//     2 Sb + 3 S -> Sb2S3
// (both become SOOT as a dark Sb2S3 proxy, the BISM + SULF
// precedent; 1/100 above 700 K, below the melt). No loop
// risk: ASH, SALT and SOOT never turn back into ANTM.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ANTM()
{
	Identifier = "DEFAULT_PT_ANTM";
	Name = "ANTM";
	Colour = 0xB8C4D0_rgb;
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

	// Antimony ~6700 kg/m3.
	Weight = 94;

	HeatConduct = 24;
	Description = "Antimony. Brittle metalloid; inert to water and dilute acid, oxidises when heated, makes halide salts with chlorine and bromine.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 903.78f;
	HighTemperatureTransition = PT_LAVA; //@ ANTM -> LAVA(ANTM)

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
				// Hot oxidation: 4 Sb + 3 O2 -> 2 Sb2O3.
				// Gate 800 K < 903.78 K melt (reachable).
				// Alloying (v0.16): antimony + molten tin ->
				// pewter above 550 K (ANTM solid to 903.78 K;
				// TIN neighbour is LAVA(TIN) at this heat).
				// Product freezes below its 503 K melt.
				if (rt==PT_LAVA && parts[ID(r)].ctype==PT_TIN && parts[i].temp > 550.15f && sim->rng.chance(1, 20))
				{
					//@ ANTM + LAVA(TIN) -> 2xPEWT (pewter alloying)
					sim->part_change_type(i,x,y,PT_PEWT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_PEWT);
					return 0;
				}
				else if (rt==PT_O2 && parts[i].temp > 800.15f && sim->rng.chance(1, 100))
				{
					//@ ANTM + O2 -> 2xASH (Sb2O3)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// 2 Sb + 3 Cl2 -> 2 SbCl3. Both become SALT.
				else if (rt==PT_CHLO && sim->rng.chance(1, 50))
				{
					//@ ANTM + CHLO -> 2xSALT (SbCl3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 Sb + 3 Br2 -> 2 SbBr3. Both become SALT.
				else if (rt==PT_BROM && sim->rng.chance(1, 50))
				{
					//@ ANTM + BROM -> 2xSALT (SbBr3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 Sb + 3 S -> Sb2S3 (stibnite), heated.
				// Gate 700 K < melt (reachable).
				else if (rt==PT_SULF && parts[i].temp > 700.15f && sim->rng.chance(1, 100))
				{
					//@ ANTM + SULF -> 2xSOOT (Sb2S3)
					sim->part_change_type(i,x,y,PT_SOOT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
			}
		}
	}
	return 0;
}
