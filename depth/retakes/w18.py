"""The quartet's leap and the light caught behind the rotating heads."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w18")
    return dict(**data, tablet=sha(header.with_name("tablet.hpp")))
