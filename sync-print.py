"""Make a private listening copy from a silent C++ print and a checked stereo handoff."""
import argparse
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import wave

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE/"engine"))
from media import CPU,LOCAL,compute,packets,sha,streams,uncached
from units import outside,read,require

PICTURES=19861
SAMPLES=15888648
RATE=48000
STEP=RATE//60


def sample_range(start,stop):
    require(type(start) is int and type(stop) is int and 0<=start<stop<=PICTURES,
            "Choose a nonempty absolute picture interval")
    return start*STEP,min(stop*STEP,SAMPLES)


def handoff(config):
    config=outside(config)
    source=read(config)
    require(set(source)=={"wave","sha256","title"} and
            all(type(value) is str and value.strip() for value in source.values()),
            "Expected a local wave file, its sha256 and a title")
    path=outside(config.parent/source["wave"])
    require(path.is_file() and sha(path)==source["sha256"],"Sound handoff has changed")
    with wave.open(str(path),"rb") as audio:
        require(audio.getparams()[:5]==(2,3,RATE,SAMPLES,"NONE"),"Wrong PCM edition")
    return path,source


def bounds(picture):
    """A review or an individual projection supplies the global clock."""
    if picture.name=="picture.mp4":
        receipt=read(picture.with_name("render.json"))
        require(receipt["rehearsal"] is False and receipt["candidate"]==sha(picture),
                "Missing or changed production print")
        return receipt["assignment"]["slots"]
    ledgers=[p for p in (picture.with_name("screen.json"),picture.with_name("joins.json")) if p.is_file()]
    require(picture.name=="review.mp4" and len(ledgers)==1,"Choose a silent print with its ledger")
    ledger=read(ledgers[0])
    require(ledger["movie"]==sha(picture),"Changed screening")
    return ledger["slots"]


def agreement(wav,decoded,first,stop):
    """Compare the whole decoded track with the original PCM at the same sample numbers."""
    import numpy as np
    n=stop-first
    require(decoded.stat().st_size==n*8,"Incomplete stereo decode")
    energy=np.zeros((3,2))
    with wave.open(str(wav),"rb") as reference, uncached(decoded.open("rb")) as audio:
        reference.setpos(first)
        for i in range(0,n,24000):
            length=min(n-i,24000)
            u=np.frombuffer(reference.readframes(length),np.uint8).reshape(length,2,3).astype(np.int32)
            values=(u[:,:,2]<<24)|(u[:,:,1]<<16)|(u[:,:,0]<<8)
            a=values.astype(np.float64)/2147483648.
            b=np.frombuffer(audio.read(length*8),"<f4").reshape(length,2).astype(np.float64)
            aa,bb,ab=((t).sum(axis=0) for t in (a*a,b*b,a*b))
            require(np.isfinite(bb).all() and ((aa<1e-5)|(bb>aa*.1)).all(),
                    f"Dropout near sample {first+i}")
            energy+=np.array((aa,bb,ab))
    aa,bb,ab=energy
    audible=aa>1e-5
    require((audible|(bb<1e-4)).all(),"Unexpected sound in a silent channel")
    level=bb[audible]/aa[audible]
    require((level>.94).all() and (level<1.06).all(),"Decoded sound level changed")
    correlation=ab[audible]/np.sqrt(aa[audible]*bb[audible])
    require((correlation>.99).all(),"Check synchronization and stereo order")
    return correlation


def attach(picture,slots,config,out):
    """Called under the shared picture lock, including for silent two-panel screenings."""
    require(not out.is_symlink() and out.suffix==".mp4","Choose a direct MP4 output")
    picture,out=outside(picture),outside(out)
    require(out.parent.is_dir() and not out.exists(),"Choose a new output")
    first,stop=sample_range(*slots)
    count=slots[1]-slots[0]
    video=streams(picture)
    require(len(video)==1 and video[0]["codec_name"]=="h264","Supply only the silent H.264 picture")
    v=video[0]
    require(v["time_base"]=="1/60000" and v["start_pts"]==0 and v["duration_ts"]==count*1000
            and v["avg_frame_rate"]=="60/1" and int(v["nb_frames"])==count,"Wrong picture interval")
    wav,info=handoff(config)
    with TemporaryDirectory(dir=out.parent) as d:
        new=Path(d)/"print.mp4"
        # One absolute PCM crop. Do not restart the score at a window, trim
        # the last picture, add a second source or process the master.
        compute(CPU+LOCAL+[picture,"-threads","1",*LOCAL,wav,
            "-map","0:v:0","-map","1:a:0","-map_metadata","-1","-map_chapters","-1",
            "-c:v","copy","-af",f"atrim=start_sample={first}:end_sample={stop},asetpts=PTS-STARTPTS",
            "-c:a","aac","-b:a","320k","-threads:a","1","-disposition:a:0","default",
            "-metadata:s:a:0","handler_name="+info["title"],"-movie_timescale","60000",
            "-video_track_timescale","60000","-movflags","+faststart",new],600,small=True)
        result=streams(new)
        require(len(result)==2 and result[0]["codec_name"]=="h264","Unexpected tracks")
        audio=result[1]
        require(audio["codec_name"]=="aac" and audio["channels"]==2 and audio["time_base"]=="1/48000"
                and audio["start_pts"]==0 and int(audio["sample_rate"])==RATE
                and audio["duration_ts"]==stop-first and audio["disposition"]["default"]==1
                and audio["tags"]["handler_name"]==info["title"],"Wrong listening copy or sample clock")
        keys=("width","height","time_base","start_pts","duration_ts","avg_frame_rate","pix_fmt",
              "color_space","color_range","color_transfer","color_primaries","sample_aspect_ratio")
        require(all(result[0].get(k)==v.get(k) for k in keys),"Video format changed")
        before=packets(picture,"v:0")
        require(len(before)==count and before==packets(new,"v:0") and all(
            p["pts"]==p["dts"]==i*1000 and p["duration"]==1000 and p.get("data_hash")
            for i,p in enumerate(before)),"Changed video packets or timestamps")
        decoded=Path(d)/"stereo"
        with uncached(decoded.open("xb")) as f:
            compute(CPU+LOCAL+[new,"-map","0:a:0","-af",f"atrim=end_sample={stop-first}",
                "-threads:a","1","-f","f32le","pipe:1"],180,stdout=f,small=True)
        scores=agreement(wav,decoded,first,stop)
        compute(CPU+LOCAL+[new,"-map","0","-threads","1","-f","null","-"],1550,small=True)
        require(sha(wav)==info["sha256"] and read(config)==info,"Handoff changed during export")
        os.link(new,out)
        print(count,"unchanged video packets, PCM",first,stop,"stereo correlation",scores,flush=True)
        print(out,sha(out),flush=True)


def main():
    from serial import reserve,wait_seconds
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--wait",type=wait_seconds,default=145)
    for option in ("config","picture","out"):
        cli.add_argument("--"+option,type=Path,required=True)
    args=cli.parse_args()
    os.umask(0o077)
    with reserve(args.wait):
        picture=outside(args.picture)
        attach(picture,bounds(picture),args.config,args.out)


if __name__=="__main__":
    try:main()
    except (MemoryError,TimeoutError,ValueError,OSError,RuntimeError,wave.Error) as exc:
        raise SystemExit(str(exc)) from exc
