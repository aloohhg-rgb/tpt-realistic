#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// CAO — quicklime (calcium oxide, CaO).
//
// Real properties: quicklime density ~3350 kg/m3, melting point
// 2572 C. It is made by calcining limestone (see LIME.cpp) and
// reacts violently with water ("slaking"), releasing a lot of
// heat:
//     CaO + H2O -> Ca(OH)2   (slaked lime), delta-H ~ -63.7 kJ/mol
// Slaked lime is a strong alkali (saturated solution pH ~12.4),
// so in game the CAO particle becomes BASE and both particles heat
// up; the water particle is consumed as a reagent here (unlike the
// ASH leaching case, where water is only a solvent), because the
// water's oxygen ends up in the hydroxide.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_CAO()
{
	Identifier = "DEFAULT_PT_CAO";
	Name = "CAO";
	Colour = 0xECE8DA_rgb;
	MenuVisible = 1;
	MenuSection = SC_POWDERS;
	Enabled = 1;

	Advection = 0.4f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.94f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.3f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 5;

	// Quicklime ~3350 kg/m3.
	Weight = 85;

	HeatConduct = 30;
	Description = "Quicklime. Slakes violently in water to alkali, releasing heat.";

	Properties = TYPE_PART;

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
				if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 30))
				{
					// Slaking: CaO + H2O -> Ca(OH)2, strongly
					// exothermic (delta-H ~ -63.7 kJ/mol). The
					// water particle is consumed (its oxygen is
					// in the hydroxide); the CAO particle becomes
					// alkaline BASE. 2 particles -> 1, plus heat.
					//@ CAO + WATR -> BASE
					sim->part_change_type(i,x,y,PT_BASE);
					parts[i].life = sim->rng.between(25, 74);
					parts[i].temp += 150.0f;
					sim->kill_part(ID(r));
					return 0;
				}
			}
		}
	}
	// v0.34 cross reaction: CaO + SiO2 -> calcium silicate slag (cement clinker) at kiln heat.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SAND) continue;
			if (parts[i].temp > 1200.0f && sim->rng.chance(1, 50))
			{
				//@ CAO + SAND -> CNCR + CNCR
				sim->part_change_type(i,x,y,PT_CNCR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CNCR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Quicklime + quartz at clinker temperature gives calcium silicate (CNCR proxy).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_QRTZ) continue;
			if (parts[i].temp > 1500.0f && sim->rng.chance(1, 50))
			{
				//@ CAO + QRTZ -> CNCR + CNCR
				sim->part_change_type(i,x,y,PT_CNCR);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CNCR);
				return 0;
			}
		}
	}
	// v0.35 cross reaction: Quicklime carbonates with dry ice (solid CO2) back to calcite.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DRIC) continue;
			if (sim->rng.chance(1, 50))
			{
				//@ CAO + DRIC -> CALC + CALC
				sim->part_change_type(i,x,y,PT_CALC);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CALC);
				return 0;
			}
		}
	}
	// v0.36 cross reaction: Quicklime slakes with snow; reaction heat flashes meltwater to steam.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SNOW) continue;
			if (sim->rng.chance(1, 40))
			{
				//@ CAO + SNOW -> CALH + WTRV
				sim->part_change_type(i,x,y,PT_CALH);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
				return 0;
			}
		}
	}
	// v0.37 cross reaction: Quicklime in carbonated water precipitates calcite (lime softening).
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_CBNW) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ CAO + CBNW -> CALC + WATR
				sim->part_change_type(i,x,y,PT_CALC);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Quicklime slakes with rime frost moisture to slaked lime.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_RIME) continue;
			if (sim->rng.chance(1, 60))
			{
				//@ CAO + RIME -> CALH + DSTW
				sim->part_change_type(i,x,y,PT_CALH);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DSTW);
				return 0;
			}
		}
	}
	// v0.38 cross reaction: Quicklime scrubs sulfur dioxide from smoke (flue-gas desulfurisation) to gypsum.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_SMKE) continue;
			if (sim->rng.chance(1, 100))
			{
				//@ CAO + SMKE -> GYPS + DYST
				sim->part_change_type(i,x,y,PT_GYPS);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_DYST);
				return 0;
			}
		}
	}
	return 0;
}
