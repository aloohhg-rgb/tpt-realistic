#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// GALN — galena powder (PbS, lead ore).
//
// Real properties: density ~7.60 g/cm3, specific heat
// ~0.20 J/g/K approx., melting point 1114 C (1387 K)
// (CRC Handbook; NIST Chemistry WebBook). The principal
// ore of lead (and a silver source); toxic like all
// lead compounds. ITH so roasting gates are reachable.
//     2 PbS + 3 O2 -> 2 PbO + 2 SO2 (GALN becomes PBOX,
//     O2 becomes SO2; 1/20 above 700 K — roasting, then
//     PBOX smelts to LEAD by the v0.10 branches)
//     PbS + Fe -> Pb + FeS (iron-precipitation smelting;
//     GALN becomes LEAD, IRON — solid or molten
//     LAVA(IRON) — becomes BMTL as the FeS proxy;
//     1/50 above 900 K, below IRON's 1811 K melt so
//     solid iron contact is reachable)
//     PbS + 2 HCl -> PbCl2 + H2S (SALT + H2S; 1/100 —
//     slow, the PbCl2 coat passivates; contrast FESU)
//     HNO3 oxidises it to lead nitrate + sulfur
//     (SALT + SULF; 1/50), HPOX to lead sulfate
//     (SALT + WATR; 1/50), BLEA likewise (2xSALT;
//     1/50), FLUO violently (SALT + SO2; 1/20).
// No loop risk: PBOX, LEAD, SALT and SO2 never become
// GALN.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_GALN()
{
	Identifier = "DEFAULT_PT_GALN";
	Name = "GALN";
	Colour = 0x5E6468_rgb;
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

	Weight = 76;

	HeatConduct = 1;
	Description = "Galena (lead ore, PbS). Roasts to lead oxide and SO2; iron precipitates the lead when hot.";

	Properties = TYPE_PART | PROP_DEADLY | PROP_NEUTPASS;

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
				// GALN + O2 -> PBOX + SO2 (roasting)
				if (rt==PT_O2 && parts[i].temp > 700.15f && sim->rng.chance(1, 20))
				{
					//@ GALN + O2 -> PBOX + SO2 (roasting)
					sim->part_change_type(i,x,y,PT_PBOX);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// GALN + IRON -> LEAD + BMTL (iron precipitation)
				else if ((rt==PT_IRON || (rt==PT_LAVA && parts[ID(r)].ctype==PT_IRON)) && parts[i].temp > 900.15f && sim->rng.chance(1, 50))
				{
					//@ GALN + IRON -> LEAD + BMTL (iron precipitation)
					sim->part_change_type(i,x,y,PT_LEAD);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_BMTL);
					return 0;
				}
				// GALN + ACID -> SALT + H2S (slow, passivating coat)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ GALN + ACID -> SALT + H2S (slow, passivating coat)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// GALN + HNO3 -> SALT + SULF
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ GALN + HNO3 -> SALT + SULF
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SULF);
					return 0;
				}
				// GALN + HPOX -> SALT + WATR (lead sulfate)
				else if (rt==PT_HPOX && sim->rng.chance(1, 50))
				{
					//@ GALN + HPOX -> SALT + WATR (lead sulfate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// GALN + BLEA -> 2xSALT (lead sulfate)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ GALN + BLEA -> 2xSALT (lead sulfate)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// GALN + FLUO -> SALT + SO2
				else if (rt==PT_FLUO && sim->rng.chance(1, 20))
				{
					//@ GALN + FLUO -> SALT + SO2
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
			}
		}
	}
	return 0;
}
