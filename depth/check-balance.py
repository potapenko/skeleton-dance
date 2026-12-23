"""Compare the original and reprojected balance studies with the printed figures."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

from projection import ROOT, TEST
from edition import player
from media import compute, sha
from units import DEFAULT, Plan, outside, read, require, within
from windows import select_windows


def run(source, calibration, packet, earlier, current):
    plan = select_windows(Plan(DEFAULT, source))
    unit = plan.get("w20")
    folder = unit.folder
    study = folder / "study.cpp"
    checker = folder / "check-print.py"
    movies, records = [], []
    for register in (earlier, current):
        location = within(register, unit.name)
        movie = within(location, "picture.mp4")
        record = read(within(location, "render.json"))
        require(record["assignment"] == unit.contract() and not record["rehearsal"]
                and record["candidate"] == sha(movie), "Invalid balance comparison")
        movies.append(movie)
        records.append(record)
    require(all(records[0][key] == records[1][key] for key in ("before", "colour", "intervals"))
            and records[0]["program"] != records[1]["program"], "Use both aperture versions")

    with TemporaryDirectory(prefix="balance-profiles-") as tmp:
        work = Path(tmp)
        with player(plan, unit, work, calibration, TEST) as app:
            # Build the same figure isolation twice. The second build
            # includes the actual edition's geometry before study.cpp.
            # No set or grading is drawn by either study.
            flags = shlex.split(sp.check_output(
                ["pkg-config", "--libs", "--cflags", "cairo", "libswscale", "libavutil"],
                timeout=10, text=True))
            common = [os.environ.get("CXX", "c++"), "-std=c++17", "-O2", "-Wall",
                      "-Wextra", "-Werror", "-I", app.parent, "-I", folder, "-I", ROOT / "engine"]
            headers = ["clock.hpp", "press.hpp", "exposure_table.hpp", "program.hpp"]
            original = work / "original"
            projected = work / "projected"
            compute([*common, study, *flags, "-o", original], 65, small=True)
            compute([*common, *(a for h in headers for a in ["-include", h]),
                     study, *flags, "-o", projected], 65, small=True)

            def inspect(view, movie, rejection=False):
                result = sp.run([sys.executable, "-B", checker, packet, view, movie],
                                capture_output=True, text=True, timeout=160)
                print(view.name, movie, result.stdout, flush=True)
                if rejection:
                    require(result.returncode != 0 and "Local loss of ink or enamel" in result.stderr
                            and "12592" in result.stdout, "Expected the moving crop on the old study")
                else:
                    require(result.returncode == 0, result.stderr)
            inspect(original, movies[0])
            inspect(original, movies[1], rejection=True)
            inspect(projected, movies[1])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("source", "calibration", "packet", "earlier", "current"):
        parser.add_argument("--" + key, type=Path, required=True)
    args = parser.parse_args()
    run(args.source, outside(args.calibration), outside(args.packet),
        outside(args.earlier), outside(args.current))
