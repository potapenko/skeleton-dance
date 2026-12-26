"""The descent through the top of the aperture."""
from functools import partial
from pathlib import Path
import daybreak

header = Path(__file__).with_suffix(".hpp")
player = partial(daybreak.player, header)
inputs = partial(daybreak.inputs, header)
