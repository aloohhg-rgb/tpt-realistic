# COLOURS.md — real-world colour audit (v0.34, pass 1)

Element `Colour` values audited against real-world appearance. No new elements; IDs frozen at 451. Colourless gases/liquids keep a faint tint so they remain visible in game — these deliberate deviations are noted per row. Elements already matching reality (e.g. CHLO yellow-green, NO2 brown, BROM dark red-brown, IODN violet-grey, SULF yellow, CUSO blue vitriol, PERM purple, PDIC dichromate orange, PRUS/AZUR/ULTR blues, VERM vermilion, flame-test salts) were left unchanged. Graphics-function colours were also audited: FIRE life-based flame table, CFLM cold-flame blue, PLSM violet plasma and LAVA temperature-driven red-to-yellow-white glow already follow blackbody/flame behaviour and were kept.

## Changed colours (78)

| Element | Old | New | Real-world basis |
|---------|-----|-----|------------------|
| ACID | #ED55FF | #E8E0A8 | Concentrated sulfuric acid is colourless to pale yellow; was magenta. Pale tint retained to stay distinct from water. |
| BASE | #90D5FF | #D8E8DC | Sodium hydroxide solution is colourless; was sky blue. Faint tint retained for distinguishability. |
| CAUS | #80FFA0 | #F0F2EC | Caustic soda is white pellets / colourless solution; was neon green. |
| WATR | #2030D0 | #2E5FA3 | Water is pale blue in bulk; was saturated royal blue. Still saturated enough to read as water in game (deliberate deviation). |
| DSTW | #1020C0 | #3A6FB8 | Distilled water, same pale blue as water, slightly lighter to distinguish. |
| SLTW | #4050F0 | #2E7F86 | Seawater reads blue-green; was violet-blue. |
| FRZW | #1020C0 | #5A8FC8 | Near-freezing water, paler blue than WATR. |
| BRIN | #3050C8 | #7FA8B8 | Brine is colourless; was dark blue. Pale blue-grey tint retained. |
| GUNP | #C0C0D0 | #3A3A3E | Black powder is black-grey; was pale lavender. |
| CO2 | #666666 | #9AA0A2 | Carbon dioxide is colourless; faint grey retained so the gas is visible. |
| O2 | #80A0FF | #B8CCE0 | Oxygen gas is colourless (liquid O2 is pale blue); faint blue tint retained. |
| H2 | #5070FF | #C8D4E4 | Hydrogen is colourless; faint tint retained. |
| CH4 | #C0E0FF | #D4DEE2 | Methane is colourless; faint tint retained, greyer than H2. |
| GAS | #E0FF20 | #C8D8A8 | Fuel gas is colourless; pale yellow-green tint retained, was neon yellow-green. |
| NITR | #20E010 | #D8E4EC | Nitroglycerin is a colourless to pale-yellow oily liquid; was neon green. |
| DEUT | #00153F | #4A7FB8 | Heavy water is colourless like water; deeper blue tint retained to distinguish from WATR. |
| WTRV | #A0A0FF | #C4D2DE | Steam/water vapour is colourless; faint blue-grey retained. |
| SMKE | #222222 | #55524E | Smoke is grey; was near-black. |
| MERC | #736B6D | #B8BCC0 | Mercury is a silvery liquid metal; was brown-grey. |
| PLUT | #407020 | #8A8D84 | Plutonium is silvery-grey, tarnishing olive-grey; was green. |
| URAN | #707020 | #7C7F72 | Uranium metal is silvery-grey, oxidising to olive-grey. |
| SEED | #88E788 | #8A6B42 | Seeds are typically brown; were bright green. |
| BRCK | #808080 | #A0522D | Fired clay brick is red-brown; was grey. |
| WOOD | #C0A040 | #9A6B3F | Wood is brown; was golden yellow. |
| DESL | #440000 | #6B4A1E | Diesel is amber-brown; was dark red. |
| GLAS | #404040 | #A8C4C0 | Soda-lime glass has a pale aqua tint from iron impurities; was dark grey. |
| BTRY | #858505 | #4A4A52 | Battery casing dark grey; was olive. |
| DUST | #FFE0A0 | #D8C49A | Household/organic dust is tan-grey. |
| SAND | #FFD090 | #E3C078 | Quartz sand is tan; was pale orange. |
| OIL | #404010 | #3B2F1A | Crude oil is near-black brown; was dark olive. |
| METL | #404060 | #7A7F85 | Generic metal: steel grey; was dark blue-grey. |
| BMTL | #505070 | #8E9299 | Breakable metal: aluminium-like grey; was purple-grey. |
| CLST | #E4A4A4 | #B08A6E | Clay dust is earthy tan; was pink. |
| GEL | #FF9900 | #D8CDB4 | Generic gel is translucent cream; was orange. |
| RIBO | #FFF8E7 | #E8A81C | Riboflavin (vitamin B2) is yellow-orange; was near-white. |
| INSL | #9EA3B6 | #F2F2EE | Insulin is a white powder; was periwinkle. |
| MELA | #C8D8F0 | #F0EEE6 | Melatonin is off-white; was pale blue. |
| SERO | #D8C8E8 | #EFEAE2 | Serotonin salt is off-white; was lavender. |
| ESTR | #F0C8D8 | #F4F0E8 | Estradiol is white; was pink. |
| TEST | #F0D8A0 | #F2EEE2 | Testosterone is white; was tan. |
| CAFF | #E6D7B8 | #F5F2EA | Caffeine is white; was tan. |
| MALC | #C8E8A0 | #F4F4EC | Malic acid is white; was light green. |
| AKET | #E0D8F0 | #F0EDE4 | Alpha-ketoglutarate salt is white; was lavender. |
| ISOC | #D8E8C0 | #EFF2E8 | Isocitrate salt is white; was light green. |
| OXAL | #E8F0E8 | #F6F6F0 | Oxalic acid dihydrate is white. |
| LIMN | #F2C230 | #E8D88A | Limonene is colourless to pale yellow; was saturated yellow. |
| MAGN | #D8D8DC | #C9CDD2 | Magnesium is silvery-white metal. |
| FESU | #4A4038 | #8A6A42 | Pyrrhotite is bronze-brown; was near-black brown. |
| APAT | #8A7A5A | #6E9A7A | Apatite is commonly green (also blue/brown); was brown. |
| QRTZ | #AADDDD | #D8E2E0 | Quartz is colourless to white translucent; was cyan. |
| LIME | #D8D0C0 | #EFEAD8 | Quicklime (CaO) is white. |
| PVCL | #D8D8DC | #EDEDE8 | PVC is white/off-white; was grey. |
| FATT | #E8D890 | #F0E6CC | Solid fat (tallow/lard) is cream-white; was yellow. |
| BENZ | #E4E0C8 | #E9EDE4 | Benzene is colourless; faint tint retained. |
| TOLU | #D8E4D0 | #E4EBE6 | Toluene is colourless; faint tint retained. |
| GLYC | #D8E8D0 | #E6EEE8 | Glycerol is colourless viscous liquid; faint tint retained. |
| ZNCL | #E2E8DC | #EFF0EA | Zinc chloride is white deliquescent solid. |
| DOPA | #E8D8B0 | #EFE8D8 | Levodopa is white (darkens on oxidation). |
| VANL | #F6EBC8 | #F4EFE0 | Vanillin is white needles. |
| MENT | #DFF2E8 | #EEF4EE | Menthol is white crystals. |
| PINN | #D8E4C0 | #E2EBD8 | Alpha-pinene is colourless; faint tint retained. |
| CARN | #F0EAF5 | #F2EEE8 | L-carnitine is white; was lavender-tinted. |
| ARGS | #E2EAF2 | #EEF0EA | Argininosuccinate salt is white; was blue-tinted. |
| PUTR | #F2E2E8 | #F2ECE8 | Putrescine dihydrochloride is white; was pink-tinted. |
| HNO3 | #E8D44A | #E8D88A | Nitric acid is colourless to pale yellow (dissolved NO2); was saturated yellow. |
| FLUO | #E8E88A | #D8E06A | Fluorine gas is pale yellow-green. |
| H2S | #C8D84A | #D8DCB0 | Hydrogen sulfide is colourless; faint yellow tint retained as hazard cue (deliberate deviation). |
| OZON | #7AB8E8 | #A8CCE8 | Ozone gas is pale blue. |
| CMON | #B0C4DE | #CBD6DE | Carbon monoxide is colourless; faint tint retained. |
| N2OX | #C8D8E8 | #DCE6EC | Nitrous oxide is colourless; faint tint retained. |
| PROP | #B8D8E8 | #D8E2E6 | Propane gas is colourless; faint tint retained. |
| BUTN | #A8D0E8 | #D2DEE4 | Butane gas is colourless; faint tint retained. |
| PRPE | #C8E0C0 | #DCE6DC | Propene gas is colourless; faint tint retained. |
| GALN | #707880 | #5E6468 | Galena (PbS) is lead-grey metallic. |
| PERM | #7A1E7A | #6E146E | Potassium permanganate is deep purple. |
| MALA | #1E9E6A | #1F7A4D | Malachite is banded deep green. |
| BARI | #D8D0B8 | #C4BBA6 | Barium metal is silvery-white, tarnishing grey. |
| LITH | #B6AABF | #C8C4C8 | Lithium metal is silvery; was lavender. |

## Palette screenshots

`palette-v34-before.png` / `palette-v34-after.png` (repo root, not pushed): same 48-block scene (`run-v34-palette/autorun.lua`) rendered with the v0.33 binary before the colour changes and with the v0.34 binary after.

## Pass 2 (v0.35)

Remaining elements audited: solids/liquids/gases, solution and
oxidation-state colours, flame colours, molten/glow colours and
temperature/state-varying graphics functions. Already-correct colours
kept include the pigments and solution colours from pass 1, NIOH green
nickel hydroxide, CUOX black, FERO/HEMA red-brown hematite, MAGT black
magnetite, PBOX litharge yellow, LITM/LITR litmus blue/red, COPR/BRAS/
BRON copper alloys, and the silvery metals (ALUM/MAGN/NICK/TIN/SILV/
PTNM/PALL/CHRM/INDI/CERI/CADM/STRN/SODM/RBDM). Deliberate deviations
kept for gameplay coding: PSCN/NSCN retain muted red/blue doping coding
on a silicon-grey base, NBLE keeps neon-like orange discharge colour,
RUBR stays vulcanised-tyre black (raw natural rubber is pale cream),
FUSE keeps green safety-fuse colour, and fictional elements
(BIZR/VOID/VIRS/EXOT/ISOZ etc.) are untouched. Graphics functions:
CFLM cold-flame blue, PLSM violet plasma and LAVA temperature glow kept;
FIRE flame table, PLNT leaf table and SLCN sparkle table corrected
below. Colourless substances again keep a faint visibility tint.

### Pass-1 refinements (6)

Pass 1 misidentified two elements and left three blues too close
together; corrected here.

| Element | Old | New | Real-world basis |
|---------|-----|-----|------------------|
| RIBO | #E8A81C | #F6F2E8 | RIBO is ribose (white sugar), not riboflavin; pass 1 yellow-orange was wrong. |
| INSL | #F2F2EE | #A8AEC0 | INSL is the electrical insulator (ceramic grey-blue), not insulin; also restores contrast against white powders. |
| DSTW | #3A6FB8 | #6FA3D0 | Distilled water paler than WATR; pass-1 value was nearly identical to WATR #2E5FA3. |
| FRZW | #5A8FC8 | #8FB8DC | Near-freezing water palest of the water family, distinct from DSTW. |
| DEUT | #4A7FB8 | #2E6EA8 | Heavy water deeper blue than DSTW so the two no longer collide. |
| HNO3 | #E8D88A | #E3C878 | Nitric acid deeper yellow (dissolved NO2) to separate from ACID #E8E0A8 and HSO4 #E8E4C8. |

### Changed colours, pass 2 (62)

| Element | Old | New | Real-world basis |
|---------|-----|-----|------------------|
| AMMO | #C0D8FF | #DCE8EE | Ammonia gas is colourless; was saturated blue, faint tint retained. |
| ASH | #9A9A9A | #B0ACA4 | Wood ash is pale grey. |
| BANG | #C05050 | #E8D88A | TNT is pale yellow crystals; was red. |
| BGLA | #606060 | #9AB8B4 | Broken glass keeps the pale aqua tint of GLAS; was dark grey. |
| BRMT | #705060 | #7A6A5E | Broken/rusted metal is brown-grey; was purple-grey. |
| CACA | #8A7F70 | #5A564E | Calcium carbide lumps are grey-black. |
| CBNW | #2030D0 | #4A86B8 | Carbonated water is near-colourless; pale blue retained, was saturated royal blue. |
| CNCT | #C0C0C0 | #A8A8A2 | Cured concrete is mid grey, darker than pass-1 value. |
| CRMC | #D6D1D4 | #C4A88E | Stoneware ceramic is tan; was lilac-grey. |
| DMND | #CCFFFF | #E8F2F2 | Diamond is colourless; was cyan. |
| DRIC | #E0E0E0 | #F2F6F8 | Dry ice is white frost. |
| ELYT | #D8C86A | #E4DCA8 | Li-ion electrolyte is colourless to pale straw; was saturated yellow. |
| ETHN | #C8DCE8 | #DCE6EA | Ethene gas is colourless; faint tint retained. |
| EUGN | #C89858 | #E4D8A8 | Eugenol is colourless to pale yellow; was brown. |
| FOG | #AAAAAA | #C8CCCC | Fog is pale grey-white. |
| GALL | #B8C8E0 | #C4CBD2 | Gallium is silvery metal; blue tint removed. |
| HPOX | #CFE8F5 | #E2EEF2 | Hydrogen peroxide is colourless; faint tint retained. |
| HFAC | #D8E8C8 | #E4EEE4 | Hydrofluoric acid is colourless; faint green hazard tint retained (deliberate deviation). |
| ICEI | #A0C0FF | #B8D4E8 | Ice is pale blue-white; was saturated blue. |
| LNTG | #80A0DF | #A8C4DC | Liquid nitrogen is colourless; pale blue mist tint retained, was saturated. |
| LO2 | #80A0EF | #7FA8D8 | Liquid oxygen is genuinely pale blue, kept deeper than LNTG to distinguish. |
| MWAX | #E0E0AA | #EDE3C0 | Liquid wax is translucent cream. |
| NICE | #C0E0FF | #E4EEF4 | Nitrogen ice is white. |
| PLEX | #D080E0 | #EDE8DC | C-4 is off-white putty; was purple. |
| PLNT | #0CAC00 | #3E8E2F | Leaf green; was neon green. Leaf-colour table usual-green entry matched (12,172,0) -> (62,142,47); dye-coded leaf colours kept. |
| PQRT | #88BBBB | #DCE4E0 | Powdered quartz is white-grey like QRTZ; was cyan. |
| PSCN | #805050 | #8A6A5E | Silicon is dark grey; muted red retained as p-type coding (deliberate deviation). |
| NSCN | #505080 | #5E6E8A | Silicon is dark grey; muted blue retained as n-type coding (deliberate deviation). |
| RFGL | #84C2CF | #B8D8DC | Liquid refrigerant is colourless; faint tint retained. |
| RFRG | #72D2D4 | #C4DEE0 | Refrigerant gas is colourless; faint tint retained, was saturated cyan. |
| RIME | #CCCCCC | #EEF2F2 | Rime frost is white. |
| ROCK | #727272 | #6E6A64 | Rock is warm grey. |
| STNE | #A0A0A0 | #98948C | Stone is warm grey, lighter than ROCK. |
| SAWD | #F0F0A0 | #DCC08A | Sawdust is pale wood tan; was neon yellow. |
| SLCN | #BCCDDF | #6A7684 | Silicon powder is dark grey with metallic lustre; sparkle table blues desaturated to match. |
| SNOW | #C0E0FF | #F4F8FA | Snow is white; was blue. |
| SO2 | #C8D8E0 | #DCE4E2 | Sulfur dioxide is colourless; faint tint retained. |
| SO3 | #E8E0C8 | #ECE8DC | Sulfur trioxide is white fuming solid/liquid. |
| SPNG | #FFBE30 | #E8C86A | Sponge is yellow-tan; was saturated orange. |
| THRM | #A08090 | #8A6A58 | Thermite (iron oxide + aluminium) is reddish grey; was mauve. |
| TTAN | #909090 | #A8ADB2 | Titanium is silvery grey, kept darker than fork TITN to distinguish. |
| TUNG | #505050 | #8A8D90 | Tungsten is steel-grey; was near-black. |
| VINE | #079A00 | #3A7D2A | Vine foliage green; was neon green. |
| WAX | #F0F0BB | #EFE6CC | Wax is cream-white. |
| ADRE | #F0E0C8 | #F4EFE2 | Adrenaline is white (darkens on oxidation). |
| ATPS | #FFF2CC | #F6F2E4 | ATP salt is white. |
| CORT | #E8E0B8 | #F2EFE4 | Cortisol is white. |
| DAPH | #C8B890 | #E6DCC4 | Diammonium phosphate granules are cream. |
| MAPH | #D8C8A8 | #EEE6D4 | Monoammonium phosphate is white. |
| THYR | #E0C8A8 | #F0EAD8 | Thyroxine is off-white. |
| VITD | #F6E8B0 | #F4EFE0 | Vitamin D is white. |
| RETI | #F0D060 | #ECD88A | Retinol is pale yellow. |
| TOCP | #D8A838 | #E0C078 | Alpha-tocopherol is pale amber oil. |
| LINO | #E0D080 | #E8DC9E | Linoleic acid is pale yellow oil. |
| PENT | #E8E0C0 | #EAEFEA | Pentane is colourless; faint tint retained. |
| KAOL | #E8DCC8 | #F0EAE0 | Kaolin is white clay. |
| FOLA | #F0C040 | #E8A81C | Folic acid is yellow-orange crystals, deepened. |
| DEOX | #FAF0DC | #F6F2E8 | Deoxyribose is white. |
| BWAX | #E8C860 | #DFB95C | Beeswax is golden yellow, softened. |
| YEST | #EEE0C0 | #E4D4AC | Yeast is cream-tan. |
| MIRON | #FF6000 | #FF9A28 | Molten iron near 1538 C glows yellow-orange, not deep orange. |
| MGLS | #FF8030 | #FF9838 | Molten glass near 1200 C glows orange-yellow. |

### Graphics-function colours (pass 2)

- FIRE flame table (`Renderer::flameTable`): stops #60300F -> #7A2E08
  (0.50), #DFBF6F -> #FFC46B (0.90), #AF9F0F -> #FFE8B0 (1.00):
  hydrocarbon flame runs deep orange to orange-yellow to pale yellow
  core, not olive-yellow.
- PLNT leaf table and SLCN sparkle table: see PLNT/SLCN rows above.
- CFLM blue, PLSM violet and LAVA temperature-driven glow audited and
  kept (blackbody-consistent).

Palette screenshots: `palette-v35-before.png` / `palette-v35-after.png`
(repo root, not pushed): same 48-block scene (`run-v35-palette/autorun.lua`)
rendered with the v0.34 binary before the pass-2 changes and with the
v0.35 binary after.

## Pass 3 (v0.36)

Coverage after passes 1-2 was essentially complete for
clearly-wrong colours: the remaining high-saturation
elements are fictional/electronics coding
(BIZR/VIRS/EXOT/sensors/clones/portals), pigments
(AZUR/MALA/PRUS/ULTR/VERM/MADR/OCHR/CUSO/PERM/PDIC/
litmus), flame-test and discharge colours, or genuinely
saturated substances (BROM, CHLO, SULF, CARO, FOLA).
Pass 3 therefore focused on (a) the last clearly-wrong
values (POLO olive, LIFP light olive, ADEN/GUAN/CYST/
TRYP/MALT cream/tan whites), (b) distinguishability
conflicts among commonly co-occurring elements:
identical PYRT/CHAL, RESN/BRAS, ANTM/INDI/NICK/CADM
silver cluster, MERC/TITN/SOLD/ZIRC cluster,
LEAD/SLCN, GRPH/GUNP, KCLO/ANIT, NH4C/POTA,
UREA/SODA, TIOX/ZNOX/BORC, STEA/STAR, PALA/CELL,
ETRD/INST, near-identical colourless liquids
(ACET/ETOH/MTOH) and faint-tint gases, and the
white-powder cluster (spread by lightness/warmth only;
real whites stay white - deliberate), and (c)
graphics-function colours below. Deliberate deviations
kept: fictional/electronics coding, PSCN/NSCN doping
coding, NBLE discharge orange, RUBR vulcanised black,
FUSE/FSEP green, LIFE GoL green, BRCK pipe-glow blue,
GEL viscosity coding (softened, below), Renderer
heat/pressure/velocity colour modes (data visualisation,
not substance colour), faint tints on colourless
substances, and the THYM/THYN and gas-tint spreads
noted per row.

### Changed colours, pass 3 (91)

| Element | Old | New | Real-world basis |
|---------|-----|-----|------------------|
| IRON | #707070 | #6E6A66 | Iron is warm silvery-grey; was neutral grey, now distinct from METL/STEL. |
| CHLO | #B8D94A | #A8C93A | Chlorine is deeper yellow-green; separated from pale FLUO. |
| FRZZ | #C0E0FF | #9CC8E8 | Freeze powder deepened to separate from SNOW/ICEI whites (fictional coding kept). |
| POLO | #506030 | #7E8288 | Polonium is silvery-grey; was olive green. Graphics grey aligned. |
| RESN | #D8A838 | #C98A2E | Rosin is deeper amber; was identical to BRAS brass. |
| PYRT | #C8A838 | #CFC08A | Pyrite is pale brass; was identical to CHAL. |
| CHAL | #C8A838 | #C9A227 | Chalcopyrite is deeper golden-yellow than pyrite. |
| PBOX | #D8A03C | #E0B84A | Litharge is paler yellow; was near-identical to BRAS. |
| FERO | #8A2A1A | #9A3A22 | Iron(III) oxide pigment is brighter red-brown; separated from HEMA. |
| HEMA | #8A3324 | #7A2E20 | Hematite mineral is darker red-brown than FERO pigment. |
| BAUX | #B06A3B | #BC7A44 | Bauxite lightened away from BRCK brick red-brown. |
| CASS | #4A3628 | #55453A | Cassiterite is brown-black with grey cast; separated from PEAT/HUMS. |
| GRPH | #3A3A42 | #33383F | Graphite is blue-grey black; was identical to GUNP. |
| SOOT | #1A1A1A | #141210 | Soot is warm near-black; separated from COAL. |
| CUOX | #2A2226 | #241E1C | Copper(II) oxide is warm black; separated from MAGT. |
| MAGT | #2A2A2E | #35383E | Magnetite has blue-grey metallic sheen; separated from CUOX/LICO. |
| LIFP | #5A6B4A | #4E5A4C | LiFePO4 cathode is dark grey-green; was light olive. |
| ETOH | #E8F0F5 | #E6F0EA | Ethanol colourless; faint tint spread from ACET/MTOH (visibility coding). |
| ACET | #E8F0F8 | #DCEBF2 | Acetone colourless; cooler faint tint vs ETOH/MTOH. |
| MTOH | #DFF2E8 | #D8EEDC | Methanol colourless; greener faint tint vs ETOH/ACET. |
| ETOV | #DCE8F0 | #E2EEE8 | Ethanol vapour colourless; paler than ETOH liquid. |
| STEA | #F0EAD8 | #F4EFE6 | Stearic acid is white waxy solid; was identical to STAR starch. |
| PALA | #EDE6D0 | #F2EDE2 | Palmitic acid is white; was identical to CELL pulp. |
| AGIO | #EFE3B0 | #E8D878 | Silver iodide is deeper yellow; separated from pale AGBR. |
| ADEN | #F2E8CF | #F4F1E8 | Adenine is white; was cream. |
| GUAN | #E8E4D8 | #EEEEE6 | Guanine is white pearly; was cream-grey. |
| DURL | #D6D9DC | #C9CDD2 | Duralumin slightly darker than ALUM to distinguish alloy from pure metal. |
| ANTM | #C0C8D0 | #B8C4D0 | Antimony is bluish-white; was identical to INDI/NICK. |
| INDI | #C0C8D0 | #C8CCD4 | Indium is silvery-white; separated from ANTM/NICK/CADM cluster. |
| NICK | #C0C8D0 | #C8C4BC | Nickel has warm silvery tint; separated from ANTM/INDI/CADM. |
| CADM | #C0C8CC | #BCC8D4 | Cadmium is blue-white metal; separated from ANTM/INDI/NICK. |
| MERC | #B8BCC0 | #C4C9CE | Mercury is bright silvery liquid; was identical to TITN. |
| TITN | #B8BCC0 | #AEB4BA | Titanium is darker grey than MERC/TTAN pair. |
| SOLD | #B8BCC2 | #A8ACB0 | Solder is dull grey; separated from MERC/TITN/ZIRC cluster. |
| PEWT | #C8CCD0 | #B4B8BC | Pewter is dull grey; was near-white silver cluster. |
| PALL | #D8D8DC | #D0D4D8 | Palladium silvery-white; separated from ALUM/MAGN. |
| CERI | #C0C4C8 | #B0B4B8 | Cerium is iron-grey; darkened from silver cluster. |
| ZIRC | #B8BCC4 | #C2C6CC | Zirconium silvery-grey; separated from MERC/TITN/SOLD. |
| BMTL | #8E9299 | #A2A8AE | Breakable metal aluminium-like, lightened away from STEL/METL. |
| LEAD | #6E7680 | #646A72 | Lead is dark blue-grey; was near-identical to SLCN. |
| SELN | #6E6E72 | #76726E | Grey selenium is warm grey; separated from LEAD. |
| TUNG | #8A8D90 | #86898E | Tungsten steel-grey, separated from METL. |
| AMMO | #DCE8EE | #D8E6F0 | Ammonia colourless; faint blue tint spread within gas cluster. |
| SO2 | #DCE4E2 | #E2E4D4 | Sulfur dioxide colourless; warm faint tint (sulfur cue, deliberate). |
| ETHN | #DCE6EA | #E0E8E2 | Ethene colourless; faint tint spread within gas cluster. |
| PRPE | #DCE6DC | #D4E4D0 | Propene colourless; greener faint tint vs ETHN/PROP. |
| PROP | #D8E2E6 | #DCE2E6 | Propane colourless; neutral faint tint. |
| BUTN | #D2DEE4 | #D0DCE8 | Butane colourless; bluer faint tint vs PROP. |
| N2OX | #DCE6EC | #E4EAF2 | Nitrous oxide colourless; palest gas tint. |
| CMON | #CBD6DE | #C8D2DC | Carbon monoxide colourless; darker tint as toxicity cue (deliberate). |
| H2 | #C8D4E4 | #C4D2E8 | Hydrogen colourless; faint blue tint spread from O2. |
| O2 | #B8CCE0 | #AEC8E4 | Oxygen colourless (liquid pale blue); deepest blue gas tint to distinguish. |
| CH4 | #D4DEE2 | #D8E2DA | Methane colourless; faint green-grey tint. |
| WTRV | #C4D2DE | #CBD8E4 | Steam colourless; faint blue-grey, separated from gases. |
| KCLO | #F2F2EC | #EEF0E8 | Potassium chlorate white; was identical to ANIT. |
| ANIT | #F2F2EC | #F4F2EC | Ammonium nitrate warm white prills; separated from KCLO/KNO3. |
| KNO3 | #F0F0EA | #EDEEE6 | Potassium nitrate white; separated from KCLO/ANIT/KOH cluster. |
| NH4C | #E8E8E0 | #ECEAE4 | Ammonium chloride white; was identical to POTA. |
| UREA | #F5F5F0 | #F2F2EA | Urea white; was identical to SODA. |
| THIO | #EDE6D6 | #F0ECE0 | Sodium thiosulfate white; lightened from cream. |
| HQON | #E8E0D0 | #EFE8D8 | Hydroquinone white (darkens on oxidation); lightened. |
| TIOX | #F8F8F4 | #FAFAFC | Titanium dioxide is brightest white pigment; was identical to ZNOX/BORC. |
| ZNOX | #F8F8F4 | #F2F2EC | Zinc oxide white; separated from TIOX. |
| BORC | #F8F8F4 | #F4F4EE | Boric acid white flakes; separated from TIOX/ZNOX. |
| GYPS | #E8E0D0 | #EDE6D8 | Plaster of Paris off-white; separated from CALC/LIME. |
| CALC | #E8E0C8 | #E2D8BC | Calcite/limestone is buff cream; deepened from GYPS/LIME cluster. |
| PHAC | #E4EFE8 | #E8EEDC | Phosphoric acid colourless syrup; warm tint vs HFAC green hazard tint. |
| ACOH | #EAF2F0 | #ECF2EE | Acetic acid colourless; faint tint spread within solvent cluster. |
| BENZ | #E9EDE4 | #E6EBE8 | Benzene colourless; faint tint spread from TOLU/GLYC. |
| TOLU | #E4EBE6 | #E0EAE2 | Toluene colourless; faint tint spread from BENZ. |
| GLYC | #E6EEE8 | #EAF0E4 | Glycerol colourless; warm faint tint for viscous liquid. |
| PINN | #E2EBD8 | #DCE8CC | Alpha-pinene colourless; greener tint (pine cue, deliberate). |
| FORA | #F0E8D8 | #ECF0E8 | Formic acid colourless; was cream. |
| CYST | #EDE6D6 | #F2EEE4 | Cysteine is white; lightened from cream. |
| TRYP | #E8DCC8 | #F0EAE0 | Tryptophan is white; lightened from tan. |
| THYM | #EDE6D0 | #EFE3C8 | Thymol white crystals; warm tint to separate from THYN thymine (deliberate). |
| THYN | #EFE6D0 | #F4F0E6 | Thymine is white; separated from THYM thymol. |
| PYRU | #F0E6C8 | #F4F0E4 | Sodium pyruvate is white; was cream. |
| LACO | #E8E0D0 | #F0ECE2 | Calcium lactate is white; lightened. |
| SUCR | #FFFFFF | #FAF7F0 | Sucrose white; softened from pure white SALT. |
| ASCO | #FFFFFF | #F8F6EE | Ascorbic acid white; softened from pure white. |
| LYSN | #FFF8DC | #F8F2E2 | Lysine white; was cornsilk yellow-white. |
| THIA | #F8F0E0 | #F6F1E6 | Thiamine white; lightened from cream. |
| CITR | #F5F0DC | #F6F2E6 | Citric acid white; lightened from cream. |
| MALT | #EDE0C8 | #F2EAD6 | Maltose is white; was tan. |
| ERGO | #E8E0C8 | #EFE8D6 | Ergosterol is white; lightened from cream. |
| LIGH | #FFFFC0 | #EAF2FF | Lightning is white-blue; menu colour aligned with graphics. |
| THDR | #FFFFA0 | #FFF2B0 | Lightning bolt pale yellow-white; separated from LIGH. |
| ETRD | #404040 | #4A4A4E | Electrode graphite grey; was identical to INST. |
| POLY | #F0EDE4 | #E8E4D8 | Polyethylene is waxy translucent; separated from PLST/PVCL whites. |
| OLEA | #E8E0A0 | #DFD08A | Oleic acid is pale yellow oil; deepened from LIMN/BANG cluster. |

### Graphics-function colours (pass 3)

- BASE graphics overrode the pass-1 pale Colour with
  saturated blues (#334CD8/#5883E8/#7DBAF7 by life);
  now pale caustic tints #B9D2C4/#C9DED2/#D8E8DC.
- ACID concentration brightening (+4/+1/+2 per step,
  saturating pink-white) softened to +1/+0.5/0.
- GEL viscosity interpolation orange #FFBA00 -> blue
  #2030D0 softened to cream #D8CDB4 -> grey-blue
  #8FA8B8 (viscosity coding retained, deliberate).
- SMKE graphics fixed grey 55 aligned to Colour
  #55524E (85,82,78); POLO graphics grey aligned to
  new Colour #7E8288.
- LITH exploding-lithium flame #FFA040 orange ->
  #E02040 crimson (lithium flame colour).
- PLNT/VINE hot scorch added red+blue (magenta);
  now browns (red up slightly, green/blue down).
  Cold frost added green+blue (cyan); now whitens.
- WOOD cold frost turned wood blue (+150 blue);
  now whitens like rime.
- Audited and kept: FIRE/CFLM/PLSM flame tables,
  LAVA life-driven glow, COAL ember glow, SLCN
  sparkle, PLNT leaf table, EMBR/SPRK/LIGH glow,
  PHOT/FILT/BIZR wavelength coding, PIPE direction
  coding, WIRE/WIFI/SWCH electronics coding.

Palette screenshots: `palette-v36-before.png` /
`palette-v36-after.png` (repo root, not pushed): same
48-block scene (`run-v36-palette/autorun.lua`) rendered
with the v0.35 binary before the pass-3 changes and
with the v0.36 binary after.

## Pass 4 (v0.37, final sweep)

Honest assessment: after passes 1-3 (237 elements
changed) there were essentially no clearly-wrong
hues left. A full re-audit of all 451 `Colour`
values found the remaining high-saturation elements
are fictional/electronics coding
(BIZR/VIRS/EXOT/sensors/clones/portals/rays),
pigments (AZUR/MALA/PRUS/ULTR/VERM/MADR/OCHR/
CUSO/PERM/PDIC/litmus), flame/discharge colours,
or genuinely saturated substances (BROM, CHLO,
SULF, CARO, FOLA, GOLD, COPR). What remained was
distinguishability debt: four amino acids still
pure white identical to SALT/PHOT, pass-3 spreads
that landed on another element's exact value
(DURL=MAGN, HQON=DOPA, TRYP=KAOL), and the last
exact-duplicate white/off-white clusters
(AMSU/LIPF/POLY, STAR/THYR, BORX/UREA, VANL/VITD,
CAMP/MALC, BORC/CALH, ALAN/PHEN, CREA/PAPR,
CYTS/MGOX/SODA, DEOX/PLST/RIBO, FUMA/TEFL,
AKET/BNIT/CAO/SEPR/URAC, BANG/LIMN, TYRO/WHOL).
Pass 4 spreads those by lightness/warmth only
(real whites stay white - deliberate), plus
RBDM/KOH neutral greys warmed and BISM pink
deepened. Remaining exact duplicates are
deliberate coding pairs only (BVBR/VIBR,
GRAV/NBHL, DCEL/RPEL, shields/spawn points,
stickmen/FIGH, BOMB/EMBR, SALT/PHOT/BRAY/NWHL
pure white). No colours were churned for their
own sake; weight this round shifted to cross
reactions (see REALISM.md Round 37).

### Changed colours, pass 4 (30)

| Element | Old | New | Real-world basis |
|---------|-----|-----|------------------|
| GLUT | #FFFFFF | #F6F3EA | Glutamic acid is white; was pure white identical to SALT/PHOT. |
| GLYN | #FFFFFF | #F8F5EE | Glycine is white; was pure white identical to SALT/PHOT. |
| PROL | #FFFFFF | #F4F1E8 | Proline is white; was pure white identical to SALT/PHOT. |
| SERI | #FFFFFF | #F7F4EC | Serine is white; was pure white identical to SALT/PHOT. |
| DURL | #C9CDD2 | #BFC7CE | Duralumin darker than MAGN; pass-3 value was identical to MAGN. |
| LIMN | #E8D88A | #EDE2AC | Limonene is colourless to pale yellow; was identical to BANG TNT. |
| AMSU | #E8E4D8 | #DED8C8 | Ammonium sulfate fertiliser granules are grey-buff; was identical to LIPF/POLY. |
| LIPF | #E8E4D8 | #E4E0D2 | Lithium hexafluorophosphate is off-white; was identical to AMSU/POLY. |
| HQON | #EFE8D8 | #F2ECDC | Hydroquinone is white; pass-3 value was identical to DOPA. |
| THYR | #F0EAD8 | #EDE4D2 | Thyroxine is off-white; was identical to STAR starch. |
| TRYP | #F0EAE0 | #F4EEE2 | Tryptophan is white; pass-3 value was identical to KAOL. |
| BORX | #F2F2EA | #EEF0E4 | Borax is white; was identical to UREA. |
| VITD | #F4EFE0 | #F6F2E4 | Vitamin D is white; was identical to VANL. |
| CAMP | #F4F4EC | #F6F4EA | Camphor is waxy white; was identical to MALC. |
| CALH | #F4F4EE | #EFF0E6 | Slaked lime is white; was identical to BORC. |
| ALAN | #F5F0E6 | #F7F2E8 | Alanine is white; was identical to PHEN. |
| CREA | #F5F2E8 | #F3EFE4 | Creatine is white; was identical to PAPR paper. |
| CYTS | #F5F5F0 | #F3F3EC | Cytosine is white; was identical to MGOX/SODA. |
| MGOX | #F5F5F0 | #F7F7F2 | Magnesia is bright white refractory; was identical to CYTS/SODA. |
| PLST | #F6F2E8 | #F2F0EA | Polystyrene foam is grey-white; was identical to DEOX/RIBO. |
| RIBO | #F6F2E8 | #F8F4EA | Ribose is white sugar; was identical to DEOX/PLST. |
| FUMA | #F8F8F8 | #F6F6F0 | Fumaric acid is white; was identical to TEFL PTFE. |
| BNIT | #F0EDE4 | #F4F4F0 | Boron nitride white graphite is bright white; was identical to AKET/CAO/SEPR/URAC. |
| CAO | #F0EDE4 | #ECE8DA | Quicklime is buff white; was identical to AKET/BNIT/SEPR/URAC. |
| SEPR | #F0EDE4 | #E8EAE2 | Polyolefin separator is translucent grey-white; was identical to AKET/BNIT/CAO/URAC. |
| URAC | #F0EDE4 | #F2EEE6 | Uracil is white; was identical to AKET/BNIT/CAO/SEPR. |
| TYRO | #EFEFEF | #F2F0EA | Tyrosine is white; was identical to WHOL vent coding. |
| RBDM | #CCCCCC | #D2CACA | Rubidium is warm silvery metal; was flat neutral grey. |
| KOH | #F0F0F0 | #F0EEE6 | Potassium hydroxide pellets are warm white; was neutral grey-white. |
| BISM | #E0C8C8 | #DCC0C4 | Bismuth is pink-tinged silvery metal; deepened from pale pink-grey. |

### Graphics-function colours (pass 4)

- CBNW speckle graphics added up to +152 blue
  (z*8) on pale carbonated water, giving saturated
  blue speckles; softened to z*3 blue / z*1 green.
- SPNG wet-darkening floor was blue 20 vs red/green
  50, blue-shifting soaked sponge; floor aligned
  to 40 so wet sponge darkens toward brown-grey.
- Re-audited and kept: FIRE/CFLM/PLSM flame tables,
  LAVA life-driven glow, COAL ember glow, DEUT
  concentration blueing (coding, deliberate), GEL
  viscosity interpolation, BASE/ACID tints, SMKE/
  POLO greys, LITH crimson flame, PLNT/VINE/WOOD
  scorch/frost, SLCN sparkle, PLNT leaf table,
  PHOT/FILT/BIZR wavelength coding, PIPE/WIRE/WIFI/
  SWCH electronics coding, Renderer data-visualisation
  colour modes.

Palette screenshots: `palette-v37-before.png` /
`palette-v37-after.png` (repo root, not pushed):
same 48-block scene (`run-v37-palette/autorun.lua`)
rendered with the v0.36 binary before the pass-4
changes and with the v0.37 binary after.

## Pass 5 note (v0.38) — audit stands complete, no changes

Round 38 re-checked for genuine remaining colour
errors after passes 1-4 (267 elements changed) and
found none: remaining saturated elements are
fictional/electronics coding, pigments, flame/
discharge colours, or genuinely saturated
substances, and remaining exact duplicates are
deliberate coding pairs. No element colours or
graphics functions were changed in v0.38, so no
palette before/after screenshots were taken this
round. The colour audit stands complete.
