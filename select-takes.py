"""Bind a private, verified set of window reviews without revising an artist's verdict."""
import argparse
from copy import deepcopy
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT/"engine"))
from assembly import select_range
from editorial import verify
from history import check_rules,findings,latest
from media import sha
from units import DEFAULT,Plan,outside,read,require,within,write
from windows import select_windows


def checked_directory(path):
    path=path.absolute()
    require(not path.is_symlink() and path.is_dir(),f"Missing or indirect series {path.name}")
    return outside(path)


def registration(old,active):
    """W4 may change the selector, never the error budgets or observation times."""
    require(all(old[k]==active[k] for k in ("assignment","edition","baseline")),
            "Recalibration must use the same source, baseline and interval")
    before,after=deepcopy(old["rules"]),deepcopy(active["rules"])
    for spec in (before,after):
        for item in spec["checks"]:
            for field in ("box","levels","largest"):
                item.pop(field,None)
    check_rules(before,after)
    probes={m["check"] for m in active["measurements"]}
    require(all(m["check"] in probes for m in old["measurements"]),
            "Recalibration left out measured frames")


def choose(units,packages,overrides):
    names={unit.name for unit in units}
    selected={}
    for label,path in overrides:
        require(label in names and label not in selected,"Unexpected or duplicate replacement series")
        folder=checked_directory(Path(path))
        require(folder.name==label and folder!=packages/label,"Select the corresponding W4 series")
        selected[label]=folder
    return {unit.name:selected[unit.name] if unit.name in selected else checked_directory(packages/unit.name)
            for unit in units}


def inputs(series,review):
    """Keep note origins and every required image with the reviewed selection."""
    files=list((series/"notes").glob("*.json"))
    files+=list(series.glob("pass-*/review/proof.json"))
    files += [review/"editor.json",review.parent/"print/render.json",review.parent/"print/picture.mp4"]
    files += [within(review,name) for name in read(review/"proof.json")["images"]]
    for path in files:
        require(path.is_file() and path.resolve()==path and path.is_relative_to(series),
                f"Invalid evidence file {path.name}")
    return {p.relative_to(series) for p in files}


def retain_notes(old,current):
    for key,note in old.items():
        require(current.get(key)==note,f"Changed or lost finding {key}")


def snapshot(plan,units,packages,folders):
    records={}
    for unit in units:
        key=unit.name
        series=folders[key]
        current=latest(series)
        movie,_=verify(plan,unit,current)
        source=checked_directory(packages/key)
        source_review=latest(source)
        if series!=source:
            registration(read(source_review/"proof.json"),read(current/"proof.json"))
            retain_notes(findings(source,unit),findings(series,unit))
        require(movie.samefile(current.parent/"print/picture.mp4"),f"Different print for {key}")
        records[key]={"series":str(series),"pass":current.parent.name,
                      "source_pass":source_review.parent.name,"source":sha(source_review/"proof.json"),
                      "proof":sha(current/"proof.json"),"review":sha(current/"editor.json")}
    return records


def match(root,records):
    for key,record in records.items():
        source=Path(record["series"])
        active=latest(source)
        linked=within(root,key)
        selected=latest(linked)
        require(active.parent.name==selected.parent.name==record["pass"],f"Stale selection for {key}")
        for name,tag in (("proof.json","proof"),("editor.json","review")):
            require(sha(active/name)==record[tag],f"Changed review for {key}")
        files=inputs(source,active)
        require(files==inputs(linked,selected),f"Different evidence for {key}")
        for relative in files:
            require((source/relative).samefile(linked/relative),f"Unbound file in {key}")


def bind(destination,records):
    require(not destination.exists() and destination.parent.is_dir(),"Use a new private selection")
    with TemporaryDirectory(prefix=".review-",dir=destination.parent) as temp:
        root=Path(temp)/"selection"
        root.mkdir(mode=0o700)
        for key,record in records.items():
            series=Path(record["series"])
            current=latest(series)
            for rel in sorted(inputs(series,current)):
                here=root/key/rel
                here.parent.mkdir(mode=0o700,parents=True,exist_ok=True)
                os.link(series/rel,here)
        match(root,records)
        write(root/"selection.json",records)
        require(not destination.exists(),"Selection already exists")
        root.rename(destination)


def main():
    from serial import reserve,wait_seconds
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--wait",type=wait_seconds,default=145)
    cli.add_argument("--source",type=Path,required=True)
    cli.add_argument("--takes",type=Path,required=True)
    cli.add_argument("--registered",nargs=2,action="append",default=[],metavar=("WINDOW","SERIES"))
    cli.add_argument("--range",nargs=2,metavar=("FIRST","LAST"))
    command=cli.add_mutually_exclusive_group(required=True)
    command.add_argument("--out",type=Path)
    command.add_argument("--check",type=Path)
    args=cli.parse_args()
    os.umask(0o077)
    packages=checked_directory(args.takes)
    requested=args.out or args.check
    require(not requested.is_symlink(),"Select a direct path")
    target=outside(requested)
    with reserve(args.wait):
        plan=select_windows(Plan(DEFAULT,args.source))
        units=select_range(plan,args.range)
        folders=choose(units,packages,args.registered)
        require(not any(target.is_relative_to(p) or p.is_relative_to(target)
                        for p in [packages,*folders.values()]),"Keep the selection apart from take histories")
        records=snapshot(plan,units,packages,folders)
        if args.out:
            bind(target,records)
        else:
            require(read(within(target,"selection.json"))==records,"Series or review changed since selection")
            match(target,records)
    print(len(records),"window reviews linked to their original prints. Check the actual joins separately.")


if __name__=="__main__":
    try:main()
    except (OSError,ValueError,RuntimeError,MemoryError) as error:
        raise SystemExit(str(error)) from error
