"""Project a scene-aware edition from checked drawings and a registered colour recipe."""
import argparse
from pathlib import Path
import os
from shutil import copyfileobj
import sys
from tempfile import TemporaryDirectory

from projection import NATIVE, RECIPE, ROOT, identity, night, player
from assembly import Piece, check_samples, compile_player, draw, join, reviewed_parts, sample, transitions
from editorial import check_movie, verify
from history import latest
from media import CPU, LOCAL, compute, packets, sha
from units import DEFAULT, Plan, outside, read, require, within, write
from windows import select_windows


def validate_input(plan, unit, series, calibration, prior):
    picture, _ = verify(plan, unit, latest(series))
    night.take(plan, unit, prior, picture, calibration, RECIPE)
    return picture, identity(plan, unit, prior, calibration, picture)


def same_drawing(plan, unit, fields, source, spans, directory):
    """Check the unchanged geometry against its signed take before adding depth.

    A projected background can move by design. Keep the registration test
    on the original camera. The depth drawing gets a separate witness at
    every presentation, before and after the colour conversion.
    """
    with night.environment(fields), TemporaryDirectory(dir=directory) as name:
        root = Path(name)
        reference = root / "signed.y"
        sample(source, reference, unit.length)
        exe = compile_player(plan, unit, root, NATIVE)
        actual = root / "drawn.y"
        with actual.open("xb") as dest:
            for a, b in spans:
                with TemporaryDirectory(dir=root) as tmp:
                    _, signal = draw(exe, Path(tmp), a, b, NATIVE)
                    with signal.open("rb") as before:
                        copyfileobj(before, dest)
        return check_samples(reference, actual, unit.length)


def render(plan, unit, series, calibration, prior, out, scratch, block):
    require(out.parent.is_dir() and not out.exists(), "Select a fresh depth print")
    base, key = validate_input(plan, unit, series, calibration, prior)
    spans = night.intervals(unit, block)
    chunks = scratch / f"{unit.name}-{key[:20]}-{block}"
    chunks.mkdir(parents=True, exist_ok=True, mode=0o700)
    _, fields = night.materials(plan, unit, calibration)
    # Store only successfully checked blocks. A retry uses the same camera,
    # source, measurements, colour recipe, compiler input and block size.
    with TemporaryDirectory(dir=out.parent) as place:
        work = Path(place)
        with player(plan, unit, work, calibration) as app:
            parts = []
            with (work / "graded.y").open("xb") as dest, (work / "depth.y").open("xb") as unlit:
                for start, end in spans:
                    if not (chunks / f"{start}-{end}").exists():
                        night.print_block(app, chunks, start, end, key)
                    movie, raw, signal = night.block_files(chunks, start, end, key)
                    for path, sink in ((raw, unlit), (signal, dest)):
                        with path.open("rb") as data:
                            copyfileobj(data, sink)
                    parts.append(Piece(start, end, movie))
                    print(unit.name, start, end, flush=True)
        require((work / "depth.y").stat().st_size == unit.length * 122 * 90,
                "Missing a depth drawing before colour")
        before = same_drawing(plan, unit, fields, base, spans, work)
        ready = work / "complete"
        ready.mkdir(mode=0o700)
        film = ready / "picture.mp4"
        decoded = join(parts, unit.start, unit.end, film, work)
        error = check_samples(work / "graded.y", decoded, unit.length)
        check_movie(film, plan, unit, True)
        require((base, key) == validate_input(plan, unit, series, calibration, prior),
                "The scene, its approval or its colour has changed")
        write(ready / "render.json", dict(
            program=key, assignment=unit.contract(), rehearsal=False, candidate=sha(film),
            before=sha(base), colour=sha(prior / "picture.mp4"), intervals=spans,
            max_luma_error=error, max_drawing_error=before, depth_witness=sha(work / "depth.y"),
            graded_witness=sha(work / "graded.y"), block=block))
        ready.rename(out)
        print(unit.name, unit.length, "checked", before, error, out, flush=True)


def piece(plan, unit, base, calibration, prior, here):
    night.take(plan, unit, prior, base, calibration, RECIPE)
    receipt = read(within(here, "render.json"))
    movie = within(here, "picture.mp4")
    book = identity(plan, unit, prior, calibration, base)
    require(receipt["assignment"] == unit.contract() and not receipt["rehearsal"]
            and receipt["before"] == sha(base) and receipt["colour"] == sha(prior / "picture.mp4")
            and receipt["program"] == book and receipt["candidate"] == sha(movie),
            "Superseded input or print for " + unit.name)
    require(receipt["intervals"] == [list(span) for span in night.intervals(unit, receipt["block"])]
            and 0 <= receipt["max_luma_error"] <= 2.7 and 0 <= receipt["max_drawing_error"] <= 2.7,
            "Incomplete depth or drawing comparisons for " + unit.name)
    check_movie(movie, plan, unit, True)
    return Piece(unit.start, unit.end, movie)


def screening(plan, packages, calibration, colour, prints, destination, scope, check):
    def gather():
        drawings, inputs = reviewed_parts(plan, packages, scope)
        units = {unit.start: unit for unit in plan.units.values()}
        parts, depth, prior = [], {}, {}
        for base in drawings:
            unit = units[base.first]
            current, earlier = within(prints, unit.name), within(colour, unit.name)
            parts.append(piece(plan, unit, base.path, calibration, earlier, current))
            depth[unit.name] = sha(current / "render.json")
            prior[unit.name] = sha(earlier / "render.json")
        return parts, inputs, depth, prior

    parts, inputs, depth, prior = gather()
    first, stop = parts[0].first, parts[-1].end
    name = "screen.json" if scope else "joins.json"
    if check:
        from workflow import check_joins
        ledger = read(within(destination, name))
        require(ledger["depth"] == depth and ledger["colour"] == prior and
                ledger["inputs"] == inputs and Path(ledger["packages"]) == packages,
                "Changed assembly input")
        check_joins(plan, destination, scope)
        stream = packets(within(destination, "review.mp4"), "v:0")
        require(len(stream) == stop - first and all(p["pts"] == p["dts"] == n * 1000
                and p["duration"] == 1000 for n, p in enumerate(stream)), "Lost picture time")
        for part in parts:
            actual = stream[part.first - first:part.end - first]
            original = packets(part.path, "v:0")
            require([p["data_hash"] for p in actual] == [p["data_hash"] for p in original],
                    "Packet change at " + str(part.first))
        print("Verified drawings, colour and depth. All assembled video packets match.")
        return
    require(not destination.exists(), "Keep the earlier screening")
    with TemporaryDirectory(dir=destination.parent) as tmp:
        work = Path(tmp)
        ready = work / "complete"
        ready.mkdir(mode=0o700)
        movie = ready / "review.mp4"
        join(parts, first, stop, movie, work)
        require(gather() == (parts, inputs, depth, prior), "Assembly changed while printing")
        changes = [dict(frame=i, kind=k, preceding="", following="", playback="")
                   for i, k in transitions(plan, scope)]
        write(ready / name, dict(movie=sha(movie), state="review required", bounds=scope,
              slots=[first, stop], packages=str(packages), inputs=inputs, colour=prior, depth=depth,
              transitions=changes, full_playback="", unresolved=[]))
        ready.rename(destination)
        print(destination, first, stop, sha(destination / "review.mp4"))


def still(plan, frame, calibration, output, empty):
    require(output.suffix == ".png" and not output.exists() and output.parent.is_dir(),
            "Use a fresh private PNG name")
    require(0 <= frame < plan.data["frames"], "Outside the film")
    unit = next(item for item in plan.units.values() if item.start <= frame < item.end)
    with TemporaryDirectory(dir=output.parent) as tmp:
        folder = Path(tmp)
        with player(plan, unit, folder, calibration, empty=empty) as app:
            raw, _ = draw(app, folder, frame, frame + 1, NATIVE)
        image = folder / "view.png"
        compute(CPU + ["-f", "rawvideo", "-pixel_format", "yuv420p", "-video_size", "2928x2160",
                "-framerate", "60", *LOCAL, raw, "-frames:v", "1", "-vf",
                "scale=in_color_matrix=bt709:in_range=tv:out_range=pc,format=rgb24",
                "-threads:v", "1", image], 60, small=True)
        os.link(image, output)


def main():
    sys.path.insert(0, str(ROOT))
    from serial import reserve, wait_seconds
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--wait", type=wait_seconds, default=145)
    for key in ("source", "calibration"):
        cli.add_argument("--" + key, type=Path, required=True)
    modes = cli.add_subparsers(dest="operation", required=True)
    view = modes.add_parser("still")
    view.add_argument("frame", type=int)
    view.add_argument("--empty", action="store_true", help="Isolate the actual set")
    view.add_argument("--out", type=Path, required=True)
    show = modes.add_parser("render")
    show.add_argument("id")
    show.add_argument("--block", type=int, default=24)
    for key in ("series", "colour", "scratch", "out"):
        show.add_argument("--" + key, type=Path, required=True)
    for action in ("assemble", "check"):
        joiner = modes.add_parser(action)
        for key in ("packages", "colour", "prints", "screen"):
            joiner.add_argument("--" + key, type=Path, required=True)
        joiner.add_argument("--range", nargs=2, metavar=("FIRST", "LAST"))
    args = cli.parse_args()
    os.umask(0o077)
    with reserve(args.wait):
        calibration = outside(args.calibration)
        plan = select_windows(Plan(DEFAULT, args.source))
        if args.operation == "still":
            require(not args.out.is_symlink(), "No indirect output")
            still(plan, args.frame, calibration, outside(args.out), args.empty)
        elif args.operation == "render":
            unit = plan.get(args.id)
            require(args.id in plan.window_rows and not args.out.is_symlink(), "Use one direct window")
            render(plan, unit, outside(args.series), calibration, within(outside(args.colour), unit.name),
                   outside(args.out), outside(args.scratch), args.block)
        else:
            screening(plan, outside(args.packages), calibration, outside(args.colour),
                      outside(args.prints), outside(args.screen), args.range, args.operation == "check")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, RuntimeError, OSError, TimeoutError, MemoryError) as error:
        raise SystemExit(str(error))
