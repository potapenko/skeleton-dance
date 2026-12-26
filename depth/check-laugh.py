"""Apply the laugh's original material checks before and after depth compression."""
import argparse
import os
from pathlib import Path
import shlex
import sys
import subprocess as sp
from tempfile import TemporaryDirectory

from projection import ROOT, NATIVE
from edition import player
from media import CPU, LOCAL, compute, sha
import numpy as np
from units import DEFAULT, Plan, outside, read, require, within
from windows import select_windows


def limits(path, slots, factor, level):
    """Follow the two slopes independently in the first eighteen original rows."""
    select = "+".join(f"eq(n{chr(92)},{n})" for n in slots)
    width, height = 290*factor, 20*factor
    command = CPU + LOCAL + [path, "-an", "-map", "0:v:0", "-vf",
               f"select={select},crop={width}:{height}:{98*factor}:0,format=gray",
               "-frames:v", str(len(slots)), "-fps_mode", "passthrough",
               "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    raw = sp.check_output(command, timeout=140)
    results = []
    for image in np.frombuffer(raw, "u1").reshape(len(slots), height, width):
        intervals = []
        for row in range(18):
            span = np.flatnonzero(image[int((row+.5)*factor)] > level)
            require(len(span) > 70*factor, "Missing the light side of the crown")
            intervals.append([98 + (span[0]+.5)/factor, 98 + (span[-1]+.5)/factor])
        results.append(intervals)
    return np.array(results)


def profiles(plan, unit, earlier, movie, record):
    first = within(earlier, unit.name)
    prev = within(first, "picture.mp4")
    old = read(within(first, "render.json"))
    require(old["candidate"] == sha(prev) and not old["rehearsal"] and
            old["program"] != record["program"] and
            all(old[k] == record[k] for k in ("assignment", "before", "colour")),
            "Use the earlier depth print of the same approach")
    drawings = [5922, 5923, 5924, 5958, 5959, 5960,
                6020, 6021, 6022, 6054, 6055, 6056]
    slots = [plan.anchors[d] - unit.start for d in drawings]
    visits = [list(range(slots[j], slots[j+2]+1)) for j in range(0, 12, 3)]
    times = [slot for visit in visits for slot in visit]
    measured = limits(plan.source, drawings, 1, 152)
    before = limits(prev, slots, 6, 155)
    motion = limits(movie, times, 6, 155)
    after = motion[[times.index(n) for n in slots]]
    for i, drawing in enumerate(drawings):
        print("Upper limits", drawing, "negative, earlier, current",
              *(x[i, 0].round(2).tolist() for x in (measured, before, after)))
    original = [0, 5, 6, 11]
    require(np.min(np.abs(before[original, 0]-measured[original, 0])) > 3.,
            "The broad first-row error was not reproduced")
    require(np.max(np.abs(after[:, 0]-measured[:, 0])) < 1.5 and
            np.max(np.abs(after[:, 4]-measured[:, 4])) < 2.,
            "Reopen the oblique edge or its tangent")
    for j in range(0, len(slots), 3):
        for index in (j, j+1):
            a, b = times.index(slots[index]), times.index(slots[index+1])
            side = motion[a:b+1, [0, 16]]
            expected = np.linspace(side[0], side[-1], len(side))
            require(np.max(np.abs(side-expected)) < 2.,
                    f"Check the travel between clipped poses at {drawings[index]}")


def test(source, calibration, study, baseline, prints, earlier):
    plan = select_windows(Plan(DEFAULT, source))
    unit = plan.get("w24")
    location = within(prints, unit.name)
    movie = within(location, "picture.mp4")
    record = read(within(location, "render.json"))
    inventory = within(study, "inventory.json")
    require(record["assignment"] == unit.contract() and not record["rehearsal"]
            and record["candidate"] == sha(movie), "Need the registered laugh")
    require(sha(within(study, "bones.bin")) == sha(within(calibration, "w24-study/bones.bin")),
            "Measurements do not belong to this performance")
    require(sha(baseline) == unit.review()["baseline_sha256"], "Changed earlier film")

    profiles(plan, unit, earlier, movie, record)
    with TemporaryDirectory(prefix="laugh-fields-") as path:
        root = Path(path)
        with player(plan, unit, root, calibration, NATIVE) as compiler:
            # The sky in the original diagnostic is the ungraded purple
            # sky. For a measurement of compression the reference must
            # include the same light as the movie under inspection.
            adapter = root / "study.cpp"
            adapter.write_text('''#include "clock.hpp"
#include "press.hpp"
#include "exposure_table.hpp"
#include "program.hpp"
namespace assignment {
struct GradedStudy {
    photographed::Player original;
    Player picture;
    explicit GradedStudy(int h):original(h),picture(h){}
    playphraseme::Cue cue(int drawing,int step)const{return original.cue(drawing,step);}
    playphraseme::Sheet& project(const playphraseme::Cue& sample,laugh::Pass view){
        return view==laugh::Pass::Print ? picture.draw(sample) : original.project(sample,view);
    }
};
}
#define Player GradedStudy
#include "test.cpp"
#undef Player
''')
            flags = shlex.split(sp.check_output(
                ["pkg-config", "--libs", "--cflags", "cairo", "libswscale", "libavutil"],
                timeout=10, text=True))
            exe = root / "study"
            compute([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                     "-O2", "-I", compiler.parent, "-I", unit.folder, "-I", ROOT / "engine",
                     adapter, *flags, "-o", exe], 90, small=True)
            for test_name in ("field-test", "persistence"):
                compute([sys.executable, "-B", unit.folder / (test_name + ".py"),
                         "--player", exe, "--inventory", inventory, "--baseline", baseline,
                         "--movie", movie, "--out", root / (test_name + ".json")], 210, small=True)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ("source", "calibration", "study", "baseline", "prints", "earlier"):
        cli.add_argument("--" + key, type=Path, required=True)
    args = cli.parse_args()
    test(args.source, outside(args.calibration), outside(args.study),
         outside(args.baseline), outside(args.prints), outside(args.earlier))
