#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// BROM — bromine, Br2 (liquid halogen).
//
// Real properties: bromine density ~3.12 g/cm3 as a liquid at
// 25 C, melting point -7.2 C (265.8 K), boiling point 58.8 C
// (332.0 K), specific heat ~0.474 J/g/K (liquid), thermal
// conductivity ~0.12 W/m/K (CRC Handbook; NIST Chemistry
// WebBook). Bromine is the only halogen that is liquid at room
// temperature, a dense red-brown liquid with a choking vapour —
// one of the most volatile liquids in the game, but the vapour
// itself is deliberately NOT tracked: no bromine-vapour element
// exists, and the generic PT_GAS would be wrong (it is
// flammable; bromine vapour is not — it is a toxic oxidiser),
// so HighTemperature is ITH and the boiling point is documented
// here rather than modelled (the same class of honest limitation
// as the KNO2 residue in KNO3.cpp). Bromine is a strong
// oxidiser. With hydrogen it gives hydrogen bromide:
//     H2 + Br2 -> 2 HBr
// (both particles become ACID — HBr is a strong acid like the
// ACID element's HCl, and no HBr-gas element exists; 1/20 — the
// real reaction is fast, light-catalysed in the gas phase).
// With sodium it makes sodium bromide:
//     2 Na + Br2 -> 2 NaBr
// (both particles become SALT; 1/10). With iron it makes
// iron(III) bromide:
//     2 Fe + 3 Br2 -> 2 FeBr3
// (both particles become SALT as an FeBr3 proxy; 1/50 — slower
// than sodium, as in reality). Like the other halogens it
// quenches flames by radical scavenging (the reason bromine
// compounds are flame retardants): an adjacent FIRE particle
// becomes SMKE while the BROM particle is unchanged — the
// quenching is catalytic, so one bromine particle can put out
// several flames (1/10; cf. BORX, which is consumed as it
// quenches). Bromine is NOT flammable itself. No loop risk:
// ACID, SALT and SMKE never turn back into BROM, and BROM never
// regenerates H2, SODM or IRON.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BROM()
{
	Identifier = "DEFAULT_PT_BROM";
	Name = "BROM";
	Colour = 0x7A1508_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.3f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 18;

	// Bromine liquid ~3120 kg/m3.
	Weight = 44;

	HeatConduct = 1;
	Description = "Bromine. Dense red-brown liquid halogen; toxic and volatile, a strong oxidiser that makes HBr with hydrogen, bromide salts with metals, and quenches flames.";

	Properties = TYPE_LIQUID | PROP_NEUTPASS;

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
				// H2 + Br2 -> 2 HBr. Both particles become
				// ACID (HBr is a strong acid, the ACID
				// element's HCl analogue); no HBr-gas element
				// exists, so the gas phase is compressed to
				// the liquid-acid proxy, as documented above.
				if (rt==PT_H2 && sim->rng.chance(1, 20))
				{
					//@ BROM + H2 -> 2xACID (HBr)
					sim->part_change_type(i,x,y,PT_ACID);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				// 2 Na + Br2 -> 2 NaBr. Both particles become
				// SALT (NaBr proxy).
				else if (rt==PT_SODM && sim->rng.chance(1, 10))
				{
					//@ BROM + SODM -> 2xSALT (NaBr)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// 2 Fe + 3 Br2 -> 2 FeBr3. Both particles
				// become SALT (FeBr3 proxy); 1:1 per particle,
				// the real 2:3 stoichiometry is compressed.
				else if (rt==PT_IRON && sim->rng.chance(1, 50))
				{
					//@ BROM + IRON -> 2xSALT (FeBr3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// v0.21: 2 Ag + Br2 -> 2 AgBr (film-emulsion
				// salt AGBR; 1/100, molten SILV accepted).
				else if ((rt==PT_SILV || (rt==PT_LAVA && parts[ID(r)].ctype==PT_SILV)) && sim->rng.chance(1, 100))
				{
					//@ BROM + SILV -> AGBR + AGBR (silver bromide)
					sim->part_change_type(i,x,y,PT_AGBR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_AGBR);
					return 0;
				}
				// Halogen flame quenching (radical scavenging):
				// the flame is put out to smoke and the BROM
				// particle is unchanged — catalytic, so one
				// bromine particle can quench several flames.
				else if (rt==PT_FIRE && sim->rng.chance(1, 10))
				{
					//@ BROM + FIRE -> BROM + SMKE (flame quench)
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SMKE);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Magnesium + bromine -> MgBr2 (SALT proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MAGN) continue;
			if (parts[i].temp > 400.0f && sim->rng.chance(1, 20))
			{
				//@ BROM + MAGN -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Bromine + lithium gives LiBr (SALT proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LITH) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ BROM + LITH -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Bromine reacts violently with rubidium to rubidium bromide (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RBDM) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ BROM + RBDM -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Bromine corrodes generic metal to metal bromide (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_METL) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ BROM + METL -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Bromine water slowly dissolves gold to gold bromide (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GOLD) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ BROM + GOLD -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	return 0;
}
