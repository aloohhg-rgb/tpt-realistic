#include "simulation/ElementCommon.h"
// APAT - apatite powder, fluorapatite Ca5(PO4)3F,
// phosphate rock. Density ~3.2 g/cm3, cp ~0.8 J/g/K
// approx. (CRC Handbook; mineral references). ITH.
// Water does nothing (why rock phosphate is a slow,
// acid-soil fertiliser); strong acid acidulates it to
// superphosphate, carbon at furnace heat reduces it to
// elemental PHOS. Also the end state of phosphate
// fixation when soluble fertiliser meets lime.
// Reactions:
//     APAT + HSO4 -> SSPH + GYPS (wet-process acidulation to superphosphate); 1/50
//     APAT + PHAC -> SSPH + WATR (triple-superphosphate route); 1/100
//     APAT + ACID -> PHAC + SALT (hydrochloric dissolution); 1/100
//     APAT + HNO3 -> PHAC + SALT (nitrophosphate route); 1/50
//     APAT + ACOH -> SSPH + CO2 (weak-acid slow dissolution); 1/500
//     APAT + COAL -> PHOS + CMON (furnace reduction to phosphorus (silica compressed out)); 1/100 above 900 K
//     APAT + HUMS -> SSPH + ASH (humic-acid weathering in soil); 1/500
//     APAT + PLNT -> WATR + 2xPLNT (root-acid uptake, very slow, plant sprouts); 1/500

static int update(UPDATE_FUNC_ARGS);

void Element::Element_APAT()
{
	Identifier = "DEFAULT_PT_APAT";
	Name = "APAT";
	Colour = 0x8A7A5A_rgb;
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

	Weight = 64;

	HeatConduct = 1;
	Description = "Apatite phosphate rock. Near-insoluble in water; acidulation makes superphosphate, furnace reduction makes phosphorus.";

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
				// APAT + HSO4 -> SSPH + GYPS (wet-process acidulation to superphosphate)
				if (rt==PT_HSO4 && sim->rng.chance(1, 50))
				{
					//@ APAT + HSO4 -> SSPH + GYPS (wet-process acidulation to superphosphate)
					sim->part_change_type(i,x,y,PT_SSPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_GYPS);
					return 0;
				}
				// APAT + PHAC -> SSPH + WATR (triple-superphosphate route)
				else if (rt==PT_PHAC && sim->rng.chance(1, 100))
				{
					//@ APAT + PHAC -> SSPH + WATR (triple-superphosphate route)
					sim->part_change_type(i,x,y,PT_SSPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_WATR);
					return 0;
				}
				// APAT + ACID -> PHAC + SALT (hydrochloric dissolution)
				else if (rt==PT_ACID && sim->rng.chance(1, 100))
				{
					//@ APAT + ACID -> PHAC + SALT (hydrochloric dissolution)
					sim->part_change_type(i,x,y,PT_PHAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// APAT + HNO3 -> PHAC + SALT (nitrophosphate route)
				else if (rt==PT_HNO3 && sim->rng.chance(1, 50))
				{
					//@ APAT + HNO3 -> PHAC + SALT (nitrophosphate route)
					sim->part_change_type(i,x,y,PT_PHAC);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_SALT);
					return 0;
				}
				// APAT + ACOH -> SSPH + CO2 (weak-acid slow dissolution)
				else if (rt==PT_ACOH && sim->rng.chance(1, 500))
				{
					//@ APAT + ACOH -> SSPH + CO2 (weak-acid slow dissolution)
					sim->part_change_type(i,x,y,PT_SSPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
					return 0;
				}
				// APAT + COAL -> PHOS + CMON (furnace reduction to phosphorus (silica compressed out))
				else if (rt==PT_COAL && parts[i].temp > 900.15f && sim->rng.chance(1, 100))
				{
					//@ APAT + COAL -> PHOS + CMON (furnace reduction to phosphorus (silica compressed out))
					sim->part_change_type(i,x,y,PT_PHOS);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_CMON);
					return 0;
				}
				// APAT + HUMS -> SSPH + ASH (humic-acid weathering in soil)
				else if (rt==PT_HUMS && sim->rng.chance(1, 500))
				{
					//@ APAT + HUMS -> SSPH + ASH (humic-acid weathering in soil)
					sim->part_change_type(i,x,y,PT_SSPH);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
					return 0;
				}
				// APAT + PLNT -> WATR + 2xPLNT (root-acid uptake, very slow, plant sprouts)
				else if (rt==PT_PLNT && sim->rng.chance(1, 500))
				{
					//@ APAT + PLNT -> WATR + 2xPLNT (root-acid uptake, very slow, plant sprouts)
					for (auto gx = -1; gx <= 1; gx++)
					{
						for (auto gy = -1; gy <= 1; gy++)
						{
							if ((gx || gy) && !pmap[y+gy][x+gx])
							{
								auto np = sim->create_part(-1, x+gx, y+gy, PT_PLNT);
								if (np >= 0)
								{
									parts[np].life = 0;
									parts[np].ctype = parts[ID(r)].ctype;
								}
								sim->part_change_type(i,x,y,PT_WATR);
								return 0;
							}
						}
					}
				}
			}
		}
	}
	return 0;
}
