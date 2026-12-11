#include "simulation/ElementCommon.h"
#include "simulation/RealisticPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);

void Element::Element_BOMB()
{
	Identifier = "DEFAULT_PT_BOMB";
	Name = "BOMB";
	Colour = 0xFFF288_rgb;
	MenuVisible = 1;
	MenuSection = SC_EXPLOSIVE;
	Enabled = 1;

	Advection = 0.6f;
	AirDrag = 0.01f * CFDS;
	AirLoss = 0.98f;
	Loss = 0.95f;
	Collision = 0.0f;
	Gravity = 0.1f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 20;

	Weight = 30;

	DefaultProperties.temp = R_TEMP - 2.0f + 273.15f;
	HeatConduct = 29;
	Description = "Bomb. Explodes and destroys all surrounding particles when it touches something.";

	Properties = TYPE_PART|PROP_SPARKSETTLE;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
	Graphics = &graphics;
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
				if (rt!=PT_BOMB && rt!=PT_EMBR && rt!=PT_DMND && rt!=PT_CLNE && rt!=PT_PCLN && rt!=PT_BCLN && rt!=PT_VIBR)
				{
					// REALISM v0.3 (physics core): explosion pressure
					// falloff. Vanilla killed everything in a flat
					// radius-8 disc and added a flat +0.1 pressure per
					// pixel. Now both destruction and pressure follow
					// exp(-r/lambda): kill probability 1.0 inside the
					// crater (r <= 1), ~0.51 soft / ~0.32 iron at
					// r = 2, ~0.07 soft / ~0.01 iron at r = 8, and
					// pressure 0.5 * exp(-r/3) per pixel — total
					// impulse ~21 units, the same as vanilla's flat
					// 0.1 * ~201 px, concentrated near the centre.
					// Hard materials survive further out (see
					// RealisticPhysics::BlastResistance); DMND / CLNE
					// / PCLN / BCLN / VIBR are still never destroyed.
					// (v0.4 fix: the v0.3 comment quoted 0.76 iron at
					// r = 2 / 0.33 at r = 8 — the pre-fix sign error.
					// The numbers above are the corrected ones.)
					// REALISM v0.6: surviving particles also get a
					// radial velocity kick (BlastVelocity, V0 = 20
					// px/frame, capped at 30), and the pressure write
					// is clamped via BlastAddPressure. The trigger
					// behaviour above (touch / heat / spark via the
					// neighbour scan) is unchanged.
					const int rad = RealisticPhysics::kBlastRadiusBomb;
					sim->kill_part(i);
					for (auto nxj=-rad; nxj<=rad; nxj++)
					{
						for (auto nxi=-rad; nxi<=rad; nxi++)
						{
							if ((nxi*nxi + nxj*nxj) <= rad*rad)
							{
								int ynxj = y+nxj, xnxi = x+nxi;

								if ((ynxj < 0) || (ynxj >= YRES) || (xnxi < 0) || (xnxi >= XRES))
									continue;

								float r = std::sqrt(float(nxi*nxi + nxj*nxj));
								auto nt = TYP(pmap[ynxj][xnxi]);
								if (RealisticPhysics::BlastImmune(nt))
									continue;
								RealisticPhysics::BlastAddPressure(sim->pv[ynxj/CELL][xnxi/CELL], RealisticPhysics::BlastPressure(r, RealisticPhysics::kBlastP0Bomb, RealisticPhysics::kBlastLambda));
								// REALISM v0.6: radial velocity kick.
								// Unit vector away from the blast centre
								// (at r = 0 the direction is undefined;
								// use +x — a particle at r = 0 is in the
								// crater and is killed with p = 1.0, so
								// this is almost never a survivor).
								float kickDirX = (r > 0.5f) ? float(nxi) / r : 1.0f;
								float kickDirY = (r > 0.5f) ? float(nxj) / r : 0.0f;
								float kick = RealisticPhysics::BlastVelocity(r, RealisticPhysics::kBlastV0Bomb, RealisticPhysics::kBlastLambda);
								if (nt)
								{
									// Destroy with the falloff
									// probability; the fireball ember
									// only spawns where something was
									// actually destroyed, and it inherits
									// the same radial kick (the fireball
									// expands instead of sitting still).
									// A survivor is thrown outward with
									// the same falloff — near particles
									// move much more than far ones.
									if (sim->rng.uniform01() < RealisticPhysics::BlastKillProbability(r, nt))
									{
										sim->kill_part(ID(pmap[ynxj][xnxi]));
										//@ BOMB -> EMBR
										auto nb = sim->create_part(-3, xnxi, ynxj, PT_EMBR);
										if (nb!=-1)
										{
											parts[nb].tmp = 2;
											parts[nb].life = 2;
											parts[nb].temp = MAX_TEMP;
											parts[nb].vx = kick * kickDirX;
											parts[nb].vy = kick * kickDirY;
										}
									}
									else
									{
										auto nid = ID(pmap[ynxj][xnxi]);
										parts[nid].vx += kick * kickDirX;
										parts[nid].vy += kick * kickDirY;
									}
								}
								else if (sim->rng.uniform01() < RealisticPhysics::BlastExpFactor(r))
								{
									// Empty cell inside the fireball:
									// ember with the same falloff, so
									// the fireball is dense in the core
									// and sparse at the edge instead of
									// a flat disc.
									//@ BOMB -> EMBR
									auto nb = sim->create_part(-3, xnxi, ynxj, PT_EMBR);
									if (nb!=-1)
									{
										parts[nb].tmp = 2;
										parts[nb].life = 2;
										parts[nb].temp = MAX_TEMP;
									}
								}
							}
						}
					}
					for (auto nxj=-(rad+1); nxj<=(rad+1); nxj++)
					{
						for (auto nxi=-(rad+1); nxi<=(rad+1); nxi++)
						{
							if ((nxi*nxi + nxj*nxj) <= (rad+1)*(rad+1))
							{
								int ynxj = y+nxj, xnxi = x+nxi;

								if ((ynxj < 0) || (ynxj >= YRES) || (xnxi < 0) || (xnxi >= XRES))
									continue;

								if (TYP(pmap[ynxj][xnxi]))
									continue;

								// Long-lived embers in the outer ring,
								// also thinned with distance (vanilla
								// filled the whole ring unconditionally).
								float r = std::sqrt(float(nxi*nxi + nxj*nxj));
								if (sim->rng.uniform01() >= RealisticPhysics::BlastExpFactor(r))
									continue;

								//@ BOMB -> EMBR
								auto nb = sim->create_part(-3, xnxi, ynxj, PT_EMBR);
								if (nb!=-1)
								{
									parts[nb].tmp = 0;
									parts[nb].life = 50;
									parts[nb].temp = MAX_TEMP;
									parts[nb].vx = float(sim->rng.between(-20, 20));
									parts[nb].vy = float(sim->rng.between(-20, 20));
								}
							}
						}
					}
					return 1;
				}
			}
		}
	}
	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*pixel_mode |= PMODE_FLARE;
	return 1;
}
