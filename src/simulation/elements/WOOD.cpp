#include "simulation/ElementCommon.h"
#include <algorithm>

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);

void Element::Element_WOOD()
{
	Identifier = "DEFAULT_PT_WOOD";
	Name = "WOOD";
	Colour = 0xC0A040_rgb;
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

	Flammable = 20;
	Explosive = 0;
	Meltable = 0;
	Hardness = 16;

	Weight = 100;

	HeatConduct = 164;
	Description = "Wood, flammable.";

	Properties = TYPE_SOLID | PROP_NEUTPENETRATE;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 873.0f;
	HighTemperatureTransition = PT_FIRE; //@ WOOD -> FIRE

	Update = &update;
	Graphics = &graphics;
}

static int update(UPDATE_FUNC_ARGS)
{
	if (parts[i].temp > 450 && parts[i].temp > parts[i].tmp)
		parts[i].tmp = (int)parts[i].temp;

	if (parts[i].temp > 773.0f && sim->pv[y/CELL][x/CELL] <= -10.0f)
	{
		float temp = parts[i].temp;
		//@ WOOD -> BCOL
		sim->create_part(i, x, y, PT_BCOL);
		parts[i].temp = temp;
	}

	// Autoignition [F1]: dry wood pyrolyses and catches fire around 300 C
	// (573 K) without any flame touching it, provided oxygen is available
	// (not a near-vacuum). Below the engine's 873 K WOOD -> FIRE
	// transition, so hot wood near lava or a heater can now catch fire on
	// its own instead of waiting for a flame particle to touch it.
	// (Charcoal formation above is unchanged; the rest of wood chemistry
	// belongs to Area 4.)
	if (parts[i].temp > 600.0f && sim->pv[y/CELL][x/CELL] > -5.0f && sim->rng.chance(1, 200))
	{
		//@ WOOD -> FIRE (autoignition)
		sim->part_change_type(i, x, y, PT_FIRE);
		parts[i].life = sim->rng.between(180, 259);
		parts[i].tmp = parts[i].ctype = 0;
	}

	// v0.26: steam distillation of turpentine from pine
	// wood; spent wood is sawdust, steam condenses as
	// pinene oil. Capped below 400 K so the PINN product
	// survives (self gate 410 K, GAS at 429 K).
	if (parts[i].temp < 400.15f)
	{
		for (auto rx = -1; rx <= 1; rx++)
		{
			for (auto ry = -1; ry <= 1; ry++)
			{
				if (rx || ry)
				{
					auto r = pmap[y+ry][x+rx];
					if (r && TYP(r)==PT_WTRV && sim->rng.chance(1, 200))
					{
						//@ WOOD + WTRV -> SAWD + PINN (steam distillation of turpentine)
						sim->part_change_type(i,x,y,PT_SAWD);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_PINN);
						return 0;
					}
				}
			}
		}
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	float maxtemp = std::max((float)cpart->tmp, cpart->temp);
	if (maxtemp > 400)
	{
		*colr -= (int)restrict_flt((maxtemp-400)/3,0,172);
		*colg -= (int)restrict_flt((maxtemp-400)/4,0,140);
		*colb -= (int)restrict_flt((maxtemp-400)/20,0,44);
	}
	if (maxtemp < 273)
	{
		*colr -= (int)restrict_flt((273-maxtemp)/5,0,40);
		*colg += (int)restrict_flt((273-maxtemp)/4,0,40);
		*colb += (int)restrict_flt((273-maxtemp)/1.5,0,150);
	}
	return 0;
}
