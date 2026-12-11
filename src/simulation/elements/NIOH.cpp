#include "simulation/ElementCommon.h"
// NIOH - nickel(II) hydroxide powder (Ni(OH)2), the
// NiMH/NiCd positive-electrode material. Density ~4.1
// g/cm3, cp ~0.9 J/g/K approx., dehydrates to NiO above
// ~230 C (CRC Handbook; battery-materials references).
// ITH. Formed by slow alkaline corrosion of NICK in BASE
// (NICK.cpp) - the charged NiOOH state is the ASH proxy
// in the bleach/peroxide oxidations below.
// Reactions:
//     NIOH -> ASH + WTRV (dehydration to NiO proxy); 1/100 above 550 K
//     NIOH + ACID -> SALT + WATR (acid dissolution); 1/20
//     NIOH + HSO4 -> SALT + WATR (sulfate dissolution); 1/20
//     NIOH + BLEA -> ASH + SALT (oxidation to NiOOH proxy, charging); 1/50
//     NIOH + HPOX -> ASH + WATR (peroxide oxidation to NiOOH proxy); 1/100
//     NIOH + H2 -> NICK + WTRV (hydrogen reduction); 1/100 above 450 K
//     NIOH + COAL -> NICK + CO2 (carbothermal reduction); 1/50 above 700 K
//     NIOH + AMMO -> SALT + WATR (ammine complex, deep blue); 1/50

static int update(UPDATE_FUNC_ARGS);

void Element::Element_NIOH()
{
	Identifier = "DEFAULT_PT_NIOH";
	Name = "NIOH";
	Colour = 0x7FA86B_rgb;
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

	Weight = 41;

	HeatConduct = 1;
	Description = "Nickel hydroxide, NiMH/NiCd cathode material. Dehydrates to nickel oxide when hot; dissolves in acid and ammonia.";

	Properties = TYPE_PART | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	// ITH so the hot gates in update() are reachable (v0.20 rule).
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 550.15f && sim->rng.chance(1, 100))
	{
		//@ NIOH -> ASH + WTRV (dehydration to NiO proxy)
		sim->part_change_type(i,x,y,PT_ASH);
		for (auto tries = 0; tries < 4; tries++)
		{
			auto srx = sim->rng.between(-1, 1);
			auto sry = sim->rng.between(-1, 1);
			if ((srx || sry) && !sim->pmap[y+sry][x+srx])
			{
				sim->create_part(-1, x+srx, y+sry, PT_WTRV);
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
				// NIOH + ACID -> SALT + WATR (acid dissolution)
				if (rt==PT_ACID && sim->rng.chance(1, 20))
				{
					//@ NIOH + ACID -> SALT + WATR (acid dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// NIOH + HSO4 -> SALT + WATR (sulfate dissolution)
				else if (rt==PT_HSO4 && sim->rng.chance(1, 20))
				{
					//@ NIOH + HSO4 -> SALT + WATR (sulfate dissolution)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// NIOH + BLEA -> ASH + SALT (oxidation to NiOOH proxy, charging)
				else if (rt==PT_BLEA && sim->rng.chance(1, 50))
				{
					//@ NIOH + BLEA -> ASH + SALT (oxidation to NiOOH proxy, charging)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// NIOH + HPOX -> ASH + WATR (peroxide oxidation to NiOOH proxy)
				else if (rt==PT_HPOX && sim->rng.chance(1, 100))
				{
					//@ NIOH + HPOX -> ASH + WATR (peroxide oxidation to NiOOH proxy)
					sim->part_change_type(i,x,y,PT_ASH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// NIOH + H2 -> NICK + WTRV (hydrogen reduction)
				else if (rt==PT_H2 && parts[i].temp > 450.15f && sim->rng.chance(1, 100))
				{
					//@ NIOH + H2 -> NICK + WTRV (hydrogen reduction)
					sim->part_change_type(i,x,y,PT_NICK);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WTRV);
					return 0;
				}
				// NIOH + COAL -> NICK + CO2 (carbothermal reduction)
				else if (rt==PT_COAL && parts[i].temp > 700.15f && sim->rng.chance(1, 50))
				{
					//@ NIOH + COAL -> NICK + CO2 (carbothermal reduction)
					sim->part_change_type(i,x,y,PT_NICK);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// NIOH + AMMO -> SALT + WATR (ammine complex, deep blue)
				else if (rt==PT_AMMO && sim->rng.chance(1, 50))
				{
					//@ NIOH + AMMO -> SALT + WATR (ammine complex, deep blue)
					sim->part_change_type(i,x,y,PT_SALT);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
			}
		}
	}
	return 0;
}
