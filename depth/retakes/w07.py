"""Register the shared teeth of the held impact before the camera handoff."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w07")
    return dict(**data, pinch=sha(header.with_name("pinch.hpp")))
