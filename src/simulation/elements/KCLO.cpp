#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include <algorithm>

// KCLO — potassium chlorate powder (KClO3).
//
// Real properties: density ~2.32 g/cm3, melts at
// 356 C (629 K) and decomposes just above it,
// specific heat ~0.8 J/g/K approx. (CRC Handbook;
// NIST Chemistry WebBook). Matches, fireworks, the
// school laboratory preparation of oxygen. ITH (the
// MNDX pattern) so the decomposition gates live in
// update():
//     2 KClO3 -> 2 KCl + 3 O2   (above ~629 K)
// (KCLO becomes SALT, an O2 is spawned into a free
// neighbouring cell when one exists, else lost —
// the SODA spawn pattern; 1/100). Manganese dioxide
// catalyses the same decomposition from ~200 C,
// unconsumed (the MNDX/YEST catalyst pattern): with
// an MNDX neighbour the gate drops to 500 K (1/20).
// With fuels it is a violent oxidiser — the reason
// chlorate mixtures are friction-sensitive:
//     2 KClO3 + 3 S -> 2 KCl + 3 SO2   (+80 K capped)
// (KCLO becomes SALT, SULF becomes SO2; 1/50)
//     5 KClO3 + 6 P -> 5 KCl + 3 P2O5  (+100 K capped)
// (KCLO becomes SALT, PHOS becomes ASH; 1/20)
//     KClO3 + glucose -> KCl + CO2 + H2O (compressed,
//     the gummy-bear reaction; +60 K capped)
// (KCLO becomes SALT, GLUC becomes CO2; 1/50).
// Acids release chlorine dioxide (compressed to
// CHLO here): ACID 1/50, concentrated HSO4 faster
// and exothermic (1/20, +50 K capped). Hot aluminium
// flash powder: KCLO becomes ASH, ALUM (solid or
// molten LAVA(ALUM)) becomes SALT above 700 K (1/50;
// gate on the ITH side, molten form accepted, the
// MNDX thermite pattern). No loop risk: SALT, O2,
// SO2, ASH, CO2 and CHLO never become KCLO.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_KCLO()
{
	Identifier = "DEFAULT_PT_KCLO";
	Name = "KCLO";
	Colour = 0xEEF0E8_rgb;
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

	Weight = 23;

	HeatConduct = 1;
	Description = "Potassium chlorate. Strong oxidiser; decomposes to oxygen (MnO2 catalyses it), violent with sulfur, phosphorus and sugar.";

	Properties = TYPE_PART | PROP_DEADLY | PROP_NEUTPASS;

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

// 2 KClO3 -> 2 KCl + 3 O2, compressed: this parcel
// becomes SALT and one O2 spawns in a free neighbour
// cell when one exists (else the oxygen is lost).
static void decompose(Simulation *sim, int i, int x, int y)
{
	// v0.23: KCl product is POTC now (was SALT proxy).
	sim->part_change_type(i,x,y,PT_POTC);
	for (auto tries = 0; tries < 4; tries++)
	{
		auto rx = sim->rng.between(-1, 1);
		auto ry = sim->rng.between(-1, 1);
		if ((rx || ry) && !sim->pmap[y+ry][x+rx])
		{
			sim->create_part(-1, x+rx, y+ry, PT_O2);
			break;
		}
	}
}

static int update(UPDATE_FUNC_ARGS)
{
	// Thermal decomposition above ~629 K (356 C).
	if (parts[i].temp > 629.15f && sim->rng.chance(1, 100))
	{
		//@ KCLO -> POTC + O2 (thermal decomposition)
		decompose(sim, i, x, y);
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
				// MnO2 catalysis: gate drops to 500 K, MNDX kept.
				if (rt==PT_MNDX && parts[i].temp > 500.15f && sim->rng.chance(1, 20))
				{
					//@ KCLO + MNDX -> POTC + O2 + MNDX (catalyst)
					decompose(sim, i, x, y);
					return 0;
				}
				// 2 KClO3 + 3 S -> 2 KCl + 3 SO2, exothermic.
				else if (rt==PT_SULF && sim->rng.chance(1, 50))
				{
					//@ KCLO + SULF -> POTC + SO2
					sim->part_change_type(i,x,y,PT_POTC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					parts[i].temp = std::min(parts[i].temp + 80.0f, 600.0f);
					return 0;
				}
				// 5 KClO3 + 6 P -> 5 KCl + 3 P2O5, violent.
				else if (rt==PT_PHOS && sim->rng.chance(1, 20))
				{
					//@ KCLO + PHOS -> POTC + ASH
					sim->part_change_type(i,x,y,PT_POTC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					parts[i].temp = std::min(parts[i].temp + 100.0f, 700.0f);
					return 0;
				}
				// Gummy-bear reaction, compressed, exothermic.
				else if (rt==PT_GLUC && sim->rng.chance(1, 50))
				{
					//@ KCLO + GLUC -> POTC + CO2
					sim->part_change_type(i,x,y,PT_POTC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					parts[i].temp = std::min(parts[i].temp + 60.0f, 600.0f);
					return 0;
				}
				// Acid releases ClO2 (compressed to CHLO).
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ KCLO + ACID -> SALT + CHLO (ClO2 proxy)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CHLO);
					return 0;
				}
				// Concentrated sulfuric acid: faster, exothermic.
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ KCLO + HSO4 -> SALT + CHLO (ClO2 proxy)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CHLO);
					parts[i].temp = std::min(parts[i].temp + 50.0f, 500.0f);
					return 0;
				}
				// Flash powder with aluminium, hot. Gate < ITH;
				// solid or molten aluminium accepted.
				else if ((rt==PT_ALUM || (rt==PT_LAVA && parts[ID(r)].ctype==PT_ALUM)) && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ KCLO + ALUM -> ASH + SALT (flash powder)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Chlorate + fuel mixture ignites on heating (match-head chemistry).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAWD) continue;
			if (parts[i].temp > 450.0f && sim->rng.chance(1, 20))
			{
				//@ KCLO + SAWD -> SALT + ASH
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
				return 0;
			}
		}
	}
	// v0.34 cross reaction: Chlorate oxidises hot charcoal.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_COAL) continue;
			if (parts[i].temp > 500.0f && sim->rng.chance(1, 20))
			{
				//@ KCLO + COAL -> SALT + ASH
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Chlorate/black-powder mixtures are friction-sensitive explosives; KCl (SALT proxy) + SO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GUNP) continue;
			if (sim->rng.chance(1, 500))
			{
				//@ KCLO + GUNP -> SALT + SO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Chlorate oxidiser burns diamond carbon to CO2 at high temperature.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DMND) continue;
			if (parts[i].temp > 900.0f && sim->rng.chance(1, 100))
			{
				//@ KCLO + DMND -> SALT + CO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Chlorate mixed with organic dust is a friction-sensitive explosive.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DUST) continue;
			if (sim->rng.chance(1, 300))
			{
				//@ KCLO + DUST -> FIRE + FIRE
				sim->part_change_type(i,x,y,PT_FIRE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Chlorate oxidiser ignites ignition cord, itself reduced to chloride salt.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_IGNT) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ KCLO + IGNT -> SALT + FIRE
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Chlorate mixed with broken coal is a friction-sensitive explosive mixture.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BCOL) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ KCLO + BCOL -> SALT + FIRE
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Chlorate with diesel fuel is an explosive oxidiser/fuel mixture.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DESL) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ KCLO + DESL -> SALT + FIRE
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Chlorate mixed with nitroglycerin is an explosive oxidiser/fuel mixture.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_NITR) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ KCLO + NITR -> SALT + FIRE
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Chlorate mixed with liquid wax is an explosive oxidiser/fuel mixture.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MWAX) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ KCLO + MWAX -> SALT + FIRE
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Chlorate mixed with C-4 explosive is an explosive oxidiser/fuel mixture.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLEX) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ KCLO + PLEX -> SALT + FIRE
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	return 0;
}
