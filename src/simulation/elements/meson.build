simulation_elem_names = [
	'NONE',
	'DUST',
	'WATR',
	'OIL',
	'FIRE',
	'STNE',
	'LAVA',
	'GUNP',
	'NITR',
	'CLNE',
	'GAS',
	'PLEX',
	'GOO',
	'ICEI',
	'METL',
	'SPRK',
	'SNOW',
	'WOOD',
	'NEUT',
	'PLUT',
	'PLNT',
	'ACID',
	'VOID',
	'WTRV',
	'CNCT',
	'DSTW',
	'SALT',
	'SLTW',
	'DMND',
	'BMTL',
	'BRMT',
	'PHOT',
	'URAN',
	'WAX',
	'MWAX',
	'PSCN',
	'NSCN',
	'LNTG',
	'INSL',
	'BHOL',
	'WHOL',
	'RBDM',
	'LRBD',
	'NTCT',
	'SAND',
	'GLAS',
	'PTCT',
	'BGLA',
	'THDR',
	'PLSM',
	'ETRD',
	'NICE',
	'NBLE',
	'BTRY',
	'LCRY',
	'STKM',
	'SWCH',
	'SMKE',
	'DESL',
	'COAL',
	'LO2',
	'O2',
	'INWR',
	'YEST',
	'DYST',
	'THRM',
	'GLOW',
	'BRCK',
	'CFLM',
	'FIRW',
	'FUSE',
	'FSEP',
	'AMTR',
	'BCOL',
	'PCLN',
	'HSWC',
	'IRON',
	'MORT',
	'LIFE',
	'DLAY',
	'CO2',
	'DRIC',
	'CBNW',
	'STOR',
	'PVOD',
	'CONV',
	'CAUS',
	'LIGH',
	'TESC',
	'DEST',
	'SPNG',
	'RIME',
	'FOG',
	'BCLN',
	'LOVE',
	'DEUT',
	'WARP',
	'PUMP',
	'FWRK',
	'PIPE',
	'FRZZ',
	'FRZW',
	'GRAV',
	'BIZR',
	'BIZRG',
	'BIZRS',
	'INST',
	'ISOZ',
	'ISZS',
	'PRTI',
	'PRTO',
	'PSTE',
	'PSTS',
	'ANAR',
	'VINE',
	'INVIS',
	'E116',
	'SPAWN2',
	'SPAWN',
	'SHLD1',
	'SHLD2',
	'SHLD3',
	'SHLD4',
	'LOLZ',
	'WIFI',
	'FILT',
	'ARAY',
	'BRAY',
	'STKM2',
	'BOMB',
	'C5',
	'SING',
	'QRTZ',
	'PQRT',
	'EMP',
	'BREC',
	'ELEC',
	'ACEL',
	'DCEL',
	'BANG',
	'IGNT',
	'BOYL',
	'GEL',
	'TRON',
	'TTAN',
	'EXOT',
	disabler(),
	'EMBR',
	'H2',
	'SOAP',
	'NBHL',
	'NWHL',
	'MERC',
	'PBCN',
	'GPMP',
	'CLST',
	'WIRE',
	'GBMB',
	'FIGH',
	'FRAY',
	'RPEL',
	'PPIP',
	'DTEC',
	'DMG',
	'TSNS',
	'VIBR',
	'BVBR',
	'CRAY',
	'PSTN',
	'FRME',
	'GOLD',
	'TUNG',
	'PSNS',
	'PROT',
	'VIRS',
	'VRSS',
	'VRSG',
	'GRVT',
	'DRAY',
	'CRMC',
	'HEAC',
	'SAWD',
	'POLO',
	'RFRG',
	'RFGL',
	'LSNS',
	'LDTC',
	'SLCN',
	'PTNM',
	'VSNS',
	'ROCK',
	'LITH',
	'RSST',
	'RSSS',
	'BASE',
	'SEED',
	# Realistic fork (Area 4, new elements): appended at the end so
	# every existing element keeps its ID and old saves still load.
	'RUST',
	'BRIN',
	'MGLS',
	'MIRON',
	'ASH',
	'SOOT',
	'CHLO',
	'AMMO',
	'LIME',
	'CAO',
	'CNCR',
	# Realistic fork v0.3 (Area 4, new elements): appended at the end
	# so every existing element keeps its ID and old saves still
	# load. IDs 207-213. SO2 takes the slot GYPS would have used:
	# sulfur combustion needs a real SO2 gas product, so GYPS
	# (gypsum) is deferred to a later round, not dropped silently.
	'SULF',
	'HPOX',
	'SODA',
	'SO2',
	'ZINC',
	'ETOH',
	'GLYC',
	# v0.3 integration: GYPS (ID 214) added after the workers
	# finished — the plaster-setting reaction deferred above.
	'GYPS',
	# Realistic fork v0.4 (Area 4, new elements): appended at the
	# end so every existing element keeps its ID and old saves
	# still load. IDs 214-219 (list index = ID; see the note in
	# REALISM-elements-v04.md about the v0.2/v0.3 off-by-one).
	'TITN',
	'LEAD',
	'BRAS',
	'MAGN',
	'PHOS',
	'ETHN',
	# Realistic fork v0.5 (Area 4, new elements): appended at the
	# end so every existing element keeps its ID and old saves
	# still load. IDs 220-226 (list index = ID).
	'COPR',
	'NICK',
	'CHRM',
	'SILV',
	'CALC',
	'ALUM',
	'SODM',
	# Realistic fork v0.6 (Area 4, new elements): appended at the
	# end so every existing element keeps its ID and old saves
	# still load. IDs 228-236 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146, so every
	# element after it is shifted by one — the known v0.2/v0.3
	# off-by-one; see build/src/ElementNumbers.h, not the list
	# index, for the true IDs).
	'TIN',
	'POTA',
	'BORX',
	'CH4',
	'ACET',
	'CACL',
	'MGOX',
	'CUSO',
	'KNO3',
	# v0.7 (Area 4, new element): appended at the end so every
	# existing element keeps its ID and old saves still load.
	# ID 237 (ID = list index + 1: the disabler() entry above
	# EMBR occupies ID 146, so every element after it is
	# shifted by one — see build/src/ElementNumbers.h, not the
	# list index, for the true IDs).
	'ETOV',
	# Realistic fork v0.7 (Area 4, new elements, worker B):
	# appended after worker A's ETOV, so every existing element
	# keeps its ID and old saves still load. IDs 238-243 (ID =
	# list index + 1: the disabler() entry above EMBR occupies
	# ID 146 — see build/src/ElementNumbers.h, not the list
	# index, for the true IDs).
	'GALL',
	'BROM',
	'UREA',
	'STRN',
	'BISM',
	'KOH',
	# Realistic fork v0.8 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 244-251 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 — see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'IODN',
	'H2S',
	'ANTM',
	'BARI',
	'NH4C',
	'FERO',
	'CMON',
	'GLUC',
	'COBT',
	'MANG',
	'NO2',
	'HNO3',
	'CITR',
	'CUOX',
	'ZNOX',
	'MTOH',
	# Realistic fork v0.10 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 260-267 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 — see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'VAND',
	'CADM',
	'HSO4',
	'ACOH',
	'PROP',
	'ANIT',
	'ALOX',
	'PBOX',
	# Realistic fork v0.11 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 268-275 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 — see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'MOLY',
	'FLUO',
	'OZON',
	'BUTN',
	'CALH',
	'PHAC',
	'PERM',
	'SELN',
	# Realistic fork v0.12 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 276-283 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 — see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'BORC',
	'HFAC',
	'THIO',
	'MNDX',
	'CACA',
	'N2OX',
	'INDI',
	'PENT',
	# Realistic fork v0.13 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 284-291 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 — see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'SODC',
	'BLEA',
	'FORA',
	'KCLO',
	'PALL',
	'BENZ',
	'ZIRC',
	'PRPE',
	'SO3',
	'PYRT',
	'GALN',
	'FESU',
	'AGNO',
	'BACL',
	'TOLU',
	'CERI',
	# Realistic fork v0.15 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 300-307 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 — see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'BAUX',
	'HEMA',
	'MAGT',
	'SPHA',
	'CASS',
	'MALA',
	'CHAL',
	'RUTI',
	# Realistic fork v0.16 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 308-315 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'BRON',
	'SOLD',
	'STEL',
	'NICH',
	'INVR',
	'DURL',
	'MONL',
	'PEWT',
	# Realistic fork v0.17 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 316-323 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'KAOL',
	'FELS',
	'PORC',
	'ZROC',
	'SICB',
	'BNIT',
	'GRPH',
	'ZEOL',
	'POLY',
	'PPRO',
	'PVCL',
	'PLST',
	'NYLN',
	'RUBR',
	'TEFL',
	'PETE',
	# Realistic fork v0.19 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 332-339 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'CELL',
	'PAPR',
	'COTT',
	'WOOL',
	'SILK',
	'LETH',
	'STAR',
	'FATT',
	# Realistic fork v0.20 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 340-347 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'OCHR',
	'ULTR',
	'AZUR',
	'VERM',
	'TIOX',
	'MADR',
	'LITM',
	'LITR',
	# Realistic fork v0.21 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 348-355 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'AGCL',
	'AGBR',
	'AGIO',
	'PRUS',
	'PDIC',
	'HQON',
	'GELT',
	'FILM',
	# Realistic fork v0.22 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 356-363 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'LICO',
	'LIFP',
	'LIPF',
	'ELYT',
	'PBSU',
	'ZNCL',
	'NIOH',
	'SEPR',
	# Realistic fork v0.23 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 364-371 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'AMSU',
	'MAPH',
	'DAPH',
	'POTC',
	'SSPH',
	'APAT',
	'HUMS',
	'PEAT',
	# Realistic fork v0.24 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 372-379 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'SUCR',
	'FRUC',
	'LACT',
	'MALT',
	'PECT',
	'AGAR',
	'CAFF',
	'CASE',
	# Realistic fork v0.25 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 380-387 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'OLEA',
	'STEA',
	'LINO',
	'PALA',
	'LECI',
	'CHOL',
	'BWAX',
	'LANO',
	# Realistic fork v0.26 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 388-395 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'LIMN',
	'PINN',
	'CAMP',
	'MENT',
	'THYM',
	'EUGN',
	'VANL',
	'RESN',
	# Realistic fork v0.27 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 396-403 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'ASCO',
	'CARO',
	'RETI',
	'TOCP',
	'ERGO',
	'VITD',
	'FOLA',
	'THIA',
	# Realistic fork v0.28 (new elements): appended at the end
	# so every existing element keeps its ID and old saves
	# still load. IDs 404-411 (ID = list index + 1: the
	# disabler() entry above EMBR occupies ID 146 - see
	# build/src/ElementNumbers.h, not the list index, for the
	# true IDs).
	'GLYN',
	'ALAN',
	'LYSN',
	'CYST',
	'TRYP',
	'GLUT',
	'HIST',
	'TYRO',
	'PHEN',
	'PROL',
	'ARGN',
	'ASPA',
	'SERI',
	'THRN',
	'VALN',
	'LEUC',
	# Realistic fork v0.30 (nucleobases, pentose sugars, ATP):
	# IDs 420-427, appended so existing IDs are unchanged.
	'ADEN',
	'GUAN',
	'CYTS',
	'THYN',
	'URAC',
	'RIBO',
	'DEOX',
	'ATPS',
	# Realistic fork v0.31 (hormones, neurotransmitters):
	# IDs 428-435, appended so existing IDs are unchanged.
	'DOPA',
	'ADRE',
	'SERO',
	'MELA',
	'THYR',
	'TEST',
	'ESTR',
	'CORT',
	# Realistic fork v0.32 (Krebs cycle, organic acids):
	# IDs 436-443, appended so existing IDs are unchanged.
	'PYRU',
	'LACO',
	'ISOC',
	'AKET',
	'SUCC',
	'FUMA',
	'MALC',
	'OXAL',
	# Realistic fork v0.33 (urea cycle, nitrogen metabolism):
	# IDs 444-451, appended so existing IDs are unchanged.
	'ORNI',
	'CITL',
	'ARGS',
	'CREA',
	'CARN',
	'TAUR',
	'PUTR',
	'GLTH',
]

simulation_elem_src = []
simulation_elem_ids = []
elem_id = 0
foreach elem_name : simulation_elem_names
	if not is_disabler(elem_name)
		simulation_elem_src += elem_name + '.cpp'
		simulation_elem_ids += [ [ elem_name, elem_id ] ]
	endif
	elem_id = elem_id + 1
endforeach
simulation_files += files(simulation_elem_src)
