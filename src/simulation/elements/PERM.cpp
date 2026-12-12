#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// PERM — potassium permanganate powder (KMnO4).
//
// Real properties: density ~2.70 g/cm3, decomposes at
// ~240 C (513 K) to K2MnO4 + MnO2 + O2, specific heat
// ~0.74 J/g/K approx. (CRC Handbook; NIST Chemistry
// WebBook). Purple oxidiser: disinfection, titration
// and the glycerol fire demonstration. ITH so the
// decomposition gate is reachable in update():
//     2 KMnO4 -> K2MnO4 + MnO2 + O2
// (PERM becomes ASH as an MnO2 proxy, the O2 of this
// branch is untracked; 1/100 above 513 K). With glycerol
// it ignites spontaneously after a delay (the classic
// demonstration — compressed to a chance per tick):
//     KMnO4 + glycerol -> MnO2 + CO2 + H2O + fire
// (PERM becomes ASH, GLYC becomes FIRE, both left at
// 900 K; 1/50). Hydrogen peroxide decolourises it,
// releasing oxygen (titration chemistry):
//     2 KMnO4 + 5 H2O2 + 3 H2SO4 -> K2SO4 + 2 MnSO4
//         + 8 H2O + 5 O2 (compressed, acid not tracked)
// (PERM becomes SALT as Mn(II) salt, HPOX becomes O2;
// 1/20). Hydrochloric acid gives chlorine (why HCl is
// not used in permanganate titrations):
//     2 KMnO4 + 16 HCl -> 2 KCl + 2 MnCl2 + 5 Cl2
//         + 8 H2O (compressed)
// (PERM becomes SALT, ACID becomes CHLO; 1/50). It
// oxidises ethanol to acetic acid:
//     KMnO4 + C2H5OH -> MnO2 + CH3COOH (compressed)
// (PERM becomes ASH, ETOH becomes ACOH; 1/100). It
// oxidises sulfur dioxide to sulfate (decolourisation
// test for SO2):
//     KMnO4 + SO2 -> Mn(II) sulfate + H2SO4 (compressed)
// (PERM becomes SALT, SO2 becomes HSO4; 1/50). Sugar is
// oxidised when hot/wet (compressed):
//     KMnO4 + C6H12O6 -> MnO2 + CO2 + H2O
// (PERM becomes ASH, GLUC becomes CO2; 1/100). No loop
// risk: ASH, FIRE, SALT, O2, CHLO, ACOH, HSO4 and CO2
// never become PERM.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PERM()
{
	Identifier = "DEFAULT_PT_PERM";
	Name = "PERM";
	Colour = 0x6E146E_rgb;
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

	Weight = 27;

	HeatConduct = 1;
	Description = "Potassium permanganate. Purple oxidiser; ignites glycerol, decolourised by peroxide and SO2, oxidises ethanol to acetic acid.";

	Properties = TYPE_PART | PROP_DEADLY | PROP_NEUTPASS;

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
	// Thermal decomposition above 513 K (O2 untracked here).
	if (parts[i].temp > 513.15f && sim->rng.chance(1, 100))
	{
		//@ PERM -> ASH (thermal decomposition, MnO2)
		sim->part_change_type(i,x,y,PT_ASH);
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
				// Spontaneous ignition with glycerol (classic demo).
				if (rt==PT_GLYC && sim->rng.chance(1, 50))
				{
					//@ PERM + GLYC -> ASH + FIRE
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
					parts[i].temp = 900.0f;
					parts[ID(r)].temp = 900.0f;
					return 0;
				}
				// Peroxide decolourises permanganate, releasing O2.
				else if (rt==PT_HPOX && sim->rng.chance(1, 20))
				{
					//@ PERM + HPOX -> SALT + O2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// 2 KMnO4 + 16 HCl -> chlorides + 5 Cl2 (compressed).
				else if (rt==PT_ACID && sim->rng.chance(1, 50))
				{
					//@ PERM + ACID -> SALT + CHLO
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CHLO);
					return 0;
				}
				// SO2 oxidised to sulfate (decolourisation test).
				else if (rt==PT_SO2 && sim->rng.chance(1, 50))
				{
					//@ PERM + SO2 -> SALT + HSO4
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_HSO4);
					return 0;
				}
				// Ethanol oxidised to acetic acid (compressed).
				else if (rt==PT_ETOH && sim->rng.chance(1, 100))
				{
					//@ PERM + ETOH -> ASH + ACOH
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ACOH);
					return 0;
				}
				// Sugar oxidised (compressed).
				else if (rt==PT_GLUC && sim->rng.chance(1, 100))
				{
					//@ PERM + GLUC -> ASH + CO2
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
			}
		}
	}

	// v0.34 cross reaction: Permanganate slowly oxidises wood (fire risk with organics).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_WOOD) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ PERM + WOOD -> ASH + CO2
				sim->part_change_type(i,x,y,PT_ASH);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.34 cross reaction: Permanganate oxidises sawdust faster (high surface area).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAWD) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ PERM + SAWD -> ASH + CO2
				sim->part_change_type(i,x,y,PT_ASH);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Permanganate oxidises diesel hydrocarbons, itself reduced to MnO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DESL) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ PERM + DESL -> MNDX + CO2
				sim->part_change_type(i,x,y,PT_MNDX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Hot permanganate oxidises liquid wax, itself reduced to MnO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MWAX) continue;
			if (parts[i].temp > 420.0f && sim->rng.chance(1, 100))
			{
				//@ PERM + MWAX -> MNDX + CO2
				sim->part_change_type(i,x,y,PT_MNDX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Permanganate oxidiser friction-ignites black powder mixture.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GUNP) continue;
			if (sim->rng.chance(1, 300))
			{
				//@ PERM + GUNP -> FIRE + FIRE
				sim->part_change_type(i,x,y,PT_FIRE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Permanganate oxidises coal surface, itself reduced to manganese dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_COAL) continue;
			if (sim->rng.chance(1, 120))
			{
				//@ PERM + COAL -> MNDX + CO2
				sim->part_change_type(i,x,y,PT_MNDX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Permanganate oxidiser ignites ignition cord, itself reduced to manganese dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_IGNT) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ PERM + IGNT -> MNDX + FIRE
				sim->part_change_type(i,x,y,PT_MNDX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Permanganate oxidises organic goo, itself reduced to manganese dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GOO) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ PERM + GOO -> MNDX + DYST
				sim->part_change_type(i,x,y,PT_MNDX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Permanganate oxidises cellulose sponge, itself reduced to manganese dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SPNG) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ PERM + SPNG -> MNDX + DYST
				sim->part_change_type(i,x,y,PT_MNDX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Permanganate oxidises starch paste, itself reduced to manganese dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PSTE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ PERM + PSTE -> MNDX + DYST
				sim->part_change_type(i,x,y,PT_MNDX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Permanganate oxidiser ignites nitroglycerin, itself reduced to manganese dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_NITR) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ PERM + NITR -> MNDX + FIRE
				sim->part_change_type(i,x,y,PT_MNDX);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	return 0;
}
