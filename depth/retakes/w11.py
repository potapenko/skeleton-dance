"""Keep the soloist's ivory edge separate from the travelling blue set."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w11")
    return dict(**data, gate=sha(header.with_name("frame-edge.hpp")))
