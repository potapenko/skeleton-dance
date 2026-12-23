"""Insert a registered performance between the ordinary set and light."""
from contextlib import contextmanager
from pathlib import Path
from tempfile import TemporaryDirectory

from assembly import compile_player
from media import sha
from projection import HERE, RECIPE, ROOT, night
from units import require


def dependencies(header, plan, calibration, neighbour):
    unit = plan.get(neighbour)
    books, _ = night.materials(plan, unit, calibration)
    return dict(driver=sha(Path(__file__)), performance=sha(header),
                neighbour=plan.fingerprint(unit, projection=True), books=books)


@contextmanager
def perform(header, plan, unit, work, calibration, size, *, empty=False):
    require(header.stem == unit.name, "A performance belongs to its own window")
    _, fields = night.materials(plan, unit, calibration)
    flag = "#define PLAYPHRASEME_EMPTY\n" if empty else ""
    flag += f"#define PLAYPHRASEME_WINDOW {int(unit.name[1:])}\n"
    entries = {
        "clock.hpp": night.include(ROOT / "engine/clock.hpp"),
        "scene.hpp": night.include(ROOT / "engine/scene.hpp"),
        "grade.hpp": night.include(ROOT / "colour/grade.hpp"),
        "palette.hpp": night.settings(RECIPE),
        "performance.hpp": night.include(header),
        "program.hpp": flag + night.include(HERE / "player.hpp"),
    }
    with TemporaryDirectory(dir=work) as temp, night.environment(fields):
        folder = Path(temp)
        for name, text in entries.items():
            with (folder / name).open("x") as stream:
                stream.write(text)
        yield compile_player(plan, unit, folder, size)
