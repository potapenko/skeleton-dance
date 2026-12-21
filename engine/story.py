"""A performance score binds the story to the camera, code and editorial checks."""
import re

FIELDS=("seen","heard","reading","protect")


def need(ok,message):
    if not ok:raise ValueError(message)


def validate_score(plan,score):
    need(score["format"]=="FrameRevival.Story.1" and score["source"]==plan.data["source_sha256"],
         "Story belongs to another source")
    shots=score["sections"]
    need(len(shots)==len(plan.shots),"Missing story section")
    for index,(row,shot) in enumerate(zip(shots,plan.shots)):
        need(row["section"]==index+1 and row["title"]==shot["name"] and row["cast"] and
             row["slots"]==plan.shot_slots[index:index+2],"Story/shot clock mismatch")
    if plan.pilot:
        start=plan.pilot.start
        ids=set()
        for beat in score["pilot"]:
            left,right=beat["slots"]
            need(beat["id"] not in ids and re.fullmatch(r"[a-z][a-z-]+",beat["id"]) and
                 left==start and right>left and right<=plan.pilot.end and
                 plan.section(left)==plan.section(right-1),"Missing or mistimed beat")
            need(beat["checks"] and beat["cases"],"Beat needs measurable and visual evidence")
            ids.add(beat["id"])
            start=right
        need(start==plan.pilot.end,"Missing end of performance")
    for row in shots+score.get("pilot",[]):
        texts=[row[k] for k in FIELDS]
        need(all(isinstance(v,str) and len(v.split())>=4 for v in texts) and
             len(set(texts))==len(texts),"Separate observation, cue, interpretation and direction")


def beats(plan,unit):
    if unit==plan.pilot:
        return plan.score["pilot"]
    if getattr(unit,"study","")=="pilot":
        rows=[dict(x) for x in plan.score["pilot"]]
        rows[-1]["slots"]=[rows[-1]["slots"][0],unit.end]
        return rows
    rows=[]
    for i in unit.sections:
        item=dict(plan.score["sections"][i-1],id=f"section-{i:02}")
        if hasattr(unit,"start"):
            a,b=item["slots"]
            item["slots"]=[max(unit.start,a),min(unit.end,b)]
            if item["slots"]!=[a,b]:item["context"]=[a,b]
        rows.append(item)
    return rows


def control_frames(rule):
    if "interval" in rule:
        left,right=rule["interval"]
        need("frames" not in rule and type(left) is int and type(right) is int and
             0<=left<right and right-left<=100000,"Invalid control interval")
        return list(range(left,right))
    return rule["frames"]


def verify_links(plan,unit,spec):
    cases={c["id"]:unit.start+c["frame"] for c in spec["cases"]}
    checks={r["name"]:[unit.start+n for n in control_frames(r)] for r in spec["checks"]}
    linked=set()
    for beat in beats(plan,unit):
        left,right=beat["slots"]
        visible={k for k,n in cases.items() if left<=n<right}
        measured={k for k,ns in checks.items() if any(left<=n<right for n in ns)}
        need(visible and measured and set(beat.get("cases",[]))<=visible and
             set(beat.get("checks",[]))<=measured,f"Unproven action in {beat['id']}")
        linked.update(beat.get("cases",visible))
    need(linked==set(cases),"Unlinked visual case")


def notes(plan,unit):
    result=[]
    for item in beats(plan,unit):
        a,b=item["slots"]
        result.extend([f'### {item.get("title",item["id"])} · [{a}, {b})',""])
        if "context" in item:
            l,r=item["context"]
            result.extend([f"Only [{a}, {b}) belongs to this assignment. The notes below describe",
                           f"the full shot [{l}, {r}). Check what is actually visible here.",""])
        result.extend([f'**Picture**  {item["seen"]}',"",
                       f'**Heard**  {item["heard"]}',"",
                       f'**Possible reading**  {item["reading"]}',"",
                       f'**Protect**  {item["protect"]}',""])
        if "cases" in item:
            result+=["Check "+" · ".join(item["cases"]),"","Measure "+" · ".join(item["checks"]),""]
    return result
