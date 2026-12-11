#include "simulation/ElementCommon.h"
#include "simulation/RealisticPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);

// REALISM v0.4 (explosion falloff): DEST's pressure is no longer dumped
// flat into its own air cell. The per-frame pressure budget (vanilla:
// +80/frame, +60 on life reset, +20/+10 on the PLUT/DEUT reaction) is
// spread over the 3x3 block of air cells around DEST's cell with
// weights exp(-d/lambda), lambda = 3 px (RealisticPhysics::kBlastLambda,
// the same falloff BOMB uses), where d is the distance in px from the
// DEST particle to the cell centre — and the weights are normalised so
// the TOTAL added pressure still equals the vanilla amount exactly
// (up to float rounding): total impulse is conserved, only
// redistributed. The centre cell keeps the largest share, 17.9-25.7 of
// the 80 depending on the particle's sub-cell position (25.7 near the
// cell centre, 17.9 at a corner); cardinals get ~5-14, diagonals
// ~3-11; at the screen edge the block clips but the total is still 80
// (renormalised over the in-bounds cells). So the peak cell pressure
// drops ~3-4x while the total stays 80/frame — the same trade BOMB
// made in v0.3, in reverse: BOMB's vanilla pressure was spread flat
// (0.1 over ~201 px, total ~20), so falloff RAISED its peak to 0.5;
// DEST's vanilla pressure was concentrated (80 in 1 cell), so falloff
// LOWERS its peak. Each cell's addition is still clamped to
// [MIN_PRESSURE, MAX_PRESSURE] as vanilla did for the single cell.
// Cost: 9 sqrt + 9 table lookups + 9 multiplies per DEST particle per
// frame (the +80 call runs every frame DEST updates) — no expf() in
// the loop (BlastExpFactor is the tabulated exp(-r/3)); DEST is a
// rare element, so this is negligible next to the per-particle
// conduction loop, and BOMB already does a sqrt per pixel in its
// blast loop.
static void addDestPressure(Simulation *sim, int x, int y, float amount)
{
	int cx = x / CELL;
	int cy = y / CELL;
	float w[3][3];
	float sum = 0.0f;
	for (int dy = -1; dy <= 1; dy++)
	{
		for (int dx = -1; dx <= 1; dx++)
		{
			int ccx = cx + dx;
			int ccy = cy + dy;
			if (ccx < 0 || ccx >= XCELLS || ccy < 0 || ccy >= YCELLS)
			{
				w[dy + 1][dx + 1] = 0.0f;
				continue;
			}
			// Centre of the air cell in px (cells are CELL px wide).
			float ccxp = float(ccx * CELL) + (CELL - 1) / 2.0f;
			float ccyp = float(ccy * CELL) + (CELL - 1) / 2.0f;
			float ddx = ccxp - float(x);
			float ddy = ccyp - float(y);
			float f = RealisticPhysics::BlastExpFactor(std::sqrt(ddx * ddx + ddy * ddy));
			w[dy + 1][dx + 1] = f;
			sum += f;
		}
	}
	if (!(sum > 0.0f))
		return;
	float scale = amount / sum;
	for (int dy = -1; dy <= 1; dy++)
	{
		for (int dx = -1; dx <= 1; dx++)
		{
			if (w[dy + 1][dx + 1] > 0.0f)
			{
				int ccx = cx + dx;
				int ccy = cy + dy;
				sim->pv[ccy][ccx] = restrict_flt(sim->pv[ccy][ccx] + scale * w[dy + 1][dx + 1], MIN_PRESSURE, MAX_PRESSURE);
			}
		}
	}
}

void Element::Element_DEST()
{
	Identifier = "DEFAULT_PT_DEST";
	Name = "DEST";
	Colour = 0xFF3311_rgb;
	MenuVisible = 1;
	MenuSection = SC_EXPLOSIVE;
	Enabled = 1;

	Advection = -0.05f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.95f;
	Loss = 0.95f;
	Collision = -0.1f;
	Gravity = 0.4f;
	Diffusion = 0.00f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 101;

	HeatConduct = 150;
	Description = "More destructive Bomb, can break through virtually anything.";

	Properties = TYPE_PART|PROP_LIFE_DEC|PROP_LIFE_KILL_DEC;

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
	auto &sd = SimulationData::CRef();
	auto &elements = sd.elements;
	int rx = sim->rng.between(-2, 2);
	int ry = sim->rng.between(-2, 2);
	int r = pmap[y+ry][x+rx];
	if (!r)
		return 0;
	int rt = TYP(r);
	if (rt == PT_DEST || rt == PT_DMND || rt == PT_BCLN  || rt == PT_CLNE  || rt == PT_PCLN  || rt == PT_PBCN)
		return 0;

	if (parts[i].life<=0 || parts[i].life>37)
	{
		parts[i].life = sim->rng.between(30, 49);
		addDestPressure(sim, x, y, 60.0f);
	}
	if (rt == PT_PLUT || rt == PT_DEUT)
	{
		addDestPressure(sim, x, y, 20.0f);
		if (sim->rng.chance(1, 2))
		{
			//@ DEST + PLUT/DEUT -> DEST + NEUT
			sim->create_part(ID(r), x+rx, y+ry, PT_NEUT);
			parts[ID(r)].temp = MAX_TEMP;
			addDestPressure(sim, x, y, 10.0f);
			parts[i].life-=4;
		}
	}
	else if (rt == PT_INSL)
	{
		//@ DEST + INSL -> DEST + PLSM
		sim->create_part(ID(r), x+rx, y+ry, PT_PLSM);
	}
	// REALISM v0.4 (explosion falloff): vanilla killed the chosen
	// neighbour with a flat 1/3 chance whatever its distance (the
	// neighbour is one uniformly random cell of the +/-2 px box, so
	// r ranges 1..2.83 px). The kill probability now falls with
	// distance as (1/3) * BlastKillProbability(r, rt) — the same
	// exp(-r/lambda), lambda = 3 px, that BOMB uses
	// (RealisticPhysics.h): 0.333 at r = 1 (the crater, exactly
	// vanilla), ~0.21 soft / ~0.27 iron at r = 1.41, ~0.17 soft /
	// ~0.25 iron at r = 2, ~0.13 soft / ~0.23 iron at r = 2.83.
	// The 1/3 anchor keeps the centre destruction rate identical to
	// vanilla; only the edge of the box is weakened. Life cost per
	// kill is unchanged (4, or 12 for solids), so DEST's life drains
	// slightly slower at range — DEST never dies from life anyway
	// (it resets at life <= 0, see above). The PLUT/DEUT and INSL
	// branches above are contact reactions, not blast kills, and are
	// untouched; the fall-through heating branch below (neighbour set
	// to MAX_TEMP when the kill roll fails) is also untouched.
	// NOTE (inherited from v0.3, flagged for the coordinator):
	// BlastKillProbability gives hard materials a LONGER effective
	// lambda (lambda_eff = 3 + 6 * resistance), i.e. iron is MORE
	// likely to be killed at range than soft material — the opposite
	// of the "hard materials survive further out" intent documented
	// in RealisticPhysics.h. DEST uses the shared helper as-is so a
	// single fix there corrects BOMB, BANG and DEST together; see
	// REALISM-heat-air.md §10.
	else if (sim->rng.uniform01() < (1.0f / 3.0f) * RealisticPhysics::BlastKillProbability(std::sqrt(float(rx * rx + ry * ry)), rt))
	{
		sim->kill_part(ID(r));
		parts[i].life -= 4*((elements[rt].Properties&TYPE_SOLID)?3:1);
		if (parts[i].life<=0)
			parts[i].life=1;
	}
	else if (!sd.IsHeatInsulator(parts[ID(r)]))
		parts[ID(r)].temp = MAX_TEMP;
	parts[i].temp=MAX_TEMP;
	addDestPressure(sim, x, y, 80.0f);

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	if(cpart->life)
	{
		*pixel_mode |= PMODE_LFLARE;
	}
	else
	{
		*pixel_mode |= PMODE_SPARK;
	}
	return 0;
}
