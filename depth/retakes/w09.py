"""Expose the two last ink strokes in front of the trunk for one drawing."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    return dependencies(header, plan, calibration, "w08")
