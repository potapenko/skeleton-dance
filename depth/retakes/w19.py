"""Keep the registered bevel, aperture and turning light local to w19."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w19")
    return dict(**data, tablet=sha(header.with_name("tablet.hpp")),
                gate=sha(header.with_name("frame-edge.hpp")),
                turn=sha(header.with_name("turn-light.hpp")),
                light=sha(header.with_name("performer-light.hpp")))
