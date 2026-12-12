#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BMTL()
{
	Identifier = "DEFAULT_PT_BMTL";
	Name = "BMTL";
	Colour = 0x8E9299_rgb;
	MenuVisible = 1;
	MenuSection = SC_SOLIDS;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.90f;
	Loss = 0.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 1;
	Hardness = 1;

	Weight = 100;

	HeatConduct = 251;
	Description = "Breakable metal. Common conductive building material, can melt and break under pressure.";

	Properties = TYPE_SOLID|PROP_CONDUCTS|PROP_LIFE_DEC|PROP_HOT_GLOW;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = 1.0f;
	HighPressureTransition = ST;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1273.0f;
	HighTemperatureTransition = PT_LAVA; //@ BMTL -> LAVA(BMTL)

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// RealisticChemistry.h, reaction 7 (v0.4): solid breakable metal
	// corrodes in water, faster in brine, to RUST
	// (4 Fe + 3 O2 + 6 H2O -> 4 Fe(OH)3). Only when tmp == 0, i.e.
	// fully solidified — molten BMTL (tmp > 0) does not rust.
	// Rusting needs an oxidant (O2 or water) as well as the brine:
	// the oxidant is consumed and becomes rust as well (1 BMTL +
	// 1 oxidant -> 2 RUST, particle-conserving). In the fresh-water
	// route the water neighbour IS the oxidant and is consumed.
	if (parts[i].tmp==0)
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
					if (TYP(r)==PT_BRIN)
					{
						int oxX = 0, oxY = 0;
						int oxidant = RealisticChemistry::FindOxidantNeighbour(pmap, x, y, oxX, oxY);
						if (oxidant >= 0 && sim->rng.chance(1, 300))
						{
							//@ BMTL + BRIN + O2/H2O -> RUST + BRIN + RUST
							sim->part_change_type(oxidant, oxX, oxY, PT_RUST);
							sim->part_change_type(i,x,y,PT_RUST);
							return 0;
						}
					}
					else if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 3000))
					{
						//@ BMTL + WATR -> RUST + RUST
						sim->part_change_type(ID(r),x+rx,y+ry,PT_RUST);
						sim->part_change_type(i,x,y,PT_RUST);
						return 0;
					}
				}
			}
		}
	}
	if (parts[i].tmp>1)
	{
		parts[i].tmp--;
		for (auto rx = -1; rx <= 1; rx++)
		{
			for (auto ry = -1; ry <= 1; ry++)
			{
				if (rx || ry)
				{
					auto r = pmap[y+ry][x+rx];
					if (!r)
						continue;
					if ((TYP(r)==PT_METL || TYP(r)==PT_IRON) && sim->rng.chance(1, 100))
					{
						//@ BMTL + METL/IRON -> 2xBMTL
						sim->part_change_type(ID(r),x+rx,y+ry,PT_BMTL);
						parts[ID(r)].tmp = (parts[i].tmp<=7) ? parts[i].tmp=1 : parts[i].tmp - sim->rng.between(0, 4);
					}
				}
			}
		}
	}
	else if (parts[i].tmp==1 && sim->rng.chance(1, 1000))
	{
		//@ BMTL -> BRMT
		parts[i].tmp = 0;
		sim->part_change_type(i,x,y,PT_BRMT);
	}
	return 0;
}
