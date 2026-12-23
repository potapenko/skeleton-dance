"""Protect the small oblique wash across the owl's forehead during AVC encoding."""
from media import CPU, LOCAL, compute, uncached
from assembly import NATIVE
from units import require


# All blocks retain the film's common picture parameter set. Expose the
# existing wash with finer residuals on both the key and predictive frames.
# A change of the encoder's base QP would also change the shared header.
BASE, FINE = 12, 4
RATIO = 2 ** ((BASE - FINE) / 6)


def inputs(plan, calibration):
    return dict(base=BASE, zone=FINE, ipratio=RATIO)


def encode_part(raw, path, size):
    require(size == NATIVE, "The plumage press is for delivery scale")
    count, tail = divmod(raw.stat().st_size, size[0] * size[1] * 3 // 2)
    require(not tail and 1 <= count <= 24, "Use the 24-frame wind blocks")
    stream = raw.with_suffix(".h264")
    with uncached(raw.open("rb")) as source:
        compute(["x264", "--quiet", "--no-progress", "--demuxer", "raw",
                 "--input-res", f"{size[0]}x{size[1]}", "--input-csp", "i420",
                 "--fps", "60/1", "--sar", "1:1", "--tune", "animation,zerolatency",
                 "--preset", "veryfast", "--qp", str(BASE), "--ipratio", str(RATIO),
                 "--zones", f"0,{count - 1},q={FINE}", "--threads", "1",
                 "--lookahead-threads", "1", "--no-mbtree", "--sync-lookahead", "0",
                 "--rc-lookahead", "0", "--bframes", "0", "--ref", "1", "--keyint", "60",
                 "--scenecut", "0", "--colorprim", "bt709", "--transfer", "bt709",
                 "--colormatrix", "bt709", "--range", "tv", "--input-range", "tv",
                 "-o", stream, "-"], 480, stdin=source, small=True)
    compute(CPU + ["-f", "h264", "-framerate", "60", *LOCAL, stream, "-map", "0:v:0", "-an",
            "-c:v", "copy", "-bsf:v", "setts=ts=round(N/(60*TB)):duration=round(1/(60*TB))",
            "-video_track_timescale", "60000", "-movie_timescale", "60000", path], 60, small=True)
