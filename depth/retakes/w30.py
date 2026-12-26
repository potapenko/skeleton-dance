"""The descent through the top of the aperture."""
from functools import partial
from pathlib import Path
from cast import dependencies, perform
from media import sha

header = Path(__file__).with_suffix(".hpp")
player = partial(perform, header)


def inputs(plan, calibration):
    data = dependencies(header, plan, calibration, "w30")
    return dict(**data, aperture=sha(header.with_name("cropped-path.hpp")),
                chest=sha(header.with_name("rib-shadow.hpp")))
