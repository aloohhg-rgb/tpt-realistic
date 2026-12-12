#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// IODN — iodine, I2 (solid halogen).
//
// Real properties: iodine density ~4.93 g/cm3, melting point
// 113.7 C (386.85 K), boiling point 184.3 C (457.4 K),
// specific heat ~0.214 J/g/K, thermal conductivity
// ~0.449 W/m/K (CRC Handbook; NIST Chemistry WebBook). Iodine
// is the solid halogen: dark grey-violet crystals that sublime
// readily to a violet vapour (the vapour is not tracked — no
// iodine-vapour element exists and PT_GAS is flammable, which
// iodine vapour is not; the BROM precedent). It completes the
// halogen series in the fork (CHLO gas, BROM liquid, IODN
// solid) and is the weakest oxidiser of the three, which the
// rates below reflect. With hydrogen, heated, it gives
// hydrogen iodide (an equilibrium reaction needing heat):
//     H2 + I2 -> 2 HI
// (both particles become ACID as an HI proxy, the BROM + H2
// convention; 1/50, gated above 380 K — just below the
// 386.85 K melt, so solid IODN can actually reach the gate;
// a gate at the real reaction temperature would be dead code
// for the solid, the v0.7 lesson). With sodium it makes
// sodium iodide:
//     2 Na + I2 -> 2 NaI
// (both become SALT; 1/20 — slower than BROM + SODM 1/10, as
// iodine is the weaker oxidiser). With iron it makes
// iron(II) iodide (iodine is too weak an oxidiser to reach
// Fe(III), unlike bromine):
//     Fe + I2 -> FeI2
// (both become SALT; 1/100, slower than BROM + IRON 1/50).
// With aluminium it makes aluminium iodide — famously
// catalysed by a drop of water in the school demonstration:
//     2 Al + 3 I2 -> 2 AlI3
// (both become SALT; 1/50). No loop risk: ACID and SALT never
// turn back into IODN, and IODN never regenerates H2, SODM,
// IRON or ALUM.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_IODN()
{
	Identifier = "DEFAULT_PT_IODN";
	Name = "IODN";
	Colour = 0x3A2A4A_rgb;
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
	Hardness = 1;

	// Iodine ~4930 kg/m3.
	Weight = 69;

	HeatConduct = 1;
	Description = "Iodine. Dark violet solid halogen; weakest oxidiser of the halogens, makes iodide salts with metals and HI with hot hydrogen.";

	Properties = TYPE_SOLID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 386.85f;
	HighTemperatureTransition = PT_LAVA; //@ IODN -> LAVA(IODN)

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
				// H2 + I2 -> 2 HI, heated. Both particles
				// become ACID (HI proxy). Gate 380 K, just
				// below the 386.85 K melt so the solid can
				// reach it (dead-gate rule).
				if (rt==PT_H2 && parts[i].temp > 380.15f && sim->rng.chance(1, 50))
				{
					//@ IODN + H2 -> 2xACID (HI)
					sim->part_change_type(i,x,y,PT_ACID);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// 2 Na + I2 -> 2 NaI. Both become SALT.
				else if (rt==PT_SODM && sim->rng.chance(1, 20))
				{
					//@ IODN + SODM -> 2xSALT (NaI)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Fe + I2 -> FeI2. Both become SALT.
				else if (rt==PT_IRON && sim->rng.chance(1, 100))
				{
					//@ IODN + IRON -> 2xSALT (FeI2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 Al + 3 I2 -> 2 AlI3. Both become SALT;
				// 1:1 per particle, stoichiometry compressed.
				else if (rt==PT_ALUM && sim->rng.chance(1, 50))
				{
					//@ IODN + ALUM -> 2xSALT (AlI3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.21: 2 Ag + I2 -> 2 AgI (iodine tarnish to
				// AGIO; 1/200, weakest halogen, slowest).
				else if ((rt==PT_SILV || (rt==PT_LAVA && parts[ID(r)].ctype==PT_SILV)) && sim->rng.chance(1, 200))
				{
					//@ IODN + SILV -> AGIO + AGIO (silver iodide)
					sim->part_change_type(i,x,y,PT_AGIO);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AGIO);
					return 0;
				}
			}
		}
	}
	// v0.35 cross reaction: Iodine + mercury gives scarlet HgI2 (VERM colour proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MERC) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ IODN + MERC -> VERM + VERM
				sim->part_change_type(i,x,y,PT_VERM);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_VERM);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Iodine reacts with rubidium to rubidium iodide (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RBDM) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ IODN + RBDM -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Iodine leaches gold (iodine-iodide gold leaching) to salt and residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GOLD) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ IODN + GOLD -> SALT + DYST
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
