"""heroes4.project - the original that this source belongs to. Written by `homm4 clean` on the branch decomp-complete-3.0; changes made here are lost."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
#: heroes4.exe of the English Complete 3.0 of GOG; `resources_sha256` is that of the linker's own .rsrc.
SPEC = {'inputs': {'retail': {'size': 6885376, 'sha256': 'b7c2f6caeeba640b1c5f1d812b172938bb4dd4ec62e34ec93ad827bd1ffaec87', 'resources_sha256': 'd23df4430ce73367297b00efda5fe785fe484e31c473070a6727769f83eb3ab6'}}}
SECTIONS_CUT_OUT = {'.text': [(5085280, 5085312), (5085344, 5085376), (5085376, 5085488), (5085488, 5092304), (5092304, 5094480), (5094480, 5094816), (5094816, 5094864), (5094864, 5095120), (5095120, 5095152), (5095152, 5095168), (5095168, 5095280), (5095280, 5100112), (5100112, 5102448), (5102448, 5103584), (5103584, 5108128), (5108128, 5108192), (5108192, 5109536), (5109536, 5109680)], '.data': [(6852420, 6852472), (6852472, 6852544), (6852544, 6852584), (6852584, 6852628), (6852628, 6852868), (6852868, 6853480), (6853480, 6853524)], '.rdata': [(5871104, 5871152), (5871152, 5871232), (5871232, 5871252)]}
