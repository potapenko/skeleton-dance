"""Carry the registered bevel through w16."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w16")
    return dict(**data, tablet=sha(header.with_name("tablet.hpp")))
