#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// THIO — sodium thiosulfate powder (Na2S2O3).
//
// Real properties: density ~1.67 g/cm3 (pentahydrate),
// the hydrate melts in its own water at ~48 C and the
// anhydrous salt decomposes from ~300 C (573 K),
// specific heat ~1.0 J/g/K approx. (CRC Handbook; NIST
// Chemistry WebBook). Photographic fixer ("hypo"),
// dechlorinator, iodine titration reagent and cyanide
// antidote. ITH with a decomposition branch above
// 573 K, so every gate is reachable. Iodine titration:
//     2 S2O3^2- + I2 -> S4O6^2- + 2 I-
// (both become SALT; 1/10, fast — the brown colour
// vanishes). Acid decomposes it (the classic rate
// experiment, sulfur cloud):
//     S2O3^2- + 2 H+ -> S + SO2 + H2O
// (THIO becomes SULF, ACID becomes SO2; 1/20).
// Dechlorination of water:
//     S2O3^2- + 4 Cl2 + 5 H2O -> 2 SO4^2- + 8 Cl- + 10 H+
// (compressed: THIO becomes SALT, CHLO becomes HSO4;
// 1/20). Fixer dissolves silver halide/metal residue:
//     Ag+ + 2 S2O3^2- -> [Ag(S2O3)2]^3-
// (both become SALT as the soluble complex proxy;
// 1/50). Peroxide and permanganate oxidise it to
// sulfate (compressed):
//     S2O3^2- + H2O2 -> sulfate + H2O
// (THIO becomes SALT, HPOX becomes WATR; 1/50)
//     KMnO4 + S2O3^2- -> MnO2 + sulfate
// (THIO becomes SALT, PERM becomes ASH; 1/50).
// No loop risk: SALT, SULF, SO2, HSO4, WATR and ASH
// never become THIO.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_THIO()
{
	Identifier = "DEFAULT_PT_THIO";
	Name = "THIO";
	Colour = 0xF0ECE0_rgb;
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

	Weight = 17;

	HeatConduct = 1;
	Description = "Sodium thiosulfate. Photographic fixer and dechlorinator; decolourises iodine, acid makes a sulfur cloud and SO2.";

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
	// Thermal decomposition above 573 K (anhydrous salt;
	// sulfate/sulfide products compressed to SALT).
	if (parts[i].temp > 573.15f && sim->rng.chance(1, 100))
	{
		//@ THIO -> SALT (thermal decomposition)
		sim->part_change_type(i,x,y,PT_SALT);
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
				// Iodine titration: colour vanishes.
				if (rt==PT_IODN && sim->rng.chance(1, 10))
				{
					//@ THIO + IODN -> 2xSALT (tetrathionate + iodide)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Acid decomposition: sulfur cloud + SO2.
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ THIO + ACID -> SULF + SO2
					sim->part_change_type(i,x,y,PT_SULF);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// Dechlorination to sulfate + chloride.
				else if (rt==PT_CHLO && sim->rng.chance(1, 20))
				{
					//@ THIO + CHLO -> SALT + HSO4
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_HSO4);
					return 0;
				}
				// Fixer: soluble silver-thiosulfate complex.
				else if (rt==PT_SILV && sim->rng.chance(1, 50))
				{
					//@ THIO + SILV -> 2xSALT (fixer complex)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Peroxide oxidises thiosulfate to sulfate.
				else if (rt==PT_HPOX && sim->rng.chance(1, 50))
				{
					//@ THIO + HPOX -> SALT + WATR
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Permanganate oxidises thiosulfate.
				else if (rt==PT_PERM && sim->rng.chance(1, 50))
				{
					//@ THIO + PERM -> SALT + ASH
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	// v0.35 cross reaction: Thiosulfate leaches gold as a soluble complex (BRIN proxy), slow without oxidant.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GOLD) continue;
			if (sim->rng.chance(1, 500))
			{
				//@ THIO + GOLD -> BRIN + BRIN
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Sodium thiosulfate dechlorinates bleach to salt (aquarium dechlorinator).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BLEA) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ THIO + BLEA -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	return 0;
}
