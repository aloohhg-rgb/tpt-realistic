#include "simulation/ElementCommon.h"
#include "simulation/RealisticPhysics.h"

static int update(UPDATE_FUNC_ARGS);

void Element::Element_BANG()
{
	Identifier = "DEFAULT_PT_BANG";
	Name = "TNT";
	Colour = 0xE8D88A_rgb;
	MenuVisible = 1;
	MenuSection = SC_EXPLOSIVE;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 1;

	Weight = 100;

	HeatConduct = 88;
	Description = "TNT, explodes all at once.";

	Properties = TYPE_SOLID | PROP_NEUTPENETRATE;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	if(parts[i].tmp==0)
	{
		if(parts[i].temp>=673.0f)
			parts[i].tmp = 1;
		else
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
						if (TYP(r)==PT_FIRE || TYP(r)==PT_PLSM || TYP(r)==PT_SPRK || TYP(r)==PT_LIGH)
						{
							parts[i].tmp = 1;
						}
					}
				}
			}
		}
	}
	else if(parts[i].tmp==1)
	{
		if (pmap[y][x] && ID(pmap[y][x]) == i)
		{
			sim->flood_prop(x, y, AccessProperty{ FIELD_TMP, 2 });
		}
		parts[i].tmp = 2;
	}
	else if(parts[i].tmp==2)
	{
		parts[i].tmp = 3;
	}
	else
	{
		float otemp = parts[i].temp-273.15f;
		//Explode!!
		// REALISM v0.3 (physics core): TNT blast with distance falloff.
		// Vanilla added a flat +0.5 pressure at this one cell and
		// destroyed nothing directly. Now pressure spreads as
		// 0.3 * exp(-r/2) over r <= 4 (total ~4.5 units, peak 0.3 per
		// cell) and particles within r <= 4 are destroyed with
		// probability exp(-r/lambda_eff) (1.0 at r <= 1, ~0.14 soft /
		// ~0.03 iron at r = 4 — v0.3 quoted 0.35 iron, the pre-fix
		// sign error; see RealisticPhysics.h); DMND / CLNE / PCLN /
		// BCLN / VIBR are still never destroyed, and the TNT particle
		// itself is spared by this loop (it becomes FIRE / SMKE /
		// EMBR below, as before). Total impulse is ~9x vanilla's
		// single-cell 0.5, but spread over ~50 px with a lower peak
		// — a wider, weaker blast than BOMB, as a TNT charge should
		// be in game terms. See RealisticPhysics.h for the scaling
		// note. REALISM v0.6: surviving particles get a radial
		// velocity kick (BlastVelocity, V0 = 12 px/frame, capped at
		// 30), and the pressure write is clamped via
		// BlastAddPressure. The trigger behaviour above (heat >=
		// 673 K, or FIRE / PLSM / SPRK / LIGH neighbour; tmp 0 -> 1
		// -> 2 -> 3 fuse) is unchanged.
		{
			const int rad = RealisticPhysics::kBlastRadiusBang;
			for (auto dj = -rad; dj <= rad; dj++)
			{
				for (auto di = -rad; di <= rad; di++)
				{
					if (di * di + dj * dj > rad * rad)
						continue;
					int nx = x + di, ny = y + dj;
					if (nx < 0 || nx >= XRES || ny < 0 || ny >= YRES)
						continue;
					float r = std::sqrt(float(di * di + dj * dj));
					RealisticPhysics::BlastAddPressure(sim->pv[ny / CELL][nx / CELL], RealisticPhysics::BlastPressure(r, RealisticPhysics::kBlastP0Bang, RealisticPhysics::kBlastLambdaBang));
					if (di || dj)
					{
						auto nt = TYP(pmap[ny][nx]);
						if (nt && !RealisticPhysics::BlastImmune(nt))
						{
							if (sim->rng.uniform01() < RealisticPhysics::BlastKillProbability(r, nt, RealisticPhysics::kBlastLambdaBang))
								sim->kill_part(ID(pmap[ny][nx]));
							else
							{
								// REALISM v0.6: survivor thrown
								// radially outward, harder the closer
								// it was (see BOMB.cpp / BlastVelocity).
								float kick = RealisticPhysics::BlastVelocity(r, RealisticPhysics::kBlastV0Bang, RealisticPhysics::kBlastLambdaBang);
								auto nid = ID(pmap[ny][nx]);
								parts[nid].vx += kick * float(di) / r;
								parts[nid].vy += kick * float(dj) / r;
							}
						}
					}
				}
			}
		}
		parts[i].tmp = 0;
		if (sim->rng.chance(1, 3))
		{
			if (sim->rng.chance(1, 2))
			{
				//@ BANG -> FIRE
				sim->create_part(i, x, y, PT_FIRE);
			}
			else
			{
				//@ BANG -> SMKE
				sim->create_part(i, x, y, PT_SMKE);
				parts[i].life = sim->rng.between(500, 549);
			}
			parts[i].temp = restrict_flt((MAX_TEMP/4)+otemp, MIN_TEMP, MAX_TEMP);
		}
		else
		{
			if (sim->rng.chance(1, 15))
			{
				//@ BANG -> EMBR
				sim->create_part(i, x, y, PT_EMBR);
				parts[i].tmp = 0;
				parts[i].life = 50;
				parts[i].temp = restrict_flt((MAX_TEMP/3)+otemp, MIN_TEMP, MAX_TEMP);
				parts[i].vx = float(sim->rng.between(-10, 10));
				parts[i].vy = float(sim->rng.between(-10, 10));
			}
			else
			{
				sim->kill_part(i);
			}
		}
		return 1;
	}
	return 0;
}
