"""Wait for the shared projector and run one window through the existing workflow."""
import argparse
import os
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
from serial import reserve


def parse(argv):
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wait",type=int,default=145,help="Wait up to 150 seconds before returning busy")
    parser.add_argument("--source",type=Path,required=True)
    commands=parser.add_subparsers(dest="command",required=True)
    for action in ("check-packet","story","cycle","verify","note"):
        sub=commands.add_parser(action)
        sub.add_argument("unit")
        if action in ("check-packet","cycle"):
            sub.add_argument("--packet",type=Path,required=True)
        if action in ("cycle","verify","note"):
            sub.add_argument("--series",type=Path,required=True)
        if action=="note":
            sub.add_argument("--id",required=True)
            sub.add_argument("--frame",type=int,required=True)
            sub.add_argument("--text",required=True)
        if action=="cycle":
            sub.add_argument("--baseline",type=Path,required=True)
            sub.add_argument("--scratch",type=Path)
            sub.add_argument("--block",type=int,default=24)
    args=parser.parse_args(argv)
    if not 0<=args.wait<=150:
        parser.error("Choose a queue wait between 0 and 150 seconds")
    return args


def observed_pass(series):
    # A queued note describes the print already on the director's screen.
    # While waiting, read its number only. Never create a pass or a note.
    return max((int(p.name[5:]) for p in series.glob("pass-*") if p.name[5:].isdigit()),default=0)


def run(args):
    expected=observed_pass(args.series) if args.command=="note" else None
    with reserve(args.wait):
        from workflow import (DEFAULT,Plan,select_windows,cycle,verify,next_round,
                              latest,check_packet,verify_links,notes,note,outside,require)
        plan=select_windows(Plan(DEFAULT,args.source))
        require(args.unit in plan.units,"Choose an assigned window")
        unit=plan.get(args.unit)
        if args.command=="story":
            if unit.checks.exists():
                verify_links(plan,unit,unit.review())
            print("\n".join(notes(plan,unit)))
        elif args.command=="check-packet":
            check_packet(plan,unit,args.packet)
            print(unit.name,"source and assignment verified")
        elif args.command=="note":
            series=outside(args.series)
            require(expected and observed_pass(series)==expected,
                    "The latest pass changed during the wait. Review the new picture before filing a note.")
            note(series,unit,args.id,args.frame,args.text)
            print("Open issue",args.id,"for",args.unit,"on",f"pass-{expected:04d}")
        elif args.command=="verify":
            movie,_=verify(plan,unit,latest(outside(args.series)))
            print("Contributor review checked for",movie)
        else:
            folder,prior=next_round(args.series,None)
            cycle(plan,unit,args.baseline,folder,args.scratch,args.block,prior,args.packet)


def main():
    os.umask(0o077)
    for key in ("OPENBLAS_NUM_THREADS","OMP_NUM_THREADS","VECLIB_MAXIMUM_THREADS",
                "MKL_NUM_THREADS","RAYON_NUM_THREADS"):
        os.environ[key]="1"
    os.environ["OPENCV_FOR_THREADS_NUM"]="0"
    run(parse(sys.argv[1:]))


if __name__=="__main__":
    try:main()
    except (OSError,ValueError,RuntimeError,MemoryError) as exc:raise SystemExit(str(exc)) from exc
