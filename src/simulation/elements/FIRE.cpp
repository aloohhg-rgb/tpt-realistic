#include "simulation/ElementCommon.h"
#include "simulation/RealisticLiquids.h" // Area 1: lava viscosity drag
#include "simulation/Air.h" // v0.5: continuous O2 field (Air::O2At / AddO2) for the flame starvation check
#include "FIRE.h"
#include <algorithm>

static int updateLegacy(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_FIRE()
{
	Identifier = "DEFAULT_PT_FIRE";
	Name = "FIRE";
	Colour = 0xFF1000_rgb;
	MenuVisible = 1;
	MenuSection = SC_EXPLOSIVE;
	Enabled = 1;

	Advection = 0.9f;
	AirDrag = 0.04f * CFDS;
	AirLoss = 0.97f;
	Loss = 0.20f;
	Collision = 0.0f;
	Gravity = -0.1f;
	Diffusion = 0.00f;
	HotAir = 0.001f  * CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 2;

	DefaultProperties.temp = R_TEMP + 400.0f + 273.15f;
	HeatConduct = 88;
	Description = "Ignites flammable materials. Heats air.";

	Properties = TYPE_GAS|PROP_LIFE_DEC|PROP_LIFE_KILL;
	CarriesTypeIn = 1U << FIELD_CTYPE;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 2773.0f;
	HighTemperatureTransition = PT_PLSM; //@ FIRE -> PLSM

	Update = &Element_FIRE_update;
	Graphics = &graphics;
	Create = &create;
}

int Element_FIRE_update(UPDATE_FUNC_ARGS)
{
	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;
	int t = parts[i].type;
	switch (t)
	{
	case PT_PLSM:
		if (parts[i].life <=1)
		{
			if (parts[i].ctype == PT_NBLE)
			{
				//@ PLSM(NBLE) -> NBLE
				sim->part_change_type(i,x,y,PT_NBLE);
				parts[i].life = 0;
			}
			else if ((parts[i].tmp&0x3) == 3)
			{
				//@ PLSM + O2 + H2 -> WTRV(FIRE)
				sim->part_change_type(i,x,y,PT_WTRV);
				parts[i].life = 0;
				parts[i].ctype = PT_FIRE;
			}
		}
		break;
	case PT_FIRE:
		if (parts[i].life <=1)
		{
			if ((parts[i].tmp&0x3) == 3)
			{
				//@ FIRE + O2 + H2 -> WTRV(FIRE)
				sim->part_change_type(i,x,y,PT_WTRV);
				parts[i].life = 0;
				parts[i].ctype = PT_FIRE;
			}
			else
			{
				// v0.4 (RealisticChemistry.h, section 24): a flame
				// that came from fuel leaves a solid residue
				// instead of vanishing into smoke — wood/plant ->
				// ash (1/20), oil/gunpowder -> soot (1/30). The
				// probabilities are low on purpose: most of the
				// fuel still becomes smoke and gas, so a fire does
				// not drown in its own ash. The fuel type is the
				// ctype recorded at ignition. Cold flames with
				// ctype 0 (lit directly, or by another path) leave
				// no residue here; hot ones are covered by the v0.5
				// ember branch below. The dying FIRE particle itself
				// becomes the residue (1:1); its temperature is
				// kept, so fresh ash is hot and cools naturally.
				// v0.5 (ember / auto-ignition gap): the third branch
				// below closes the bypass where a flame that dies
				// hot but carries no recorded fuel type never left
				// residue at all. Such a flame was lit by a path
				// that does not record the fuel: a SMKE ember
				// (SMKE.cpp sets ctype = 0 when it ignites fuel),
				// auto-ignition (GUNP at 673 K, WOOD at 873 K —
				// the element turns itself into FIRE with ctype 0),
				// a pressure explosion, the COAL slow burn, or
				// ACID + explosive -> 2xFIRE. Before v0.5 those
				// flames always became smoke, so lighting fuel with
				// an ember instead of a flame dodged the residue
				// path entirely. The fuel is unknown here, so the
				// residue type is a coin flip and the rate (1/40)
				// is lower than the fuel-known rates: most of the
				// fuel mass has already become smoke and gas by the
				// time a flame is dying hot. The roll only applies
				// at or above the 625 K ember threshold (the SMKE
				// re-ignition point); cold unknown-fuel flames
				// (temp < 625 K, e.g. user-placed FIRE) still leave
				// no residue, as in v0.4. THRM is not covered here
				// on purpose: thermite self-ignition at 1473 K
				// produces LAVA(THRM), not FIRE, and solidifies to
				// BMTL — molten iron is its residue, it needs no
				// air, and ash/soot does not apply.
				int residue = PT_NONE;
				if ((parts[i].ctype == PT_WOOD || parts[i].ctype == PT_PLNT) && sim->rng.chance(1, 20))
					residue = PT_ASH;
				else if ((parts[i].ctype == PT_OIL || parts[i].ctype == PT_GUNP) && sim->rng.chance(1, 30))
					residue = PT_SOOT;
				else if (parts[i].ctype == PT_NONE && parts[i].temp >= 625.0f && sim->rng.chance(1, 40))
					residue = sim->rng.chance(1, 2) ? PT_ASH : PT_SOOT;
				if (residue != PT_NONE)
				{
					sim->part_change_type(i,x,y,residue);
					parts[i].life = 0;
					parts[i].ctype = 0;
					parts[i].tmp = 0;
					parts[i].tmp2 = 0;
				}
				else if (parts[i].temp<625)
				{
					//@ FIRE -> SMKE
					sim->part_change_type(i,x,y,PT_SMKE);
					parts[i].life = sim->rng.between(250, 269);
					parts[i].ctype = 0;
				}
				else
				{
					// Ember: a hot flame (still >= 625 K) does not just vanish;
					// it collapses into glowing smoke just below smoke's
					// re-ignition point (SMKE -> FIRE at 625 K), so it does not
					// immediately re-ignite itself, but it can still set fuel
					// alight on contact (see the SMKE update function).
					sim->part_change_type(i,x,y,PT_SMKE);
					parts[i].life = sim->rng.between(200, 269);
					parts[i].temp = 600.0f;
					parts[i].ctype = 0;
				}
			}
		}
		break;
	case PT_LAVA: {
		// Temperature-dependent viscosity [L1]: hot lava flows, cooling
		// lava stiffens and crusts. Applied here because LAVA shares
		// FIRE's update function; compounds with the element Loss of 0.70.
		// (Solidification itself is unchanged: the engine turns lava to
		// STNE below 973 K in Simulation::TransitionPhase.)
		float lavaDrag = RealisticLiquids::LavaViscosityDrag(parts[i].temp);
		parts[i].vx *= lavaDrag;
		parts[i].vy *= lavaDrag;

		float pres = sim->pv[y / CELL][x / CELL];
		if (parts[i].ctype == PT_ROCK)
		{			
			if (pres <= -9)
			{
				//@ LAVA(ROCK) -> LAVA(STNE)
				parts[i].ctype = PT_STNE;
				break;
			}

			if (pres >= 25 && sim->rng.chance(1, 12500))
			{
				if (pres <= 50)
				{
					//@ LAVA(ROCK) -> LAVA(BRMT/CNCT)
					if (sim->rng.chance(1, 2))
						parts[i].ctype = PT_BRMT;
					else
						parts[i].ctype = PT_CNCT;
				}
				else if (pres <= 75)
				{
					//@ LAVA(ROCK) -> LAVA(GOLD/QRTZ)
					if (pres >= 73 || sim->rng.chance(1, 8))
						parts[i].ctype = PT_GOLD;
					else
						parts[i].ctype = PT_QRTZ;
				}
				else if (pres <= 100 && parts[i].temp >= 5000)
				{
					//@ LAVA(ROCK) -> LAVA(TTAN/IRON)
					if (sim->rng.chance(1, 5)) // 1 in 5 chance IRON to TTAN
						parts[i].ctype = PT_TTAN;
					else
						parts[i].ctype = PT_IRON;
				}
				else if (parts[i].temp >= 5000 && sim->rng.chance(1, 5))
				{
					//@ LAVA(ROCK) -> LAVA(URAN/PLUT/TUNG)
					if (sim->rng.chance(1, 5))
						parts[i].ctype = PT_URAN;
					else if (sim->rng.chance(1, 5))
						parts[i].ctype = PT_PLUT;
					else
						parts[i].ctype = PT_TUNG;
				}
			}
		}
		else if (parts[i].ctype == PT_GOLD && pres < -200.0f && parts[i].temp > elements[PT_PTNM].HighTemperature && sim->rng.chance(1, 20000))
		{
			//@ LAVA(GOLD) -> LAVA(PTNM)
			parts[i].ctype = PT_PTNM;
			sim->pv[y/CELL][x/CELL] += 2.0f;
		}
		else if ((parts[i].ctype == PT_STNE || !parts[i].ctype) && pres >= 30.0f && (parts[i].temp > elements[PT_ROCK].HighTemperature || pres < elements[PT_ROCK].HighPressure)) // Form ROCK with pressure, if it will stay molten or not immediately break
		{
			//@ LAVA -> LAVA(ROCK)
			parts[i].tmp2 = sim->rng.between(0, 10); // Provide tmp2 for color noise
			parts[i].ctype = PT_ROCK;
		}
		break;
	}
	default:
		break;
	}
	// Area 1: fuel / oxygen context for the flame, collected during the
	// neighbour scan below (only meaningful when t == PT_FIRE).
	bool nearFuel = false;
	bool nearO2 = false;
	for (auto rx = -2; rx <= 2; rx++)
	{
		for (auto ry = -2; ry <= 2; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				auto rt = TYP(r);

				// Track what the flame is burning in before any of the
				// branches below `continue` past this point.
				if (t == PT_FIRE)
				{
					if (rt == PT_O2)
						nearO2 = true;
					else if (elements[rt].Flammable)
						nearFuel = true;
				}

				//THRM burning
				if (rt==PT_THRM && (t==PT_FIRE || t==PT_PLSM || t==PT_LAVA))
				{
					//@ FIRE/PLSM/LAVA + THRM -> FIRE/PLSM/LAVA + LAVA(BMTL/THRM)
					if (sim->rng.chance(1, 500)) {
						sim->part_change_type(ID(r),x+rx,y+ry,PT_LAVA);
						parts[ID(r)].ctype = PT_BMTL;
						parts[ID(r)].temp = 3500.0f;
						sim->pv[(y+ry)/CELL][(x+rx)/CELL] += 50.0f;
					} else {
						sim->part_change_type(ID(r),x+rx,y+ry,PT_LAVA);
						parts[ID(r)].life = 400;
						parts[ID(r)].ctype = PT_THRM;
						parts[ID(r)].temp = 3500.0f;
						parts[ID(r)].tmp = 20;
					}
					continue;
				}

				if ((rt==PT_COAL) || (rt==PT_BCOL))
				{
					if ((t==PT_FIRE || t==PT_PLSM))
					{
						if (parts[ID(r)].life>100 && sim->rng.chance(1, 500))
						{
							parts[ID(r)].life = 99;
						}
					}
					else if (t==PT_LAVA)
					{
						//@ LAVA(IRON) + COAL/BCOL -> LAVA(METL)
						if (parts[i].ctype == PT_IRON && sim->rng.chance(1, 500))
						{
							parts[i].ctype = PT_METL;
							sim->kill_part(ID(r));
							continue;
						}
						//@ LAVA + COAL/BCOL -> LAVA(SLCN)
						if ((parts[i].ctype == PT_STNE || parts[i].ctype == PT_NONE) && sim->rng.chance(1, 60))
						{
							parts[i].ctype = PT_SLCN;
							sim->kill_part(ID(r));
							continue;
						}
					}
				}

				if (t == PT_LAVA)
				{
					//@ LAVA(QRTZ) + LAVA(CLST) -> 2xLAVA(CRMC)
					if (parts[i].ctype == PT_QRTZ && rt == PT_LAVA && parts[ID(r)].ctype == PT_CLST)
					{
						float pres = std::max(sim->pv[y/CELL][x/CELL]*10.0f, 0.0f);
						if (parts[i].temp >= pres+elements[PT_CRMC].HighTemperature+50.0f)
						{
							parts[i].ctype = PT_CRMC;
							parts[ID(r)].ctype = PT_CRMC;
						}
					}
					else if (rt == PT_O2 && parts[i].ctype == PT_SLCN)
					{
						//@ LAVA(SLCN) + O2 -> LAVA(SAND/CLST/PQRT/STNE)
						switch (sim->rng.between(0, 2))
						{
						case 0:
							parts[i].ctype = PT_SAND;
							break;

						case 1:
							parts[i].ctype = PT_CLST;
							// avoid creating CRMC.
							if (parts[i].temp >= elements[PT_PQRT].HighTemperature * 3)
							{
								parts[i].ctype = PT_PQRT;
							}
							break;

						case 2:
							parts[i].ctype = PT_STNE;
							break;
						}
						parts[i].tmp = 0;
						sim->kill_part(ID(r));
						continue;
					}
					else if (rt == PT_LAVA && (parts[ID(r)].ctype == PT_METL || parts[ID(r)].ctype == PT_BMTL) && parts[i].ctype == PT_SLCN)
					{
						//@ LAVA(SLCN) + LAVA(METL/BMTL) -> LAVA(NSCN) + LAVA(PSCN)
						parts[i].tmp = 0;
						parts[i].ctype = PT_NSCN;
						parts[ID(r)].ctype = PT_PSCN;
					}
					else if (parts[i].ctype == PT_SLCN && rt == PT_LAVA && parts[ID(r)].ctype == PT_SALT)
					{
						//@ LAVA(SLCN) + LAVA(SALT) -> LAVA(LITH)
						if (parts[i].temp > elements[PT_LITH].HighTemperature && sim->rng.chance(1, 1000))
						{
							parts[i].ctype = PT_LITH;
							parts[i].tmp = 0;
							parts[i].tmp2 = 0;
							parts[i].life = 0;

							sim->kill_part(ID(r));
							continue;
						}
					}
					else if (rt == PT_HEAC && parts[i].ctype == PT_HEAC)
					{
						if (parts[ID(r)].temp > elements[PT_HEAC].HighTemperature)
						{
							sim->part_change_type(ID(r), x+rx, y+ry, PT_LAVA);
							parts[ID(r)].ctype = PT_HEAC;
						}
					}
					else if (parts[i].ctype == PT_ROCK && rt == PT_LAVA && parts[ID(r)].ctype == PT_GOLD && parts[ID(r)].tmp == 0 &&
						sim->pv[y / CELL][x / CELL] >= 50 && sim->rng.chance(1, 10000)) // Produce GOLD veins/clusters
					{
						//@ LAVA(ROCK) + LAVA(GOLD) -> 2xLAVA(GOLD)
						parts[i].ctype = PT_GOLD;
						if (rx > 1 || rx < -1) // Trend veins vertical
							parts[i].tmp = 1;
					}
					else if (parts[i].ctype == PT_SALT && rt == PT_GLAS && parts[ID(r)].life < 234 * 120)
					{
						parts[ID(r)].life++;
					}
				}

				if ((surround_space || elements[rt].Explosive) &&
				    elements[rt].Flammable && sim->rng.chance(int(elements[rt].Flammable + (sim->pv[(y+ry)/CELL][(x+rx)/CELL] * 10.0f)), 1000) &&
				    //exceptions, t is the thing causing the spark and rt is what's burning
				    (t != PT_SPRK || (rt != PT_RBDM && rt != PT_LRBD && rt != PT_INSL)) &&
				    (t != PT_PHOT || rt != PT_INSL) &&
				    (rt != PT_SPNG || parts[ID(r)].life == 0))
				{
					sim->part_change_type(ID(r), x+rx, y+ry, PT_FIRE);
					parts[ID(r)].temp = restrict_flt(elements[PT_FIRE].DefaultProperties.temp + (elements[rt].Flammable/2), MIN_TEMP, MAX_TEMP);
					parts[ID(r)].life = sim->rng.between(180, 259);
					parts[ID(r)].tmp = 0;
					// v0.4 (RealisticChemistry.h, section 24):
					// remember what fuel this flame came from, so
					// the dying flame can leave the right solid
					// residue (wood/plant -> ash, oil/gunpowder ->
					// soot). FIRE already carries ctype in saves
					// (CarriesTypeIn includes FIELD_CTYPE) and
					// nothing reads a FIRE particle's ctype, so
					// this is free storage. Fuel ignited by other
					// paths (SMKE embers, pressure explosions,
					// auto-ignition) keeps ctype 0 and leaves no
					// residue.
					parts[ID(r)].ctype = rt;
					if (elements[rt].Explosive)
						sim->pv[y/CELL][x/CELL] += 0.25f * CFDS;
				}
			}
		}
	}
	// Guard on parts[i].type: the PT_FIRE case above may already have turned
	// this particle into SMKE (ember) or WTRV, in which case there is no
	// flame left to starve or feed.
	if (t == PT_FIRE && parts[i].type == PT_FIRE)
	{
		// Realistic burn: a flame needs fuel and oxygen, and its
		// temperature falls off with distance from fuel.
		// - Detached from fuel (no flammable neighbour in radius 2): the
		//   flame cools towards ~400 K and burns out one extra life/frame.
		// - Oxygen nearby (O2 particles): the flame is fed, occasionally
		//   gaining a life back. Ambient air is still implicit — a fire in
		//   plain air burns normally; only a near-vacuum suffocates it.
		// - Near-vacuum (pressure below -20) with no O2 around: the flame
		//   is starved and dies two extra life/frame.
		// - v0.5 (continuous O2 field, Air.h): when no O2 particle is
		//   adjacent, the flame falls back on the background O2 field
		//   in its air cell. At or above Air::kO2StarveThreshold
		//   (0.05) the ambient air sustains a normal burn, so a fire
		//   in plain air behaves exactly as before — the field starts
		//   at ambient 0.21. Below the threshold the flame starves
		//   exactly like in near-vacuum (two extra life/frame). A
		//   flame that is actively burning fuel draws down the field
		//   in its cell (Air::kO2BurnDepletion per frame), so a
		//   sustained fire in a sealed room drains the room and
		//   suffocates, while diffusion + slow replenishment
		//   (Air::update_o2) keep open-air fires supplied. Particle
		//   O2 is still the primary reagent: nearO2 keeps its 1/30
		//   life bonus, and O2.cpp still consumes O2 particles next
		//   to a burning flame.
		// Note: WOOD/GUNP autoignition and the ignition chance itself are
		// unchanged; this only shapes how long a flame lasts once lit.
		float fieldO2 = sim->air->O2At(x / CELL, y / CELL);
		if (!nearFuel)
		{
			parts[i].temp = std::max(parts[i].temp - 4.0f, 400.0f);
			if (parts[i].life > 1)
				parts[i].life -= 1;
		}
		else if (nearO2 || fieldO2 >= Air::kO2StarveThreshold)
		{
			// Actively burning fuel: draw down the background O2
			// in this cell. Skipped when the field is already
			// below the starvation threshold — there is nothing
			// left to draw, and AddO2 would only clamp at 0.
			sim->air->AddO2(x / CELL, y / CELL, -Air::kO2BurnDepletion);
		}
		if (nearO2 && sim->rng.chance(1, 30))
			parts[i].life += 1;
		if (sim->pv[y / CELL][x / CELL] < -20.0f && !nearO2)
			parts[i].life -= 2;
		if (!nearO2 && fieldO2 < Air::kO2StarveThreshold)
			parts[i].life -= 2;
	}
	if (sim->legacy_enable && t!=PT_SPRK) // SPRK has no legacy reactions
		updateLegacy(UPDATE_FUNC_SUBCALL_ARGS);
	return 0;
}

static int updateLegacy(UPDATE_FUNC_ARGS)
{
	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;
	int t = parts[i].type;
	for (auto rx = -2; rx <= 2; rx++)
	{
		for (auto ry = -2; ry <= 2; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				if (sim->bmap[(y+ry)/CELL][(x+rx)/CELL] && sim->bmap[(y+ry)/CELL][(x+rx)/CELL]!=WL_STREAM)
					continue;
				auto rt = TYP(r);

				auto lpv = (int)sim->pv[(y+ry)/CELL][(x+rx)/CELL];
				if (lpv < 1) lpv = 1;
				if (elements[rt].Meltable &&
				        ((rt!=PT_RBDM && rt!=PT_LRBD) || t!=PT_SPRK)
				        && ((t!=PT_FIRE&&t!=PT_PLSM) || (rt!=PT_METL && rt!=PT_IRON && rt!=PT_ETRD && rt!=PT_PSCN && rt!=PT_NSCN && rt!=PT_NTCT && rt!=PT_PTCT && rt!=PT_BMTL && rt!=PT_BRMT && rt!=PT_SALT && rt!=PT_INWR))
				        && sim->rng.chance(elements[rt].Meltable*lpv, 1000))
				{
					if (t!=PT_LAVA || parts[i].life>0)
					{
						if (rt==PT_BRMT)
							parts[ID(r)].ctype = PT_BMTL;
						else if (rt==PT_SAND)
							parts[ID(r)].ctype = PT_GLAS;
						else
							parts[ID(r)].ctype = rt;
						sim->part_change_type(ID(r),x+rx,y+ry,PT_LAVA);
						parts[ID(r)].life = sim->rng.between(240, 359);
					}
					else
					{
						parts[i].life = 0;
						parts[i].ctype = PT_NONE;//rt;
						sim->part_change_type(i,x,y,(parts[i].ctype)?parts[i].ctype:PT_STNE);
						return 1;
					}
				}
				if (rt==PT_ICEI || rt==PT_SNOW)
				{
					sim->part_change_type(ID(r), x+rx, y+ry, PT_WATR);
					if (t==PT_FIRE)
					{
						sim->kill_part(i);
						return 1;
					}
					if (t==PT_LAVA)
					{
						parts[i].life = 0;
						sim->part_change_type(i,x,y,PT_STNE);
					}
				}
				if (rt==PT_WATR || rt==PT_DSTW || rt==PT_SLTW)
				{
					if (t==PT_LAVA)
					{
						// Lava quenching water boils it to steam instead of
						// deleting it: 1 LAVA + 1 WATR -> 1 STNE + 1 WTRV.
						// (Realistic fork: Area 4 open item, closed here.)
						// part_change_type keeps the particle's temperature,
						// so set it explicitly to freshly boiled steam,
						// well above WTRV's 371 K condensation point.
						if (!sim->part_change_type(ID(r), x+rx, y+ry, PT_WTRV))
							parts[ID(r)].temp = 450.0f;
					}
					else
						sim->kill_part(ID(r));
					if (t==PT_FIRE)
					{
						sim->kill_part(i);
						return 1;
					}
					if (t==PT_LAVA)
					{
						parts[i].life = 0;
						parts[i].ctype = PT_NONE;
						sim->part_change_type(i,x,y,(parts[i].ctype)?parts[i].ctype:PT_STNE);
					}
				}
			}
		}
	}
	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	RGB color = Renderer::flameTableAt(cpart->life);
	*colr = color.Red;
	*colg = color.Green;
	*colb = color.Blue;

	*firea = 255;
	*firer = *colr;
	*fireg = *colg;
	*fireb = *colb;

	*pixel_mode = PMODE_NONE; //Clear default, don't draw pixel
	*pixel_mode |= FIRE_ADD;
	//Returning 0 means dynamic, do not cache
	return 0;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].life = sim->rng.between(120, 169);
}
