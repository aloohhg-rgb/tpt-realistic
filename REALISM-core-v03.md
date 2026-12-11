# REALISM-core-v03.md — Physics core, v0.3 (worker A)

Owner: worker A (physics core). Do NOT edit REALISM.md — this is the
v0.3 working note for the physics-core items only. Status as of
2026-12-11 (commit cb40e6a + v0.3 physics-core changes, uncommitted).

Files owned by this worker (only these were touched):
- `src/simulation/RealisticThermal.h` (extended: § temperature-dependent
  k/cp, § latent heat)
- `src/simulation/RealisticChemistry.h` (pH section 21 only)
- `src/simulation/Air.cpp`, `src/simulation/Air.h` (gas law)
- `src/simulation/elements/BOMB.cpp`, `src/simulation/elements/BANG.cpp`
  (explosion falloff)
- NEW `src/simulation/RealisticPhysics.h` (explosion falloff + gas law
  + radiation helpers)
- `src/simulation/Simulation.cpp` — SMALL, clearly-marked hooks only
  (conduction block, radiation block, latent-heat clamp after
  `part_change_type` in the temperature-transition block). No rewrite
  of `TransitionPhase`, no other files.

## 1. Explosion pressure falloff — DONE

BOMB: flat kill radius 8 + flat +0.1 pressure/pixel replaced by
`exp(-r/lambda)` falloff. Kill probability 1.0 for r <= 1 (crater),
then `exp(-r/lambda_eff)`, `lambda_eff = 3 + 6 * resistance`:
soft material 0.51 at r = 2, 0.07 at r = 8; iron 0.76 at r = 2,
0.33 at r = 8. Pressure `0.5 * exp(-r/3)` per pixel. Total impulse
~21 units — same as vanilla's flat `0.1 * ~201 px`, concentrated
near the centre. DMND/CLNE/PCLN/BCLN/VIBR still never destroyed.
Fireball EMBR spawns (both loops) now also thin out with the same
falloff instead of filling a flat disc. Trigger behaviour (touch /
heat / spark neighbour scan) unchanged.

BANG (TNT): flat +0.5 at one cell replaced by `0.3 * exp(-r/2)`
over r <= 4 (total ~4.5 units, peak 0.3/cell) plus destruction
within r <= 4 with the same falloff shape. BEHAVIOUR CHANGE:
vanilla BANG destroyed nothing directly; it now does. The fuse
(tmp 0 -> 1 -> 2 -> 3, heat >= 673 K or FIRE/PLSM/SPRK/LIGH
neighbour) and the FIRE/SMKE/EMBR outcome chances are unchanged.

Equations / sources:
- Real far-field blast overpressure ~ 1/r^3 (Hopkinson-Cranz
  scaling; Kinney & Graham, "Explosive Shocks in Air", 1985).
  TNT detonation pressure ~21 GPa (Cooper, "Explosives
  Engineering", 1996).
- Game scaling: 1/r^3 is singular at r = 0 on a pixel grid, so
  the game uses `exp(-r/lambda)`, finite at r = 0, same qualitative
  shape, cheap to tabulate. Game pv units are arbitrary (clamped
  to +/-256), particles are arbitrary parcels, one pixel has no
  real size — there is NO pascal conversion and none is claimed.
  "TNT-equivalent" means only: one BANG injects ~1/5 of one BOMB's
  total impulse at a lower peak, as a smaller charge should.
- Cost: one `sqrt` + two table lookups per pixel in the blast disc,
  once per detonation (not per frame). No hot-loop cost.

## 2. Real gas law for air — DONE (approximation)

`Air::update_air` ends with a relaxation step (after the final
`memcpy`, inside `airMode == AIR_ON || AIR_VELOCITYOFF`):
`pv += 0.05 * (P0 * (T/T_ref - 1) - pv)`, `P0 = 1.0` game unit,
`T_ref = 295.15 K`, gated to cells more than 5 K from ambient and
to cells already off target by > 1e-4. Hot regions pressurise
(lava-heated air at 1500 K targets pv ~4.1; 9999 K plasma targets
~32.9), cold regions depressurise. Time constant ~20 frames.

Equation / source: pV = nRT, R = 8.314 J/mol/K (CODATA 2018).
Game scaling: the air grid has no molar-density field, so the only
usable form is constant-density (p proportional to T at fixed V, n).
Molar density is assumed uniform (= ambient). That is the documented
limitation: a dense cold gas and a thin hot gas at the same
temperature get the same pressure here. If a density field is ever
added (e.g. from gas-particle counts per cell), the target becomes
`P0 * (n/n0) * (T/T_ref - 1)` with the same relaxation.
Hot air rising is NOT done here — it is already the Boussinesq
convection in `update_airh` (weight proportional to hv - ambient).
Stability: the relaxation is a convex combination toward a bounded
target (T clamped to MAX_TEMP), so it cannot diverge; the ambient
gate means ambient-temperature pressure anomalies (wind, old
explosions) are NOT damped away.
Cost: one subtraction + comparison per interior air cell per frame
in a cold scene; one multiply-add per hot/cold cell.

## 3. Latent heat on phase change — DONE (helper + live hooks)

Two mechanisms, both live in `Simulation::TransitionPhase`:
(a) APPARENT HEAT CAPACITY (conduction block): within +/-25 K of
    a melt/boil point, a particle's volumetric heat capacity is
    multiplied by `1 + L / (cp * 50 K)` — water boiling ~11.8x,
    water freezing ~2.6x, iron melting ~12.0x. Material lingers at
    its transition temperature while it melts/boils.
(b) ISOTHERMAL CLAMP (`AbsorbLatentHeat`, one line after
    `part_change_type` in the TEMPERATURE-transition block only):
    the new phase starts at the transition temperature; the excess
    heat that crossed the threshold in that frame is treated as
    spent on (or released by) latent heat. Only pairs with a
    tabulated latent heat are clamped (WATR/DSTW/SLTW <-> WTRV,
    <-> ICEI/SNOW; IRON <-> MIRON; LAVA <-> STNE). The pressure-
    transition block is NOT clamped (pressure changes are not
    thermal phase changes), and the THRM/PLUT lava temperature
    holds below still override the clamp where they apply.

Values (J/kg; NIST / CRC Handbook): water fusion 334e3,
vaporisation 2260e3; iron fusion 247e3 (13.8 kJ/mol),
vaporisation 6260e3 (349.6 kJ/mol); basalt solidification 400e3.
Transition temperatures: water boil 373.15 K, freeze 273.15 K;
iron melt 1811.15 K; LAVA -> STNE uses the game solidus 973.15 K
(700 C), STNE -> LAVA the table melt point 1473.15 K.
NOT implemented: per-particle melt-progress bookkeeping (would
need a new per-particle field and a change to every transition
site). The two mechanisms above capture the main observable
effect without new state.
Cost: `LatentHeatMultiplier` is a table lookup + two comparisons
per particle per frame; the clamp runs once per actual phase
change (rare).

## 4. Radiation heat transfer — DONE

In `TransitionPhase`, after the conduction block, inside the
non-insulator branch: particles above 600 K lose
`dT = kRadGame * epsilon * (T^4 - T_amb^4) / c_vol` per frame,
and each of the 8 neighbours gains 3% of the loss (max ~24%
reabsorbed; the rest is treated as lost to air / out of scene).
T^4 comes from a 100 K-step table (0..10000 K) with linear
interpolation — no `pow()` per particle (interpolation error
< 4% vs `pow`, verified in the /tmp test).

Equation / source: P/A = epsilon * sigma * (T^4 - T_amb^4),
sigma = 5.670374419e-8 W/m^2/K^4 (CODATA 2018, exact).
Emissivity: polished metals ~0.05-0.3, oxidised metal ~0.8,
non-metals ~0.85-0.95 (Incropera & DeWitt); game uses 0.3 for
iron/steel/brass, 0.15 diamond, 0.4 titanium/tungsten, 0.85 default.
Game scaling: `kRadGame = 1.5e-6`, calibrated so iron
(c_vol = 3.53e6 J/m^3/K, emissivity 0.30) at 2000 K loses ~2 K/frame,
~0.05 K/frame at 800 K, ~19 K/frame at 3500 K; loss clamped to 50 K/frame so a
MAX_TEMP plasma particle cannot freeze in a few frames.
Cost: one comparison per particle per frame below 600 K; above,
two table lookups + one neighbour loop (reuses the neighbourhood
already computed for conduction). Neighbours are heated
regardless of insulator rules (documented simplification —
radiation is not conduction).

## 5. Temperature-dependent k / rho / cp — DONE

`RealisticThermal.h`: linear-in-T approximations around 300 K,
`cp(T) = cp300 * clamp(1 + a_cp*(T-300), 0.5, 2.0)`,
`k(T) = k300 * clamp(1 + a_k*(T-300), 0.3, 4.0)`, density kept
constant (thermal expansion ~1e-4/K is not resolved at game
scale). Slopes from standard-table trends (NIST / CRC):
iron cp 449 -> ~700 J/kg/K over 300-1000 K (a_cp +0.0008/K),
iron k 80 -> ~55 (a_k -0.0004/K); air k 0.026 -> 0.068 over
300-1000 K (a_k +0.0023/K), air cp 1005 -> 1150 (a_cp +0.0002/K);
water cp ~flat (a_cp +0.0002/K), water k +0.0015/K; ice k
-0.003/K (k rises as T falls). Full per-type table in
`TempCoeffsForType()`.

Bucketing: temperatures are quantised to 300 K buckets
(`TempBucket`, 12 buckets covering 0..3600 K; hotter particles
use the top bucket, no extrapolation). `CachedPropsAtTemp(type, T)`
is built ONCE for all 512 x 12 (type, bucket) pairs (48 KiB) —
one array index per particle, exactly like `CachedProps()`.
Nothing is recomputed per degree and nothing is invalidated as
temperatures drift, so EFFICIENCY.md §2.1 stays valid: the
300 K pair table (`PairExchangeFraction`) is unchanged, and the
temperature dependence of the exchange fraction enters through
`PairTempCorrection()` — a quantised 12x12x13 table lookup (rho
levels x diffusivity-mix levels), no sqrt/divide in the hot path.
Error vs the exact on-the-fly `PairExchangeFractionT()` (one sqrt,
provided as the reference), measured in the /tmp unit test over 8
table types x 4 temperatures: worst 10.5%, same-bucket 9.2%. (An
earlier 5-level linear w grid was off by 66% on a water(1200 K) /
stone(2400 K) pair — the harmonic mean flips which material
dominates it — so the w levels are log-spaced toward the ends.)
Sign and order always right, factor clamped to [0.4, 2.5], and the
corrected product is capped at kExchangeBase = 0.25 in
`TransitionPhase` (as `ExchangeFraction` itself clamps). Both live in the shipped code:
`TransitionPhase` uses bucketed `c_i`/`c_n` (cp(T) live in the
equilibrium weighting) and multiplies the pair fraction by
`PairTempCorrection` (k(T) live in the exchange rate). At ~300 K
the correction is 1.0, so room-temperature conduction is exactly
the v0.2 cached value.
Cost: two extra array lookups per particle (c_i) / per pair
(c_n, correction) — no sqrt, no divide, no per-degree rebuild.

## 6. pH for acids/bases — HELPERS DONE, integration DEFERRED

Helpers + documentation are in `RealisticChemistry.h` §21
(namespace `RealisticChemistry`); NO element file was changed.
Storage: `parts[i].tmp2`, encoded as pH*10+1 (0 = unset, use the
type default; range 1..141 = pH 0.0..14.0; out-of-range values
fall back to default). VERIFIED FREE before use: neither
ACID.cpp nor BASE.cpp reads/writes tmp2, and none of the elements
that can turn into ACID/BASE in place (RIME, CHLO -> ACID; CAO,
ASH, AMMO -> BASE/SALT) uses tmp2. `part_change_type()` preserves
tmp2, which is safe because every source element leaves it at 0;
newly created particles get tmp2 = 0 from DefaultProperties.
Defaults: ACID pH 1.0 (strong acid, HCl ~0-1), BASE pH 13.0
(strong alkali, NaOH/KOH ~13-14; slaked lime is 12.4 — see the
life-based refinement note in §21), neutral pH 7.0.
Neutralisation: ACID + BASE -> SALT + WATR, probability per tick
`1/20 * (|dpH| / 12)` (1/20 at pH 1 vs pH 13, falling linearly
with |dpH|). `MixPH()` computes the equal-volume mixture pH from
[H+]/[OH-] concentrations (MixPH(1,13) = 7.0). `AcidStrengthFactor`
scales a dissolve rate as 10^(1-pH) (pH 1 -> 1, pH 2 -> 0.1).

DEFERRED (not my files): the actual reaction call sites in
ACID.cpp / BASE.cpp — one side should own the ACID+BASE ->
SALT+WATR reaction (see exact call sites in §21; the AMMO+ACID
-> SALT code is the pattern to copy). Optional refinements also
documented there: dissolve chance scaling with pH, BASE pH from
life (concentration). The old "No pH" bullets in
`RealisticChemistry.h` (§1 and "What is still simplified") were
updated to point at §21.
Cost: GetPH/StorePH are integer arithmetic; MixPH uses powf/
log10f but only on a neutralisation event (a few per frame at
most, never in a hot loop). This header alone adds no per-frame
cost.

## Efficiency summary (all items)

| Item | Per-frame cost added |
|---|---|
| Explosion falloff | None per frame; ~200 sqrt + table lookups per detonation only |
| Gas law | 1 subtraction + comparison per interior air cell (cold scene); 1 multiply-add per hot/cold cell |
| Latent heat | 1 table lookup + 2 comparisons per particle (multiplier); clamp runs once per phase change |
| Radiation | 1 comparison per particle below 600 K; table lookups + neighbour loop only above 600 K |
| k(T)/cp(T) | 2 extra array lookups per particle/pair; no sqrt/divide per pair |
| pH | None (helpers only; cost appears at future ACID/BASE call sites, gated on an existing neighbour pair) |

No `pow()`/`exp()` per particle per frame anywhere in the new
hot paths: `exp(-r/lambda)` and `T^4` are tabulated with linear
interpolation; the pair-fraction temperature correction is a
quantised table lookup. The only remaining `sqrt` in a per-pair
context is the exact reference `PairExchangeFractionT()`, which
is NOT called from the hot path (unit-test reference only).

## Verification

- Standalone unit test (helpers only, no simulation): compiled
  and run from /tmp (see below) — covers the exp table vs expf,
  kill probabilities, pressure totals vs vanilla, gas-law
  stability/convergence, T^4 table vs pow, radiative loss
  calibration, latent-heat values/multipliers/clamp, k(T)/cp(T)
  spot values, correction-table error vs the exact evaluation,
  and pH round-trip/mixing/chance. All checks passed (exact
  numbers in the test output; rerun with the commands below).
- `g++ -fsyntax-only` checks (see report): RealisticPhysics.h /
  RealisticThermal.h / RealisticChemistry.h via a test TU with
  meson-generated `ElementNumbers.h` produced in /tmp; Air.cpp,
  BOMB.cpp, BANG.cpp, Simulation.cpp checked the same way.
- NO full meson build was run (per task: ~10 min, conflicts with
  other workers). The integrator must do the full build + the
  Xvfb smoke test before merging.

Rerun the unit test:
  python3 /tmp/v03-gen-headers.py   # regenerates /tmp/gen/ElementNumbers.h
  g++ -std=c++20 -O2 -I ~/workspace/tpt-realistic/src -I /tmp/gen \
      /tmp/v03-test.cpp -o /tmp/v03-test && /tmp/v03-test
Syntax-check the touched TUs:
  g++ -std=c++20 -fsyntax-only -I ~/workspace/tpt-realistic/src -I /tmp/gen \
      ~/workspace/tpt-realistic/src/simulation/Air.cpp \
      ~/workspace/tpt-realistic/src/simulation/Simulation.cpp \
      ~/workspace/tpt-realistic/src/simulation/elements/BOMB.cpp \
      ~/workspace/tpt-realistic/src/simulation/elements/BANG.cpp

## Integration risks for the integrator

1. BEHAVIOUR CHANGES (intended, but visible — expect v0.2 test
   scenes to differ): water/iron/lava now linger at transition
   temperatures (latent heat); hot material cools measurably by
   radiation; BOMB kills probabilistically at range instead of
   clearing a flat disc (some particles at r = 5-8 now survive);
   BANG now destroys within r <= 4 (vanilla destroyed nothing)
   and its total pressure impulse is ~9x vanilla's single cell
   (spread over ~50 px, lower peak); hot air pressurises. The v0.2
   frame-600 comparison screenshots will NOT match — that is
   expected, not a regression.
2. `Simulation.cpp` hooks are small and marked `REALISM v0.3`,
   but they sit in `TransitionPhase`, which other workers may also
   touch — merge conflicts there are the main risk; the hooks are
   confined to the conduction block, one block after it
   (radiation), and one line after `part_change_type` in the
   temperature block (line ~2823).
3. `RealisticThermal.h` static tables grew: +48 KiB bucketed
   per-type table, +256 KiB mix-level table, +6 KiB rho-level
   table, +7.3 KiB correction table (all built once on first use;
   the mix-level build is 262k trivial iterations, ~1 ms).
   The 1 MiB pair table from v0.2 is unchanged.
4. `RealisticChemistry.h` now includes `ElementClasses.h` and
   defines `namespace RealisticChemistry` with inline functions.
   It is included by 9 element files (ACID, BMTL, CO2, GUNP,
   IRON, O2, PLNT, THRM, WATR, RUST) — all already include the
   element headers, so no new dependency cycle, but the full
   build will confirm.
5. `Air.cpp` now binds `sim.hv` in `update_air` — no conflict
   expected; the gas-law pass runs after the final `memcpy(pv)`.
6. If the integrator wants the old BOMB behaviour back for a
   specific scene, the only knobs are `kBlastP0Bomb` /
   `kBlastLambda` / `kBlastCraterRadius` in RealisticPhysics.h —
   total impulse is calibrated to vanilla, so do not raise P0
   without lowering lambda.
