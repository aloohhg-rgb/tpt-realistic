#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// ETOH — ethanol liquid (C2H5OH).
//
// Real properties: ethanol density ~0.789 g/cm3, melting point
// -114.1 C (159 K), boiling point 78.4 C (351.5 K), specific
// heat ~2.44 J/g/K, thermal conductivity ~0.17 W/m/K, flash
// point 13 C, auto-ignition 363 C (636 K) (CRC Handbook / NIST).
// It burns cleanly:
//     C2H5OH + 3 O2 -> 2 CO2 + 3 H2O
// (the real 1:3 stoichiometry is compressed to 1:1 per particle:
// the ETOH particle becomes CO2 and the O2 particle becomes
// WTRV). The auto-ignition itself does NOT live here: the
// auto-ignition temperature (636 K) is far above the boiling
// point (351.5 K), and the engine converts a liquid ETOH
// particle to vapour (TransitionPhase runs before update())
// before it can ever reach 636 K, so an ignition branch in
// this file could never fire — the pre-v0.7 branch was dead
// code and was removed. Auto-ignition is modelled in the
// vapour phase, in ETOV.cpp, where the particle can actually
// be above 636 K; below that the generic Flammable path in
// FIRE.cpp still ignites ETOH from an adjacent flame.
// Ethanol is fully miscible with water, so a concentrated
// ethanol parcel mixed into water is modelled as diluting away
// to WATR (no ethanol/water mixture element exists). Ethanol is
// also a co-solvent: with SOAP it helps disperse OIL — soap
// emulsifies oil (upstream SOAP.cpp already equalises SOAP/OIL
// velocities) and ethanol carries the dispersed droplets along,
// which is modelled here by giving a neighbouring OIL particle
// the ethanol's velocity when SOAP is also adjacent.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ETOH()
{
	Identifier = "DEFAULT_PT_ETOH";
	Name = "ETOH";
	Colour = 0xE6F0EA_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 60;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	// Ethanol ~789 kg/m3, lighter than water.
	Weight = 25;

	HeatConduct = 10;
	Description = "Ethanol. Flammable; burns to CO2 and water, mixes with water, helps soap disperse oil.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// Boiling point 78.4 C (351.5 K); vapour is PT_ETOV, the
	// dedicated ethanol-vapour element (added v0.7 — the
	// pre-v0.7 generic PT_GAS target lost the vapour's identity
	// and with it any vapour-phase auto-ignition).
	HighTemperature = 351.5f;
	HighTemperatureTransition = PT_ETOV; //@ ETOH -> ETOV

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// No combustion branch here: the pre-v0.7 auto-ignition
	// branch above 636 K was dead code — a liquid ETOH particle
	// boils at 351.5 K (TransitionPhase converts it to ETOV
	// before update() runs), so it can never be at 636 K as a
	// liquid. Auto-ignition now lives in the vapour phase, in
	// ETOV.cpp; below 636 K the generic Flammable path in
	// FIRE.cpp still ignites ETOH from an adjacent flame.
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				// Miscible with water: a concentrated ethanol
				// parcel dilutes away into the surrounding water.
				// 1:1 per particle; the mixture itself is not
				// modelled (no ethanol/water element exists).
				if (TYP(r)==PT_WATR && sim->rng.chance(1, 200))
				{
					//@ ETOH + WATR -> 2xWATR (dilution)
					sim->part_change_type(i,x,y,PT_WATR);
					return 0;
				}
				// v0.24: solvent extraction of caffeine from
			// coffee/tea plant material; residue is sawdust.
			// Rolled before madder extraction below.
			else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 500))
			{
				//@ ETOH + PLNT -> CAFF + SAWD (caffeine solvent extraction)
				sim->part_change_type(i,x,y,PT_CAFF);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// v0.25: solvent extraction of lecithin from
			// soy seed; residue is sawdust (seed meal).
			else if (TYP(r)==PT_SEED && sim->rng.chance(1, 500))
			{
				//@ ETOH + SEED -> LECI + SAWD (lecithin solvent extraction)
				sim->part_change_type(i,x,y,PT_LECI);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// v0.27: solvent extraction of tocopherol
			// from seed oil; rolled after lecithin above.
			else if (TYP(r)==PT_SEED && sim->rng.chance(1, 500))
			{
				//@ ETOH + SEED -> TOCP + SAWD (tocopherol seed-oil extraction)
				sim->part_change_type(i,x,y,PT_TOCP);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// Dye extraction: ethanol draws madder dye out
			// of plant material (root proxy); the plant is
			// kept, the ethanol parcel becomes the dye.
			else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 200))
			{
				//@ ETOH + PLNT -> MADR + PLNT (madder extraction)
				sim->part_change_type(i,x,y,PT_MADR);
				return 0;
			}
			// v0.26: citrus-peel limonene extraction;
			// rolled after caffeine/madder above, so all
			// three PLNT branches stay reachable.
			else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 100))
			{
				//@ ETOH + PLNT -> LIMN + SAWD (citrus limonene extraction)
				sim->part_change_type(i,x,y,PT_LIMN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// v0.26: thyme thymol extraction; rolled
			// after the other PLNT branches above.
			else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 500))
			{
				//@ ETOH + PLNT -> THYM + SAWD (thyme thymol extraction)
				sim->part_change_type(i,x,y,PT_THYM);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// v0.27: fruit ascorbic-acid extraction;
			// rolled after the other PLNT branches above.
			else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 200))
			{
				//@ ETOH + PLNT -> ASCO + SAWD (fruit vitamin C extraction)
				sim->part_change_type(i,x,y,PT_ASCO);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// v0.26: rosin extraction from pine wood.
			else if (TYP(r)==PT_WOOD && sim->rng.chance(1, 50))
			{
				//@ ETOH + WOOD -> RESN + SAWD (rosin extraction from pine wood)
				sim->part_change_type(i,x,y,PT_RESN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// v0.27: ergosterol extraction from yeast;
			// residue is dead yeast.
			else if (TYP(r)==PT_YEST && sim->rng.chance(1, 200))
			{
				//@ ETOH + YEST -> ERGO + DYST (yeast ergosterol extraction)
				sim->part_change_type(i,x,y,PT_ERGO);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
			// v0.27: thiamine extraction from yeast
			// extract; rolled after ergosterol above.
			else if (TYP(r)==PT_YEST && sim->rng.chance(1, 200))
			{
				//@ ETOH + YEST -> THIA + DYST (yeast-extract thiamine extraction)
				sim->part_change_type(i,x,y,PT_THIA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
			// v0.28: yeast-extract histidine extraction;
			// third YEST branch, rolled after the two above.
			else if (TYP(r)==PT_YEST && sim->rng.chance(1, 50))
			{
				//@ ETOH + YEST -> HIST + DYST (yeast-extract histidine extraction)
				sim->part_change_type(i,x,y,PT_HIST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
			// v0.29: yeast-extract threonine extraction; fourth YEST branch
			else if (TYP(r)==PT_YEST && sim->rng.chance(1, 50))
			{
				//@ ETOH + YEST -> THRN + DYST (yeast-extract threonine extraction)
				sim->part_change_type(i,x,y,PT_THRN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
			// v0.30: yeast nucleic-acid adenine extraction; fifth YEST branch
			else if (TYP(r)==PT_YEST && sim->rng.chance(1, 20))
			{
				//@ ETOH + YEST -> ADEN + DYST (yeast nucleic-acid adenine extraction)
				sim->part_change_type(i,x,y,PT_ADEN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
			// v0.30: yeast nucleic-acid guanine extraction; sixth YEST branch
			else if (TYP(r)==PT_YEST && sim->rng.chance(1, 20))
			{
				//@ ETOH + YEST -> GUAN + DYST (yeast nucleic-acid guanine extraction)
				sim->part_change_type(i,x,y,PT_GUAN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
			// v0.28: seed-protein tryptophan extraction;
			// third SEED branch, rolled after lecithin/tocopherol.
			else if (TYP(r)==PT_SEED && sim->rng.chance(1, 200))
			{
				//@ ETOH + SEED -> TRYP + SAWD (seed-protein tryptophan extraction)
				sim->part_change_type(i,x,y,PT_TRYP);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// v0.29: seed-protein phenylalanine extraction; fourth SEED branch
			else if (TYP(r)==PT_SEED && sim->rng.chance(1, 200))
			{
				//@ ETOH + SEED -> PHEN + SAWD (seed-protein phenylalanine extraction)
				sim->part_change_type(i,x,y,PT_PHEN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SAWD);
				return 0;
			}
			// Soap emulsification, co-solvent role: when
				// SOAP is adjacent, a neighbouring OIL droplet
				// is dispersed and carried along with the
				// ethanol's velocity (no particle changes type;
				// this is a physical dispersion, not a chemical
				// reaction — the oil is not destroyed).
				else if (TYP(r)==PT_OIL && sim->rng.chance(1, 10))
				{
					for (auto sx = -1; sx <= 1; sx++)
					{
						for (auto sy = -1; sy <= 1; sy++)
						{
							if (sx || sy)
							{
								auto s = pmap[y+sy][x+sx];
								if (s && TYP(s)==PT_SOAP)
								{
									//@ ETOH + SOAP + OIL -> dispersed OIL (carried)
									parts[ID(r)].vx = parts[i].vx;
									parts[ID(r)].vy = parts[i].vy;
									return 0;
								}
							}
						}
					}
				}
			}
		}
	}
	// v0.36 cross reaction: Ethanol melts snow by freezing-point depression, diluting itself.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SNOW) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ ETOH + SNOW -> DSTW + DSTW
				sim->part_change_type(i,x,y,PT_DSTW);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DSTW);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Ethanol dissolves rosin (rosin flux tincture) to inert residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RESN) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ ETOH + RESN -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Ethanol dissolves nitroglycerin, desensitising it to inert residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_NITR) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ ETOH + NITR -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
