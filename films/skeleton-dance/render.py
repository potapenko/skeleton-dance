"""Make a private C++ cat study or its four-panel proof, one CPU stage at a time."""
import argparse
import csv
import io
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "engine"))
from media import CPU, LOCAL, PROBE, compute, media_slot, packets, sha, streams, uncached

SOURCE = "3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b"
EARLIER = "fd935e23f9942d7014064a95ebbd3d07e00eb0f7bd2bcb40bb43dc71e9d59496"
FIRST_CPP = "9d32a91c340590c67d2d8964901c9cc6629221cb0bb281c255d646af8e205e97"
FRAMES = 480
FIRST = 2110
FPS = 60
SIZE = 122 * 90


def build(path, name="main.cpp"):
    libraries = ["cairo"]
    if name in ("print.cpp", "review.cpp"):
        libraries += ["libswscale", "libavutil"]
    flags = sp.check_output(["pkg-config", "--libs", "--cflags", *libraries],
                            text=True, timeout=10)
    compute([os.environ.get("CXX", "c++"), "-std=c++17", "-O2", "-Wall", "-Wextra",
             "-Werror", HERE/name, *shlex.split(flags), "-o", path], 60, small=True)


def clock(player, source):
    pts = json.loads(sp.check_output(PROBE+["-select_streams", "v:0", "-show_entries",
        "packet=pts_time", "-of", "json", source], timeout=20))["packets"]
    positions = [int(float(x["pts_time"])*FPS+.5)-5280 for x in pts[FIRST:FIRST+193]]
    reader = csv.DictReader(io.StringIO(sp.check_output([player, "--clock"],
                                                       timeout=8, text=True)))
    rows = list(reader)
    if len(rows) != FRAMES or len(positions) != 193:
        raise ValueError("Incomplete scene clock")
    for j, row in enumerate(rows):
        i = int(row["source_drawing"])-FIRST
        if not 0 <= i < 192 or not positions[i] <= j < positions[i+1]:
            raise ValueError(f"Exposure indexing at {j}")
        phase = (j-positions[i])/(positions[i+1]-positions[i])
        if (int(row["local_frame"]) != j or int(row["film_frame"]) != j+5280
                or abs(float(row["phase"])-phase) > 1e-8):
            raise ValueError(f"Exposure timing at {j}")
    print("Verified 192 original exposures and 480 frame positions.", flush=True)


def check(movie, previous, width, height):
    v, a, b = streams(movie)
    expected = {"width": width, "height": height, "codec_name": "h264",
                "time_base": "1/60000", "avg_frame_rate": "60/1", "start_pts": 0,
                "duration_ts": 480000, "nb_frames": "480", "color_space": "bt709",
                "color_range": "tv", "color_transfer": "bt709", "color_primaries": "bt709",
                "field_order": "progressive", "sample_aspect_ratio": "1:1", "pix_fmt": "yuv420p"}
    wrong = {k: v.get(k) for k in expected if v.get(k) != expected[k]}
    if wrong:
        raise ValueError(f"Picture format mismatch {wrong}")
    times = json.loads(sp.check_output(PROBE+["-select_streams", "v:0", "-show_entries",
        "packet=pts,dts,duration", "-of", "json", movie], timeout=40))["packets"]
    if len(times) != FRAMES or any(t["pts"] != 1000*i or t["dts"] != 1000*i
                                   or t["duration"] != 1000 for i, t in enumerate(times)):
        raise ValueError("Unexpected picture clock")
    old = streams(previous)
    for i, track in enumerate((a, b)):
        original = old[i+1]
        for key in ("channels", "codec_name", "sample_rate", "time_base", "duration_ts",
                    "start_pts", "nb_frames"):
            if track[key] != original[key]:
                raise ValueError(f"Sound {i} changed {key}")
        if (track["disposition"]["default"] != original["disposition"]["default"]
                or track["tags"]["handler_name"] != original["tags"]["handler_name"]):
            raise ValueError("Changed track choices")
        incoming = packets(previous, f"a:{i}")
        if (len(incoming) != 375 or not all("data_hash" in x for x in incoming)
                or packets(movie, f"a:{i}") != incoming):
            raise ValueError("Sound or timing changed")
    print("Complete 60 fps clock and both sets of 375 AAC packets match.", flush=True)


def panel(path, raw, h, source=False):
    w = h * 61 // 45
    select = r"select=between(n\,2110\,2301)," if source else ""
    size = 192 if source else FRAMES
    scale = f"scale={w}:{h}:flags={'lanczos' if source else 'area'}"
    if source:
        scale += ",format=gray"
    with uncached(raw.open("xb")) as out:
        compute(CPU+LOCAL+[path, "-map", "0:v:0", "-an", "-vf", select+scale,
                "-frames:v", str(size), "-threads:v", "1", "-fps_mode", "passthrough",
                "-pix_fmt", "bgr0", "-f", "rawvideo", "pipe:1"], 250, stdout=out, small=True)
    if raw.stat().st_size != size*w*h*4:
        raise ValueError(f"Missing reference pixels in {path}")


def encode(raw, film, previous, w, h, witness, small):
    conversion = ("scale=in_range=full:out_range=tv:out_color_matrix=bt709:"
                  "flags=lanczos+accurate_rnd,format=yuv420p,setsar=1,"
                  "setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709")
    # The uncompressed thumbnail forms an independent check for each decoded picture.
    graph = (f"[0:v]{conversion},split[view][ref];"
             "[ref]extractplanes=y,scale=122:90:flags=area[small]")
    with uncached(raw.open("rb")) as images:
        compute(CPU+["-f", "rawvideo", "-video_size", f"{w}x{h}", "-framerate", "60",
            "-pixel_format", "bgr0", "-i", "pipe:0", "-threads", "1", *LOCAL, previous,
            "-filter_complex", graph, "-map", "[view]", "-map", "1:a:0", "-map", "1:a:1",
            "-map_metadata", "1", "-map_chapters", "-1", "-c:a", "copy",
            "-c:v", "libx264", "-pix_fmt", "yuv420p", "-preset", "veryfast", "-qp", "12",
            "-threads:v", "1", "-tune", "animation,zerolatency", "-x264-params",
            "ref=1:bframes=0:rc-lookahead=0:sync-lookahead=0:mbtree=0:scenecut=0:keyint=60",
            "-color_primaries", "bt709", "-color_trc", "bt709", "-colorspace", "bt709",
            "-color_range", "tv", "-movie_timescale", "60000", "-video_track_timescale", "60000",
            "-metadata", "title=The Skeleton Dance (1929) · C++ scene study",
            "-movflags", "+faststart", film, "-map", "[small]", "-threads:v", "1",
            "-pix_fmt", "gray", "-f", "rawvideo", witness], 600, stdin=images, small=small)


def print_native(temp, film, previous, witness, comparison=None, overlay=False):
    """Limit RAM by closing the painter before opening a single x264 encoder."""
    if not shutil.which("x264"):
        raise ValueError("Install the x264 CLI for the 2160-line print")
    printer, planes, video = temp/"print", temp/"picture.yuv", temp/"picture.h264"
    h = 2340 if comparison else 2160
    byte_count = 2928*h*3//2*FRAMES
    if shutil.disk_usage(temp).free < byte_count+3*2**30:
        raise OSError("Insufficient space for the native resolution planes")
    if not comparison:
        build(printer, "print.cpp")
    with uncached(planes.open("xb")) as out:
        args = (comparison or [printer])+[witness]
        compute(args+(["--overlay"] if overlay else []), 420, stdout=out, small=True)
    if planes.stat().st_size != byte_count:
        raise ValueError("Incomplete native picture")
    with uncached(planes.open("rb")) as src:
        compute(["x264", "--quiet", "--no-progress", "--demuxer", "raw",
                 "--input-res", f"2928x{h}", "--input-csp", "i420", "--fps", "60/1",
                 "--sar", "1:1", "--tune", "animation,zerolatency", "--preset", "veryfast",
                 "--qp", "12", "--threads", "1", "--lookahead-threads", "1", "--no-mbtree",
                 "--sync-lookahead", "0", "--rc-lookahead", "0", "--bframes", "0",
                 "--ref", "1", "--keyint", "60", "--scenecut", "0", "--colorprim", "bt709",
                 "--transfer", "bt709", "--colormatrix", "bt709", "--range", "tv",
                 "--input-range", "tv", "-o", video, "-"], 420, stdin=src, small=True)
    planes.unlink()
    # No B-frames. Decode order and display order agree for every access unit.
    compute(CPU+["-f", "h264", "-framerate", "60", *LOCAL, video, "-threads", "1",
            *LOCAL, previous, "-map", "0:v:0", "-map", "1:a:0", "-map", "1:a:1",
            "-map_chapters", "-1", "-c", "copy", "-bsf:v",
            "setts=ts=round(N/(60*TB)):duration=round(1/(60*TB))",
            "-video_track_timescale", "60000", "-movie_timescale", "60000",
            "-metadata", "title=The Skeleton Dance (1929) · C++ scene study",
            "-movflags", "+faststart", film], 90, small=True)


def audit(path, ref, small):
    scan = ref.with_name("decoded.y")
    compute(CPU+LOCAL+[path, "-map", "0:v:0", "-vf", "extractplanes=y,scale=122:90:flags=area",
            "-threads:v", "1", "-pix_fmt", "gray", "-fps_mode", "passthrough", "-f", "rawvideo",
            scan, "-map", "0:a", "-threads", "1", "-f", "null", "-"], 260, small=small)
    if any(p.stat().st_size != SIZE*FRAMES for p in (scan, ref)):
        raise ValueError("Incomplete picture audit")
    with scan.open("rb") as f, ref.open("rb") as g:
        errors = [sum(abs(a-b) for a, b in zip(f.read(SIZE), g.read(SIZE)))/SIZE
                  for _ in range(FRAMES)]
    if max(errors) > 2.7:
        raise ValueError("Decoded pictures differ from the drawing")
    print("Decoded all streams. Largest frame mean luma error", round(max(errors), 4),
          "at", errors.index(max(errors)), flush=True)


def deliver(a, temp):
    player, proof = temp/"cats", temp/"compare"
    film, raw, witness = temp/"out.mp4", temp/"frames.raw", temp/"reference.y"
    if sha(a.previous) != EARLIER or sha(a.source) != SOURCE:
        raise ValueError("Check the source and previous eight-second preview")
    build(player)
    clock(player, a.source)
    h = a.height
    w = h * 61 // 45
    small = h <= 1080
    command = [player, "--height", str(h)]
    if a.compare:
        if h > 1080:
            raise ValueError("Choose 1080 lines per panel or less")
        small = h <= 540
        panel_bytes = w*h*4*(192+2*FRAMES)
        output_bytes = (2928*2340*3//2 if h == 1080 else (w*2+4)*2*(h+h*56//720)*4)
        if shutil.disk_usage(temp).free < panel_bytes + output_bytes*FRAMES + 4*2**30:
            raise OSError("Insufficient room for the comparison")
        build(proof, "review.cpp")
        refs = [temp/f"panel-{i}.raw" for i in range(3)]
        s = streams(a.compare)[0]
        check(a.compare, a.previous, s["width"], s["height"])
        if a.first_pass and sha(a.first_pass) != FIRST_CPP:
            raise ValueError("Use the first 2160-line C++ study for this comparison")
        for i, item in enumerate((a.source, a.first_pass or a.previous, a.compare)):
            panel(item, refs[i], h, source=i == 0)
        command = [proof, str(h), *refs]
        w, h = (2928, 2340) if h == 1080 else (w*2+4, 2*(h+h*56//720))
    if h in (2160, 2340):
        print_native(temp, film, a.previous, witness, command if a.compare else None,
                     bool(a.first_pass))
        small = True
    else:
        if shutil.disk_usage(temp).free < w*h*4*FRAMES + 3*2**30:
            raise OSError("Insufficient room for the uncompressed stream")
        with uncached(raw.open("xb")) as target:
            compute(command+(["--overlay"] if a.first_pass else []), 350, stdout=target, small=small)
        if raw.stat().st_size != w*h*4*FRAMES:
            raise ValueError("Incomplete raw stream")
        encode(raw, film, a.previous, w, h, witness, small)
        raw.unlink()
    check(film, a.previous, w, h)
    audit(film, witness, small)
    os.link(film, a.output)
    print(w, h, a.output, sha(a.output), flush=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT/".local/source.webm")
    cli.add_argument("--previous", type=Path, default=Path.home()/
        "Movies/FrameRevival/The-Skeleton-Dance-Moonlight/Review/Moonlight-Cats-8s.mp4")
    cli.add_argument("--height", type=int, choices=(360, 540, 720, 1080, 1440, 2160), default=1080)
    cli.add_argument("--compare", type=Path, help="Verified C++ movie for the four-panel proof")
    cli.add_argument("--first-pass", type=Path,
                     help="Compare the first C++ print and add a registered 50/50 panel")
    cli.add_argument("-o", "--output", type=Path, required=True)
    a = cli.parse_args()
    os.umask(0o077)
    if (a.output.suffix.lower() != ".mp4" or a.output.resolve().is_relative_to(ROOT)
            or not a.output.parent.is_dir() or a.output.exists() or a.output.is_symlink()):
        cli.error("Choose an unused MP4 file outside the project")
    if a.compare and a.height > 1080:
        cli.error("Select a panel height from 360 to 1080")
    if a.first_pass and not a.compare:
        cli.error("Use --first-pass with --compare")
    with media_slot(), tempfile.TemporaryDirectory(prefix="framerevival-cats-") as folder:
        root = Path(folder)
        if root.stat().st_dev != a.output.parent.stat().st_dev:
            cli.error("Choose a destination on the same volume as temporary storage")
        deliver(a, root)


if __name__ == "__main__":
    main()
