#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CHLO — chlorine gas (Cl2).
//
// Real properties: chlorine is a yellow-green gas, density
// 3.2 kg/m3 at STP (~2.5x air), boiling point -34 C (239 K),
// strongly oxidising and toxic (CRC Handbook). It hydrolyses in
// water, which is how chlorine disinfects:
//     Cl2 + H2O <=> HCl + HOCl
// (hypochlorous acid; the equilibrium lies far to the left at low
// pH, so the game compresses it to CHLO + WATR -> ACID, with the
// water acting as solvent). With hydrogen it reacts, explosively
// in sunlight, to hydrogen chloride:
//     H2 + Cl2 -> 2 HCl
// and it corrodes iron (chloride attack), producing rust. Chlorine
// is heavier than air, so it pools in low spots (Gravity 0.15).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CHLO()
{
	Identifier = "DEFAULT_PT_CHLO";
	Name = "CHLO";
	Colour = 0xA8C93A_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.15f;
	Diffusion = 1.5f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// Cl2 ~3.2 kg/m3, ~2.5x air: heavier than O2/CO2 in game.
	Weight = 3;

	HeatConduct = 30;
	Description = "Chlorine gas. Hydrolyses in water to acid, reacts with hydrogen to acid, corrodes iron.";

	Properties = TYPE_GAS | PROP_DEADLY;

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
	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 100))
				{
					// Hydrolysis: Cl2 + H2O <=> HCl + HOCl. The
					// water is the solvent and is not consumed;
					// the chlorine particle becomes ACID.
					//@ CHLO + WATR -> ACID + WATR
					sim->part_change_type(i,x,y,PT_ACID);
					return 0;
				}
				else if (TYP(r)==PT_H2 && sim->rng.chance(1, 50) && RealisticChemistry::HasDaylight(pmap, sim->photons, sim->bmap, x, y, [&elements](int rt) { return (elements[rt].Properties & TYPE_SOLID) != 0; }))
				{
					// H2 + Cl2 -> 2 HCl (explosive in sunlight).
					// Photochemical: it needs light, so the
					// reaction only runs in daylight — see
					// RealisticChemistry.h, section 22 for the
					// proxy (open sky above, or a PHOT particle
					// adjacent). In the dark the reaction is
					// negligibly slow and does not run.
					//@ CHLO + H2 -> 2xACID
					sim->part_change_type(i,x,y,PT_ACID);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
					return 0;
				}
				else if ((TYP(r)==PT_IRON || TYP(r)==PT_METL) && sim->rng.chance(1, 500))
				{
					// Chloride corrosion of iron/steel. Chloride
					// is a catalyst here and is NOT consumed; the
					// oxidant is a neighbouring O2 or water
					// particle, which is consumed and becomes rust
					// as well: 1 IRON + 1 O2/H2O -> 2 RUST
					// (RealisticChemistry.h, reaction 7, v0.4).
					// With no oxidant neighbour the chloride
					// alone does not rust iron.
					int oxX = 0, oxY = 0;
					int oxidant = RealisticChemistry::FindOxidantNeighbour(pmap, x, y, oxX, oxY);
					if (oxidant < 0)
						continue;
					//@ CHLO + IRON/METL + O2/H2O -> CHLO + RUST + RUST
					sim->part_change_type(oxidant, oxX, oxY, PT_RUST);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_RUST);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Chlorine bleaches and kills plant tissue (HOCl/HCl in tissue water); DYST = dead tissue proxy.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLNT) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ CHLO + PLNT -> SALT + DYST
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.34 cross reaction: Magnesium burns in chlorine to MgCl2 (SALT proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MAGN) continue;
			if (parts[i].temp > 400.0f && sim->rng.chance(1, 20))
			{
				//@ CHLO + MAGN -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.34 cross reaction: Methane chlorination: CH4 + Cl2 -> CH3Cl (GAS proxy) + HCl (ACID proxy), heat-initiated.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CH4) continue;
			if (parts[i].temp > 350.0f && sim->rng.chance(1, 100))
			{
				//@ CHLO + CH4 -> GAS + ACID
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_ACID);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Hot chlorine chlorinates gold to AuCl3 (SALT proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GOLD) continue;
			if (parts[i].temp > 450.0f && sim->rng.chance(1, 100))
			{
				//@ CHLO + GOLD -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Hot chlorine chlorinates tungsten to WCl6 (SALT proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_TUNG) continue;
			if (parts[i].temp > 650.0f && sim->rng.chance(1, 100))
			{
				//@ CHLO + TUNG -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Chlorine pulping/bleaching of sawdust to cellulose pulp + HCl (ACID proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAWD) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ CHLO + SAWD -> ACID + CELL
				sim->part_change_type(i,x,y,PT_ACID);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CELL);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Chlorine combines with mercury to mercury chloride (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MERC) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ CHLO + MERC -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Chlorine reacts violently with rubidium to rubidium chloride (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RBDM) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ CHLO + RBDM -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Chlorine corrodes breakable metal to metal chloride (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BMTL) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ CHLO + BMTL -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Chlorine combines with lithium to lithium chloride (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_LITH) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ CHLO + LITH -> SALT + SALT
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Chlorine chlorinates fuel gas hydrocarbons, releasing hydrogen (salt proxy for chlorinated product).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GAS) continue;
			if (sim->rng.chance(1, 120))
			{
				//@ CHLO + GAS -> SALT + H2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Chlorine chlorinates titanium to volatile titanium tetrachloride (gas proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_TTAN) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ CHLO + TTAN -> SALT + GAS
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GAS);
				return 0;
			}
		}
	}
	return 0;
}
