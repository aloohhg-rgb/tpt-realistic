#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// HNO3 — nitric acid liquid (HNO3).
//
// Real properties: density ~1.51 g/cm3 (anhydrous),
// melting point -42 C (231 K), boiling point 83 C (356 K)
// with decomposition to NO2, specific heat ~1.72 J/g/K,
// thermal conductivity ~0.37 W/m/K approx. (CRC Handbook;
// NIST Chemistry WebBook). A strong oxidising acid: unlike
// ACID (hydrochloric proxy) it dissolves copper and silver
// with NO hydrogen, releasing brown NO2 instead:
//     Cu + 4 HNO3 -> Cu(NO3)2 + 2 NO2 + 2 H2O
// (HNO3 becomes NO2, COPR becomes SALT; 1/50)
//     Ag + 2 HNO3 -> AgNO3 + NO2 + H2O
// (HNO3 becomes NO2, SILV becomes SALT; 1/100, slower)
//     Co + 4 HNO3 -> Co(NO3)2 + 2 NO2 + 2 H2O
// (HNO3 becomes NO2, COBT becomes SALT; 1/50)
// Carbonates fizz as with any acid:
//     CaCO3 + 2 HNO3 -> Ca(NO3)2 + CO2 + H2O
// (HNO3 becomes CO2, CALC becomes SALT; 1/20). It
// neutralises bases through the pH model (v0.9 system
// deepening): DefaultPH(HNO3) = 0.0 (concentrated nitric
// acid, pH ~0 or below; the model clamps at 0), and the
// HNO3 + BASE pair uses the same MixPH outcome rules as
// ACID + BASE — matched strengths give SALT + WATR, a
// mismatched pair spends only the weaker reagent and the
// survivor's pH moves to the mixture pH (tmp2). Above
// 356 K the engine converts it to NO2 (boiling with
// decomposition), so every branch here is below that
// transition and reachable. Concentrated HNO3 passivates
// iron/aluminium (oxide film) — deliberately NO IRON or
// ALUM branch. Loop note: NO2 + WATR regenerates HNO3,
// a real cycle needing heat + water input (see NO2.cpp).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_HNO3()
{
	Identifier = "DEFAULT_PT_HNO3";
	Name = "HNO3";
	Colour = 0xE3C878_rgb;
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

	Weight = 21;

	HeatConduct = 1;
	Description = "Nitric acid. Strong oxidising acid; dissolves copper and silver releasing brown NO2, fizzes on limestone, boils off as NO2.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 356.15f;
	HighTemperatureTransition = PT_NO2; //@ HNO3 -> NO2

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
					//@ HNO3 + BASE -> SALT + WATR (pH model)
					float phAcid = RealisticChemistry::GetPH(PT_HNO3, parts[i].tmp2);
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
				// Cu + 4 HNO3 -> Cu(NO3)2 + 2 NO2 + 2 H2O. No H2.
				else if (rt==PT_COPR && sim->rng.chance(1, 50))
				{
					//@ HNO3 + COPR -> NO2 + SALT
					sim->part_change_type(i,x,y,PT_NO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Ag + 2 HNO3 -> AgNO3 + NO2 + H2O.
				else if (rt==PT_SILV && sim->rng.chance(1, 100))
				{
					//@ HNO3 + SILV -> NO2 + SALT
					sim->part_change_type(i,x,y,PT_NO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Co + 4 HNO3 -> Co(NO3)2 + 2 NO2 + 2 H2O.
				else if (rt==PT_COBT && sim->rng.chance(1, 50))
				{
					//@ HNO3 + COBT -> NO2 + SALT
					sim->part_change_type(i,x,y,PT_NO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// CaCO3 + 2 HNO3 -> Ca(NO3)2 + CO2 + H2O.
				else if (rt==PT_CALC && sim->rng.chance(1, 20))
				{
					//@ HNO3 + CALC -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}

	// v0.34 cross reaction: Nitric acid oxidises wood, venting NO2 (fire risk).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_WOOD) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ HNO3 + WOOD -> SOOT + NO2
				sim->part_change_type(i,x,y,PT_SOOT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_NO2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Nitric acid oxidises organic dust to nitrogen dioxide and carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DUST) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ HNO3 + DUST -> NO2 + CO2
				sim->part_change_type(i,x,y,PT_NO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Nitric acid slowly oxidises coal to nitrogen dioxide and carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_COAL) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ HNO3 + COAL -> NO2 + CO2
				sim->part_change_type(i,x,y,PT_NO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Nitric acid dissolves polonium, releasing nitrogen dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_POLO) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ HNO3 + POLO -> NO2 + SALT
				sim->part_change_type(i,x,y,PT_NO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Nitric acid attacks concrete, forming soluble calcium nitrate (salt proxy) and carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CNCT) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ HNO3 + CNCT -> SALT + CO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Nitric acid oxidises liquid wax, releasing nitrogen dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MWAX) continue;
			if (sim->rng.chance(1, 120))
			{
				//@ HNO3 + MWAX -> NO2 + DYST
				sim->part_change_type(i,x,y,PT_NO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Nitric acid ignites black powder, releasing nitrogen dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GUNP) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ HNO3 + GUNP -> NO2 + FIRE
				sim->part_change_type(i,x,y,PT_NO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Nitric acid herbicide kills vine growth, releasing nitrogen dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_VINE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ HNO3 + VINE -> NO2 + DYST
				sim->part_change_type(i,x,y,PT_NO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
