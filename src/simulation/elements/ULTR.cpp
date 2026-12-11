#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// ULTR — ultramarine, sodium aluminosilicate
// sulfide Na8-10Al6Si6O24S2-4; natural form is
// ground lapis lazuli, synthetic form fired from
// kaolin, soda ash and sulfur (1828).
//
// Real properties: density ~2.35 g/cm3, cp ~0.9
// J/g/K, k ~0.5 W/m/K powder-effective (pigment
// references; CRC Handbook). The blue chromophore
// is the sulfide radical anion in a zeolite-like
// cage: stable to alkali (fresco pigment) and heat,
// but acid collapses the cage and releases H2S —
// the classic ultramarine failure. Formed by
// firing KAOL with SODC (KAOL.cpp, sulfur
// compressed out) or seeded as lapis:
//     ULTR + ACID -> ASH + H2S (acid destruction,
//     silicate residue as ASH; 1/20)
//     ULTR + HSO4 -> SALT + SO2 (oxidising acid;
//     1/20)
//     ULTR + ACOH -> ASH + H2S (even vinegar attacks
//     it, slowly; 1/200)
//     ULTR (self) -> ASH + SO2 spawn (thermal
//     breakdown of the chromophore; 1/100 >1100 K)
//     ULTR + O2 -> ASH + SO2 (roasting; 1/100 >900 K)
//     ULTR + BLEA -> ASH + SALT (oxidative fading;
//     1/200)
//     ULTR + PERM -> ASH + SALT (permanganate
//     oxidation; 1/100)
// Deliberate non-reactions: BASE/KOH/CALH (alkali-
// fast — why it suits fresco), WATR/BRIN/FATT.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_ULTR()
{
	Identifier = "DEFAULT_PT_ULTR";
	Name = "ULTR";
	Colour = 0x1E3FAE_rgb;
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

	Weight = 35;

	HeatConduct = 1;
	Description = "Ultramarine blue pigment. Alkali-fast fresco blue, but acid destroys it releasing hydrogen sulfide.";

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
	if (parts[i].temp > 1100.15f && sim->rng.chance(1, 100))
	{
		//@ ULTR -> ASH + SO2 (thermal breakdown)
		sim->part_change_type(i,x,y,PT_ASH);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto rx = sim->rng.between(-1, 1);
			auto ry = sim->rng.between(-1, 1);
			if ((rx || ry) && !sim->pmap[y+ry][x+rx])
			{
				sim->create_part(-1, x+rx, y+ry, PT_SO2);
				break;
			}
		}
		return 0;
	}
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
				// ULTR + ACID -> ASH + H2S (acid destruction)
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ ULTR + ACID -> ASH + H2S (acid destruction)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// ULTR + HSO4 -> SALT + SO2 (oxidising acid destruction)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ ULTR + HSO4 -> SALT + SO2 (oxidising acid destruction)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// ULTR + ACOH -> ASH + H2S (weak-acid attack)
				else if (rt==PT_ACOH && sim->rng.chance(1, 200))
				{
					//@ ULTR + ACOH -> ASH + H2S (weak-acid attack)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_H2S);
					return 0;
				}
				// ULTR + O2 -> ASH + SO2 (roasting)
				else if (rt==PT_O2 && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ ULTR + O2 -> ASH + SO2 (roasting)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SO2);
					return 0;
				}
				// ULTR + BLEA -> ASH + SALT (oxidative fading)
				else if (rt==PT_BLEA && sim->rng.chance(1, 200))
				{
					//@ ULTR + BLEA -> ASH + SALT (oxidative fading)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// ULTR + PERM -> ASH + SALT (permanganate oxidation)
				else if (rt==PT_PERM && sim->rng.chance(1, 100))
				{
					//@ ULTR + PERM -> ASH + SALT (permanganate oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
			}
		}
	}
	return 0;
}
