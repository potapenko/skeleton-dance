"""Build the silent comparison on the assignment's 60 Hz clock."""
import argparse
import csv
from pathlib import Path
import subprocess

CPU = ["ffmpeg", "-v", "error", "-xerror", "-n", "-nostdin",
       "-filter_threads", "1", "-filter_complex_threads", "1"]
LOCAL = ["-threads", "1", "-protocol_whitelist", "file", "-i"]

def compare(packet, earlier, picture, destination):
    with (packet/"timeline.csv").open() as f:
        rows = list(csv.DictReader(f))
    if len(rows)!=304 or int(rows[0]["source_ms"])!=191108:
        raise ValueError("Wrong handles")
    for row in rows:
        slot = (int(row["clip_ms"])*60+480+500)//1000+11466
        if slot!=int(row["film_start"]):
            raise ValueError("Changed phase of the camera")
    # The packet starts 8 ms after slot 11466. Keep the negative on
    # the left at the photographed cadence. No optical interpolation.
    filters = ("[0:v]settb=1/1000,setpts=PTS-STARTPTS+8,fps=fps=60:round=near,"
               "trim=start_frame=30:end_frame=731,setpts=PTS-STARTPTS,"
               "scale=488:360:out_color_matrix=bt709:out_range=tv,format=yuv420p,setsar=1[a];"
               "[1:v]scale=488:360:flags=area:out_color_matrix=bt709:out_range=tv,"
               "format=yuv420p,setsar=1[b];"
               "[2:v]scale=488:360:flags=area:out_color_matrix=bt709:out_range=tv,"
               "format=yuv420p,setsar=1[c];"
               "[a][b][c]hstack=inputs=3:shortest=1[strip]")
    subprocess.run(CPU+LOCAL+[packet/"original.mkv"]+LOCAL+[earlier]+LOCAL+[picture,
        "-filter_complex",filters,"-map","[strip]","-an","-c:v","libx264",
        "-threads:v","1","-preset","veryfast","-tune","zerolatency","-crf","12",
        "-color_primaries","bt709","-colorspace","bt709","-color_trc","bt709",
        "-color_range","tv","-video_track_timescale","60000","-movflags","+faststart",
        destination],check=True)
    subprocess.run(CPU+LOCAL+[destination,"-threads","1","-f","null","-"],check=True)
    entries=subprocess.check_output(["ffprobe","-v","error","-threads","1",
         "-select_streams","v:0","-show_entries","frame=pts","-of","csv=p=0",destination],
         text=True)
    if [int(s.split(",")[0]) for s in entries.splitlines() if s.strip()]!=list(range(0,701000,1000)):
        raise ValueError("Changed viewing clock")

if __name__=="__main__":
    cli=argparse.ArgumentParser()
    for name in ("packet","earlier","picture","out"):
        cli.add_argument("--"+name,type=Path,required=True)
    args=cli.parse_args()
    compare(args.packet,args.earlier,args.picture,args.out)
