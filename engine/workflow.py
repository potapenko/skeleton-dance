"""Local picture workflow. Each command is one foreground operation."""
import argparse
from pathlib import Path
import os
from tempfile import TemporaryDirectory

from assembly import collect,render,reviewed_parts,transitions
from editorial import check_movie,proof,verify,observation,validate_spec
from media import CPU,LOCAL,compute,media_slot,packets as packet_list,sha,streams
from units import DEFAULT,INPUT,Plan,outside,read,require,write
from story import notes,verify_links
from windows import select_windows
from reference import check_packet,reference_packets
from history import next_round,previous_review,latest,note


def packets(plan, dest):
    destination=outside(dest)
    destination.mkdir(mode=0o700,exist_ok=False)
    for u in plan.units.values():
        folder=destination/u.name
        folder.mkdir(mode=0o700)
        (folder/"ASSIGNMENT.md").write_text(plan.brief(u),encoding="utf-8")
        write(folder/"window.json",u.contract())
    print("Prepared",len(plan.units),"inactive briefs at",destination)


def check_joins(plan,path,bounds=None):
    folder=outside(path)
    notes=read(folder/("screen.json" if bounds else "joins.json"))
    require(notes.get("bounds")==bounds,"Different review range")
    require(notes["movie"]==sha(folder/"review.mp4") and notes["state"]=="reviewed"
            and notes["unresolved"]==[] and observation(notes["full_playback"]),
            "Full review is incomplete or stale")
    packages=outside(Path(notes["packages"]))
    parts,current=reviewed_parts(plan,packages,bounds)
    require(notes.get("slots",[0,plan.data["frames"]])==[parts[0].first,parts[-1].end],
            "Changed screen extent")
    require(current==notes["inputs"],"Changed unit or editorial record after assembly")
    expected=transitions(plan,bounds)
    actual=[(row["frame"],row["kind"]) for row in notes["transitions"]]
    require(actual==expected,"Incomplete transition ledger")
    for row in notes["transitions"]:
        require(all(observation(row[k]) for k in ("preceding","following","playback")),
                f'Unchecked transition at {row["frame"]}')
    print("Excerpt joins checked." if bounds else "All joins checked.","Owner approval is separate.")


def cycle(plan,unit,baseline,folder,scratch,block,prior=None,packet=None):
    """Run every machine check in order. Never invent an editorial decision."""
    folder=outside(folder)
    baseline=outside(baseline)
    spec=unit.review()
    if hasattr(plan,"window_rows"):
        require(packet,"Select the verified private packet with --packet")
        check_packet(plan,unit,packet)
    if prior:previous_review(prior,unit,baseline,spec)
    validate_spec(spec,plan,unit)
    check_movie(baseline,plan,unit,False)
    require(not spec.get("baseline_sha256") or sha(baseline)==spec["baseline_sha256"],
            "Restore the named baseline before running the cycle")
    require(not folder.exists() and folder.parent.is_dir(),"Use a fresh cycle folder")
    print("1. Checked story, visual inventory and original clock.",flush=True)
    folder.mkdir(mode=0o700)
    picture=folder/"print"
    render(plan,unit,picture,scratch=scratch,block=block)
    print("2. Compared all encoded frames to their pre-encode signals.",flush=True)
    proof(plan,unit,baseline,picture/"picture.mp4",folder/"review",
          picture if unit==plan.pilot else None,prior,packet)
    print("3. Review the complete performance and verify the contributor record.",flush=True)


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
    sub.add_parser("windows")
    pack=sub.add_parser("packets")
    pack.add_argument("--out",type=Path,required=True)
    pack.add_argument("--only")
    check=sub.add_parser("check-packet")
    check.add_argument("unit")
    check.add_argument("--packet",type=Path,required=True)
    issue=sub.add_parser("note")
    issue.add_argument("unit")
    issue.add_argument("--series",type=Path,required=True)
    issue.add_argument("--id",required=True)
    issue.add_argument("--frame",type=int,required=True)
    issue.add_argument("--text",required=True)
    sub.add_parser("story").add_argument("unit")
    sub.add_parser("briefs").add_argument("--out",type=Path,required=True)
    sub.add_parser("rehearse").add_argument("--out",type=Path,required=True)
    copy=sub.add_parser("viewing-copy")
    for flag in ("picture","earlier","out"):
        copy.add_argument("--"+flag,type=Path,required=True)
    for command in ("render","inspect","verify","cycle"):
        p=sub.add_parser(command)
        p.add_argument("unit")
        if command in ("render","cycle"):
            p.add_argument("--scratch",type=Path,help="Private per-unit temporary recovery folder")
            p.add_argument("--block",default=180,type=int,help="Maximum frames per CPU stage")
        if command in ("inspect","cycle"):
            p.add_argument("--baseline",type=Path,required=True)
        if command=="inspect":
            p.add_argument("--candidate",type=Path,required=True)
            p.add_argument("--print",type=Path,dest="render",help="Pilot silent print directory")
        if command=="cycle":
            dest=p.add_mutually_exclusive_group(required=True)
            dest.add_argument("--out",type=Path)
            dest.add_argument("--series",type=Path)
            p.add_argument("--previous",type=Path)
            p.add_argument("--packet",type=Path)
        elif command=="verify":
            dest=p.add_mutually_exclusive_group(required=True)
            dest.add_argument("--package",type=Path)
            dest.add_argument("--series",type=Path)
        else:p.add_argument("--out",type=Path,required=True)
    join=sub.add_parser("assemble")
    join.add_argument("--packages",type=Path,required=True)
    join.add_argument("--out",type=Path,required=True)
    join.add_argument("--windows",action="store_true")
    assembly=sub.add_parser("check-joins")
    assembly.add_argument("--assembly",type=Path,required=True)
    assembly.add_argument("--windows",action="store_true")
    for cmd in (join,assembly):
        cmd.add_argument("--range",dest="bounds",nargs=2,metavar=("FIRST","LAST"),
                         help="Screen a contiguous subset of windows, inclusive")
    args=cli.parse_args()
    os.umask(0o077)
    with media_slot():
        plan=Plan(args.plan,args.source)
        if (args.action in ("windows","packets","check-packet") or
            getattr(args,"unit","").startswith("w") or getattr(args,"windows",False)
            or getattr(args,"bounds",None)):
            select_windows(plan)
        if args.action=="packets":
            reference_packets(plan,args.out,args.only)
        elif args.action=="check-packet":
            check_packet(plan,plan.get(args.unit),args.packet)
            print(args.unit,"source and assignment verified")
        elif args.action=="note":
            require(hasattr(plan,"window_rows"),"Use the window ID for a director note")
            note(outside(args.series),plan.get(args.unit),args.id,args.frame,args.text)
            print("Open issue",args.id,"for",args.unit)
        elif args.action in ("plan","windows"):
            for unit in plan.units.values():
                print(unit.name,unit.start,unit.end,unit.entry,unit.title)
            print("Complete clock:",plan.data["frames"],"frames.",len(plan.handoffs),"continuous handoff(s).")
            for study in plan.studies.values():
                print("Study",study.name,study.start,study.end,study.title)
        elif args.action=="briefs":
            packets(plan,args.out)
        elif args.action=="story":
            unit=plan.get(args.unit)
            if unit.checks.exists():
                verify_links(plan,unit,unit.review())
            print("\n".join(notes(plan,unit)))
        elif args.action=="render":
            render(plan,plan.get(args.unit),args.out,scratch=args.scratch,block=args.block)
        elif args.action=="cycle":
            if hasattr(plan,"window_rows"):
                require(args.packet and args.series,"Supply --packet and --series for window work")
            folder,prior=next_round(args.series,args.previous)
            cycle(plan,plan.get(args.unit),args.baseline,folder or args.out,args.scratch,args.block,
                  prior,args.packet)
        elif args.action=="rehearse":
            require(plan.pilot is not None,"Missing rehearsal")
            render(plan,plan.pilot,args.out,rehearsal=True)
        elif args.action=="viewing-copy":
            viewing_copy(plan,args.picture,args.earlier,args.out)
        elif args.action=="inspect":
            require(not hasattr(plan,"window_rows"),"Use cycle for window reviews")
            proof(plan,plan.get(args.unit),args.baseline,args.candidate,args.out,args.render)
        elif args.action=="verify":
            movie,_=verify(plan,plan.get(args.unit),args.package or latest(outside(args.series)))
            print("Contributor review checked for",movie)
        elif args.action=="assemble":
            collect(plan,args.packages,args.out,args.bounds)
        elif args.action=="check-joins":
            check_joins(plan,args.assembly,args.bounds)


if __name__=="__main__":
    try:
        main()
    except (ValueError,FileNotFoundError,FileExistsError,RuntimeError,MemoryError,TimeoutError) as exc:
        raise SystemExit(str(exc)) from exc
