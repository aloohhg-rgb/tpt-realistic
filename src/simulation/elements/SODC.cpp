#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SODC — sodium carbonate powder (Na2CO3, washing soda).
//
// Real properties: density ~2.54 g/cm3, melting point
// 851 C (1124 K), specific heat ~1.04 J/g/K approx.,
// very soluble in water; a 1% solution has pH ~11.6
// (CRC Handbook; NIST Chemistry WebBook). Glassmaking,
// detergents, water softening. ITH (the THIO pattern):
// no branch needs a gate above the melt, and the solid
// is thermally stable far above every gate used here.
// v0.13 system deepening (carbonate cycle + pH weak-
// base end): SODC is the weakest base parcel in the
// model — dissolving stamps pH 11.6 into the BASE
// parcel it becomes (DefaultPH(SODC) = 11.6, below
// CALH limewater 12.4 and BASE 13.0), so MixPH
// neutralisation against a strong acid is asymmetric
// in the base's disfavour, mirroring BORC on the acid
// side in v0.12. The carbonate cycle also closes:
// SODA heated now decomposes to SODC (SODA.cpp, was a
// SALT proxy), and SODC carbonates back to SODA with
// CO2 below — a real cycle that consumes heat one way
// and CO2/water the other, not a free loop.
//     Na2CO3(s) -> Na2CO3(aq), pH ~11.6
// (SODC becomes BASE with tmp2 = StorePH(11.6), the
// water parcel is unchanged; 1/20, very soluble).
// Acids fizz (two-stage neutralisation compressed):
//     Na2CO3 + 2 HCl -> 2 NaCl + CO2 + H2O
// (SODC becomes CO2, ACID becomes SALT; 1/10; HSO4
// likewise 1/10, weaker ACOH 1/20). Causticising, the
// historical route to caustic soda:
//     Na2CO3 + Ca(OH)2 -> 2 NaOH + CaCO3
// (SODC becomes CALC, CALH becomes BASE stamped
// pH 13.0; 1/50). Carbonation (Solvay chemistry):
//     Na2CO3 + CO2 + H2O -> 2 NaHCO3
// (both parcels become SODA, water compressed out;
// 1/200, slow without pressure). Copper precipitates
// as basic carbonate (compressed to salt):
//     CuSO4 + Na2CO3 -> CuCO3 + Na2SO4
// (both become SALT; 1/20). No loop risk beyond the
// documented carbonate cycle: BASE, CO2, SALT and
// CALC never become SODC except via heated SODA.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SODC()
{
	Identifier = "DEFAULT_PT_SODC";
	Name = "SODC";
	Colour = 0xEDEBE2_rgb;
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

	Weight = 25;

	HeatConduct = 1;
	Description = "Sodium carbonate (washing soda). Weak alkali (pH 11.6 parcel); fizzes in acid, causticises limewater, carbonates back to baking soda.";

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
				// Dissolves to a weak base parcel, pH 11.6.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 20))
				{
					//@ SODC + WATR -> BASE pH 11.6 (weakest base parcel)
					sim->part_change_type(i,x,y,PT_BASE);
					parts[i].tmp2 = RealisticChemistry::StorePH(11.6f);
					return 0;
				}
				// Na2CO3 + 2 HCl -> 2 NaCl + CO2 + H2O.
				else if (rt==PT_ACID && sim->rng.chance(1, 10))
				{
					//@ SODC + ACID -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Na2CO3 + H2SO4 -> Na2SO4 + CO2 + H2O.
				else if (rt==PT_HSO4 && sim->rng.chance(1, 10))
				{
					//@ SODC + HSO4 -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Vinegar-strength acid fizzes slower.
				else if (rt==PT_ACOH && sim->rng.chance(1, 20))
				{
					//@ SODC + ACOH -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Causticising: Na2CO3 + Ca(OH)2 -> 2 NaOH + CaCO3.
				else if (rt==PT_CALH && sim->rng.chance(1, 50))
				{
					//@ SODC + CALH -> CALC + BASE pH 13.0 (causticising)
					sim->part_change_type(i,x,y,PT_CALC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BASE);
					parts[ID(r)].tmp2 = RealisticChemistry::StorePH(13.0f);
					return 0;
				}
				// Carbonation: Na2CO3 + CO2 + H2O -> 2 NaHCO3.
				else if (rt==PT_CO2 && sim->rng.chance(1, 200))
				{
					//@ SODC + CO2 -> 2xSODA (carbonation)
					sim->part_change_type(i,x,y,PT_SODA);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SODA);
					return 0;
				}
				// Litmus making: lichen fermented with carbonate
			// (ammonia/carbonate process compressed); the
			// plant is kept, the soda parcel becomes dye.
			else if (rt==PT_PLNT && sim->rng.chance(1, 500))
			{
				//@ SODC + PLNT -> LITM + PLNT (litmus fermentation)
				sim->part_change_type(i,x,y,PT_LITM);
				return 0;
			}
			// CuSO4 + Na2CO3 -> CuCO3 + Na2SO4 (precipitate).
				else if (rt==PT_CUSO && sim->rng.chance(1, 20))
				{
					//@ SODC + CUSO -> 2xSALT (copper carbonate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Soda ash + sand glass batch melts to soda-lime glass (MGLS), CO2 vented. (Host is SODC: SODA decomposes to soda ash long before batch temperature.)
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAND) continue;
			if (parts[i].temp > 1300.0f && sim->rng.chance(1, 30))
			{
				//@ SODC + SAND -> MGLS + CO2
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Soda-ash/quartz glass batch melts to molten glass + CO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_QRTZ) continue;
			if (parts[i].temp > 1400.0f && sim->rng.chance(1, 50))
			{
				//@ SODC + QRTZ -> MGLS + CO2
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Soda flux remelts broken glass cullet to molten glass.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BGLA) continue;
			if (parts[i].temp > 1000.0f && sim->rng.chance(1, 60))
			{
				//@ SODC + BGLA -> MGLS + MGLS
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MGLS);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Soda flux smelts silicate rock to molten glass at furnace heat.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ROCK) continue;
			if (parts[i].temp > 1100.0f && sim->rng.chance(1, 80))
			{
				//@ SODC + ROCK -> MGLS + MGLS
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MGLS);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Soda flux glazes/remelts ceramic to molten glass at furnace heat.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CRMC) continue;
			if (parts[i].temp > 1100.0f && sim->rng.chance(1, 80))
			{
				//@ SODC + CRMC -> MGLS + MGLS
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MGLS);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Soda ash alkali hydrolyses nitroglycerin to salt and glycerol.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_NITR) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ SODC + NITR -> SALT + GLYC
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Soda flux remelts silicate insulation to molten glass at furnace heat.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_INSL) continue;
			if (parts[i].temp > 1100.0f && sim->rng.chance(1, 80))
			{
				//@ SODC + INSL -> MGLS + MGLS
				sim->part_change_type(i,x,y,PT_MGLS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_MGLS);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Soda ash alkaline hydrolysis degrades TNT to salt and residue (pink-water chemistry).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BANG) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ SODC + BANG -> SALT + DYST
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Soda ash in carbonated water forms sodium bicarbonate (salt proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CBNW) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ SODC + CBNW -> SALT + WATR
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Soda ash neutralises caustic (acidic) gas, fizzing carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CAUS) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ SODC + CAUS -> SALT + CO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	return 0;
}
