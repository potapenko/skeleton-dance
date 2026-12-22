"""Compare stable material strips before and after the picture press."""
import argparse
import json
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

from survey import FFMPEG, START, require, sha256

# Global presentation time maps to different holds on the two visits.
# Include the block restart between 95 and 96, and the shift from 383 to 384.
SLOTS = [90,91,92,93,94,95,96,97,98,99,100,101,150,336,337,381,382,383,384,385,386,387,391]
SHUT = {90,91,92,93,150,336,391}
OPEN = {98,99,100,381,382,383,384,385,386}
STRIPS = {
    "crown": (118,6,353,15),
    "sky": (461,20,485,71),
    "mandible": (168,319,290,338),
    "left-orbit": (102,78,145,92),
    "cavity": (175,227,302,261)
}


def strips(slot):
    names = ["crown", "sky", "left-orbit"]
    if slot in SHUT:
        names.append("mandible")
    if slot in OPEN:
        names.append("cavity")
    return {k: STRIPS[k] for k in names}


def profiles(pixels, scale):
    data = pixels[:, :, :3].astype(np.float32)
    line = data.mean(0)
    step = max(1, round(4*scale/6))
    # Compare small groups on an equal-tone line to separate repeatable
    # low-amplitude quantisation texture from broad patches of colour.
    jump = np.abs(line[step:]-line[:-step]).max(axis=0)
    blur = cv.GaussianBlur(data, (5,5), 1.15)
    grain = np.abs(data-blur).mean(axis=(0,1))
    return {"mean":line.mean(0).round(3).tolist(), "slope":(line[-1]-line[0]).round(3).tolist(),
            "span":np.ptp(line,axis=0).round(3).tolist(), "step":jump.round(3).tolist(),
            "grain":grain.round(3).tolist()}


def read_stream(output, slot, scale, channels):
    width = 488*scale
    height = 360*scale
    regions = strips(slot)
    result = {}
    # Keep only the selected horizontal strips. Avoid two native-size
    # images in memory while checking the compression of one held pose.
    cursor = 0
    stride = channels*width
    def discard(count):
        while count:
            chunk = output.read(min(256*1024,count))
            require(chunk,"Short field check")
            count -= len(chunk)
    for name,(l,t,r,b) in sorted(regions.items(),key=lambda z:z[1][1]):
        discard((t*scale-cursor)*stride)
        raw = output.read((b-t)*scale*stride)
        cropped = np.frombuffer(raw,np.uint8).reshape(-1, width, channels)[:, l*scale:r*scale]
        # The sky falls vertically, while the light on the skull varies
        # across the face. Stay beyond the rim at maximum approach.
        if name == "sky":
            cropped = cropped.transpose(1, 0, 2)
        result[name] = profiles(cropped,scale)
        cursor = b*scale
    discard((height-cursor)*stride)
    return result


def fields(command, scale, channels, queries=None):
    result = {}
    with subprocess.Popen(command, stdin=subprocess.PIPE if queries else None, stdout=subprocess.PIPE) as app:
        if queries:
            app.stdin.write(queries)
            app.stdin.close()
        for n in SLOTS:
            result[n] = read_stream(app.stdout,n,scale,channels)
        require(not app.stdout.read(1) and app.wait(timeout=10) == 0, "Invalid field stream")
    return result


def decoded(path, scale):
    selection = "+".join(f"eq(n\\,{i})" for i in SLOTS)
    return fields(FFMPEG+["-i",path,"-map","0:v:0","-an","-vf",
        "select="+selection+",format=bgr24","-fps_mode","passthrough",
        "-threads:v","1","-f","rawvideo","-"],scale,3)


def test(player,inventory,previous,movie,out):
    require(not out.exists() and not out.resolve().is_relative_to(Path(__file__).resolve().parents[4]),
            "Use a fresh private report")
    data=json.loads(inventory.read_text())
    commands=[]
    for n in SLOTS:
        row=next(s for s in data["samples"] if s["first"]<=START+n<s["end"])
        commands.append(f'{row["drawing"]} {n+START-row["first"]}\n')
    evidence={"movie":sha256(movie),"curve-book":data["sha256"],
              "old":decoded(previous,2),
              "raw":fields([player,"2160","print"],6,4,"".join(commands).encode()),
              "print":decoded(movie,6)}
    faults=[]
    for variant in ("old","raw","print"):
        for role in STRIPS:
            views=[(n, m[role]) for n,m in evidence[variant].items() if role in m]
            worst=max((max(p["step"]),n) for n,p in views)
            print(variant,role,"peak step %.2f at %d"%worst)
            if worst[0]>4.5:
                faults.append([variant,role,"step",worst])
            if variant!="old" and role=="crown" and min(max(p["span"]) for _,p in views)<2:
                faults.append([variant,role,"lost modelling"])
            if variant!="old" and max(max(p["grain"]) for _,p in views)>2:
                faults.append([variant,role,"grain"])
            if role == "sky" and variant != "old":
                variation = float(np.ptp([p["mean"] for _, p in views], axis=0).max())
                print(variant, role, "temporal range %.3f" % variation)
                if variation > (0. if variant == "raw" else 2.):
                    faults.append([variant, role, "moving sky", variation])
    for n in SLOTS:
        for name, m in evidence["raw"][n].items():
            decoded_mean=evidence["print"][n][name]["mean"]
            if np.max(np.abs(np.array(m["mean"])-decoded_mean))>5:
                faults.append(["print",name,"mean",n])
    evidence["differences"]=faults
    with out.open("x") as f:
        json.dump(evidence,f,indent=1)
    require(any(v[0]=="old" for v in faults),"Missing earlier lighting defect")
    require(all(v[0]=="old" for v in faults),"Review the field differences")


if __name__ == "__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    for k in ("player","inventory","baseline","movie","out"):
        cli.add_argument("--"+k,type=Path,required=True)
    args=cli.parse_args()
    test(args.player,args.inventory,args.baseline,args.movie,args.out)
