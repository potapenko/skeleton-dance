"""Make local reference packets. Only the camera clock is shared between films."""
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import subprocess as sp
from tempfile import TemporaryDirectory

from media import CPU,LOCAL,PROBE,compute,sha,streams,uncached
from units import outside,require,read,within,write
from windows import directory,neighbours,outline


def camera_ms(plan):
    if not hasattr(plan,"source_ms"):
        cmd=PROBE+["-select_streams","v:0","-show_entries","frame=best_effort_timestamp_time",
                   "-of","csv=p=0",plan.source]
        ticks=[round(float(v.split(",")[0])*1000) for v in
               sp.check_output(cmd,text=True,timeout=90).splitlines() if v.strip()]
        require(len(ticks)==plan.data["drawings"] and
                all((t*60+500)//1000==n for t,n in zip(ticks,plan.anchors)),"Unexpected camera clock")
        plan.source_ms=ticks+[round(plan.data["frames"]*1000/60)]
    return plan.source_ms


def timing(plan,u):
    a,b=neighbours(plan,u)
    ms=camera_ms(plan)
    rows=io.StringIO()
    out=csv.writer(rows,lineterminator="\n")
    out.writerow(("clip_drawing","source_drawing","source_ms","clip_ms","film_start","film_stop",
                  "section","ownership"))
    for j in range(a,b):
        role="before" if j<u.first else "after" if j>=u.stop else "owned"
        out.writerow([j-a,j,ms[j],ms[j]-ms[a],plan.anchors[j],plan.anchors[j+1],
                      plan.section(plan.anchors[j]),role])
    return rows.getvalue()


def decode_reference(movie,target):
    with uncached(target.open("xb")) as output:
        compute(CPU+LOCAL+[movie,"-map","0:v:0","-an","-vf","format=gray","-fps_mode",
            "passthrough","-threads:v","1","-f","rawvideo","pipe:1"],180,stdout=output,small=True)


def drawing_sheet(plan,u,raw,target):
    from measure import np,cv,save,zoom,labelled
    w,h=plan.data["source_grid"]
    a,b=neighbours(plan,u)
    first,last=u.first,u.stop-1
    points=[(max(a,first-1),"Context" if first>a else "Opening"),(first,"First owned"),
            (min(last,first+1),"Next"),(max(first,last-1),"Previous"),(last,"Last owned"),
            (min(last+1,b-1),"Context" if last+1<b else "End")]
    result=[]
    with raw.open("rb") as f:
        for i,note in points:
            f.seek((i-a)*w*h)
            frame=cv.cvtColor(np.frombuffer(f.read(w*h),np.uint8).reshape(h,w),cv.COLOR_GRAY2BGR)
            result.append(labelled(zoom(frame,w,h),f"{note}   /   {i}   /   slot {plan.anchors[i]}"))
    save(target,np.vstack((np.hstack(result[:3]),np.hstack(result[3:]))))


def selection(plan,u):
    a,b=neighbours(plan,u)
    return dict(format="FrameRevival.Packet.1",source=plan.data["source_sha256"],
                assignment=u.contract(),context=[a,b],grid=plan.data["source_grid"],
                fps=plan.data["fps"],brief=plan.window_rows[u.name])


def check_packet(plan,u,path,*,decoded=True):
    folder=outside(path)
    data=read(folder/"packet.json")
    require(data["window"]==selection(plan,u),"Changed film or assignment")
    required={"assignment.md","timeline.csv","original.mkv","reference.mp4","boundaries.png"}
    require(set(data["files"])==required,"Incomplete package")
    for filename in required:
        require(sha(within(folder,filename))==data["files"][filename],
                f"Changed or missing {filename} in {u.name}")
    require((folder/"timeline.csv").read_text()==timing(plan,u) and
            (folder/"assignment.md").read_text()==outline(plan,u),"Outdated handoff")
    if decoded:
        a,b=neighbours(plan,u)
        w,h=plan.data["source_grid"]
        with TemporaryDirectory(prefix="frame-check-") as tmp:
            raw=Path(tmp)/"reference.y"
            decode_reference(folder/"original.mkv",raw)
            require(raw.stat().st_size==(b-a)*w*h and sha(raw)==data["planes"],
                    "Reference cannot reproduce its recorded drawings")
    return data


def inspect_cut(plan,u,path,reference,target):
    a,b=neighbours(plan,u)
    w,h=plan.data["source_grid"]
    decoded=target/"clip.y"
    decode_reference(path/"original.mkv",decoded)
    require(decoded.stat().st_size==w*h*(b-a),"Lost or added a source exposure")
    expected=hashlib.sha256()
    with reference.open("rb") as f:
        f.seek(w*h*a)
        for _ in range(a,b):expected.update(f.read(w*h))
    require(expected.hexdigest()==sha(decoded),f"Changed reference in {u.name}")
    ms=camera_ms(plan)
    pts=sp.check_output(PROBE+["-select_streams","v:0","-show_entries","packet=pts_time",
        "-of","csv=p=0",path/"original.mkv"],text=True,timeout=25)
    require([round(float(q.split(",")[0])*1000)for q in pts.splitlines() if q.strip()]==
            [ms[j]-ms[a] for j in range(a,b)],"Changed source time")
    av=streams(path/"reference.mp4")
    require(len(av)==2 and av[0]["codec_name"]=="h264" and av[1]["codec_name"]=="aac"
            and int(av[0]["nb_frames"])==b-a,"Bad viewing reference")
    require(abs(float(av[1]["duration"])-(ms[b]-ms[a])/1000.)<.03,"Short listening reference")
    compute(CPU+LOCAL+[path/"reference.mp4","-map","0","-threads","1","-f","null","-"],
            120,small=True)
    drawing_sheet(plan,u,decoded,path/"boundaries.png")
    return expected.hexdigest()


def export_one(plan,u,dest,reference):
    a,b=neighbours(plan,u)
    ms=camera_ms(plan)
    with TemporaryDirectory(dir=dest,prefix=".building-") as tmp:
        root=Path(tmp)
        folder=root/"package"
        folder.mkdir(mode=0o700)
        (folder/"assignment.md").write_text(outline(plan,u),encoding="utf-8")
        (folder/"timeline.csv").write_text(timing(plan,u),encoding="utf-8")
        # Read the original pictures in decode order. Preserve the exact
        # presentation-time deltas, including the last partial millisecond.
        compute(CPU+LOCAL+[plan.source,"-map","0:v:0","-an","-vf",
            f"trim=start_frame={a}:end_frame={b},setpts=PTS-STARTPTS,format=gray",
            "-fps_mode","passthrough","-enc_time_base","1:1000","-threads:v","1",
            "-c:v","ffv1","-level","3","-g","1","-map_metadata","-1",folder/"original.mkv"],
            300,small=True)
        # The viewing copy adds only the historical reference sound.
        # It is private and never used as the drawing authority.
        compute(CPU+LOCAL+[folder/"original.mkv","-threads","1","-ss",f"{ms[a]/1000:.3f}",
            "-t",f"{(ms[b]-ms[a])/1000:.3f}",*LOCAL,plan.source,
            "-map","0:v:0","-map","1:a:0","-map_metadata","-1","-map_chapters","-1",
            "-vf","scale=iw*2:ih*2:flags=lanczos:out_range=tv,format=yuv420p,setsar=1",
            "-fps_mode","passthrough","-enc_time_base","1:1000",
            "-c:v","libx264","-threads:v","1","-preset","veryfast","-crf","14",
            "-tune","animation,zerolatency","-x264-params","bframes=0:ref=1:rc-lookahead=0:mbtree=0",
            "-c:a","aac","-threads:a","1","-b:a","160k","-movflags","+faststart",
            "-video_track_timescale","60000",folder/"reference.mp4"],240,small=True)
        raw_digest=inspect_cut(plan,u,folder,reference,root)
        files={q.name:sha(q)for q in sorted(folder.iterdir())}
        write(folder/"packet.json",dict(window=selection(plan,u),files=files,planes=raw_digest))
        check_packet(plan,u,folder,decoded=False)
        folder.rename(dest/directory(plan,u))
    print(u.name,"checked",b-a,"source pictures,",u.length,"assigned slots",flush=True)


def reference_packets(plan,dest,only=None):
    root=outside(dest)
    root.mkdir(mode=0o700,exist_ok=True)
    require(set(q.name for q in root.iterdir())<=
            {directory(plan,u) for u in plan.units.values()}|{"index.md","source.webm"},
            "Select a dedicated private packet folder")
    # Keep a single local master beside the private folders. Its digest
    # is validated every time. No full movie is stored in a code checkout.
    copy=root/"source.webm"
    if not copy.exists():
        with copy.open("xb")as target,plan.source.open("rb")as source:
            for data in iter(lambda:source.read(2**20),b""):target.write(data)
    require(not copy.is_symlink() and sha(copy)==plan.data["source_sha256"],"Wrong local master")
    pending=[]
    for u in plan.units.values():
        if only and u.name!=only:continue
        folder=root/directory(plan,u)
        if folder.exists():check_packet(plan,u,folder,decoded=False)
        else:pending.append(u)
    if only:require(only in plan.units,"Unknown window")
    if pending:
        with TemporaryDirectory(prefix="frame-packets-") as d:
            raw=Path(d)/"negative.y"
            decode_reference(plan.source,raw)
            w,h=plan.data["source_grid"]
            require(raw.stat().st_size==w*h*plan.data["drawings"],"Incomplete source")
            for u in pending:export_one(plan,u,root,raw)
    if only:return
    lines=[f'# {plan.data["title"]} · private assignments',"",
           "The private reference folder contains the film. Never commit or upload it.",
           "Read the instructions for one window. The numbered drawings on the boundary sheets",
           "are global. Only the owned range goes into the final projection.",
           "The master is source.webm in this folder. A person on another machine must have",
           "authorized access to the same edition before starting work.","",
           "| Assignment | Source range | Film slots | Seconds | Entry | Private reference |",
           "| --- | --- | --- | ---: | --- | --- |"]
    for u in plan.units.values():
        folder=directory(plan,u)
        check_packet(plan,u,root/folder,decoded=False)
        lines.append(f"| [{u.name} · {u.title}]({folder}/assignment.md) | [{u.first}, {u.stop}) "
                     f"| [{u.start}, {u.end}) | {u.length/60:.2f} | {u.entry} | "
                     f"[Watch]({folder}/reference.mp4) · [Check]({folder}/boundaries.png) |")
    body="\n".join(lines)+"\n"
    index=root/"index.md"
    if index.exists():require(index.read_text()==body,"A different index exists")
    else:
        with index.open("x") as out:out.write(body)
    print("All",len(plan.units),"packets checked.",flush=True)
