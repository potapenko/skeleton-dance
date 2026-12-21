"""Split a plan at exposure boundaries and keep camera ownership explicit."""
from pathlib import Path
import re

from units import Unit, read, within, require
from story import notes


def select_windows(plan):
    if hasattr(plan,"window_rows"):return plan
    path=within(plan.path.parent,plan.data["windows"])
    index=read(path)
    require(index["format"]=="FrameRevival.Windows.1" and
            index["edition"]==plan.data["source_sha256"],"Wrong film packet list")
    plan.handles=index["handles"]
    require(type(plan.handles) is int and 2<=plan.handles<=96,"Invalid handle length")
    plan.blocks=plan.units
    plan.window_rows={}
    assignments={}
    cursor=0
    labels=set()
    for i,row in enumerate(index["windows"],1):
        name=row["id"]
        a,b=row["exposures"]
        require(name==f"w{i:02d}" and type(a) is int and type(b) is int and
                a==cursor and a<b<=plan.data["drawings"],"Exposure omission or overlap")
        require(re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*",row["name"]) and
                row["name"] not in labels,"Repeated or invalid folder name")
        labels.add(row["name"])
        left,right=plan.anchors[a],plan.anchors[b]
        parents=[p for p in plan.blocks.values() if p.start<=left<right<=p.end]
        require(len(parents)==1,f"{name} crosses its parent block")
        sections=tuple(range(plan.section(left),plan.section(right-1)+1))
        def boundary(k):
            if k in plan.shot_slots:return plan.boundary(plan.shot_slots.index(k))
            return "join"
        folder=plan.path.parent/"windows"/name
        require(folder.resolve()==folder,"Invalid assignment write path")
        for field in ("parts","subjects"):
            require(row[field] and len(set(row[field]))==len(row[field]),"Missing or duplicate inventory")
        require(all(re.fullmatch(r"[a-z][a-z0-9-]+",s)for s in row["subjects"]),"Invalid actor")
        require(len(row["action"].split())>=7,"Missing acting notes")
        require(all(k in plan.studies for k in row.get("uses",[])),"Unknown set dependency")
        study=row.get("study","")
        sample=None
        if study:
            require(study in plan.studies or (plan.pilot and study==plan.pilot.name),"Unknown study")
            sample=plan.get(study)
            require((sample.first,sample.stop,sample.start)==(a,b,left) and
                    (sample.end==right or (sample==plan.pilot and sample.end+1==right and
                     plan.drawing(right-1)==plan.drawing(sample.end-1))),"Study clock differs")
            if sample!=plan.pilot:folder=sample.folder
            require(set(plan.data["subjects"][study])==set(row["subjects"]),"Study cast differs")
        require(all(old.folder!=folder for old in assignments.values()),"Overlapping write scope")
        u=Unit(name,left,right,a,b,sections,boundary(left),boundary(right),
               folder,sample.checks if sample else folder/"review.json",tuple(row["parts"]),
               row["title"],study,sample.length if sample else 0)
        assignments[name]=u
        plan.window_rows[name]=dict(row,parent=parents[0].name)
        # Exact visibility spans are set against the actual source by the
        # assignee. All listed roles remain mandatory.
        if sample:
            plan.data["subjects"][name]={s:[a0,u.length if b0==sample.length else b0]
                for s,(a0,b0) in plan.data["subjects"][study].items()}
        else:plan.data["subjects"][name]={s:None for s in row["subjects"]}
        cursor=b
    require(cursor==plan.data["drawings"],"Incomplete source coverage")
    plan.units=assignments
    large=plan.handoffs
    plan.handoffs={}
    owners=list(assignments.values())
    for a,b in zip(owners,owners[1:]):
        require(a.end==b.start and a.exit==b.entry,"Broken assignment join")
        if b.entry=="join":
            fields=large.get(a.end,{}).get("match",[
                "actor identity and facing","gaze and expression","contact and movement",
                "camera, objects and light"])
            plan.handoffs[a.end]=dict(first=a.end,kind="join",match=fields,
                                     **{"from":a.name,"to":b.name})
    return plan


def neighbours(plan,u):
    a=max(0,u.first-plan.handles)
    b=min(plan.data["drawings"],u.stop+plan.handles)
    return a,b


def directory(plan,u):
    return u.name+"-"+plan.window_rows[u.name]["name"]


def outline(plan,u):
    a,b=neighbours(plan,u)
    row=plan.window_rows[u.name]
    L=[f"# {u.name} · {u.title}","",plan.data["title"],"",
       f"Assembly block {row['parent']}. Start only when assigned by the owner.",
       "Work in a single chat on the selected local branch. No worktrees or delegation.",
       "Keep the movie, audio, review pictures and builds private. No pushes from a shot assignment.",
       "","## Read before drawing","",
       "Read the project instructions and specification index. Follow windows@2 W1–W9,",
       "story@3 S1–S6, editorial@9 E1–E13, picture@3 D1–D6, the handoff and form guides.",
       "Check the provided source against its identity. The reference clip has context on",
       "both sides when available. Read timeline.csv to separate the work from the handles.",
       "A video title or an earlier colour print cannot replace the actual source.",
       "","## Scope","",
       f"- Own only {u.folder.relative_to(plan.path.parents[2]).as_posix()}/ and private output.",
       f"- Deliver global slots [{u.start}, {u.end}) at 60/1, exactly {u.length} pictures.",
       f"- The source exposures are [{u.first}, {u.stop}).",
       f"- The reference covers [{a}, {b}). The owned picture begins at reference drawing {u.first-a}.",
       f"- Entry is {u.entry}. Exit is {u.exit}. Read the pictures on both sides.",
       "- Keep the full camera. Do not animate the handles as additional footage.",
       "- Preserve the soundtrack, other assignments, the shared clock and the engine.",
       "","## Performance","",row["action"],""]
    if u.study:
        L.extend([f"Use the {u.study} study and all its controls. Keep the study clock intact.",
                  "Additional window slots use the global projector. Do not stretch the example.",""])
    if row.get("uses"):
        L+=["Read-only dependencies: "+", ".join(row["uses"])+". Recheck after a shared change.",""]
    for direction,idx in (("Incoming",u.first-1),("Outgoing",u.stop)):
        if 0<=idx<plan.data["drawings"]:
            n=plan.anchors[idx]
            L.append(f"{direction} drawing {idx} belongs to {plan.shots[plan.section(n)-1]['name']}.")
            L.append("")
    L.extend(notes(plan,u))
    L+=["## Required inventory","", "Mark each visible interval in the original. Use these exact track IDs.","",
        *["- "+v for v in row["subjects"]],"","Give each item a case with this exact part name.","",
        *["- "+v for v in row["parts"]],""]
    for n in (u.start,u.end):
        if n in plan.handoffs:
            h=plan.handoffs[n]
            L.extend([f"## Shared action at {n} · {h['from']} to {h['to']}","",
                      "Check adjacent drawings and agree on every item before assembly.","",
                      *["- "+v for v in plan.handoffs[n]["match"]],""])
    L+=["## Rebuild and inspect","",
        ("Reuse the protected review inventory and C++ entry. Do not edit the earlier pilot."
         if u.study else "Write review.json and program.hpp inside the assigned folder."),
        "Test each performer separately in monochrome. Count marked features on both sides.",
        "Inspect every relevant exposure and the intervening slots. Recheck any opening, glint,",
        "tooth, fingertip or feather that could vanish without disturbing the large silhouette.",
        "Describe one physical attachment and the object that hides or supports it.",
        "Keep the first pass as the fixed comparison. Record all failures. A higher overall score",
        "cannot cancel a missing local feature. Rebuild after each edit and repeat every check.",
        "Use a new evidence directory for every attempt. A previous failure must remain detectable.",
        "Do not copy another review or auto-sign a print. Return the actual print, overlays, named",
        "findings, genuine reviewer notes, unverified details and matching boundary observations.","",
        "Start in the pinned project root. Set PACKET to this folder, WORK to the private",
        "production directory and P to Python with NumPy and headless OpenCV. Use one CPU job.",
        "The coordinator supplies these paths. Keep the same WORK for all revisions.","",
        "    set -eu", "    umask 077",'    SOURCE="$PACKET/../source.webm"',
        f'    SERIES="$WORK/takes/{u.name}"',f'    FIRST="$WORK/baselines/{u.name}.mp4"',
        '    mkdir -p "$WORK/takes" "$WORK/baselines"',
        f'    timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet {u.name} --packet "$PACKET"',
        f'    timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story {u.name}',""]
    if not u.study:
        L+=["When no earlier take exists, build the first drawing, preserve it and diagnose",
            "it before revising. Skip this command when the coordinator supplied FIRST.","",
            f'    if [ ! -f "$FIRST" ]; then',
            f'      timeout 1800 "$P" -B engine/workflow.py --source "$SOURCE" render {u.name} --out "$WORK/baselines/{u.name}-first" --block 24',
            f'      ln "$WORK/baselines/{u.name}-first/picture.mp4" "$FIRST"',
            '    fi',""]
    L+=["After a repair, run the cycle. The latest pass keeps the preceding measurements.",
        "Only reuse a scratch folder for a retry of the same code and exact block size.","",
        f'    timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle {u.name} --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24',"",
        "Inspect the reported review folder. Record a director finding with its global frame",
        "using the note command in the technical guide. Edit only the new editor.json after",
        "viewing. Describe each resolution and move its ID out of unresolved after rechecking.",
        "Do not mark any issue resolved on the print where it was reported.","",
        f'    timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify {u.name} --series "$SERIES"',""]
    return "\n".join(L)
