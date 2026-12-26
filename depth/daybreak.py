"""Expose the final two windows on a single, continuously lit fence."""
from contextlib import contextmanager
from pathlib import Path
from tempfile import TemporaryDirectory

from assembly import compile_player
from media import sha
from projection import HERE, RECIPE, ROOT, night
from units import require

RAIL = HERE / "retakes/dawn-rail.hpp"


def inputs(header, plan, calibration):
    unit = plan.get(header.stem)
    books, _ = night.materials(plan, unit, calibration)
    return dict(driver=sha(Path(__file__)), performance=sha(header),
                neighbour=plan.fingerprint(unit, projection=True), books=books,
                aperture=sha(header.with_name("cropped-path.hpp")),
                shared_step=sha(header.with_name("shared-step.hpp")),
                chest=sha(header.with_name("rib-shadow.hpp")), fence=sha(RAIL))


@contextmanager
def player(header, plan, unit, work, calibration, size, *, empty=False):
    require(header.stem == unit.name and unit.name in ("w29", "w30"), "Expected the last roll")
    _, fields = night.materials(plan, unit, calibration)
    mode = "#define PLAYPHRASEME_EMPTY\n" if empty else ""
    mode += f"#define PLAYPHRASEME_WINDOW {int(unit.name[1:])}\n"
    entries = {
        "clock.hpp": night.include(ROOT / "engine/clock.hpp"),
        "scene.hpp": night.include(ROOT / "engine/scene.hpp"),
        "grade.hpp": night.include(ROOT / "colour/grade.hpp"),
        "palette.hpp": night.settings(RECIPE),
        "performance.hpp": night.include(header),
        "program.hpp": mode + night.include(RAIL) + night.include(HERE / "player.hpp"),
    }
    with TemporaryDirectory(dir=work) as temp, night.environment(fields):
        folder = Path(temp)
        for name, text in entries.items():
            with (folder / name).open("x") as stream:
                stream.write(text)
        yield compile_player(plan, unit, folder, size)
