#include "simulation/ElementCommon.h"
#include "simulation/RealisticChemistry.h"

// TITN — titanium metal (Ti).
//
// Real properties: titanium density ~4.50 g/cm3, melting point
// 1668 C (1941 K), boiling point 3287 C (3560 K), specific heat
// ~0.523 J/g/K, thermal conductivity ~21.9 W/m/K (CRC Handbook).
// It is famous for corrosion resistance: a thin, self-healing
// TiO2 film protects it from acids and salt water, so unlike
// IRON or ZINC it does not corrode in ACID or BRIN at ordinary
// temperatures — that resistance is modelled here by having no
// acid/brine reaction at all. At very high temperature the
// protection fails and titanium burns in air:
//     Ti + O2 -> TiO2
// (titanium fires burn above ~1200 C / 1473 K and are notoriously
// hard to extinguish; water makes them worse, but that feedback
// is not modelled). The TiO2 product has no element of its own,
// so the particles become ASH as a proxy for the white titanium
// dioxide powder. Titanium is also much lighter than steel at
// similar strength, which is why Weight here (63) is well below
// IRON's — the game has no strength model, so that is only
// reflected in the density.

static int update(UPDATE_FUNC_ARGS);

void Element::Element_TITN()
{
	Identifier = "DEFAULT_PT_TITN";
	Name = "TITN";
	Colour = 0xB8BCC0_rgb;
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

	Flammable = 0;
	Explosive = 0;
	Meltable = 1;
	Hardness = 2;

	// Titanium ~4500 kg/m3.
	Weight = 63;

	HeatConduct = 22;
	Description = "Titanium metal. Corrosion-resistant: ignores acid and brine; burns in air only at very high temperature.";

	Properties = TYPE_SOLID | PROP_CONDUCTS | PROP_HOT_GLOW | PROP_NEUTPASS;

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = 1941.0f;
	HighTemperatureTransition = PT_LAVA; //@ TITN -> LAVA(TITN)

	Update = &update;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Titanium burns in air only when very hot (above ~1473 K):
	// Ti + O2 -> TiO2, 1:1 per particle, both particles become
	// ASH as a proxy for the white TiO2 powder. Below that
	// temperature the protective oxide film holds and nothing
	// happens — including in ACID and BRIN, which is the point
	// of this element.
	if (parts[i].temp > 1473.15f)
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
					if (TYP(r)==PT_O2 && sim->rng.chance(1, 10))
					{
						//@ TITN + O2 -> 2xASH (TiO2)
						sim->part_change_type(i,x,y,PT_ASH);
						sim->part_change_type(ID(r),x+rx,y+ry,PT_ASH);
						return 0;
					}
				}
			}
		}
	}
	return 0;
}
