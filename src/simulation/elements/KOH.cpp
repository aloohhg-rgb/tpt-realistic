#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// KOH — potassium hydroxide, caustic potash (KOH).
//
// Real properties: potassium hydroxide density ~2.04 g/cm3,
// melting point 360 C (633.15 K), boiling point 1327 C
// (1600 K), specific heat ~1.16 J/g/K, thermal conductivity
// ~0.5 W/m/K (CRC Handbook; NIST Chemistry WebBook). KOH is a
// deliquescent white solid and one of the strongest common
// bases — the electrolyte of alkaline batteries and the
// traditional lye for liquid soaps. It dissolves readily in
// water to a caustic solution:
//     KOH(s) -> KOH(aq)
// (the KOH particle becomes BASE — the fork's aqueous-hydroxide
// element — with a life of 25–74 modelling the concentration,
// the POTA lye-leach pattern; the water particle is unchanged.
// Rate 1/50). As a base it neutralises acid:
//     KOH + HCl -> KCl + H2O
// (the KOH particle becomes SALT as a KCl proxy and the ACID
// particle becomes WATR; 1/20). Left in air it absorbs carbon
// dioxide (the reason solid KOH goes crusty in an open jar):
//     2 KOH + CO2 -> K2CO3 + H2O
// (the KOH particle becomes SALT as a K2CO3 proxy and the CO2
// particle becomes WATR; 1/100). It also scrubs sulfur dioxide
// from flue gas, the same chemistry as the CALC + SO2 scrubber:
//     2 KOH + SO2 -> K2SO3 + H2O
// (the KOH particle becomes SALT as a K2SO3 proxy and the SO2
// particle becomes WATR; 1/100). No loop risk: BASE, SALT and
// WATR never turn back into KOH (BASE + ACID neutralisation in
// BASE.cpp consumes BASE to SALT, it does not regenerate KOH).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_KOH()
{
	Identifier = "DEFAULT_PT_KOH";
	Name = "KOH";
	Colour = 0xF0EEE6_rgb;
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
	Meltable = 1;
	Hardness = 1;

	// Potassium hydroxide ~2040 kg/m3.
	Weight = 29;

	HeatConduct = 1;
	Description = "Potassium hydroxide (caustic potash). Strong base; dissolves in water to caustic lye, neutralises acid, absorbs CO2 and scrubs SO2 from air.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 633.15f;
	HighTemperatureTransition = PT_LAVA; //@ KOH -> LAVA(KOH)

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
				// KOH(s) -> KOH(aq). The KOH particle becomes
				// BASE (aqueous hydroxide) with a life of
				// 25–74 modelling the concentration — the
				// POTA lye-leach pattern — and the water
				// particle is unchanged.
				if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 50))
				{
					//@ KOH + WATR -> BASE + WATR (caustic lye)
					sim->part_change_type(i,x,y,PT_BASE);
					parts[i].life = sim->rng.between(25, 74);
					return 0;
				}
				// Neutralisation: KOH + HCl -> KCl + H2O. The
				// KOH particle becomes POTC (v0.23; was SALT
				// proxy) and the ACID particle becomes WATR.
				else if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ KOH + ACID -> POTC + WATR (KCl potash)
					sim->part_change_type(i,x,y,PT_POTC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Carbonation in air: 2 KOH + CO2 -> K2CO3 +
				// H2O. The KOH particle becomes SALT (K2CO3
				// proxy) and the CO2 particle becomes WATR;
				// 1:1 per particle, the real 2:1 stoichiometry
				// is compressed.
				else if (rt==PT_CO2 && sim->rng.chance(1, 100))
				{
					//@ KOH + CO2 -> SALT + WATR (K2CO3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// Flue-gas scrubbing: 2 KOH + SO2 -> K2SO3 +
				// H2O. The KOH particle becomes SALT (K2SO3
				// proxy) and the SO2 particle becomes WATR.
				else if (rt==PT_SO2 && sim->rng.chance(1, 100))
				{
					//@ KOH + SO2 -> SALT + WATR (K2SO3)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Aluminium + KOH -> potassium aluminate + hydrogen.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ALUM) continue;
			if (sim->rng.chance(1, 30))
			{
				//@ KOH + ALUM -> BRIN + H2
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Hot caustic potash etches glass to potassium silicate solution (BRIN proxy). Gate below 633 K melt.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_GLAS) continue;
			if (parts[i].temp > 480.0f && sim->rng.chance(1, 100))
			{
				//@ KOH + GLAS -> BRIN + BRIN
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Caustic potash absorbs CO2 from dry ice to potash + water.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DRIC) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ KOH + DRIC -> POTA + WATR
				sim->part_change_type(i,x,y,PT_POTA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Alkaline hydrolysis destroys TNT (remediation chemistry); soluble products (BRIN/DYST proxies).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_BANG) continue;
			if (sim->rng.chance(1, 200))
			{
				//@ KOH + BANG -> BRIN + DYST
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Alkali activation of clay synthesises zeolite. Gate below 633 K melt.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CLST) continue;
			if (parts[i].temp > 420.0f && sim->rng.chance(1, 100))
			{
				//@ KOH + CLST -> ZEOL + WATR
				sim->part_change_type(i,x,y,PT_ZEOL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Caustic potash dissolves exothermically in snow to caustic solution.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SNOW) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ KOH + SNOW -> BASE + WATR
				sim->part_change_type(i,x,y,PT_BASE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Hot caustic potash pulps wood (kraft-style delignification) to cellulose.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_WOOD) continue;
			if (parts[i].temp > 440.0f && parts[i].temp < 600.0f && sim->rng.chance(1, 80))
			{
				//@ KOH + WOOD -> POTA + CELL
				sim->part_change_type(i,x,y,PT_POTA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CELL);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Alkali hydrolyses nitroglycerin to potassium nitrate and glycerol.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_NITR) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ KOH + NITR -> KNO3 + GLYC
				sim->part_change_type(i,x,y,PT_KNO3);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Caustic potash dissolves natural sponge protein to gel.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SPNG) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ KOH + SPNG -> BASE + GEL
				sim->part_change_type(i,x,y,PT_BASE);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Caustic potash anisotropically etches silicon, releasing hydrogen.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SLCN) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ KOH + SLCN -> GEL + H2
				sim->part_change_type(i,x,y,PT_GEL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_H2);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Alkali-silica reaction: caustic potash attacks rock aggregate forming expansive gel.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ROCK) continue;
			if (sim->rng.chance(1, 150))
			{
				//@ KOH + ROCK -> GEL + GEL
				sim->part_change_type(i,x,y,PT_GEL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GEL);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Alkali hydrolyses C-4 explosive binder/RDX to potassium nitrate and residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_PLEX) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ KOH + PLEX -> KNO3 + DYST
				sim->part_change_type(i,x,y,PT_KNO3);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Caustic potash saponifies liquid wax esters to soap and glycerol.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_MWAX) continue;
			if (sim->rng.chance(1, 80))
			{
				//@ KOH + MWAX -> SOAP + GLYC
				sim->part_change_type(i,x,y,PT_SOAP);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_GLYC);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Hot caustic potash dissolves quartz to potassium silicate gel.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_QRTZ) continue;
			if (parts[i].temp > 500.0f && parts[i].temp < 620.0f && sim->rng.chance(1, 100))
			{
				//@ KOH + QRTZ -> GEL + WATR
				sim->part_change_type(i,x,y,PT_GEL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Hot caustic potash attacks sand to potassium silicate (water glass) gel.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAND) continue;
			if (parts[i].temp > 500.0f && parts[i].temp < 620.0f && sim->rng.chance(1, 100))
			{
				//@ KOH + SAND -> GEL + WATR
				sim->part_change_type(i,x,y,PT_GEL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Hot caustic potash drives alkali-silica reaction in concrete, forming silicate gel.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CNCT) continue;
			if (parts[i].temp > 500.0f && parts[i].temp < 620.0f && sim->rng.chance(1, 100))
			{
				//@ KOH + CNCT -> GEL + DYST
				sim->part_change_type(i,x,y,PT_GEL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Hot caustic potash dissolves glass-fibre insulation to potassium silicate gel.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_INSL) continue;
			if (parts[i].temp > 500.0f && parts[i].temp < 620.0f && sim->rng.chance(1, 100))
			{
				//@ KOH + INSL -> GEL + WATR
				sim->part_change_type(i,x,y,PT_GEL);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Caustic potash absorbs carbonated water to potassium carbonate (potash).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CBNW) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ KOH + CBNW -> POTA + WATR
				sim->part_change_type(i,x,y,PT_POTA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Caustic potash neutralises caustic (acidic) gas to potash and water.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CAUS) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ KOH + CAUS -> POTA + WATR
				sim->part_change_type(i,x,y,PT_POTA);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	return 0;
}
