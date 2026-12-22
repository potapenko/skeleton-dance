"""Synchronized private screening. Run inside the one CPU reservation."""
import argparse
import csv
import json
import os
from pathlib import Path
import subprocess as sp


FF = ["ffmpeg", "-nostdin", "-v", "error", "-xerror", "-n",
      "-filter_threads", "1", "-filter_complex_threads", "1"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packet", type=Path, required=True)
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    with (args.packet / "timeline.csv").open() as f:
        timeline = list(csv.DictReader(f))
    origin = int(timeline[0]["source_ms"])
    assert len(timeline) == 295
    assert all(((int(row["clip_ms"]) + origin) * 60 + 500) // 1000 == int(row["film_start"])
               for row in timeline)
    assert timeline[12]["film_start"] == "14069" and timeline[283]["film_start"] == "14747"
    # The first exposure belonging to w24 provides only the duration of
    # the last w23 drawing. No interpolation is used on the reference.
    graph = (
        "[0:v]trim=start_frame=12:end_frame=284,settb=expr=1/60000,"
        f"setpts='1000*(floor((PTS+{origin * 60 + 500})/1000)-14069)',"
        "fps=60:round=near,trim=end_frame=678,"
        "scale=976:720:flags=bicubic:in_range=full:out_range=tv,format=yuv420p,"
        "setsar=1,split[s][a];"
        "[1:v]scale=976:720:flags=area,setsar=1,format=yuv420p[b];"
        "[2:v]scale=976:720:flags=area,setsar=1,format=yuv420p,split[c][d];"
        "[a][d]blend=all_expr='(A+B)/2':shortest=1[m];"
        "[s][b]hstack=inputs=2:shortest=1[upper];"
        "[m][c]hstack=inputs=2:shortest=1[lower];"
        "[upper][lower]vstack=inputs=2:shortest=1[view]")
    cmd = list(FF)
    for path in (args.packet / "original.mkv", args.baseline, args.candidate):
        cmd += ["-threads", "1", "-protocol_whitelist", "file", "-i", str(path)]
    cmd += ["-filter_complex", graph, "-map", "[view]", "-an", "-map_metadata", "-1",
            "-frames:v", "678", "-c:v", "libx264", "-threads", "1", "-tune", "animation,zerolatency",
            "-preset", "veryfast", "-rc-lookahead", "0", "-bf", "0", "-crf", "14", "-pix_fmt", "yuv420p",
            "-color_range", "tv", "-color_primaries", "bt709", "-colorspace", "bt709",
            "-color_trc", "bt709", "-video_track_timescale", "60000", "-movflags", "+faststart",
            str(args.out)]
    sp.run(cmd, check=True)
    probe = ["ffprobe", "-threads", "1", "-v", "error", "-show_entries",
             "stream=width,height,duration_ts,avg_frame_rate,time_base,nb_frames:packet=pts",
             "-of", "json", str(args.out)]
    info = json.loads(sp.check_output(probe))
    assert len(info["streams"]) == 1 and info["streams"][0]["duration_ts"] == 678000
    assert sorted(p["pts"] for p in info["packets"]) == list(range(0,678000,1000))
    print(info["streams"][0])
    sp.run(FF+["-threads", "1", "-i", str(args.out), "-threads", "1", "-f", "null", "-"], check=True)


if __name__ == "__main__":
    os.umask(0o077)
    main()
