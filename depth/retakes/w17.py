"""Carry the registered bevel through w17."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w17")
    return dict(**data, tablet=sha(header.with_name("tablet.hpp")),
                light=sha(header.with_name("performer-light.hpp")))
