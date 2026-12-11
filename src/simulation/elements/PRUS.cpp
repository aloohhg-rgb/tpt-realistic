#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
// PRUS — Prussian blue powder, ferric
// ferrocyanide Fe4[Fe(CN)6]3, the cyanotype and
// blueprint pigment. Density ~1.8 g/cm3 (hydrated
// pigment), cp ~0.9 J/g/K approx., decomposes
// above ~200 C (pigment references; CRC). Its
// identity is inverted versus ULTR (v0.20): acid
// and daylight leave it alone, alkali destroys it
// to brown iron(III) hydroxide (OCHR proxy) —
// which is why cyanotypes are never washed in
// alkaline water. Formed by the historical
// blood-and-potash route compressed (LETH + POTA
// hot, LETH.cpp; ferrocyanide intermediate and
// iron salt compressed out):
//     PRUS + BASE -> OCHR + SALT (alkali
//     destruction; 1/20)
//     PRUS + KOH -> OCHR + SALT (1/20)
//     PRUS + SODC -> OCHR + CO2 (weak alkali,
//     slow; 1/200)
//     PRUS + BLEA -> ASH + SALT (bleach fading;
//     1/50)
//     PRUS + OZON -> ASH + O2 (ozone fading; 1/200)
//     PRUS + PERM -> ASH + ASH (permanganate
//     oxidation; 1/100)
//     PRUS + HQON -> ASH + ASH (reduction to
//     Prussian white proxy; 1/200)
//     PRUS (self) -> HEMA + CO2 spawn (thermal
//     decomposition; 1/50 above 600 K)
// Deliberate non-reactions: ACID/HSO4 (acid-fast),
// daylight (light-fast — the cyanotype point),
// WATR.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_PRUS()
{
	Identifier = "DEFAULT_PT_PRUS";
	Name = "PRUS";
	Colour = 0x1B3A8C_rgb;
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

	Weight = 30;

	HeatConduct = 1;
	Description = "Prussian blue. Cyanotype pigment: acid-fast and light-fast, but alkali destroys it to brown iron hydroxide.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the decomposition/photolysis gates in
	// update() are reachable (no clean melt modelled
	// for photographic salts/proteins; v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// PRUS -> HEMA + CO2 (thermal decomposition)
	if (parts[i].temp > 600.15f && sim->rng.chance(1, 50))
	{
		//@ PRUS -> HEMA + CO2 (thermal decomposition)
		sim->part_change_type(i,x,y,PT_HEMA);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_CO2);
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
				// PRUS + BASE -> OCHR + SALT (alkali destruction)
				if (rt==PT_BASE && sim->rng.chance(1, 20))
				{
					//@ PRUS + BASE -> OCHR + SALT (alkali destruction)
					sim->part_change_type(i,x,y,PT_OCHR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PRUS + KOH -> OCHR + SALT (alkali destruction)
				else if (rt==PT_KOH && sim->rng.chance(1, 20))
				{
					//@ PRUS + KOH -> OCHR + SALT (alkali destruction)
					sim->part_change_type(i,x,y,PT_OCHR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PRUS + SODC -> OCHR + CO2 (weak alkali, slow)
				else if (rt==PT_SODC && sim->rng.chance(1, 200))
				{
					//@ PRUS + SODC -> OCHR + CO2 (weak alkali, slow)
					sim->part_change_type(i,x,y,PT_OCHR);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// PRUS + BLEA -> ASH + SALT (bleach fading)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ PRUS + BLEA -> ASH + SALT (bleach fading)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// PRUS + OZON -> ASH + O2 (ozone fading)
				else if (rt==PT_OZON && sim->rng.chance(1, 200))
				{
					//@ PRUS + OZON -> ASH + O2 (ozone fading)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				// PRUS + PERM -> ASH + ASH (oxidation)
				else if (rt==PT_PERM && sim->rng.chance(1, 100))
				{
					//@ PRUS + PERM -> ASH + ASH (oxidation)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// PRUS + HQON -> ASH + ASH (reduction to white proxy)
				else if (rt==PT_HQON && sim->rng.chance(1, 200))
				{
					//@ PRUS + HQON -> ASH + ASH (reduction to white proxy)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
			}
		}
	}
	return 0;
}
