"""heroes4.project - the original that this source belongs to. Written by `homm4 clean` on the branch decomp-complete-3.0; changes made here are lost."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
#: heroes4.exe of the English Complete 3.0 of GOG; `resources_sha256` is that of the linker's own .rsrc.
SPEC = {'inputs': {'retail': {'size': 6885376, 'sha256': 'b7c2f6caeeba640b1c5f1d812b172938bb4dd4ec62e34ec93ad827bd1ffaec87', 'resources_sha256': 'd23df4430ce73367297b00efda5fe785fe484e31c473070a6727769f83eb3ab6'}}}
