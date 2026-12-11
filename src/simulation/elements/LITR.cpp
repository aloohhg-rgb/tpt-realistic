#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// LITR — red litmus, the acid form of LITM;
// transition pH ~4.5-8.3.
//
// Real properties: as LITM (organic dye carrier,
// density ~1.3 g/cm3, cp ~1.3 J/g/K). The reversible
// half of the indicator pair: strong alkali flips
// it back blue fast, weak alkali (limewater CALH,
// washing soda SODC, ammonia vapour AMMO — the
// classic ammonia test) slower, while acid, water
// and brine leave it red. Only formed from LITM
// by acid (LITM.cpp) or seeded:
//     LITR + BASE -> LITM + SALT (alkali turns it
//     blue; 1/10)
//     LITR + KOH -> LITM + SALT (1/10)
//     LITR + CALH -> LITM + SALT (limewater; 1/20)
//     LITR + SODC -> LITM + CO2 (washing soda, CO2
//     from carbonate meeting acid form; 1/50)
//     LITR + AMMO -> LITM + WATR (ammonia vapour
//     test; 1/50)
//     LITR + BLEA -> ASH + SALT (destroyed, not
//     flipped; 1/20)
//     LITR + OZON -> ASH + O2 (fading; 1/100)
//     LITR + O2 -> CO2 + WTRV (burning; 1/50 >500 K)
// Deliberate non-reactions: ACID/HSO4/HNO3/ACOH/
// CITR (stays red — the point), WATR/BRIN.
// Loop: LITM<->LITR spends an acid then an alkali
// parcel per flip; bleach ends the cycle.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_LITR()
{
	Identifier = "DEFAULT_PT_LITR";
	Name = "LITR";
	Colour = 0xC03028_rgb;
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
	Description = "Red litmus indicator (acid form). Alkali turns it blue (LITM); acid leaves it red; bleach destroys it.";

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
				// LITR + BASE -> LITM + SALT (alkali turns litmus blue)
				if (rt==PT_BASE && sim->rng.chance(1, 10))
				{
					//@ LITR + BASE -> LITM + SALT (alkali turns litmus blue)
					sim->part_change_type(i,x,y,PT_LITM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LITR + KOH -> LITM + SALT (alkali turns litmus blue)
				else if (rt==PT_KOH && sim->rng.chance(1, 10))
				{
					//@ LITR + KOH -> LITM + SALT (alkali turns litmus blue)
					sim->part_change_type(i,x,y,PT_LITM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LITR + CALH -> LITM + SALT (limewater turns litmus blue)
				else if (rt==PT_CALH && sim->rng.chance(1, 20))
				{
					//@ LITR + CALH -> LITM + SALT (limewater turns litmus blue)
					sim->part_change_type(i,x,y,PT_LITM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LITR + SODC -> LITM + CO2 (washing soda turns litmus blue)
				else if (rt==PT_SODC && sim->rng.chance(1, 50))
				{
					//@ LITR + SODC -> LITM + CO2 (washing soda turns litmus blue)
					sim->part_change_type(i,x,y,PT_LITM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// LITR + AMMO -> LITM + WATR (ammonia turns litmus blue)
				else if (rt==PT_AMMO && sim->rng.chance(1, 50))
				{
					//@ LITR + AMMO -> LITM + WATR (ammonia turns litmus blue)
					sim->part_change_type(i,x,y,PT_LITM);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// LITR + BLEA -> ASH + SALT (bleach destruction)
				else if (rt==PT_BLEA && sim->rng.chance(1, 20))
				{
					//@ LITR + BLEA -> ASH + SALT (bleach destruction)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// LITR + OZON -> ASH + O2 (ozone fading)
				else if (rt==PT_OZON && sim->rng.chance(1, 100))
				{
					//@ LITR + OZON -> ASH + O2 (ozone fading)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// LITR + O2 -> CO2 + WTRV (burning)
				else if (rt==PT_O2 && parts[i].temp > 500.15f && sim->rng.chance(1, 50))
				{
					//@ LITR + O2 -> CO2 + WTRV (burning)
					sim->part_change_type(i,x,y,PT_CO2);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
			}
		}
	}
	return 0;
}
