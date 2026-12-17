"""Build original raiders on the same T-pose bind as the village company."""
from pathlib import Path
from functools import partial
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from footman_v2 import skeleton, Module
from raiders import sculpt
from build_rig import build

skeleton()
for role, weapon in [('Waxbound', 'Blade'), ('Warden', 'Maul'), ('Wisp', 'Bow')]:
    design = partial(sculpt, role, modular=True)
    build('BH_'+role+'V2', design, module=Module())
    build('BH_'+role+'V2'+weapon, design, module=Module('bow' if role == 'Wisp' else 'sword'))
