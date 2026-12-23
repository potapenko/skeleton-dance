"""Keep the soloist's ivory edge separate from the travelling blue set."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    return dependencies(header, plan, calibration, "w11")
