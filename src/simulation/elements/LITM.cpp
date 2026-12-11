#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// LITM — blue litmus, lichen dye indicator in its
// alkaline (blue) form; transition pH ~4.5-8.3.
//
// Real properties: organic dye on a carrier,
// density ~1.3 g/cm3, cp ~1.3 J/g/K (dye/polymer
// value class; indicator references). The pH
// system made visible: any acid parcel below the
// transition — strong ACID/HSO4/HNO3 fast, weak
// ACOH/CITR slower — flips it to the red form
// LITR, while alkali, water and brine leave it
// blue. Bleach/ozone do not flip it, they destroy
// the chromophore. Formed by fermenting PLNT with
// SODC (SODC.cpp, lichen-and-carbonate process
// compressed, plant kept) or seeded:
//     LITM + ACID -> LITR + SALT (acid turns it red;
//     1/10)
//     LITM + HSO4 -> LITR + SALT (1/10)
//     LITM + HNO3 -> LITR + SALT (1/20)
//     LITM + ACOH -> LITR + WATR (weak acid still
//     below transition; 1/50)
//     LITM + CITR -> LITR + WATR (citric acid; 1/100)
//     LITM + BLEA -> ASH + SALT (chromophore
//     destroyed, not flipped; 1/20)
//     LITM + OZON -> ASH + O2 (oxidative fading;
//     1/100)
//     LITM + O2 -> CO2 + WTRV (burning; 1/50 >500 K)
// Deliberate non-reactions: BASE/KOH/CALH/SODC/
// AMMO (stays blue — the point), WATR/BRIN
// (neutral; tincture dissolution not modelled).
// Parcel note: the acid particle is spent to SALT/
// WATR, so indication costs one parcel — a real
// drop of indicator consumes negligible acid.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LITM()
{
	Identifier = "DEFAULT_PT_LITM";
	Name = "LITM";
	Colour = 0x3A4FB0_rgb;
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

	Flammable = 15;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 22;

	HeatConduct = 1;
	Description = "Blue litmus indicator (alkaline form). Acids turn it red (LITR); alkali leaves it blue; bleach destroys it.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH powder so decomposition gates in update()
	// are reachable (pigments/dyes decompose or
	// sublime rather than melting cleanly).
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
				// LITM + ACID -> LITR + SALT (acid turns litmus red)
				if (rt==PT_ACID && sim->rng.chance(1, 10))
				{
					//@ LITM + ACID -> LITR + SALT (acid turns litmus red)
					sim->part_change_type(i,x,y,PT_LITR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LITM + HSO4 -> LITR + SALT (acid turns litmus red)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 10))
				{
					//@ LITM + HSO4 -> LITR + SALT (acid turns litmus red)
					sim->part_change_type(i,x,y,PT_LITR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LITM + HNO3 -> LITR + SALT (acid turns litmus red)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 20))
				{
					//@ LITM + HNO3 -> LITR + SALT (acid turns litmus red)
					sim->part_change_type(i,x,y,PT_LITR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LITM + ACOH -> LITR + WATR (weak acid turns litmus red)
				else if (rt==PT_ACOH && sim->rng.chance(1, 50))
				{
					//@ LITM + ACOH -> LITR + WATR (weak acid turns litmus red)
					sim->part_change_type(i,x,y,PT_LITR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LITM + CITR -> LITR + WATR (citric acid turns litmus red)
				else if (rt==PT_CITR && sim->rng.chance(1, 100))
				{
					//@ LITM + CITR -> LITR + WATR (citric acid turns litmus red)
					sim->part_change_type(i,x,y,PT_LITR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LITM + BLEA -> ASH + SALT (bleach destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ LITM + BLEA -> ASH + SALT (bleach destruction)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LITM + OZON -> ASH + O2 (ozone fading)
				else if (rt==PT_OZON && sim->rng.chance(1, 100))
				{
					//@ LITM + OZON -> ASH + O2 (ozone fading)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// LITM + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ LITM + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
