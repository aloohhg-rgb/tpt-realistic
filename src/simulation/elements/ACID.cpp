#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// Stoichiometry of acid dissolution (see RealisticChemistry.h, reaction 1):
// one ACID particle carries a life budget (default 75) and only dissolves
// while life > 50. Each dissolved target costs ACID_DISSOLVE_COST life, so
// a single acid particle at pH 1 neutralises at most 13 targets (life 75, 73,
// ..., 51 each dissolve once) and is then spent. Neighbouring ACID particles share life by diffusion
// below, which conserves the total budget of a pool.
// pH scaling (v0.5, RealisticChemistry.h section 21): both the dissolve
// chance and the life cost scale with the particle's pH proxy (tmp2, read
// with GetPH — no new pH field). Chance = Hardness/1000 *
// AcidStrengthFactor(pH): pH 1 dissolves at full rate, pH 2 at ~1/10,
// pH 3 at ~1/100, so a near-neutral acid barely dissolves. Cost =
// ACID_DISSOLVE_COST + (pH - 1), capped at 10 life: strong acid is
// cheaper per dissolve, weak acid burns its budget after only a few
// targets as well as dissolving more slowly.
static const int ACID_DISSOLVE_COST = 2;
static const int ACID_DISSOLVE_COST_MAX = 10;

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);

// pH-scaled dissolve chance (v0.5, RealisticChemistry.h section 21):
// the flat Hardness/1000 chance is multiplied by
// AcidStrengthFactor(GetPH(...)) — 1 at pH 1, 0.1 at pH 2, 0.01 at
// pH 3 — so each pH unit costs a factor of 10 in [H+], exactly as in
// real acid strength. A near-neutral acid (pH 6-7) still has a
// nonzero chance (clamped to 1e-6 by AcidStrengthFactor), just a very
// small one. Read fresh on every call: the acid's tmp2 can change
// mid-frame in the neutralisation branch below, and the next
// neighbour must see the weakened pH.
static bool AcidDissolves(Simulation *sim, Parts &parts, int i, int hardness)
{
	float strength = RealisticChemistry::AcidStrengthFactor(
		RealisticChemistry::GetPH(PT_ACID, parts[i].tmp2));
	return sim->rng.uniform01() < (hardness / 1000.0f) * strength;
}

// pH-scaled dissolve cost (v0.5): strong acid is cheaper per
// dissolve — base cost at pH 1, +1 life per pH unit above 1, capped
// at ACID_DISSOLVE_COST_MAX. A pH 1 acid still dissolves at most 13
// targets; a pH 3 acid pays 4 life per dissolve (at most 6 targets)
// on top of its 1/100 chance, so weak acid is doubly limited.
static int AcidDissolveCost(Parts &parts, int i)
{
	int cost = ACID_DISSOLVE_COST + int(RealisticChemistry::GetPH(PT_ACID, parts[i].tmp2) - 1.0f);
	if (cost < ACID_DISSOLVE_COST)
		cost = ACID_DISSOLVE_COST;
	if (cost > ACID_DISSOLVE_COST_MAX)
		cost = ACID_DISSOLVE_COST_MAX;
	return cost;
}

void Element::Element_ACID()
{
	Identifier = "DEFAULT_PT_ACID";
	Name = "ACID";
	Colour = 0xED55FF_rgb;
	MenuVisible = 1;
	MenuSection = SC_LIQUID;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 2;

	Flammable = 40;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;
	PhotonReflectWavelengths = 0x1FE001FE;

	Weight = 10;

	HeatConduct = 34;
	Description = "Dissolves almost everything.";

	Properties = TYPE_LIQUID|PROP_DEADLY;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	DefaultProperties.life = 75;

	Update = &update;
	Graphics = &graphics;
}

static int update(UPDATE_FUNC_ARGS)
{
	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;
	for (auto rx = -2; rx <= 2; rx++)
	{
		for (auto ry = -2; ry <= 2; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				int rt = TYP(r);
				if (rt != PT_ACID && rt != PT_CAUS)
				{
					if (rt == PT_PLEX || rt == PT_NITR || rt == PT_GUNP || rt == PT_RBDM || rt == PT_LRBD)
					{
						//@ ACID + PLEX/NITR/GUNP/RBDM/LRBD -> 2xFIRE
						sim->part_change_type(i,x,y,PT_FIRE);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_FIRE);
						parts[i].life = 4;
						parts[ID(r)].life = 4;
					}
					else if (rt == PT_WTRV)
					{
						if (sim->rng.chance(1, 250))
						{
							//@ ACID + WTRV -> CAUS
							sim->part_change_type(i, x, y, PT_CAUS);
							parts[i].life = sim->rng.between(25, 74);
							sim->kill_part(ID(r));
						}
					}
					else if (rt == PT_BASE)
					{
						// RealisticChemistry.h, section 21 (v0.4):
						// acid-base neutralisation, HCl + NaOH ->
						// NaCl + H2O. This side owns the reaction
						// (BASE.cpp has no acid branch) so the rate
						// is counted once. The per-tick chance grows
						// with the pH gap, and MixPH decides the
						// outcome, so the reaction is proportional:
						// a pair of matched strengths cancels fully
						// (1 ACID + 1 BASE -> 1 SALT + 1 WATR), while
						// a mismatched pair spends only the weaker
						// reagent (it becomes SALT) and leaves the
						// stronger one weakened toward the mixture
						// pH, stored in tmp2. Particle count is
						// conserved in every case (2 -> 2); neutral
						// products carry no pH (tmp2 = 0).
						float phAcid = RealisticChemistry::GetPH(PT_ACID, parts[i].tmp2);
						float phBase = RealisticChemistry::GetPH(PT_BASE, parts[ID(r)].tmp2);
						if (sim->rng.uniform01() < RealisticChemistry::NeutralisationChancePerTick(phAcid, phBase))
						{
							float mixed = RealisticChemistry::MixPH(phAcid, phBase);
							if (mixed < 6.5f)
							{
								// Acid dominates: the base is spent,
								// the acid survives, weakened.
								sim->part_change_type(ID(r), x + rx, y + ry, PT_SALT);
								parts[ID(r)].tmp2 = 0;
								parts[i].tmp2 = RealisticChemistry::StorePH(mixed);
							}
							else if (mixed > 7.5f)
							{
								// Base dominates: the acid is spent,
								// the base survives, weakened.
								sim->part_change_type(i, x, y, PT_SALT);
								parts[i].tmp2 = 0;
								parts[ID(r)].tmp2 = RealisticChemistry::StorePH(mixed);
								return 0;
							}
							else
							{
								// Matched strengths: both spent.
								//@ ACID + BASE -> SALT + WATR
								sim->part_change_type(i, x, y, PT_SALT);
								parts[i].tmp2 = 0;
								sim->part_change_type(ID(r), x + rx, y + ry, PT_WATR);
								parts[ID(r)].tmp2 = 0;
								return 0;
							}
						}
					}
					else if (rt != PT_CLNE && rt != PT_PCLN && ((rt != PT_FOG && rt != PT_RIME) || parts[ID(r)].tmp <= 5) && parts[i].life > 50 && AcidDissolves(sim, parts, i, elements[rt].Hardness))
					{
						if (sim->parts_avg(i, ID(r),PT_GLAS)!= PT_GLAS)//GLAS protects stuff from acid
						{
							float newtemp = ((60.0f-(float)elements[rt].Hardness))*7.0f;
							if(newtemp < 0){
								newtemp = 0;
							}
							parts[i].temp += newtemp;
							// Acid is consumed by the reaction: dissolving
							// costs a pH-scaled amount of the acid's
							// budget (AcidDissolveCost above), so one
							// particle cannot dissolve unlimited material
							// and weak acid runs out sooner as well as
							// dissolving more slowly.
							parts[i].life -= AcidDissolveCost(parts, i);
							switch (rt)
							{
							case PT_LITH:
								//@ ACID + LITH -> ACID + H2
								sim->part_change_type(ID(r), x + rx, y + ry, PT_H2);
								break;

							case PT_LIME:
								// RealisticChemistry.h, reaction 11:
								// limestone fizzes in acid,
								// CaCO3 + 2 HCl -> CaCl2 + CO2 + H2O.
								// The limestone particle becomes the
								// released CO2; the CaCl2 + H2O
								// products are not modelled. The
								// acid still pays its dissolve cost.
								//@ ACID + LIME -> ACID + CO2
								sim->part_change_type(ID(r), x + rx, y + ry, PT_CO2);
								break;

							default:
								sim->kill_part(ID(r));
								break;
							}
						}
					}
					else if (parts[i].life<=50)
					{
						sim->kill_part(i);
						return 1;
					}
				}
			}
		}
	}
	for (auto trade = 0; trade<2; trade++)
	{
		auto rx = sim->rng.between(-2, 2);
		auto ry = sim->rng.between(-2, 2);
		if (rx || ry)
		{
			auto r = pmap[y+ry][x+rx];
			if (!r)
				continue;
			if (TYP(r) == PT_ACID && (parts[i].life > parts[ID(r)].life) && parts[i].life>0)//diffusion
			{
				int temp = parts[i].life - parts[ID(r)].life;
				if (temp == 1)
				{
					parts[ID(r)].life++;
					parts[i].life--;
				}
				else if (temp>0)
				{
					parts[ID(r)].life += temp/2;
					parts[i].life -= temp/2;
				}
			}
		}
	}
	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	int s = cpart->life;
	if (s>75) s = 75; //These two should not be here.
	if (s<49) s = 49;
	s = (s-49)*3;
	if (s==0) s = 1;
	*colr += s*4;
	*colg += s*1;
	*colb += s*2;
	*pixel_mode |= PMODE_BLUR;
	return 0;
}
