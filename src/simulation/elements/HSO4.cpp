#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// HSO4 — sulfuric acid liquid (H2SO4).
//
// Real properties: density ~1.84 g/cm3 (concentrated),
// melting point 10.3 C, boiling/decomposition ~337 C
// (610 K), specific heat ~1.42 J/g/K, thermal
// conductivity ~0.43 W/m/K approx. (CRC Handbook; NIST
// Chemistry WebBook). The king of chemicals: strong
// diprotic acid, oxidiser when hot and concentrated,
// and a powerful dehydrating agent. Above 610 K the
// engine converts it to SO2 (real decomposition is
// H2SO4 -> H2O + SO3, and SO3 -> SO2 + 1/2 O2 when hot;
// SO3 is not tracked, SO2 is the sulfur-oxide proxy), so
// every branch below is under that transition and
// reachable. It neutralises bases through the pH model
// (v0.10 system deepening): DefaultPH(HSO4) = 0.0
// (concentrated acid, pH below 0, model clamps), same
// MixPH outcome rules as ACID/HNO3 + BASE. Hot
// concentrated acid dissolves copper, unlike dilute
// acid, releasing SO2 and making blue copper sulfate:
//     Cu + 2 H2SO4 -> CuSO4 + SO2 + 2 H2O
// (HSO4 becomes SO2, COPR becomes CUSO; 1/50 above
// 400 K, below the 610 K transition). With zinc it
// behaves as a dilute acid:
//     Zn + H2SO4 -> ZnSO4 + H2
// (HSO4 becomes SALT, ZINC becomes H2; 1/20). Limestone:
//     CaCO3 + H2SO4 -> CaSO4 + CO2 + H2O
// (HSO4 becomes CO2, CALC becomes GYPS, the calcium
// sulfate hydrate; 1/20). It dehydrates sugar to carbon:
//     C6H12O6 -> 6 C + 6 H2O (acid-catalysed, compressed)
// (GLUC becomes SOOT, HSO4 becomes WATR as the diluted
// acid parcel; 1/20). Diluting it in water is strongly
// exothermic (the reason acid is added to water, never
// the reverse): a water neighbour heats both parcels by
// 25 K per event, capped at 360 K so it cannot boil a
// pool by itself (1/20, only below 350 K). No loop risk:
// SO2, CUSO, SALT, H2, CO2, GYPS, SOOT and WATR never
// turn back into HSO4.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_HSO4()
{
	Identifier = "DEFAULT_PT_HSO4";
	Name = "HSO4";
	Colour = 0xE8E4C8_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	Weight = 26;

	HeatConduct = 1;
	Description = "Sulfuric acid. Strong dehydrating acid; hot concentrated acid dissolves copper to blue sulfate, chars sugar, heats violently on dilution.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 610.15f;
	HighTemperatureTransition = PT_SO2; //@ HSO4 -> SO2 (decomposition proxy);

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
				// Neutralisation via pH model (see header).
				if (rt==PT_BASE)
				{
					//@ HSO4 + BASE -> SALT + WATR (pH model)
					float phAcid = RealisticChemistry::GetPH(PT_HSO4, parts[i].tmp2);
					float phBase = RealisticChemistry::GetPH(PT_BASE, parts[ID(r)].tmp2);
					if (sim->rng.uniform01() < RealisticChemistry::NeutralisationChancePerTick(phAcid, phBase))
					{
						float mixed = RealisticChemistry::MixPH(phAcid, phBase);
						if (mixed < 6.5f)
						{
							sim->part_change_type(ID(r), x + rx, y + ry, PT_SALT);
							parts[ID(r)].tmp2 = 0;
							parts[i].tmp2 = RealisticChemistry::StorePH(mixed);
						}
						else if (mixed > 7.5f)
						{
							sim->part_change_type(i, x, y, PT_SALT);
							parts[i].tmp2 = 0;
							parts[ID(r)].tmp2 = RealisticChemistry::StorePH(mixed);
						}
						else
						{
							sim->part_change_type(i, x, y, PT_SALT);
							parts[i].tmp2 = 0;
							sim->part_change_type(ID(r), x + rx, y + ry, PT_WATR);
							parts[ID(r)].tmp2 = 0;
						}
					}
					return 0;
				}
				// Cu + 2 H2SO4 -> CuSO4 + SO2 + 2 H2O, hot conc.
				else if (rt==PT_COPR && parts[i].temp > 400.15f && sim->rng.chance(1, 50))
				{
					//@ HSO4 + COPR -> SO2 + CUSO
					sim->part_change_type(i,x,y,PT_SO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CUSO);
					return 0;
				}
				// Zn + H2SO4 -> ZnSO4 + H2 (dilute behaviour).
				else if (rt==PT_ZINC && sim->rng.chance(1, 20))
				{
					//@ HSO4 + ZINC -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// CaCO3 + H2SO4 -> CaSO4 + CO2 + H2O.
				else if (rt==PT_CALC && sim->rng.chance(1, 20))
				{
					//@ HSO4 + CALC -> CO2 + GYPS
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GYPS);
					return 0;
				}
				// Dehydration: sugar -> carbon char.
				else if (rt==PT_GLUC && sim->rng.chance(1, 20))
				{
					//@ HSO4 + GLUC -> WATR + SOOT (dehydration)
					sim->part_change_type(i,x,y,PT_WATR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SOOT);
					return 0;
				}
				// Exothermic dilution in water (capped, see header).
				else if ((rt==PT_WATR || rt==PT_DSTW) && parts[i].temp < 350.0f && sim->rng.chance(1, 20))
				{
					//@ HSO4 + WATR -> heat (exothermic dilution)
					parts[i].temp += 25.0f;
					if (parts[i].temp > 360.0f)
						parts[i].temp = 360.0f;
					parts[ID(r)].temp += 25.0f;
					if (parts[ID(r)].temp > 360.0f)
						parts[ID(r)].temp = 360.0f;
					return 0;
				}
			}
		}
	}

	// v0.34 cross reaction: Concentrated sulfuric acid dehydrates and chars wood.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_WOOD) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ HSO4 + WOOD -> SOOT + WTRV
				sim->part_change_type(i,x,y,PT_SOOT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Hot concentrated sulfuric acid oxidises coal carbon to CO2, itself reduced to SO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BCOL) continue;
			if (parts[i].temp > 500.0f && sim->rng.chance(1, 50))
			{
				//@ HSO4 + BCOL -> SO2 + CO2
				sim->part_change_type(i,x,y,PT_SO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Concentrated sulfuric acid melts snow exothermically, diluting to acid.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SNOW) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ HSO4 + SNOW -> ACID + WATR
				sim->part_change_type(i,x,y,PT_ACID);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Sulfuric acid acid-activates clay, leaching it to spent earth.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CLST) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ HSO4 + CLST -> DYST + DYST
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Concentrated sulfuric acid hydrolyses sawdust cellulose toward glucose.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAWD) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ HSO4 + SAWD -> GLUC + DYST
				sim->part_change_type(i,x,y,PT_GLUC);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Sulfuric acid sulfate-attacks concrete, forming gypsum and releasing carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CNCT) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ HSO4 + CNCT -> GYPS + CO2
				sim->part_change_type(i,x,y,PT_GYPS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Sulfuric acid attacks brick mortar joints, forming gypsum efflorescence and residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BRCK) continue;
			if (sim->rng.chance(1, 120))
			{
				//@ HSO4 + BRCK -> GYPS + DYST
				sim->part_change_type(i,x,y,PT_GYPS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Sulfuric acid hydrolyses C-4/RDX explosive, releasing nitrogen oxides.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLEX) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ HSO4 + PLEX -> DYST + NO2
				sim->part_change_type(i,x,y,PT_DYST);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Hygroscopic sulfuric acid absorbs fog moisture, condensing it to distilled water; acid remains.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_FOG) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ HSO4 + FOG -> HSO4 + DSTW
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DSTW);
				return 0;
			}
		}
	}
	return 0;
}
