#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"
#include "simulation/Air.h" // v0.5: O2 field depletion hook

static int update(UPDATE_FUNC_ARGS);

void Element::Element_O2()
{
	Identifier = "DEFAULT_PT_O2";
	Name = "OXYG";
	Colour = 0xAEC8E4_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.0f;
	Diffusion = 3.0f;
	HotAir = 0.000f	* CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 1;

	HeatConduct = 70;
	Description = "Oxygen gas. Ignites easily.";

	Properties = TYPE_GAS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = 90.0f;
	LowTemperatureTransition = PT_LO2; //@ O2 -> LO2
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	auto &sd = SimulationData::CRef();
	auto &can_move = sd.can_move;
	auto &elements = sd.elements;
	// Fuel / hydrogen context for this O2 particle (radius 1), shared by
	// the FIRE and PLSM branches below. See the FIRE branch comment for
	// why hydrogen is tracked separately from flammable fuel.
	bool fuelNear = false;
	bool h2Near = false;
	for (auto fx = -1; fx <= 1; fx++)
	{
		for (auto fy = -1; fy <= 1; fy++)
		{
			if (!fx && !fy)
				continue;
			auto fr = pmap[y+fy][x+fx];
			if (!fr)
				continue;
			int ft = TYP(fr);
			if (ft == PT_H2)
				h2Near = true;
			else if (elements[ft].Flammable > 0)
				fuelNear = true;
		}
	}
	for (auto rx = -2; rx <= 2; rx++)
	{
		for (auto ry = -2; ry <= 2; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;

				if (TYP(r)==PT_FIRE)
				{
					parts[ID(r)].temp += sim->rng.between(0, 99);
					if (parts[ID(r)].tmp & 0x01)
						parts[ID(r)].temp = 3473;
					parts[ID(r)].tmp |= 2;

					// RealisticChemistry.h, reaction 2 (v0.4):
					// oxygen is an oxidiser, not a fuel (fuel + O2
					// -> CO2 + H2O + heat), so it is only consumed
					// when it is actually oxidising fuel. This O2
					// particle scans its own neighbours for a
					// flammable fuel particle; if one is present,
					// the O2 is spent with chance 1/3 per tick and
					// becomes CO2, the combustion product (the
					// carbon comes from the fuel parcel: 1 O2 +
					// fuel -> 1 CO2). With no fuel nearby the O2
					// is only heated by the flame, not consumed,
					// and a flame front no longer advances through
					// pure oxygen. Hydrogen is excluded: H2 + O2
					// is handled by the FIRE tmp-bit path (both
					// bits set -> WTRV), not by turning O2 into
					// CO2 — so O2 next to H2 and a flame is left
					// alone here.
					if (fuelNear && !h2Near && sim->rng.chance(1, 3))
					{
						//@ O2 + FIRE + fuel -> CO2 (oxidiser spent)
						sim->create_part(i, x, y, PT_CO2);
						// v0.5: also deplete the continuous O2 field in this air cell.
						sim->air->AddO2(x / CELL, y / CELL, -Air::kO2BurnDepletion);
						parts[i].temp += sim->rng.between(0, 99);
					}
				}
				else if (TYP(r)==PT_PLSM && !(parts[ID(r)].tmp&4))
				{
					// v0.5 bugfix (investigation, see REALISM.md):
					// the v0.4 fuel gate above closed O2 + FIRE,
					// but O2 + PLSM -> FIRE was left ungated, and
					// it re-opens exactly the same hole. O2 heats
					// an adjacent flame by up to 99 K per tick
					// (above), so a spark in pure oxygen still
					// climbs past FIRE's 2773 K plasma point
					// (FIRE.cpp) and the resulting plasma then
					// converts every O2 particle it touches into
					// FIRE, which heats up and becomes plasma in
					// turn — a self-sustaining front through pure
					// oxygen with no fuel at all, and no CO2 (the
					// gated path never fires). Measured in a
					// controlled scene: a real 225-particle spark
					// in a 1544-particle O2 pocket left only 303
					// O2 by frame 300, all of it via this branch.
					// Gate it the same way: plasma only turns O2
					// into flame when there is something to burn
					// (flammable fuel) or hydrogen (H2 + O2 is
					// handled by the FIRE tmp-bit path -> WTRV,
					// which needs this conversion to set bit 2).
					// With neither nearby the O2 is left alone;
					// the plasma itself still dies on its own life.
					if (fuelNear || h2Near)
					{
						//@ O2 + PLSM + fuel/H2 -> FIRE + PLSM
						sim->create_part(i,x,y,PT_FIRE);
						parts[i].temp += sim->rng.between(0, 99);
						parts[i].tmp |= 2;
					}
				}
			}
		}
	}
	if (parts[i].temp > 9973.15 && sim->pv[y/CELL][x/CELL] > 250.0f)
	{
		auto gravx = sim->gravOut.forceX[Vec2{ x, y } / CELL];
		auto gravy = sim->gravOut.forceY[Vec2{ x, y } / CELL];
		//@ O2 -> BRMT + NEUT + PHOT + GRVT + sometimes PLSM
		if (gravx*gravx + gravy*gravy > 400)
		{
			if (sim->rng.chance(1, 5))
			{
				int j;
				sim->create_part(i,x,y,PT_BRMT);

				j = sim->create_part(-3,x,y,PT_NEUT);
				if (j != -1)
					parts[j].temp = MAX_TEMP;
				j = sim->create_part(-3,x,y,PT_PHOT);
				if (j != -1)
				{
					parts[j].temp = MAX_TEMP;
					parts[j].tmp = 0x1;
				}
				auto rx = x + sim->rng.between(-1, 1), ry = y + sim->rng.between(-1, 1), r = TYP(pmap[ry][rx]);
				if (can_move[PT_PLSM][r] || r == PT_O2)
				{
					j = sim->create_part(-3,rx,ry,PT_PLSM);
					if (j > -1)
					{
						parts[j].temp = MAX_TEMP;
						parts[j].tmp |= 4;
					}
				}
				j = sim->create_part(-3,x,y,PT_GRVT);
				if (j != -1)
					parts[j].temp = MAX_TEMP;
				parts[i].temp = MAX_TEMP;
				sim->pv[y/CELL][x/CELL] = MAX_PRESSURE;
			}
		}
	}
	// v0.37 cross reaction: Diamond oxidises in hot oxygen above about 800 C to carbon dioxide.
	{
		for (auto rx = -1; rx <= 1; rx++)
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry) continue;
			auto r = pmap[y+ry][x+rx];
			if (!r || TYP(r)!=PT_DMND) continue;
			if (parts[i].temp > 1100.0f && sim->rng.chance(1, 200))
			{
				//@ O2 + DMND -> CO2 + CO2
				sim->part_change_type(i,x,y,PT_CO2);
				sim->part_change_type(ID(r),x+rx,y+ry,PT_CO2);
				return 0;
			}
		}
	}
	return 0;
}
