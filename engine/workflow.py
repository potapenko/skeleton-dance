"""Local picture workflow. Each command is one foreground operation."""
import argparse
from pathlib import Path
import os
from tempfile import TemporaryDirectory

from assembly import collect,render,reviewed_parts
from editorial import proof,verify,observation
from media import CPU,LOCAL,compute,media_slot,packets as packet_list,sha,streams
from units import DEFAULT,INPUT,Plan,outside,read,require,write
from story import notes,verify_links


def packets(plan, dest):
    destination=outside(dest)
    destination.mkdir(mode=0o700,exist_ok=False)
    for u in plan.units.values():
        folder=destination/u.name
        folder.mkdir(mode=0o700)
        (folder/"ASSIGNMENT.md").write_text(plan.brief(u),encoding="utf-8")
        write(folder/"window.json",u.contract())
    print("Prepared",len(plan.units),"inactive briefs at",destination)


def check_joins(plan,path):
    folder=outside(path)
    notes=read(folder/"joins.json")
    require(notes["movie"]==sha(folder/"review.mp4") and notes["state"]=="reviewed"
            and notes["unresolved"]==[] and observation(notes["full_playback"]),
            "Full review is incomplete or stale")
    packages=outside(Path(notes["packages"]))
    _,current=reviewed_parts(plan,packages)
    require(current==notes["inputs"],"Changed unit or editorial record after assembly")
    expected=[(u.start,u.entry) for u in list(plan.units.values())[1:]]
    actual=[(row["frame"],row["kind"]) for row in notes["transitions"]]
    require(actual==expected,"Incomplete transition ledger")
    for row in notes["transitions"]:
        require(all(observation(row[k]) for k in ("preceding","following","playback")),
                f'Unchecked transition at {row["frame"]}')
    print("All joins have an editorial record. Owner approval is separate.")


def viewing_copy(plan,picture,earlier,destination):
    """Package the unchanged choices after picture work. Never encode a new mix."""
    picture,earlier,destination=map(outside,(picture,earlier,destination))
    require(destination.suffix==".mp4" and not destination.exists() and
            destination.parent.is_dir(),"Select an unused viewing filename")
    silent,prev=streams(picture),streams(earlier)
    require(len(silent)==1 and len(prev)==3 and
            all(s["codec_name"]=="aac" for s in prev[1:]),"Check the input stream counts")
    v=silent[0]
    count=int(v["nb_frames"])
    require(count in (plan.pilot.length,plan.data["frames"]) and
            all(v[k]==prev[0][k] for k in ("nb_frames","avg_frame_rate")) and
            v["time_base"]=="1/60000" and v["duration_ts"]==1000*count,
            "Review copy requires matching clips")
    if count==plan.pilot.length:
        require(sha(earlier)=="fd935e23f9942d7014064a95ebbd3d07e00eb0f7bd2bcb40bb43dc71e9d59496",
                "Use the preserved eight-second reference")
    with TemporaryDirectory(prefix="framerevival-watch-") as d:
        new=Path(d)/"viewer.mp4"
        compute(CPU+LOCAL+[picture,"-threads","1",*LOCAL,earlier,"-map","0:v:0",
                "-map","1:a:0","-map","1:a:1","-map_chapters","-1",
                "-c","copy","-movie_timescale","60000","-video_track_timescale","60000",
                "-movflags","+faststart",new],240,small=True)
        result=streams(new)
        require(len(result)==3 and result[0]["time_base"]==v["time_base"],"Lost a stream or clock")
        for i,t in enumerate(("v:0","a:0","a:1")):
            origin=earlier if i else picture
            expected=packet_list(origin,t)
            require(expected and all("data_hash" in p for p in expected) and
                    expected==packet_list(new,t),f"Changed content or timing on {t}")
            if i:
                keys=("duration_ts","start_pts","sample_rate","time_base","channels","codec_name")
                require(all(prev[i][k]==result[i][k] for k in keys) and
                        result[i]["disposition"]["default"]==prev[i]["disposition"]["default"] and
                        result[i]["tags"].get("handler_name")==prev[i]["tags"].get("handler_name"),
                        f"Audio or selection changed on {t}")
            print(len(expected),"unchanged packets on",t,flush=True)
        compute(CPU+LOCAL+[new,"-map","0","-threads","1","-f","null","-"],1800,small=True)
        os.link(new,destination)
    print(destination,sha(destination))


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--plan",type=Path,default=DEFAULT)
    cli.add_argument("--source",type=Path,default=INPUT)
    sub=cli.add_subparsers(dest="action",required=True)
    sub.add_parser("plan")
    sub.add_parser("story").add_argument("unit")
    sub.add_parser("briefs").add_argument("--out",type=Path,required=True)
    sub.add_parser("rehearse").add_argument("--out",type=Path,required=True)
    copy=sub.add_parser("viewing-copy")
    for flag in ("picture","earlier","out"):
        copy.add_argument("--"+flag,type=Path,required=True)
    for command in ("render","inspect","verify"):
        p=sub.add_parser(command)
        p.add_argument("unit")
        if command=="inspect":
            p.add_argument("--baseline",type=Path,required=True)
            p.add_argument("--candidate",type=Path,required=True)
            p.add_argument("--print",type=Path,dest="render",help="Pilot silent print directory")
        p.add_argument("--package" if command=="verify" else "--out",type=Path,required=True)
    join=sub.add_parser("assemble")
    join.add_argument("--packages",type=Path,required=True)
    join.add_argument("--out",type=Path,required=True)
    sub.add_parser("check-joins").add_argument("--assembly",type=Path,required=True)
    args=cli.parse_args()
    os.umask(0o077)
    with media_slot():
        plan=Plan(args.plan,args.source)
        if args.action=="plan":
            for unit in plan.units.values():
                print(unit.name,unit.start,unit.end,unit.entry,unit.title)
            print("Complete clock:",plan.data["frames"],"frames.",len(plan.handoffs),"continuous handoff(s).")
        elif args.action=="briefs":
            packets(plan,args.out)
        elif args.action=="story":
            unit=plan.get(args.unit)
            if unit.checks.exists():
                verify_links(plan,unit,read(unit.checks))
            print("\n".join(notes(plan,unit)))
        elif args.action=="render":
            render(plan,plan.get(args.unit),args.out)
        elif args.action=="rehearse":
            require(plan.pilot is not None,"Missing rehearsal")
            render(plan,plan.pilot,args.out,rehearsal=True)
        elif args.action=="viewing-copy":
            viewing_copy(plan,args.picture,args.earlier,args.out)
        elif args.action=="inspect":
            proof(plan,plan.get(args.unit),args.baseline,args.candidate,args.out,args.render)
        elif args.action=="verify":
            movie,_=verify(plan,plan.get(args.unit),args.package)
            print("Contributor review checked for",movie)
        elif args.action=="assemble":
            collect(plan,args.packages,args.out)
        elif args.action=="check-joins":
            check_joins(plan,args.assembly)


if __name__=="__main__":
    try:
        main()
    except (ValueError,FileNotFoundError,FileExistsError,RuntimeError,MemoryError,TimeoutError) as exc:
        raise SystemExit(str(exc)) from exc
