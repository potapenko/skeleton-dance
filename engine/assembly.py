"""Isolated C++ shot builds, ordered picture assembly and a split-shot rehearsal."""
from dataclasses import dataclass
from pathlib import Path
import hashlib
import os
import shlex
import shutil
import subprocess as sp
from tempfile import TemporaryDirectory

from media import CPU, LOCAL, ROOT, compute, sha, streams, uncached
from units import require, read, write, outside, within
from editorial import verify, check_movie, stable_digest
from history import latest

NATIVE=(2928,2160)
TEST=(488,360)
SAMPLE=122*90


@dataclass(frozen=True)
class Piece:
    first: int
    end: int
    path: Path


def ordered(parts, first, end):
    result=sorted(parts,key=lambda part:part.first)
    require(result and len({p.path.resolve() for p in result})==len(result),"Missing or duplicate input")
    cursor=first
    for part in result:
        require(part.first==cursor and part.end>cursor,f"Gap or overlap at {cursor}")
        cursor=part.end
    require(cursor==end,"Incomplete film")
    return result


def compile_player(plan,u,work,size):
    require(size in (NATIVE,TEST),"Unhandled print size")
    offsets=[n-u.start for n in plan.anchors[u.first:u.stop+1]]
    hold={s["frame"]-1 for s in plan.shots if not s.get("join") and s["frame"]>0}
    hold.add(len(plan.anchors)-2)
    # The opening storm exposes the original onsets, never a blend of flashes.
    for i,s in enumerate(plan.shots):
        if s["motion"]=="flash":
            stop=plan.shots[i+1]["frame"] if i+1<len(plan.shots) else plan.data["drawings"]
            hold.update(range(s["frame"],stop))
    indices=sorted(x for x in hold if u.first<=x<u.stop)
    def table(label,seq):
        return f'inline constexpr std::array<int,{len(seq)}> {label}={{{",".join(map(str,seq))}}};\n'
    text=("namespace sheet {\n"+table("times",offsets)+table("hold",indices)+
          f"inline constexpr playphraseme::Clock<times.size()> clock(times,{u.first},{u.start});\n"+
          f"inline constexpr playphraseme::Interval window{{{u.start},{u.end}}};\n"+
          f"inline constexpr int width={size[0]},height={size[1]};\n"+"}\n")
    require((u.folder/"program.hpp").is_file(),f"Missing {u.name}/program.hpp")
    (work/"exposure_table.hpp").write_text(text)
    app=work/"projector"
    flags=sp.check_output(["pkg-config","--libs","--cflags","cairo","libswscale","libavutil"],
                          text=True,timeout=10)
    compute([os.environ.get("CXX","c++"),"-std=c++17","-O2","-Wall","-Wextra","-Werror",
             "-I",work,"-I",u.folder,ROOT/"engine/projector.cpp",*shlex.split(flags),"-o",app],
            70,small=True)
    return app


def draw(app,work,first,end,size):
    raw,reference=work/"planes.yuv",work/"ref.y"
    expected=size[0]*size[1]*3*(end-first)//2
    require(shutil.disk_usage(work).free>expected+3*2**30,"Insufficient private workspace")
    with uncached(raw.open("xb")) as f:
        compute([app,str(first),str(end),reference],480,stdout=f,small=True)
    require(raw.stat().st_size==expected and reference.stat().st_size==SAMPLE*(end-first),
            f"Incomplete print at {first}")
    return raw,reference


def encode_part(raw,path,size):
    """Only one encoder is open. Store no sound or unrelated metadata."""
    stream=raw.with_suffix(".h264")
    with uncached(raw.open("rb")) as src:
        compute(["x264","--quiet","--no-progress","--demuxer","raw","--input-res",
                 f"{size[0]}x{size[1]}","--input-csp","i420","--fps","60/1","--sar","1:1",
                 "--tune","animation,zerolatency","--preset","veryfast","--qp","12",
                 "--threads","1","--lookahead-threads","1","--no-mbtree","--sync-lookahead","0",
                 "--rc-lookahead","0","--bframes","0","--ref","1","--keyint","60",
                 "--scenecut","0","--colorprim","bt709","--transfer","bt709","--colormatrix",
                 "bt709","--range","tv","--input-range","tv","-o",stream,"-"],
                480,stdin=src,small=True)
    compute(CPU+["-f","h264","-framerate","60",*LOCAL,stream,"-map","0:v:0","-an",
                 "-c:v","copy","-bsf:v","setts=ts=round(N/(60*TB)):duration=round(1/(60*TB))",
                 "-video_track_timescale","60000","-movie_timescale","60000",path],
            60,small=True)


def sample(path,target,count):
    with uncached(target.open("xb")) as dest:
        compute(CPU+LOCAL+[path,"-map","0:v:0","-an","-vf","extractplanes=y,scale=122:90:flags=area",
                 "-threads:v","1","-pix_fmt","gray","-fps_mode","passthrough","-f",
                 "rawvideo","pipe:1"],1700,stdout=dest,small=True)
    require(target.stat().st_size==SAMPLE*count,"Missing a decoded frame")


def check_samples(reference,samples,count):
    require(reference.stat().st_size==samples.stat().st_size==SAMPLE*count,"Incomplete luma witnesses")
    maximum=0.
    with reference.open("rb") as a,samples.open("rb") as b:
        for n in range(count):
            error=sum(abs(x-y) for x,y in zip(a.read(SAMPLE),b.read(SAMPLE)))/SAMPLE
            require(error<=2.7,f"Picture mismatch at {n}")
            maximum=max(maximum,error)
    return maximum


def join(parts,first,end,output,work):
    """Validate contiguous ownership before copying any packets."""
    items=ordered(parts,first,end)
    index=work/"list.txt"
    reference=hashlib.sha256()
    with index.open("x") as files:
        for j,p in enumerate(items):
            part=work/f"input{j:04d}.mp4"
            try:
                os.link(p.path,part)
            except OSError:
                shutil.copyfile(p.path,part)
            frame_count=p.end-p.first
            media=streams(part)
            require(len(media)==1 and int(media[0]["nb_frames"])==frame_count and
                    media[0]["time_base"]=="1/60000" and media[0]["duration_ts"]==frame_count*1000,
                    f"Wrong piece clock at {p.first}")
            decoded=work/f"part{j}.y"
            sample(part,decoded,frame_count)
            with decoded.open("rb") as data:
                for buf in iter(lambda:data.read(2**20),b""):reference.update(buf)
            decoded.unlink()
            files.write(f"file '{part.name}'\n")
    compute(CPU+["-f","concat","-safe","1","-auto_convert","0",*LOCAL,index,
                 "-map","0:v:0","-an","-c","copy","-bsf:v",
                 "setts=ts=round(N/(60*TB)):duration=round(1/(60*TB))",
                 "-movie_timescale","60000","-video_track_timescale","60000",
                 "-movflags","+faststart",output],480,small=True)
    scan=work/"joined.y"
    sample(output,scan,end-first)
    require(sha(scan)==reference.hexdigest(),"Joined film changed one or more decoded frames")
    return scan


def reusable(folder,start,end,program):
    """Allow a closed, verified interval to survive a stopped CPU stage."""
    name=f"{start}-{end}"
    if not folder:return None
    part=within(folder,name)
    if not part.exists():return None
    record=read(part/"part.json")
    movie,signal=within(part,"part.mp4"),within(part,"part.y")
    require(record["program"]==program and record["range"]==[start,end]
            and signal.stat().st_size==SAMPLE*(end-start)
            and sha(movie)==record["picture"] and sha(signal)==record["luma"],
            f"Changed work interval at {start}. Choose a new scratch directory.")
    return movie,signal


def remember(folder,start,end,program,movie,signal):
    with TemporaryDirectory(dir=folder,prefix="closing-") as d:
        item=Path(d)/"verified"
        item.mkdir(mode=0o700)
        for raw,filename in ((movie,"part.mp4"),(signal,"part.y")):
            shutil.copyfile(raw,item/filename)
        write(item/"part.json",{"program":program,"range":[start,end],
                                "picture":sha(movie),"luma":sha(signal)})
        item.rename(folder/f"{start}-{end}")


def render(plan,u,destination,rehearsal=False,scratch=None,block=180):
    destination=outside(destination)
    require(not destination.exists() and destination.parent.is_dir(),"Select a new print folder")
    require(not rehearsal or u==plan.pilot,"Rehearsals run only inside the pilot")
    require(1<=block<=180 and not (rehearsal and scratch),"Invalid block setup")
    if scratch:
        scratch=outside(scratch)
        scratch.mkdir(exist_ok=True,mode=0o700)
    size=TEST if rehearsal else NATIVE
    # Intentionally include holds, moving in-betweens and a shot join.
    stops=([0,39,73,116,128,206,246,284,349,411,480] if rehearsal
           else list(range(0,u.length,block))+[u.length])
    require(stops[-1]==u.length,"Rehearsal fixture must cover the whole pilot")
    order=[5,0,9,2,7,1,8,3,6,4] if rehearsal else list(range(len(stops)-1))
    signature=plan.fingerprint(u,projection=True)
    with TemporaryDirectory(prefix="framerevival-unit-") as d:
        root=Path(d)
        app=compile_player(plan,u,root,size)
        pieces=[]
        cold={}
        reference=root/"record.y"
        peak=0.
        with reference.open("xb") as f:
            for i in order:
                start,end=u.start+stops[i],u.start+stops[i+1]
                path=root/f"output{i}.mp4"
                f.seek((start-u.start)*SAMPLE)
                closed=reusable(scratch,start,end,signature)
                if closed:
                    path,ref=closed
                    f.write(ref.read_bytes())
                    pieces.append(Piece(start,end,path))
                    print("Reused interval",start,end,flush=True)
                    continue
                with TemporaryDirectory(dir=root) as temp:
                    raw,ref=draw(app,Path(temp),start,end,size)
                    if rehearsal:
                        with raw.open("rb") as data:
                            for n in range(start,end):
                                cold[n]=hashlib.sha256(data.read(size[0]*size[1]*3//2)).digest()
                    f.write(ref.read_bytes())
                    encode_part(raw,path,size)
                    if scratch:
                        scan=Path(temp)/"checked.y"
                        sample(path,scan,end-start)
                        check_samples(ref,scan,end-start)
                        remember(scratch,start,end,signature,path,ref)
                    pieces.append(Piece(start,end,path))
        if rehearsal:
            with TemporaryDirectory(dir=root) as temp:
                raw,ref=draw(app,Path(temp),u.start,u.end,size)
                require(sha(ref)==sha(reference),"A restart changed the measured pose")
                with raw.open("rb") as data:
                    for n in range(u.start,u.end):
                        frame=data.read(size[0]*size[1]*3//2)
                        require(hashlib.sha256(frame).digest()==cold[n],f"Restart drift at {n}")
                print(f"All {u.length} uncompressed frames match across ten cold starts.",flush=True)
        film=root/"picture.mp4"
        scan=join(pieces,u.start,u.end,film,root)
        peak=check_samples(reference,scan,u.length)
        if not rehearsal:
            check_movie(film,plan,u,True)
        require(plan.fingerprint(u,projection=True)==signature,"Source changed during projection")
        destination.mkdir(mode=0o700)
        os.link(film,destination/"picture.mp4")
        write(destination/"render.json",{"program":signature,"assignment":u.contract(),
              "rehearsal":rehearsal,"candidate":sha(film),"max_luma_error":peak,
              "intervals":[[u.start+a,u.start+b] for a,b in zip(stops,stops[1:])]})
        print(f"{len(pieces)} intervals, {u.length} decoded frames, worst luma MAE {peak:.4f}")


def select_range(plan,bounds=None):
    """Explicit IDs in film order. The end ID is inclusive for the operator."""
    units=list(plan.units.values())
    if bounds is None:return units
    names=list(plan.units)
    require(len(bounds)==2 and all(k in names for k in bounds),"Unknown screening range")
    left,right=(names.index(k) for k in bounds)
    require(left<right and right-left+1<len(units),"Select two or more consecutive windows short of the full film")
    return units[left:right+1]


def reviewed_parts(plan, packages, bounds=None):
    """Validate the review and both sides of each continuity agreement."""
    packages=outside(packages)
    parts=[]
    handoffs={}
    package_set={}
    units=select_range(plan,bounds)
    first,end=(units[0].start,units[-1].end) if bounds else (0,plan.data["frames"])
    for u in units:
        folder=within(packages,u.name)
        if hasattr(plan,"window_rows"):folder=latest(folder)
        movie,records=verify(plan,u,folder)
        package_set[u.name]=stable_digest([sha(folder/file) for file in ("proof.json","editor.json")])
        for slot,record in records.items():
            handoffs.setdefault(int(slot),[]).append(record)
        parts.append(Piece(u.start,u.end,movie))
    for n in plan.handoffs:
        if not first<n<end:continue
        pair=handoffs.get(n,[])
        require(len(pair)==2 and pair[0]==pair[1],f"Continuity disagreement at {n}")
    return ordered(parts,first,end),package_set


def transitions(plan,bounds=None):
    return [(u.start,u.entry) for u in select_range(plan,bounds)[1:]]


def collect(plan, packages, destination,bounds=None):
    """Prepare a private review copy. Missing units and unverified joins cannot pass."""
    destination=outside(destination)
    packages=outside(packages)
    require(not destination.exists() and destination.parent.is_dir(),"Choose a new assembly folder")
    parts,package_set=reviewed_parts(plan,packages,bounds)
    first,end=parts[0].first,parts[-1].end
    with TemporaryDirectory(prefix="framerevival-assembly-") as d:
        root=Path(d)
        film=root/"review.mp4"
        join(parts,first,end,film,root)
        # Check for edits during a long assembly before reserving the final names.
        require(reviewed_parts(plan,packages,bounds)==(parts,package_set),"Input changed during assembly")
        destination.mkdir(mode=0o700)
        os.link(film,destination/film.name)
        write(destination/("screen.json" if bounds else "joins.json"),{
              "movie":sha(film),"state":"review required","bounds":bounds,"slots":[first,end],
              "inputs":package_set,"packages":str(packages),
              "transitions":[{"frame":frame,"kind":kind,
                              "preceding":"","following":"","playback":""} for frame,kind in transitions(plan,bounds)],
              "full_playback":"","unresolved":[]})
    print("Review copy prepared. Inspect transitions and playback before acceptance.")
