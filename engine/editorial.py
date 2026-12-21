"""Private review packets for motion, topology and whole-picture checks."""
import hashlib
import json
from fractions import Fraction
from pathlib import Path
import re
import shutil
import subprocess as sp
from tempfile import TemporaryDirectory

from media import CPU, LOCAL, PROBE, compute, packets, sha, streams, uncached
from units import outside, read, require, write, within
from screening import validate_tracks,screen,check_coverage,spans
from story import control_frames,verify_links,beats
from history import previous_review,compare,findings,check_findings,latest
from reference import check_packet

FIELDS = ("source_reading","previous_issue","change","part_recheck","whole_frame","motion")
FORMAT = "FrameRevival.Editorial.1"


def stable_digest(data):
    return hashlib.sha256(json.dumps(data,ensure_ascii=False,sort_keys=True).encode()).hexdigest()


def observation(text):
    return bool(isinstance(text,str) and len(text.split())>=4 and
                not re.search(r"\b(todo|pending|tbd|unverified|unchecked)\b",text,re.I))


def check_movie(path, plan, unit, delivery):
    media=streams(path)
    require(media and media[0]["codec_type"]=="video", "Expected picture first")
    v=media[0]
    width,height=plan.data["output_grid"]
    require(v["width"]*height==width*v["height"], "Framing changed")
    length=unit.length if delivery else unit.comparison_frames or unit.length
    require(v.get("avg_frame_rate")=="60/1" and int(v["nb_frames"])==length,
            "The assignment and movie have different clocks")
    require(v.get("start_pts")==0,"Unexpected time offset")
    if not delivery:
        pts=json.loads(sp.check_output(PROBE+["-select_streams","v:0","-show_entries",
            "packet=pts","-of","json",path],timeout=60))["packets"]
        base=Fraction(v["time_base"])
        require(len(pts)==length and all(60*p*base==i for i,p in
                enumerate(sorted(t["pts"] for t in pts))),"Shifted baseline frames")
    if delivery:
        shape={"width":width,"height":height,"time_base":"1/60000","duration_ts":1000*unit.length,
               "codec_name":"h264","sample_aspect_ratio":"1:1","field_order":"progressive",
               "pix_fmt":"yuv420p","color_primaries":"bt709","color_trc":"bt709",
               "color_range":"tv","color_space":"bt709"}
        for key,value in shape.items():
            actual=v.get("color_transfer" if key=="color_trc" else key)
            require(actual==value,f"Unexpected {key}: {actual!r}")
        if unit!=plan.pilot:
            require(len(media)==1, "Units submit only their own picture")
        packets=json.loads(sp.check_output(PROBE+["-select_streams","v:0","-show_entries",
            "packet=pts,dts,duration,flags","-of","json",path],timeout=65))["packets"]
        require(len(packets)==unit.length and "K" in packets[0]["flags"], "Missing start keyframe")
        for j,p in enumerate(packets):
            require(p["pts"]==p["dts"]==j*1000 and p["duration"]==1000, f"Bad clock {j}")


def validate_spec(spec, plan, unit):
    require(spec["format"]=="FrameRevival.Review.1","Unknown review specification")
    names=set()
    sections=set()
    parts=set()
    w,h=plan.data["source_grid"]
    for item in spec["cases"]:
        name=item["id"]
        require(re.fullmatch(r"[a-z][a-z0-9-]{1,35}",name) and name not in names,
                "Each case needs a unique short name")
        names.add(name)
        frames=item["neighbours"]
        require(3<=len(frames)<=12 and sorted(set(frames))==frames and item["frame"] in frames and
                all(type(n) is int and 0<=n<unit.length for n in frames),f"Bad movement selection in {name}")
        # At the end of a clip use the available side. Otherwise bracket the event.
        require((item["frame"]==0 or frames[0]<item["frame"]) and
                (item["frame"]==unit.length-1 or frames[-1]>item["frame"]),f"Missing approach or release in {name}")
        l,t,r,b=item["box"]
        require(0<=l<r<=w and 0<=t<b<=h and min(r-l,b-t)>=6,f"Invalid crop in {name}")
        require(item["material"] in ("light","dark","linework") and len(item["levels"])==2 and
                all(0<x<255 for x in item["levels"]),"Invalid mattes")
        sections.add(plan.section(unit.start+item["frame"]))
        parts.add(item["part"])
    require(sections==set(unit.sections),"Not every shot has a marked case")
    require(set(range(1,len(plan.shots)+1)).issuperset(sections),"Unknown shot")
    require(set(unit.parts)<=parts,"Missing a specifically assigned visual check")
    validate_tracks(spec,plan,unit)
    verify_links(plan,unit,spec)
    require(spec["checks"],"The package needs measured controls")
    labels=set()
    for rule in spec["checks"]:
        frames=control_frames(rule)
        require(rule["name"] not in labels and frames and
                all(type(n) is int and 0<=n<unit.length for n in frames) and
                sorted(set(frames))==frames,
                "Missing or invalid control frame")
        if "reference_frames" in rule:
            refs=rule["reference_frames"]
            require(rule["kind"]=="relief" and 2<=len(refs)<=40 and sorted(set(refs))==refs
                    and all(type(n) is int and 0<=n<unit.length and
                            plan.anchors[plan.drawing(unit.start+n)]==unit.start+n for n in refs)
                    and len({plan.section(unit.start+n) for n in refs+frames})==1,
                    "Use distinct source anchors of one action for contour consensus")
        labels.add(rule["name"])
    require(set(spec.get("regressions",[]))<=labels,"Unknown regression control")
    for tracker in spec.get("repeat",[]):
        require(tracker["case"] in names and .5<=tracker["min_correlation"]<=1
                and 2<=tracker["min_matches"]<=unit.length and tracker["apply"]
                and set(tracker["apply"])<=labels,"Invalid recurrence control")
        l,t,r,b=tracker["box"]
        require(0<=l<r<=w and 0<=t<b<=h,"Invalid recurrence crop")


def expand_checks(spec,repeats):
    require(len(repeats)==len(spec.get("repeat",[])),"Unreviewed recurrent poses")
    selected={rule["name"]:set(control_frames(rule)) for rule in spec["checks"]}
    for item,match in zip(spec.get("repeat",[]),repeats):
        found=match["frames"]
        require(match["case"]==item["case"] and len(set(found))>=item["min_matches"],
                "Insufficient matching source poses")
        for key in item["apply"]:
            selected[key].update(found)
    for rule in spec["checks"]:
        for n in sorted(selected[rule["name"]]):
            yield rule,n


def require_regressions(spec,rows):
    failed={r["check"].rsplit(" @ ",1)[0] for r in rows if not r["old_pass"]}
    missing=set(spec.get("regressions",[]))-failed
    require(not missing,"Earlier defect no longer detected: "+", ".join(sorted(missing)))


def decode(movie,path,w,h,count,first=None):
    cut="" if first is None else f"select=between(n\\,{first}\\,{first+count-1}),format=gray,"
    with uncached(path.open("xb")) as f:
        compute(CPU+LOCAL+[movie,"-an","-map","0:v:0","-vf",
            f"{cut}scale={w}:{h}:flags=area,format=bgr24","-fps_mode","passthrough",
            "-frames:v",str(count),"-threads:v","1","-f","rawvideo","pipe:1"],
            600,stdout=f,small=True)
    require(path.stat().st_size==w*h*3*count, "Short decode")


def identity(plan,unit,baseline,candidate):
    require(baseline.resolve()!=candidate.resolve(),"Use a different baseline")
    values={"format":FORMAT,"assignment":unit.contract(),"program":plan.fingerprint(unit),
            "edition":plan.data["source_sha256"],"baseline":sha(baseline),"candidate":sha(candidate)}
    expected=read(unit.checks).get("baseline_sha256")
    require(not expected or expected==values["baseline"],"Wrong baseline")
    require(values["baseline"]!=values["candidate"],"The revision repeats its baseline file")
    if unit!=plan.pilot:
        receipt=read(candidate.with_name("render.json"))
        require(receipt["program"]==plan.fingerprint(unit,projection=True) and receipt["assignment"]==unit.contract()
                and receipt["candidate"]==values["candidate"] and receipt["rehearsal"] is False
                and 0<=receipt["max_luma_error"]<=2.7,"Stale or invalid source binding")
    return values


def pilot_projection(plan,unit,candidate,render):
    """Bind a sound-equipped print to the actual silent projection."""
    require(unit==plan.pilot,"Only the pilot can have a separate viewing file")
    render=outside(render)
    silent=within(render,"picture.mp4")
    receipt=read(within(render,"render.json"))
    require(receipt["assignment"]==unit.contract() and
            receipt["program"]==plan.fingerprint(unit,projection=True) and
            receipt["candidate"]==sha(silent) and receipt["rehearsal"] is False and
            0<=receipt["max_luma_error"]<=2.7,"Stale pilot projection")
    video=packets(silent,"v:0")
    require(len(video)==unit.length and all("data_hash" in row for row in video) and
            packets(candidate,"v:0")==video,"Pilot movie differs from the projection")
    return {"folder":str(render),"receipt":stable_digest(receipt)}


def proof(plan,unit,baseline,candidate,folder,render=None,prior=None,packet=None):
    """Build evidence from actual decodes, never from a newly drawn substitute."""
    spec=unit.review()
    validate_spec(spec,plan,unit)
    baseline,candidate=outside(baseline),outside(candidate)
    folder=outside(folder)
    require(not folder.exists() and folder.parent.is_dir(),"Choose a new evidence folder")
    check_movie(baseline,plan,unit,False)
    check_movie(candidate,plan,unit,True)
    pin=identity(plan,unit,baseline,candidate)
    registered={}
    if hasattr(plan,"window_rows"):
        require(packet and folder.name=="review" and folder.parent.name.startswith("pass-"),
                "Use cycle with the verified packet and one continuing series")
        pin["packet"]={"folder":str(outside(packet)),
                       "identity":stable_digest(check_packet(plan,unit,packet,decoded=False))}
        registered=findings(folder.parents[1],unit)
    projection=pilot_projection(plan,unit,candidate,render) if render else None
    w,h=plan.data["source_grid"]
    with TemporaryDirectory(prefix="framerevival-proof-") as temp:
        root=Path(temp)
        count=unit.stop-unit.first
        require(shutil.disk_usage(root).free>w*h*3*(2*unit.length+count)+2**30,
                "Insufficient space for review decodes")
        decode(plan.source,root/"source",w,h,count,unit.first)
        count_before=unit.comparison_frames or unit.length
        decode(baseline,root/"before",w,h,count_before)
        if count_before!=unit.length:
            require(unit.study=="pilot" and count_before+1==unit.length,"Unmatched baseline")
            # One extra diagnostic slot lies in the same photographed
            # exposure. Never pad the C++ projection or its measurements.
            with (root/"before").open("r+b") as old:
                old.seek(-w*h*3,2)
                held=old.read()
                old.write(held)
            pin["held_comparison_slot"]=unit.end-1
        decode(candidate,root/"after",w,h,unit.length)
        require(identity(plan,unit,baseline,candidate).items()<=pin.items(),"Content changed during decoding")
        folder.mkdir(mode=0o700)
        result=compare_grids(root,folder,spec,plan,unit)
    result.update(pin)
    result["notes"]=registered
    result["rules"]=spec
    result["history"]=None
    recheck={}
    if prior:
        before=previous_review(prior,unit,baseline,spec)
        require(all(registered.get(k)==v for k,v in before.get("notes",{}).items()),
                "A director note was removed or changed")
        changes=compare(before,result|{"images":{p.name:None for p in folder.glob("*.png")}})
        result["history"]={"folder":str(prior.resolve()),"proof":stable_digest(before),**changes}
        recheck={key:"" for key in changes["inspect_again"]}
    result["projection"]=projection
    result["inputs"]={"baseline":str(baseline),"candidate":str(candidate)}
    result["images"]={p.name:sha(p) for p in sorted(folder.glob("*.png"))}
    token=stable_digest(result)
    sheet={"proof":token,"reviewer":"","role":"contributor","unresolved":list(registered),
           "resolutions":{k:{"repair":"","recheck":""} for k in registered},
           "recheck":recheck,
           "boundaries":{key:"" for key in spans(spec,plan,unit)},
           "subjects":{item["id"]:"" for item in spec["tracks"]},
           "performance":{beat["id"]:"" for beat in beats(plan,unit)},
           "uncertainties":[],"decisions":{x["id"]:{key:"" for key in FIELDS}
                                        for x in spec["cases"]},
           "joins":{str(n):{k:"" for k in plan.handoffs[n]["match"]}
                    for n in (unit.start,unit.end) if n in plan.handoffs}}
    write(folder/"proof.json",result)
    write(folder/"editor.json",sheet)
    print("Review folder:",folder,flush=True)
    for key,row in registered.items():print("Review",key,"at",row["frame"],row["observation"])
    print(f'{len(spec["cases"])} visual cases · {len(result["measurements"])} measurements')
    check_coverage(result["subjects"],spec,plan,unit)
    require_regressions(spec,result["measurements"])
    if prior:
        print("Previously tested:",changes["previous_controls"],"· repairs:",len(changes["repaired"]),
              "· regressions:",len(changes["regressions"]),"· visual questions:",len(recheck))
    if result["failures"]:
        raise ValueError("Repair before acceptance: "+", ".join(result["failures"]))
    if unit==plan.pilot and not projection:
        print("Diagnostic only. Supply --print with the matching projection for handoff.")
    else:
        print("Numerical checks passed. Inspect parts, full pictures and movement before signing.")


def compare_grids(root,folder,spec,plan,unit):
    from measure import cv,np,measure,parts_sheet,sequence_sheet,whole_sheet,save,mono,roi
    w,h=plan.data["source_grid"]
    files=[uncached((root/name).open("rb")) for name in ("source","before","after")]
    size=w*h*3
    def picture(j,n):
        pos=plan.drawing(unit.start+n)-unit.first if j==0 else n
        files[j].seek(pos*size)
        return np.frombuffer(files[j].read(size),np.uint8).reshape(h,w,3)
    try:
        measurements=[]
        failures=[]
        repeats=[]
        for entry in spec.get("repeat",[]):
            # Find repetitions in the negative only. The same-size crops
            # permit exactly one correlation value, with no translation.
            example=next(x for x in spec["cases"] if x["id"]==entry["case"])
            def source_patch(n):
                return mono(roi(picture(0,n),entry["box"]))
            target=source_patch(example["frame"])
            require(target.std()>5,"Use a recognisable reference for pose recurrence")
            found=[]
            for anchor in plan.anchors[unit.first:unit.stop]:
                n=anchor-unit.start
                score=cv.matchTemplate(source_patch(n),target,cv.TM_CCOEFF_NORMED)[0,0]
                if score>=entry["min_correlation"]:found.append(n)
            repeats.append({"case":entry["case"],"frames":found})
        consensuses={}
        for rule,n in expand_checks(spec,repeats):
            ref=picture(0,n)
            if "reference_frames" in rule:
                key=tuple(rule["reference_frames"])
                if key not in consensuses:
                    # Multiple source drawings establish the same edge.
                    # They stay registered. Never average a candidate or a
                    # moving pose into its own comparison.
                    plates=[mono(picture(0,k)) for k in key]
                    consensuses[key]=np.median(np.stack(plates),axis=0).astype(np.uint8)
                ref=consensuses[key]
            pre,old_ok=measure(ref,picture(1,n),rule)
            now,ok=measure(ref,picture(2,n),rule)
            tag=f'{rule["name"]} @ {n}'
            measurements.append({"check":tag,"baseline":pre,"candidate":now,
                                 "old_pass":bool(old_ok),"pass":bool(ok)})
            if not ok:failures.append(tag)
        for item in spec["cases"]:
            n=item["frame"]
            images=[picture(i,n) for i in range(3)]
            case=item["id"]
            save(folder/f"{case}-parts.png",parts_sheet(images,item,plan.drawing(unit.start+n)))
            save(folder/f"{case}-whole.png",whole_sheet(images,n,unit))
            sequence=[(k,plan.drawing(unit.start+k),picture(0,k),picture(2,k))
                      for k in item["neighbours"]]
            save(folder/f"{case}-sequence.png",sequence_sheet(sequence,item["box"]))
        # Whole-film movement ranking is a viewing aid, never artistic approval.
        peaks=[]
        previous=None
        for n in range(unit.length):
            small=cv.resize(mono(picture(2,n)),(122,90),interpolation=cv.INTER_AREA)
            if previous is not None:
                peaks.append((round(cv.mean(cv.absdiff(previous,small))[0],4),n))
            previous=small
        return {"measurements":measurements,"failures":failures,"recurrences":repeats,
                "subjects":screen(spec,plan,unit,picture,folder),
                "largest_changes":sorted(peaks,reverse=True)[:12]}
    finally:
        for stream in files:stream.close()


def verify(plan,unit,folder):
    folder=outside(folder)
    require(folder.is_dir(),f"Missing package for {unit.name}")
    result,review=read(folder/"proof.json"),read(folder/"editor.json")
    require(review["proof"]==stable_digest(result),"Review does not match this evidence")
    spec=unit.review()
    validate_spec(spec,plan,unit)
    before,after=(outside(Path(result["inputs"][k])) for k in ("baseline","candidate"))
    require(result.get("rules")==spec,"Stale review contract")
    if hasattr(plan,"window_rows"):
        require(folder.name=="review" and latest(folder.parents[1])==folder,
                "Verify the current window pass")
        packet=result.get("packet")
        require(packet and packet["identity"]==stable_digest(
            check_packet(plan,unit,Path(packet["folder"]),decoded=False)),"Stale or missing packet")
        check_findings(findings(folder.parents[1],unit),result,review,observation)
    record=result["history"]
    if record:
        old=previous_review(Path(record["folder"]),unit,before,spec)
        changes=compare(old,result)
        require(stable_digest(old)==record["proof"] and not changes["regressions"]
                and all(changes[k]==record[k]for k in changes),"Unresolved regression or changed history")
        revisit=review["recheck"]
        require(set(revisit)==set(changes["inspect_again"]) and
                all(observation(v) for v in revisit.values()) and len(set(revisit.values()))==len(revisit),
                "Recheck each changed feature")
    for k,value in identity(plan,unit,before,after).items():
        require(result[k]==value,f"Stale {k} in {unit.name}")
    expected=[f'{rule["name"]} @ {n}' for rule,n in expand_checks(spec,result["recurrences"])]
    require([m["check"] for m in result["measurements"]]==expected
            and not result["failures"] and all(m["pass"] is True for m in result["measurements"]),
            "Failed or omitted controls")
    cases={c["id"] for c in spec["cases"]}
    check_coverage(result["subjects"],spec,plan,unit)
    require_regressions(spec,result["measurements"])
    images={f"{c}-{part}.png" for c in cases for part in ("parts","whole","sequence")}
    images.update(f"{key}-ends.png" for key in spans(spec,plan,unit))
    images.update(f"cast-{item['id']}.png" for item in spec["tracks"])
    require(set(result["images"])==images,"Missing review sheets")
    for name,signature in result["images"].items():
        require(sha(within(folder,name))==signature,f"Evidence changed: {name}")
    require(review["role"]=="contributor" and review["reviewer"].strip(),
            "Named contributor review required")
    if unit==plan.pilot:
        pin=result["projection"]
        require(pin and pin==pilot_projection(plan,unit,after,Path(pin["folder"])),
                "Missing or changed pilot projection")
    require(review["unresolved"]==[] and isinstance(review["uncertainties"],list),
            "Open findings or missing disposition")
    for name,keys in [("boundaries",spans(spec,plan,unit)),("subjects",result["subjects"]),
                      ("performance",[row["id"] for row in beats(plan,unit)])]:
        records=review[name]
        require(set(records)==set(keys) and len(set(records.values()))==len(keys) and
                all(observation(v) for v in records.values()),f"Incomplete {name} review")
    require(set(review["decisions"])==cases,"Incomplete case coverage")
    signed=set()
    for case,answer in review["decisions"].items():
        require(set(answer)==set(FIELDS),f"Missing step for {case}")
        for key in FIELDS:
            text=answer[key]
            require(observation(text),
                    f"Incomplete {case} / {key}")
        require(len(set(answer.values()))==len(FIELDS),f"Repeated sign-off for {case}")
        stamp=stable_digest(answer)
        require(stamp not in signed,f"Copied sign-off for {case}")
        signed.add(stamp)
    joins={str(n) for n in (unit.start,unit.end) if n in plan.handoffs}
    require(set(review["joins"])==joins,"Missing or unexpected boundary record")
    for slot,record in review["joins"].items():
        require(set(record)==set(plan.handoffs[int(slot)]["match"]) and
                all(observation(v) for v in record.values()),"Incomplete join")
    check_movie(after,plan,unit,True)
    return after,review["joins"]
