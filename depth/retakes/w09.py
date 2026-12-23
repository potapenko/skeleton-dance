"""Protect the final spray and the light on the landing face."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w08")
    return dict(**data, light=sha(header.with_name("performer-light.hpp")))
