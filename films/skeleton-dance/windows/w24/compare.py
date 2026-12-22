"""Make a private, silent, three-column comparison on the global print clock."""
import argparse
import csv
from pathlib import Path
import subprocess

from survey import END, FFMPEG, START, require


def comparison(packet, baseline, picture, output):
    require(not output.resolve().is_relative_to(Path(__file__).resolve().parents[4])
            and not output.exists(), "Use a fresh private comparison filename")
    with (packet/"timeline.csv").open() as f:
        rows = list(csv.DictReader(f))
    first = int(rows[0]["film_start"])
    origin = int(rows[0]["source_ms"])*60 - first*1000
    # Round absolute timestamps, preserving the subframe offset of the
    # first handle. Rounding the relative clip time alone moves some keys.
    for row in rows:
        ticks = int(row["clip_ms"])*60 + origin
        require((ticks+500)//1000 + first == int(row["film_start"]), "Relative clock drift")
    count = END-START
    select = (f"settb=1/60000,setpts=PTS+{origin},fps=60:round=near,"
              f"trim=start_frame={START-first}:end_frame={END-first},setpts=PTS-STARTPTS")
    graphs = [
        f"[0:v]{select},scale=976:720:flags=lanczos:out_range=tv,format=yuv420p,setsar=1[original]",
        "[1:v]scale=976:720:flags=area,format=yuv420p,setsar=1[prior]",
        "[2:v]scale=976:720:flags=area,format=yuv420p,setsar=1[latest]",
        "[original][prior][latest]hstack=inputs=3:shortest=1[comparison]"
    ]
    cmd = FFMPEG + ["-n", "-i", packet/"original.mkv",
            "-threads", "1", "-protocol_whitelist", "file", "-i", baseline,
            "-threads", "1", "-protocol_whitelist", "file", "-i", picture,
            "-filter_complex", ";".join(graphs), "-map", "[comparison]", "-an",
            "-map_metadata", "-1", "-map_chapters", "-1", "-frames:v", str(count),
            "-c:v", "libx264", "-threads:v", "1", "-preset", "veryfast",
            "-tune", "animation,zerolatency", "-crf", "14",
            "-x264-params", "bframes=0:ref=1:rc-lookahead=0:mbtree=0",
            "-color_primaries", "bt709", "-color_trc", "bt709", "-colorspace", "bt709",
            "-color_range", "tv", "-movie_timescale", "60000", "-video_track_timescale", "60000",
            "-movflags", "+faststart", output]
    subprocess.run(cmd, check=True, timeout=430)
    pts = subprocess.check_output(["ffprobe","-v","error","-threads","1","-protocol_whitelist","file",
        "-select_streams","v:0","-show_entries","frame=best_effort_timestamp","-of","csv=p=0",
        output], timeout=140, text=True)
    decoded = [int(p.split(",")[0]) for p in pts.splitlines() if p.strip()]
    require(decoded == list(range(0, count*1000, 1000)), "Short or mistimed comparison")
    print(len(decoded), "decoded views. Left to right: camera, earlier print, new projection.")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ("packet", "baseline", "picture", "out"):
        cli.add_argument("--"+name, required=True, type=Path)
    args = cli.parse_args()
    comparison(args.packet, args.baseline, args.picture, args.out)
