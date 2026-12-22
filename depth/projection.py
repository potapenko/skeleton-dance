"""Expose the registered geometry with the depth and colour passes in that order."""
from contextlib import contextmanager
import importlib.util
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT / "engine"))
from assembly import NATIVE, TEST, compile_player
from editorial import stable_digest
from media import sha
from units import require

# Reuse the checked colour compiler's calibration and recipe. Its file,
# palette and inputs are bound to the unmodified colour print first.
spec = importlib.util.spec_from_file_location("night", ROOT / "colour/print.py")
night = importlib.util.module_from_spec(spec)
spec.loader.exec_module(night)
DEPTH = ROOT / "films/skeleton-dance/units/depth"
RECIPE = night.DEFAULT_RECIPE


def files(index):
    """The set of source files visible to this particular projector."""
    names = ["camera.hpp", "planes.hpp", "player.hpp", "projection.py"]
    if 2 <= index <= 8:
        names.append("opening.hpp")
    if 7 <= index <= 10:
        names.append("cats.hpp")
    if 13 <= index <= 15:
        names.append("cutaways.hpp")
    if index in (11, 12, 16, 17, 18, 19, 20, 21, 24, 25, 26, 29, 30):
        names.append("rolling-yard.hpp")
    if index in (29, 30):
        names.append("last-grave.hpp")
    if index in (22, 23, 27, 28):
        names.append("percussion.hpp")
    return [HERE / n for n in names] + sorted(DEPTH.glob("*.hpp"))


def identity(plan, unit, current, calibration, reference):
    key, _ = night.binding(plan, unit, calibration, RECIPE, reference)
    selected = files(int(unit.name[1:])) + [HERE / "print.py"]
    sources = {p.relative_to(ROOT).as_posix(): sha(p) for p in selected}
    return stable_digest(dict(edition="depth-2", colour=key, source=plan.data["source_sha256"],
                              print=sha(current / "render.json"), files=sources))


def build(plan, unit, folder, size, *, empty=False):
    require(size in (NATIVE, TEST), "Expected the camera or delivery scale")
    index = int(unit.name[1:])
    require(1 <= index <= 30, "Expected a film window")
    mode = "#define PLAYPHRASEME_EMPTY\n" if empty else ""
    entries = {
        "clock.hpp": night.include(ROOT / "engine/clock.hpp"),
        "scene.hpp": night.include(ROOT / "engine/scene.hpp"),
        "grade.hpp": night.include(ROOT / "colour/grade.hpp"),
        "palette.hpp": night.settings(RECIPE),
        "performance.hpp": night.include(unit.folder / "program.hpp"),
        "program.hpp": mode + f"#define PLAYPHRASEME_WINDOW {index}\n" + night.include(HERE / "player.hpp"),
    }
    for name, body in entries.items():
        with (folder / name).open("x") as stream:
            stream.write(body)
    return compile_player(plan, unit, folder, size)


@contextmanager
def player(plan, unit, work, calibration, size=NATIVE, *, empty=False):
    _, fields = night.materials(plan, unit, calibration)
    with TemporaryDirectory(dir=work) as path, night.environment(fields):
        directory = Path(path)
        yield build(plan, unit, directory, size, empty=empty)
