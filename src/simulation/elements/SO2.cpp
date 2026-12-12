#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// SO2 — sulfur dioxide gas.
//
// Real properties: SO2 density ~2.63 kg/m3 at STP (~2.3x air),
// boiling point -10 C (263 K), specific heat ~0.62 J/g/K,
// thermal conductivity ~0.0086 W/m/K (CRC Handbook). The real
// gas is colourless; the pale blue-grey colour here is only so
// the player can see it. It is toxic and choking (the smell of
// burning sulfur / struck matches) and very soluble in water,
// where it forms sulfurous acid:
//     SO2 + H2O <=> H2SO3
// (textbook chemistry; the equilibrium is written as SO2 + WATR
// -> ACID with the water acting as solvent, as with CHLO
// hydrolysis). Dissolved SO2 / sulfurous acid damages plant
// leaves (acid-gas injury), and like CO2 the gas is heavier than
// air, pools in low spots, and smothers flames. SO2 is the
// product of sulfur combustion (SULF.cpp), of roasting
// sulfide ores (PYRT/GALN/FESU, v0.14) and of burning
// sulfur-bearing fuels. v0.14 closes the sulfur cycle:
// oxidising SO2 further to SO3 (the industrial Contact
// process) is now modelled two ways —
//     2 SO2 + O2 --Pt, ~450 C--> 2 SO3
// (SO2 becomes SO3 next to a PTNM neighbour when
// either is above 723 K — the catalyst bed is the hot
// part in the real process, and a cold PTNM block
// quenches adjacent gas below the gate — PTNM
// unconsumed, the oxygen compressed out of
// ambient air as in PALL + CMON; 1/50 — slow, the
// equilibrium/exotherm balance of the real process),
// and ozone oxidises it directly (SO2 becomes SO3,
// OZON becomes O2; 1/50). SO3 then hydrates to HSO4
// (SO3.cpp).

static int update(UPDATE_FUNC_ARGS);

void Element::Element_SO2()
{
	Identifier = "DEFAULT_PT_SO2";
	Name = "SO2";
	Colour = 0xE2E4D4_rgb;
	MenuVisible = 1;
	MenuSection = SC_GAS;
	Enabled = 1;

	Advection = 2.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 0.99f;
	Loss = 0.30f;
	Collision = -0.1f;
	Gravity = 0.15f;
	Diffusion = 1.5f;
	HotAir = 0.000f	* CFDS;
	Falldown = 1;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	// SO2 ~2.63 kg/m3, ~2.3x air: heavier than O2/CO2 in game.
	Weight = 3;

	HeatConduct = 30;
	Description = "Sulfur dioxide gas. Dissolves in water to sulfurous acid, smothers flames, damages plants.";

	Properties = TYPE_GAS | PROP_DEADLY;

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
	for (auto rx = -1; rx <= 1; rx++)
	{
		for (auto ry = -1; ry <= 1; ry++)
		{
			if (rx || ry)
			{
				auto r = pmap[y+ry][x+rx];
				if (!r)
					continue;
				// Dissolves in water to sulfurous acid:
				// SO2 + H2O <=> H2SO3. The water is the solvent
				// and is unchanged; the SO2 particle becomes
				// ACID (same convention as CHLO hydrolysis).
				// Contact process: 2 SO2 + O2 --Pt--> 2 SO3,
				// gate ~450 C, PTNM catalyst kept.
				if (TYP(r)==PT_PTNM && (parts[i].temp > 723.15f || parts[ID(r)].temp > 723.15f) && sim->rng.chance(1, 50))
				{
					//@ SO2 + PTNM -> SO3 + PTNM (Contact process catalyst)
					sim->part_change_type(i,x,y,PT_SO3);
					return 0;
				}
				// Ozone oxidises SO2 directly to SO3.
				else if (TYP(r)==PT_OZON && sim->rng.chance(1, 50))
				{
					//@ SO2 + OZON -> SO3 + O2
					sim->part_change_type(i,x,y,PT_SO3);
					sim->part_change_type(ID(r),x+rx,y+ry,PT_O2);
					return 0;
				}
				else if ((TYP(r)==PT_WATR || TYP(r)==PT_DSTW) && sim->rng.chance(1, 100))
				{
					//@ SO2 + WATR -> ACID + WATR
					sim->part_change_type(i,x,y,PT_ACID);
					return 0;
				}
				// Smothers flames like CO2 (inert blanket gas).
				else if (TYP(r)==PT_FIRE && sim->rng.chance(1, 30))
				{
					//@ SO2 + FIRE -> SO2 (fire smothered)
					sim->kill_part(ID(r));
					return 0;
				}
				// Acid-gas injury to plants: leaves are damaged
				// and the plant particle is destroyed; the SO2
				// is not consumed.
				else if (TYP(r)==PT_PLNT && sim->rng.chance(1, 500))
				{
					//@ SO2 + PLNT -> SO2 (plant destroyed)
					sim->kill_part(ID(r));
					return 0;
				}
			}
		}
	}
	return 0;
}
