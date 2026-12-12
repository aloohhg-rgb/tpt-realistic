#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// HFAC — hydrofluoric acid liquid (HF, aqueous).
//
// Real properties: density ~1.15 g/cm3 (48% solution),
// pure HF boils at 19.5 C; the aqueous azeotrope boils
// at ~112 C (385 K), used here as the engine transition
// to generic GAS, specific heat ~3.0 J/g/K approx. for
// dilute solution, pKa 3.17 — a weak acid by pH that
// is nevertheless uniquely dangerous: it penetrates
// skin, binds calcium, and etches glass (CRC Handbook;
// NIST Chemistry WebBook). v0.12 pH deepening:
// DefaultPH(HFAC) = 3.2, between vinegar ACOH (2.4)
// and boric BORC (5.1) — its MixPH neutralisation
// against BASE is asymmetric, yet its etching branches
// below do not care about pH at all, which is the real
// lesson of HF. Every branch is below the 385 K
// transition and reachable. Glass etching:
//     SiO2 + 4 HF -> SiF4 + 2 H2O
// (HFAC becomes GAS as the SiF4 proxy, GLAS becomes
// WATR; 1/20; SAND, also SiO2, etches slower, 1/50).
// Carbonates give insoluble calcium fluoride:
//     CaCO3 + 2 HF -> CaF2 + CO2 + H2O
// (HFAC becomes SALT as the CaF2 proxy, CALC becomes
// CO2; 1/20)
//     NaHCO3 + HF -> NaF + CO2 + H2O
// (HFAC becomes CO2, SODA becomes SALT; 1/20). Metals
// and alumina dissolve as fluorides:
//     Zn + 2 HF -> ZnF2 + H2
// (HFAC becomes SALT, ZINC becomes H2; 1/50)
//     Al2O3 + 6 HF -> 2 AlF3 + 3 H2O
// (HFAC becomes SALT, ALOX becomes WATR; 1/50).
// Neutralisation uses the pH model (PHAC pattern).
// No loop risk: GAS, WATR, SALT, CO2 and H2 never
// become HFAC.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_HFAC()
{
	Identifier = "DEFAULT_PT_HFAC";
	Name = "HFAC";
	Colour = 0xE4EEE4_rgb;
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

	Weight = 12;

	HeatConduct = 1;
	Description = "Hydrofluoric acid. Weak by pH (3.2) but etches glass and sand, dissolves alumina and zinc; handle with extreme care.";

	Properties = TYPE_LIQUID | PROP_DEADLY | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 385.15f;
	HighTemperatureTransition = PT_GAS; //@ HFAC -> GAS (azeotrope boiling proxy);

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
					//@ HFAC + BASE -> SALT + WATR (pH model)
					float phAcid = RealisticChemistry::GetPH(PT_HFAC, parts[i].tmp2);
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
				// SiO2 + 4 HF -> SiF4 + 2 H2O (glass etching).
				else if (rt==PT_GLAS && sim->rng.chance(1, 20))
				{
					//@ HFAC + GLAS -> GAS + WATR (SiF4 etching)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Sand is SiO2 too; etches slower.
				else if (rt==PT_SAND && sim->rng.chance(1, 50))
				{
					//@ HFAC + SAND -> GAS + WATR (SiF4 etching)
					sim->part_change_type(i,x,y,PT_GAS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// CaCO3 + 2 HF -> CaF2 + CO2 + H2O.
				else if (rt==PT_CALC && sim->rng.chance(1, 20))
				{
					//@ HFAC + CALC -> SALT + CO2 (CaF2)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// NaHCO3 + HF -> NaF + CO2 + H2O.
				else if (rt==PT_SODA && sim->rng.chance(1, 20))
				{
					//@ HFAC + SODA -> CO2 + SALT
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// Zn + 2 HF -> ZnF2 + H2.
				else if (rt==PT_ZINC && sim->rng.chance(1, 50))
				{
					//@ HFAC + ZINC -> SALT + H2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
					return 0;
				}
				// Al2O3 + 6 HF -> 2 AlF3 + 3 H2O.
				else if (rt==PT_ALOX && sim->rng.chance(1, 50))
				{
					//@ HFAC + ALOX -> SALT + WATR (AlF3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	// v0.35 cross reaction: HF etches ceramic glaze silica to volatile SiF4 (GAS proxy) + water.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CRMC) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ HFAC + CRMC -> GAS + WATR
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: HF attacks concrete calcium phases to CaF2 (SALT proxy) + CO2.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CNCT) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ HFAC + CNCT -> SALT + CO2
				sim->part_change_type(i,x,y,PT_SALT);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: HF dissolves titanium to volatile TiF4 (GAS proxy) + hydrogen; titanium resists most other acids.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_TTAN) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ HFAC + TTAN -> GAS + H2
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: HF etches porcelain/ceramic electrical insulator (silica to SiF4 GAS proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_INSL) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ HFAC + INSL -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Hydrofluoric acid etches silicate brick, releasing volatile fluorides.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BRCK) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ HFAC + BRCK -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Hydrofluoric acid etches silicate rock, releasing volatile fluorides.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ROCK) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ HFAC + ROCK -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Hydrofluoric acid etches broken glass, releasing volatile fluorides.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BGLA) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ HFAC + BGLA -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Hydrofluoric acid etches silicate stone, releasing volatile fluorides.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_STNE) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ HFAC + STNE -> GAS + DYST
				sim->part_change_type(i,x,y,PT_GAS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
