#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CACL — calcium chloride (CaCl2).
//
// Real properties: calcium chloride density ~2.15 g/cm3,
// melting point 772 C (1045 K), boiling point 1935 C (2208 K),
// specific heat ~0.68 J/g/K (CRC Handbook; NIST Chemistry
// WebBook). CaCl2 is strongly hygroscopic and deliquescent: it
// pulls water vapour out of the air until it dissolves in the
// water it has absorbed, which is why it is sold as a
// dehumidifier and a road de-icer (it also melts ice down to
// about -52 C, far below salt's limit). In game the
// deliquescence is modelled as CACL + WTRV -> 2xSLTW (both
// particles become brine — the SLTW salt-water proxy) and
// direct dissolution as CACL + WATR -> 2xSLTW. CaCl2 is what
// the limestone-acid reaction really makes, so CALC + ACID
// now produces CACL instead of the SALT proxy:
//     CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O
// No loop risk: SLTW never turns back into CACL, and CALC
// never regenerates from CACL.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CACL()
{
	Identifier = "DEFAULT_PT_CACL";
	Name = "CACL";
	Colour = 0xF0F0E8_rgb;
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

	// Calcium chloride ~2150 kg/m3.
	Weight = 30;

	HeatConduct = 1;
	Description = "Calcium chloride. Hygroscopic de-icer and desiccant: absorbs steam until it dissolves into brine; the real product of limestone + acid.";

	Properties = TYPE_PART;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1045.15f;
	HighTemperatureTransition = PT_LAVA; //@ CACL -> LAVA(CACL)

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
				// Deliquescence: CaCl2 pulls water vapour out
				// of the air and dissolves in it. Both
				// particles become SLTW (brine proxy); the
				// real process absorbs many water molecules
				// per CaCl2, compressed to 1:1 per particle.
				if (rt==PT_WTRV && sim->rng.chance(1, 10))
				{
					//@ CACL + WTRV -> 2xSLTW (deliquescence)
					sim->part_change_type(i,x,y,PT_SLTW);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SLTW);
					return 0;
				}
				// Direct dissolution in liquid water: CaCl2
				// is very soluble (~745 g/L at 20 C). Both
				// particles become SLTW (brine proxy).
				else if ((rt==PT_WATR || rt==PT_DSTW) && sim->rng.chance(1, 10))
				{
					//@ CACL + WATR -> 2xSLTW (brine)
					sim->part_change_type(i,x,y,PT_SLTW);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SLTW);
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: Calcium chloride de-icer melts snow to brine.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SNOW) continue;
			if (sim->rng.chance(1, 20))
			{
				//@ CACL + SNOW -> BRIN + WATR
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Deliquescent calcium chloride captures fog moisture, dissolving to brine.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_FOG) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ CACL + FOG -> BRIN + BRIN
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_BRIN);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Calcium chloride hard-water ions precipitate soap scum.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SOAP) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ CACL + SOAP -> BRIN + DYST
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Calcium chloride de-icer melts ice exothermically to brine.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_ICEI) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ CACL + ICEI -> BRIN + DSTW
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DSTW);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Calcium chloride de-icer damages concrete via calcium oxychloride formation, leaving brine and residue.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CNCT) continue;
			if (sim->rng.chance(1, 120))
			{
				//@ CACL + CNCT -> BRIN + DYST
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Calcium chloride de-icer melts rime frost exothermically to brine.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RIME) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ CACL + RIME -> BRIN + DSTW
				sim->part_change_type(i,x,y,PT_BRIN);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DSTW);
				return 0;
			}
		}
	}
	return 0;
}
