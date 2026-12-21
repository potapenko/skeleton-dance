"""Project the self-contained performance. Run the painter and encoder separately."""
import os
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0,str(Path(__file__).resolve().parent/"engine"))
from media import CPU,compute,media_slot,streams,uncached

def main():
    os.umask(0o077)
    destination=Path(sys.argv[1]).resolve()
    study=sys.argv[2] if len(sys.argv)>2 else "cats"
    if study not in ("cats","owl"):
        raise SystemExit("Choose cats or owl.")
    target=destination/(study+".mp4")
    if target.exists() or target.is_symlink():
        raise SystemExit("Choose a new output folder.")
    if shutil.disk_usage(destination).free < 2*2**30:
        raise SystemExit("Allow 2 GiB of free space.")
    with media_slot(),TemporaryDirectory(dir=destination,prefix="frames-") as tmp:
        raw=Path(tmp)/"scene.bgr0"
        with uncached(raw.open("xb")) as output:
            compute([destination/study,"--height","720"],180,stdout=output,small=True)
        if raw.stat().st_size!=976*720*4*480:
            raise ValueError("Short drawing")
        movie=Path(tmp)/"sample.mp4"
        with uncached(raw.open("rb")) as frames:
            compute(CPU+["-f","rawvideo","-pixel_format","bgr0","-video_size","976x720",
                         "-framerate","60","-i","pipe:0","-an","-vf",
                         "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p,setsar=1",
                         "-color_range","tv","-color_primaries","bt709","-colorspace","bt709",
                         "-color_trc","bt709","-c:v","libx264","-threads:v","1",
                         "-preset","veryfast","-qp","14","-tune","animation,zerolatency",
                         "-x264-params","bframes=0:ref=1:rc-lookahead=0:mbtree=0",
                         "-video_track_timescale","60000","-movflags","+faststart",movie],
                    240,stdin=frames,small=True)
        (v,)=streams(movie)
        if (v["avg_frame_rate"],int(v["nb_frames"]),v["duration_ts"])!=("60/1",480,480000):
            raise ValueError("Unexpected sample clock")
        compute(CPU+["-i",movie,"-threads","1","-f","null","-"],90,small=True)
        os.link(movie,target)
        print(target)

if __name__=="__main__":
    main()
