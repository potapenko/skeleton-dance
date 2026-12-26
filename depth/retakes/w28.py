"""The last lift before the dawn cut."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w28")
    return dict(**data, aperture=sha(header.with_name("cropped-path.hpp")),
                fingers=sha(header.with_name("open-hand.hpp")))
