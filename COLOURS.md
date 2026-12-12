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
