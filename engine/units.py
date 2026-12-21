"""Film clock, ownership, shared cuts and future assignment packets."""
from bisect import bisect_right
from dataclasses import dataclass
from decimal import Decimal, ROUND_HALF_UP
import hashlib
import json
from pathlib import Path
import subprocess as sp

from media import ROOT, PROBE, sha
from story import validate_score,notes,beats

DEFAULT = ROOT/"films/skeleton-dance/units.json"
INPUT = ROOT/".local/source.webm"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def strict_dict(pairs):
    result = {}
    for k, v in pairs:
        require(k not in result, f"Duplicate field {k}")
        result[k] = v
    return result


def read(path):
    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=strict_dict,
                      parse_constant=lambda t: require(False, f"Invalid number {t}"))


def write(path, item):
    with path.open("x", encoding="utf-8") as f:
        json.dump(item, f, ensure_ascii=False, indent=2, allow_nan=False)
        f.write("\n")


def outside(path):
    result = path.resolve()
    require(not result.is_relative_to(ROOT), "Keep private files outside the checkout")
    return result


def within(parent, relative):
    name = (parent/relative).resolve()
    require(name != parent and name.is_relative_to(parent), f"Out of scope: {relative}")
    return name


def anchors(source, expected, fps, count):
    require(sha(source) == expected, "Reference edition has changed")
    cmd = PROBE+["-select_streams", "v:0", "-show_entries",
                 "frame=best_effort_timestamp_time", "-of", "csv=p=0", source]
    text = sp.check_output(cmd, timeout=90, text=True)
    pts = [Decimal(line.split(",")[0]) for line in text.splitlines() if line.strip()]
    slots = [int((t*fps).to_integral_value(rounding=ROUND_HALF_UP)) for t in pts]
    require(len(slots) == count and slots[0] == 0 and
            all(i < j for i,j in zip(slots,slots[1:])), "Invalid source clock")
    return slots


@dataclass(frozen=True)
class Unit:
    name: str
    start: int
    end: int
    first: int
    stop: int
    sections: tuple
    entry: str
    exit: str
    folder: Path
    checks: Path
    parts: tuple
    title: str
    study: str = ""
    comparison_frames: int = 0

    @property
    def length(self):
        return self.end-self.start

    def contract(self):
        return {"id":self.name, "slots":[self.start,self.end],
                "exposures":[self.first,self.stop],"sections":list(self.sections),
                "entry":self.entry, "exit":self.exit,
                "scope":self.folder.relative_to(ROOT).as_posix()}

    def review(self):
        """Inherit the protected controls without changing the study itself."""
        spec=read(self.checks)
        if self.study!="pilot" or self.comparison_frames==self.length:return spec
        end=self.comparison_frames
        require(self.length==end+1 and spec.get("baseline_sha256"),
                "Unexpected tail on the study comparison")
        for track in spec["tracks"]:
            if track["slots"][1]==end:track["slots"][1]=self.length
        for case in spec["cases"]:
            if case["frame"]==end-1:case["neighbours"].append(end)
        for rule in spec["checks"]:
            if rule.get("frames",[])[-1:]==[end-1]:rule["frames"].append(end)
            if rule.get("interval",[])[-1:]==[end]:rule["interval"][1]=self.length
        return spec


class Plan:
    def __init__(self, path=DEFAULT, source=INPUT):
        self.path = path.resolve()
        self.data = d = read(self.path)
        self.source = source.resolve()
        require(d["format"] == "FrameRevival.Units.1" and d["fps"] == 60, "Expected 60 Hz")
        self.ledger = within(ROOT, d["ledger"])
        book = read(self.ledger)
        require(book["source"] == d["source_sha256"] and book["fps"] == d["fps"],
                "Source or timebase disagreement")
        self.anchors = anchors(self.source, d["source_sha256"], d["fps"], d["drawings"])
        self.anchors.append(d["frames"])
        require(self.anchors[-2] < self.anchors[-1], "Truncated final drawing")
        self.shots = book["shots"]
        starts = [s["frame"] for s in self.shots]+[d["drawings"]]
        require(starts[0] == 0 and all(a < b for a,b in zip(starts,starts[1:])),
                "Check the order of the shot ledger")
        self.shot_slots = [self.anchors[j] for j in starts]
        self.units = {}
        cursor = 1
        for number, item in enumerate(d["units"], 1):
            name = item["id"]
            a,b = item["shots"]
            require(name == f"u{number:02d}" and a == cursor and a <= b < len(starts),
                    f"Overlapping, missing or reordered sections at {name}")
            first,stop = starts[a-1],starts[b]
            start,end = self.anchors[first],self.anchors[stop]
            require([start,end] == item["slots"], f"Clock mismatch in {name}")
            folder = self.path.parent/"units"/name
            require(folder.resolve() == folder, f"Indirect ownership for {name}")
            self.units[name] = Unit(name,start,end,first,stop,tuple(range(a,b+1)),
                                    self.boundary(a-1),self.boundary(b),folder,
                                    folder/"review.json",tuple(item["parts"]),item["lead"])
            cursor = b+1
        require(cursor == len(starts), "Missing final shot")
        self.handoffs = {h["first"]:h for h in d["handoffs"]}
        expected = {u.start for u in self.units.values() if u.entry == "join"}
        require(len(d["handoffs"]) == len(expected) and set(self.handoffs) == expected,
                "Every continuing action needs exactly one agreement")
        for h in self.handoffs.values():
            left,right = self.units[h["from"]],self.units[h["to"]]
            require(left.end == h["first"] == right.start and left.exit == right.entry == "join"
                    and h["kind"] == "join" and h["match"], "Mismatched handoff partners")
        self.pilot = None
        if d.get("pilot"):
            ex = d["pilot"]
            start,end = ex["slots"]
            first,stop = ex["exposures"]
            require(self.anchors[first] == start and self.anchors[stop-1]<end<=self.anchors[stop]
                    and 0<=start<end<=d["frames"], "Incorrect pilot boundary")
            ids = tuple(i+1 for i,(l,r) in enumerate(zip(self.shot_slots,self.shot_slots[1:]))
                        if start<r and l<end)
            self.pilot = Unit(ex["id"],start,end,first,stop,ids,"excerpt","excerpt",
                              within(ROOT,ex["program"]),within(ROOT,ex["checks"]),(),"Cat study")
        self.story_path=within(self.path.parent,d["story"])
        self.score=read(self.story_path)
        validate_score(self,self.score)
        self.studies={}
        for example in d.get("studies",[]):
            name=example["id"]
            require(name.isalpha() and name.islower() and name not in self.studies
                    and name not in self.units and (not self.pilot or name!=self.pilot.name),
                    "Duplicate or invalid study")
            start,end=example["slots"]
            first,stop=example["exposures"]
            require(0<=first<stop<=d["drawings"] and self.anchors[first]==start
                    and self.anchors[stop]==end,"Study must be bracketed by measured anchors")
            folder=within(self.path.parent,"units/"+name)
            sections=tuple(range(self.section(start),self.section(end-1)+1))
            self.studies[name]=Unit(name,start,end,first,stop,sections,"excerpt","excerpt",
                                    folder,folder/"review.json",tuple(example["parts"]),example["title"])

    def boundary(self, j):
        if j == 0:
            return "opening"
        if j == len(self.shots):
            return "end"
        return "join" if self.shots[j].get("join") else "cut"

    def get(self, name):
        if self.pilot and self.pilot.name == name:
            return self.pilot
        if name in self.studies:
            return self.studies[name]
        require(name in self.units, f"Unknown unit {name}")
        return self.units[name]

    def drawing(self, n):
        require(0 <= n < self.data["frames"], "Out-of-range frame")
        return bisect_right(self.anchors,n)-1

    def section(self, n):
        return bisect_right(self.shot_slots,n)

    def fingerprint(self, unit, *, projection=False):
        # Include shared controls. A different unit cannot stale this take.
        inputs = {self.ledger,ROOT/"core/drawing.hpp"}
        if not projection:
            inputs.add(unit.checks)
        require(unit.folder.is_dir(), "No submitted scene source")
        folders=[ROOT/"engine",unit.folder]
        if unit.folder not in {s.folder for s in self.studies.values()} and unit!=self.pilot:
            # A unit can use the common stage and the immutable example,
            # never a neighbouring unit's private implementation.
            folders.extend([self.path.parent,unit.folder.parent/"common"])
        if hasattr(self,"window_rows") and unit.name in self.window_rows:
            folders.extend(self.studies[name].folder for name in self.window_rows[unit.name].get("uses",[]))
        for folder in folders:
            for file in folder.rglob("*"):
                if folder==self.path.parent and file.relative_to(folder).parts[0] in ("units","standalone","windows"):
                    continue
                if file in (self.path,self.story_path,self.path.parent/"windows.json",ROOT/"engine/kit.py"):
                    continue
                if projection and (file.name=="review.json" or
                                    (folder==ROOT/"engine" and file.name in
                                     {"measure.py","editorial.py","screening.py","workflow.py","story.py"})):
                    continue
                if file.is_file() and file.suffix in (".hpp",".h",".cpp",".cc",".py",".json",".sksl"):
                    require(file.resolve().is_relative_to(folder), "Indirect artwork dependencies")
                    inputs.add(file)
        require(unit.folder/"program.hpp" in inputs,"Missing C++ drawing")
        h = hashlib.sha256()
        # Scope the ledger to this assignment. A neighbour's review
        # windows do not change this projection or its editorial state.
        contract={k:v for k,v in self.data.items() if k not in ("subjects","units","handoffs","studies")}
        contract["assigned"]=unit.contract()
        if hasattr(self,"window_rows") and unit.name in self.window_rows:
            contract["window"]=self.window_rows[unit.name]
        contract["parts"]=unit.parts
        contract["handoffs"]=[self.handoffs[n]for n in (unit.start,unit.end) if n in self.handoffs]
        if not projection:
            contract["subjects"]=self.data["subjects"][unit.name]
            contract["beats"]=beats(self,unit)
        h.update(json.dumps(contract,sort_keys=True).encode())
        for file in sorted(inputs):
            h.update(file.relative_to(ROOT).as_posix().encode()+b"\0"+sha(file).encode())
        return h.hexdigest()

    def brief(self, u):
        lines = [f"# {u.name} · {u.title}", "", self.data["title"], "",
                 "Prepared assignment. Start only when explicitly assigned by the owner.",
                 "Use the selected checkout and the existing branch. Read agents.md,",
                 "docs/specs/readme.md, the editorial contract, docs/editorial.md and",
                 "engine/readme.md before editing. Use one chat for this assignment.",
                 "Keep the source and renders private.", "",
                 f"Own only {u.folder.relative_to(ROOT)}/ and your private output folder.",
                 f"Deliver film frames [{u.start}, {u.end}) at 60/1 and source drawings "
                 f"[{u.first}, {u.stop}).", f"Enter on {u.entry}. Exit on {u.exit}.",
                 "Use the global exposure clock. Keep adjacent poses available for inspection.",
                 "Keep music, other units, engine, contract and registry unchanged.",
                 "Coordinate shared repairs with the assembly owner.", "",
                 "## Coverage", ""]
        for i in u.sections:
            a,b=self.shot_slots[i-1:i+1]
            lines.append(f"- {i:02} · {self.shots[i-1]['name']} · [{max(a,u.start)}, {min(b,u.end)})"
                         f" · {self.boundary(i-1)}")
        lines += ["","## Parts requiring individual checks",""]
        lines += ["- "+p for p in u.parts]
        for slot in (u.start,u.end):
            if slot in self.handoffs:
                entry=self.handoffs[slot]
                lines += ["",f"## Continuing action at {slot} · {entry['from']} to {entry['to']}",""]
                lines += ["- "+p for p in entry["match"]]
                lines += ["", "Use the identical reviewed boundary record in both packages.",
                          "Check at least two frames on each side of this handoff."]
        lines += ["","## Read before drawing","",*notes(self,u),
                  "## Required method","",
                  "Start with the lit cat study and its frame 128 overlay. Review the original",
                  "in motion. Record both sides of the eyes, nose, jaw, fingers, feet,",
                  "openings and other defining features. Use independent shading and pose",
                  "curves. Test foreground removal, contacts and occlusions. Compare the",
                  "source, first pass and actual revision without registration shifts.",
                  "Inspect the 50/50 overlay, colour difference, surrounding exposures,",
                  "whole picture and movement. Repeat with fresh evidence after repairs.",
                  "Write review.json in your unit. Cover every action and section.",
                  "Use a fresh review directory. Resolve open findings before handoff.",
                  "Only the assembly owner checks the combined film.", "",
                  f'    python3 -B engine/workflow.py inspect {u.name} --baseline "$FIRST" '
                  '--candidate "$TAKE" --out "$REVIEW"',
                  f'    python3 -B engine/workflow.py verify {u.name} --package "$REVIEW"', ""]
        return "\n".join(lines)
