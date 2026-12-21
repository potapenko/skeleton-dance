"""Protect prior controls, failures and independent editorial questions."""
from pathlib import Path

from media import sha
import re
from units import read,require,outside,within,write


def check_rules(old,current):
    # The first print captures the test set. New tests can extend it.
    # Recalibration needs a separate, documented run from the old baseline.
    for family,key in (("checks","name"),("cases","id"),("tracks","id")):
        now={item[key]:item for item in current[family]}
        for previous in old[family]:
            name=previous[key]
            require(name in now and previous==now[name],f"Changed or removed {family}: {name}")
    for family in ("repeat","regressions"):
        require(all(r in current.get(family,[]) for r in old.get(family,[])),
                f"Lost an earlier {family} requirement")


def previous_review(folder,unit,baseline,spec):
    folder=outside(folder)
    data=read(within(folder,"proof.json"))
    require(data["assignment"]==unit.contract() and data["baseline"]==sha(baseline),
            "Keep the assignment and baseline fixed across rounds")
    if "rules" in data:check_rules(data["rules"],spec)
    for name,digest in data["images"].items():
        require(sha(within(folder,name))==digest,"A previous comparison changed")
    require(sha(outside(Path(data["inputs"]["candidate"])))==data["candidate"],
            "The earlier revision changed")
    return data


def compare(before,after):
    earlier={m["check"]:m for m in before["measurements"]}
    current={m["check"]:m for m in after["measurements"]}
    missing=set(earlier)-set(current)
    require(not missing,"Removed controls: "+", ".join(sorted(missing)[:6]))
    require(set(before["images"])<=set(after["images"]),"Earlier visual coverage was lost")
    require(before["edition"]==after["edition"],"Source changed between rounds")
    require(before["candidate"]!=after["candidate"] or not before["failures"],
            "An unchanged failed movie needs a repair")
    fixed=[]
    regressions=[]
    revisit={}
    # Counts and hard conditions are never averaged. Changes smaller than
    # these flags still remain visible in the paired images and measurements.
    for tag,old in earlier.items():
        new=current[tag]
        if not old["pass"] and new["pass"]:fixed.append(tag)
        if old["pass"] and not new["pass"]:regressions.append(tag)
        a,b=old["candidate"],new["candidate"]
        for key,step in (("p95_edge_px",.75),("distance_px",.75),("offset_px",.75),
                         ("rotation_deg",3.),("worst_endpoint_px",1.),("max_channel_span",3.),
                         ("intersection_over_union",.015)):
            if isinstance(a.get(key),(float,int)) and isinstance(b.get(key),(float,int)):
                change=b[key]-a[key]
                if key=="intersection_over_union":change=-change
                if change>=step:
                    label=tag.rsplit(" @ ",1)[0]
                    revisit.setdefault(label,[]).append([tag,key,a[key],b[key]])
    return {"previous_controls":len(earlier),"repaired":fixed,"regressions":regressions,
            "inspect_again":revisit}


def next_round(series,previous):
    if series is None:return None,previous
    require(not series.is_symlink(),"Indirect series directory")
    series=outside(series)
    series.mkdir(exist_ok=True,mode=0o700)
    require(series.is_dir() and not series.is_symlink(),"Use a private series directory")
    completed=[]
    passes=[]
    for child in sorted(series.iterdir()):
        if child.name.startswith("pass-") and child.name[5:].isdigit():
            require(child.is_dir() and not child.is_symlink(),"Indirect review folder")
            passes.append(int(child.name[5:]))
            if (child/"review/proof.json").exists():completed.append((passes[-1],child/"review"))
    if completed:
        prior=max(completed)[1]
        require(previous is None or previous.resolve()==prior,"Cannot skip a round")
        previous=prior
    return series/f"pass-{1+max(passes,default=0):04}",previous


def latest(series):
    """A partial or failed newer pass cannot fall back to an older sign-off."""
    require(series.is_dir() and not series.is_symlink(),"Missing or indirect series")
    following,previous=next_round(series,None)
    require(previous and int(previous.parent.name[5:])+1==int(following.name[5:]),
            "No complete latest pass. Finish the interrupted pass first.")
    return previous


def note(series,unit,key,frame,text):
    """Append a private finding tied to the actual take the director saw."""
    review=latest(series)
    data=read(within(review,"proof.json"))
    require(data["assignment"]==unit.contract() and unit.start<=frame<unit.end,
            "Use the matching window and a global frame it owns")
    require(re.fullmatch(r"[a-z][a-z0-9-]{1,63}",key) and text.strip(),"Use a short issue ID and observation")
    destination=within(series.resolve(),"notes")
    destination.mkdir(exist_ok=True,mode=0o700)
    write(destination/(key+".json"),dict(id=key,assignment=unit.contract(),frame=frame,
          observation=text.strip(),opened=review.parent.name,candidate=data["candidate"]))


def findings(series,unit):
    """Keep every note accessible on later passes, including its original proof."""
    folder=within(outside(series),"notes")
    notes={}
    for path in sorted(folder.glob("*.json")):
        row=read(within(folder,path.name))
        require(path.stem==row["id"] and row["assignment"]==unit.contract()
                and re.fullmatch("pass-[0-9]{4,}",row["opened"])
                and unit.start<=row["frame"]<unit.end and row["observation"].strip(),
                "Unbound director note")
        origin=read(within(outside(series),row["opened"]+"/review/proof.json"))
        require(origin["candidate"]==row["candidate"] and origin["assignment"]==unit.contract()
                and sha(outside(Path(origin["inputs"]["candidate"])))==row["candidate"],
                "The noted take must stay available")
        notes[row["id"]]=row
    return notes


def check_findings(notes,result,review,observation):
    require(notes==result.get("notes",{}) and not review["unresolved"],
            "Open or changed director notes. Review the next pass.")
    closed=review.get("resolutions",{})
    require(set(notes)==set(closed),"Each note needs its own resolution")
    for key,row in notes.items():
        answer=closed[key]
        require(result["candidate"]!=row["candidate"] and set(answer)=={"repair","recheck"}
                and answer["repair"]!=answer["recheck"]
                and all(observation(v) for v in answer.values()),f"Reopen {key} on a changed take")
