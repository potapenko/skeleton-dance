"""Keep the dark landing separate from the low grass."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    return dependencies(header, plan, calibration, "w25")
