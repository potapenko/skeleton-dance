"""Build one released C++ player with the independent colour pass before Press."""
import argparse
from contextlib import contextmanager
import math
import os
from pathlib import Path
import re
import sys
from tempfile import TemporaryDirectory

HERE=Path(__file__).resolve().parent
HOME=HERE.parent if (HERE.parent/'engine').is_dir() else HERE.parents[3]
sys.path.insert(0,str(HOME/"engine"))
from assembly import NATIVE,Piece,check_samples,compile_player,draw,encode_part,join,sample
from media import ROOT,sha
from units import Plan,DEFAULT,require,read,write,outside
from windows import select_windows

DEFAULT_RECIPE=HERE/"recipe.json"
ROLES=("paper","moon","chapel","howl","cats","solo","returning","yard","marker",
       "path","procession","strikes","portrait","fiddle","split","dawn","home")
PIGMENTS={"ink-to-sky":"night","stone":"stone","meadow":"meadow","moon":"moon","sunrise":"sunrise"}

def numeric(x,lo,hi):
    require(type(x) in (float,int) and math.isfinite(x) and lo<=x<=hi,"Invalid colour parameter")
    return f"{float(x):.8f}f"

def settings(recipe):
    r=read(recipe)
    require(set(r)=={"format","ramp-input","sections","pools",*PIGMENTS} and r["format"]==1,
            "Unknown colour recipe")
    levels=r["ramp-input"]
    require(isinstance(levels,list) and len(levels)>=2 and all(type(k)is int for k in levels)
            and levels==sorted(set(levels)) and levels[0]==0 and levels[-1]==255,
            "Expected an increasing eight-bit ramp")
    def array(kind,key,values):
        return "inline constexpr std::array<"+kind+","+str(len(values))+"> "+key+"={{"+",".join(values)+"}};\n"
    text=array("int","levels",list(map(str,levels)))
    for name,label in PIGMENTS.items():
        stops=r[name]
        require(len(stops)==len(levels) and all(re.fullmatch("[0-9a-f]{6}",s) for s in stops),
                "Use one RGB value per stop")
        text+=array("unsigned",label,["0x"+s for s in stops])
    fields=[]
    for x,y,w,h,value in r["pools"]:
        fields.append("{"+",".join([numeric(x,0,1973),numeric(y,0,360),numeric(w,1,700),
                                    numeric(h,1,360),numeric(value,0,90)])+"}")
    require(fields,"Empty reflected light")
    text+=array("Pool","pools",fields)
    shots=[]
    for first,role,horizon,*gains in r["sections"]:
        require(type(first)is int and role in ROLES and len(gains)==4,"Invalid scene recipe")
        shots.append("{"+str(first)+",Set::"+role+","+numeric(horizon,0,360)+","+
                     ",".join(numeric(v,0,1.6)for v in gains)+"}")
    require([p[0] for p in r["sections"]]==[0,449,1158,1438,1590,2554,3013,3069,3197,3261,3333,
              3397,3525,3653,5389,5893,6277,6517,6697,7117,7237,7807],
            "Keep the approved colour boundaries")
    require(all(r["sections"][i][1]==name for i,name in ((0,"paper"),(-1,"paper"),(-3,"dawn"))),
            "Protect opening, flashes, rooster and last title")
    return text+array("Section","sections",shots)

def include(path):
    name=path.resolve().as_posix()
    require('"' not in name and '\n' not in name,"Invalid source path")
    return '#include "'+name+'"\n'

def compile_grade(plan,unit,folder,size,recipe):
    # assembly.compile_player places the private clock directory first on
    # the include path. The original player and its files remain unmodified.
    require(not (ROOT/"engine/program.hpp").exists(),"Unexpected global programme")
    shots=unit.folder.parent.parent/"units"
    source=""
    perch=unit.name in ("w02","w03","w04")
    if perch:
        # Run each scene with its actor, eyes and crossings on a clear sheet.
        # The original sky and supporting bough are exposed below it.
        source+=include(shots/"owl/perch.hpp")+'''
namespace owl {
struct ClearPerch : Perch {
    using Perch::Perch;
    void sky(){
        Layer keep(c);
        cairo_set_operator(c,CAIRO_OPERATOR_CLEAR);
        cairo_paint(c);
    }
    void bough(){}
};
}
#define Perch ClearPerch
'''
    if "lawn" in plan.window_rows[unit.name].get("uses",[]):
        # Extend the existing stage before the actor is drawn. The native
        # drawing and its private curves remain the same in both editions.
        solo=unit.name in ("w11","w12")
        group="panorama" if solo else "procession"
        path=shots/("lawn" if solo else "procession")/"program.hpp"
        source+="#define PLAYPHRASEME_EMBED\n#define Stage Underpainting\n"+include(path)
        source+="#undef Stage\n#undef PLAYPHRASEME_EMBED\n"+include(HERE/"marks.hpp")
        source+="namespace "+group+" {\n"
        source+="class Stage : public Underpainting {\npublic:\n"
        source+="    void paint(cairo_t* c,const playphraseme::Cue& t) const {\n"
        source+="        Underpainting::paint(c,t);\n        auto p=camera(t);\n"
        if solo:source+="        p.x=1350.-p.x;\n"
        source+="        playphraseme::colour::baseMarks(c,p);\n    }\n};\n}\n"
    source+="#define assignment playphraseme_original\n"+include(unit.folder/"program.hpp")+"#undef assignment\n"
    if perch:source+="#undef Perch\n"
    lens,position="","playphraseme::Point{0,0}"
    if unit.name in ("w11","w12"):
        source+=include(shots/"lawn/plate.hpp")
        lens,position="panorama::Set world;","world.camera(cue)"
    elif unit.name in ("w16","w17","w18","w19","w20","w21","w24","w25","w26","w29","w30"):
        source+=include(shots/"procession/camera.hpp")
        lens="procession::Camera world;"
        position="cue.drawing<7807 ? world.at(cue) : playphraseme::Point{0,0}"
    source+='#include "grade.hpp"\nnamespace assignment {\nclass Player {\n'
    source+='    playphraseme_original::Player stage;\n    playphraseme::colour::Grade colour;\n    '+lens+'\n'
    if perch:
        plates="    playphraseme::Sheet sky;\n"
        ctor=",sky(h*61/45,h) { cairo_scale(sky.ctx,h/360.,h/360.); }"
    elif unit.name=="w05":
        plates="    playphraseme::colour::Coverage church;\n"
        ctor=''',
        church(stage.still) {
        midnight::Stage(church.context(),true,{}).paint(true,"church");
    }'''
    else:plates,ctor=""," {}"
    source+=plates+'public:\n    explicit Player(int h):stage(h),colour(h)'+ctor+'\n'
    source+='    playphraseme::Sheet& draw(const playphraseme::Cue& cue) {\n'
    if perch:
        frame={"w02":"(cue.drawing>=480&&cue.drawing<=483)?cue.drawing:owl::pullTime(cue.pose())",
               "w03":"cue.pose()","w04":"865."}[unit.name]
        source+='        owl::Camera view('+frame+');\n'
        source+='''
        owl::Direction light;
        owl::Perch perch(sky.ctx,view,light);
        perch.sky();
        perch.bough();
        // On the retreat the original clock exposes a held pair before
        // each advance. The light shares its measured disc, even then.
        auto& result=colour.layers(sky,stage.draw(cue),cue,nullptr,
                                   {view.x,view.y,view.r,view.f});
'''
    elif unit.name=="w05":
        source+='''
        auto& front=stage.frame;
        {
            playphraseme::Layer clear(front.ctx);
            cairo_set_operator(front.ctx,CAIRO_OPERATOR_CLEAR);
            cairo_paint(front.ctx);
        }
        stage.live(front.ctx,cue.drawing==1437?279.:cue.pose()-1158.,{});
        auto& result=colour.layers(stage.still,front,cue,&church);
'''
    else:source+='        auto& original=stage.draw(cue);\n'
    if unit.name in ("w09","w10"):
        # Only the actor can tell us which part of the disc is covered.
        source+='''        using playphraseme::colour::Coverage;
        std::unique_ptr<Coverage> mask;
        double f=cue.pose();
        if(f>2272. && (f<2332. || f>2434.)){
            mask=std::make_unique<Coverage>(original);
            auto* c=mask->context();
            cats::Style style;
            style.flat=true;
'''
        if unit.name=="w09":
            source+='''            if(f<2277.)w09::Recoil(c).face(style,f,true);
            else cats::Cat(c,style,f,true).perform();
'''
        else:
            source+='''            if(f<=2302.)cats::Cat(c,style,f,true).perform();
            else if(f<2332.)flight::Escape(c,style,f,true).run();
            else if(f<2530.){
                flight::Performance(c,style,f).play();
                if(f>2509.)flight::Rush(c,style,f,flight::RushPose::sample(f)).play();
            }else flight::Passage(c,style,f).through();
'''
        source+='        }\n        auto& result=colour.expose(original,cue,'+position+',mask.get());\n'
    elif not perch and unit.name!='w05':
        source+='        auto& result=colour.expose(original,cue,'+position+');\n'
    if unit.name=="w14":
        # A warm skull crosses the equally warm moon in both directions.
        # Replay just that drawing on transparency to protect its ivory.
        source+='''        if((cue.drawing>=3335&&cue.drawing<=3342)||
           (cue.drawing>=3361&&cue.drawing<=3366)){
            playphraseme::Sheet skull(original.width,original.height);
            playphraseme_original::Survey paths;
            playphraseme_original::Layers layers;
            layers.feathers=layers.owl=false;
            layers.flat=true;
            cairo_scale(skull.ctx,original.height/360.,original.height/360.);
            playphraseme_original::Cast cast(skull.ctx,paths,layers);
            cast.onBranch(cue);
            kvakva::Layer keep(result.ctx);
            cairo_set_source_surface(result.ctx,original.surface,0.,0.);
            cairo_mask_surface(result.ctx,skull.surface,0.,0.);
            result.check();
        }
'''
    source+='        return result;\n    }\n};\n}\n'
    for name,body in (("clock.hpp",include(ROOT/"engine/clock.hpp")),
                      ("scene.hpp",include(ROOT/"engine/scene.hpp")),
                      ("palette.hpp",settings(recipe)),("grade.hpp",(HERE/"grade.hpp").read_text()),
                      ("program.hpp",source)):
        with (folder/name).open("x") as out:out.write(body)
    return compile_player(plan,unit,folder,size)

@contextmanager
def witness(output):
    k="PLAYPHRASEME_UNGRADED"
    require(k not in os.environ,"A previous witness is still open")
    os.environ[k]=str(output)
    try:yield
    finally:del os.environ[k]

# Public names of the private, measured inputs. The archive contains
# no books. A fresh calibration directory also isolates the measured
# header and avoids a stale inherited override on a cold build.
BOOKS={
    "w06":("CPLUS_INCLUDE_PATH","w06-study/include/w06-curves.hpp"),
    "w07":(None,"w07-study/dare.curves"),
    "w08":("W08_CURVES","w08-study/answer.curves"),
    "w11":("PLAYPHRASEME_W11_CURVES","w11-study/solo.curves"),
    "w12":("PLAYPHRASEME_W12","w12-study/stride.bin"),
    "w13":("PLAYPHRASEME_W13","w13-study/call-and-hide.curves"),
    "w14":("PLAYPHRASEME_W14","w14-study/throw-and-return.curves"),
    "w15":("PLAYPHRASEME_W15_CURVES","w15-study/garden.curves"),
    "w16":("PLAYPHRASEME_W16","w16-study/survey-07/quartet.curves"),
    "w17":("PLAYPHRASEME_W17","w17-study/score/quartet.bin"),
    "w18":("PLAYPHRASEME_W18","w18-study/quartet.curves"),
    "w20":("PLAYPHRASEME_BALANCE","w20-study/balance.bin"),
    "w21":("PLAYPHRASEME_W21","w21-study/current/poses.bin"),
    "w22":(None,"w22-study/first-strikes.curves"),
    "w23":(None,"w23-study/poses.bin"),
    "w24":("PLAYPHRASEME_LAUGH","w24-study/bones.bin"),
    "w25":("PLAYPHRASEME_BOW","w25-study/bow.bin"),
    "w26":("PLAYPHRASEME_SPLIT","w26-study/split.bin"),
    "w27":("FR_W27_CURVES","w27-study/w27-registered.curves"),
    "w28":("PLAYPHRASEME_W28_CURVES","w28-study/w28.curves"),
    "w29":("PLAYPHRASEME_RUN_HOME","w29-study/score/run.curves"),
    "w30":("PLAYPHRASEME_W30","w30-study/finale.curves"),
    "lawn":("PLAYPHRASEME_LAWN","lawn-study/survey.bin"),
    "procession":("PLAYPHRASEME_PROCESSION","procession-study/camera.bin"),
}

def materials(plan,unit,root):
    from units import within
    checked={}
    fields={"WORK":str(root)}
    ids={unit.name,*plan.window_rows[unit.name].get("uses",[])}
    if "procession" in ids:ids.add("lawn")
    for k in sorted(ids):
        if k=="w19":
            # This player selects its versioned book by name.
            matches=re.findall(r'"/(w19-study/[a-z0-9-]+\.bin)"',(unit.folder/"score.hpp").read_text())
            require(len(matches)==1,"Check the bows dependency")
            key,path=None,matches[0]
        elif k in BOOKS:key,path=BOOKS[k]
        else:continue
        file=within(root,path)
        require(file.is_file(),"Missing calibration "+path)
        checked[path]=sha(file)
        if key:fields[key]=str(file.parent if key=="CPLUS_INCLUDE_PATH" else file)
    return checked,fields

@contextmanager
def environment(fields):
    previous={k:os.environ.get(k) for k in fields}
    os.environ.update(fields)
    try:yield
    finally:
        for k,value in previous.items():
            if value is None:os.environ.pop(k,None)
            else:os.environ[k]=value

def binding(plan,unit,calibration,recipe,base):
    from editorial import stable_digest
    files,fields=materials(plan,unit,calibration)
    identity={"player":plan.fingerprint(unit,projection=True),"base":sha(base),
              "shader":sha(HERE/"grade.hpp"),"controls":files,
              "recipe":stable_digest(settings(recipe)),"printer":sha(Path(__file__))}
    if "lawn" in plan.window_rows[unit.name].get("uses",[]):
        identity["marks"]=sha(HERE/"marks.hpp")
    return stable_digest(identity),fields

def block_files(folder,lo,hi,program):
    from units import within
    p=within(folder,f"{lo}-{hi}")
    files=[within(p,n) for n in ("part.mp4","original.y","colour.y")]
    receipt=read(within(p,"part.json"))
    require(receipt==dict(program=program,slots=[lo,hi],files=[sha(f) for f in files]),
            f"Stale colour block at {lo}")
    return files

def print_block(app,folder,lo,hi,program):
    # Keep just the encoded picture and two tiny luma witnesses after
    # each block. A killed renderer can never leave a completed receipt.
    with TemporaryDirectory(dir=folder) as d:
        work=Path(d)
        sealed=work/"sealed"
        sealed.mkdir(mode=0o700)
        original=sealed/"original.y"
        with witness(original):
            raw,y=draw(app,work,lo,hi,NATIVE)
        film=sealed/"part.mp4"
        encode_part(raw,film,NATIVE)
        test=work/"decode.y"
        sample(film,test,hi-lo)
        check_samples(y,test,hi-lo)
        y.rename(sealed/"colour.y")
        require(original.stat().st_size==122*90*(hi-lo),"Short drawing witness")
        write(sealed/"part.json",dict(program=program,slots=[lo,hi],
              files=[sha(f) for f in (film,original,sealed/"colour.y")]))
        sealed.rename(folder/f"{lo}-{hi}")

def intervals(unit,block):
    require(type(block)is int and 1<=block<=60,"Use 1 to 60 frames per colour block")
    return [(t,min(t+block,unit.end)) for t in range(unit.start,unit.end,block)]

def render(plan,unit,series,calibration,recipe,out,scratch,block):
    from editorial import check_movie,verify
    from history import latest
    from shutil import copyfileobj
    require(not out.exists() and out.parent.is_dir(),"Choose a new colour print directory")
    base,_=verify(plan,unit,latest(series))
    key,fields=binding(plan,unit,calibration,recipe,base)
    place=scratch/(unit.name+"-"+key[:20]+f"-{block}")
    place.mkdir(parents=True,exist_ok=True,mode=0o700)
    spans=intervals(unit,block)
    with TemporaryDirectory(dir=out.parent) as d, environment(fields):
        work=Path(d)
        app=compile_grade(plan,unit,work,NATIVE,recipe)
        parts=[]
        reference=work/"base.y"
        sample(base,reference,unit.length)
        with (work/"ungraded.y").open("xb")as previous,(work/"graded.y").open("xb")as current:
            for k,(start,end) in enumerate(spans,1):
                if not (place/f"{start}-{end}").exists():
                    print_block(app,place,start,end,key)
                film,a,b=block_files(place,start,end,key)
                with a.open("rb")as f:copyfileobj(f,previous)
                with b.open("rb")as f:copyfileobj(f,current)
                parts.append(Piece(start,end,film))
                print(unit.name,k,len(spans),"through",end-1,flush=True)
        # A correct new colour print cannot excuse a wrong source player.
        before=check_samples(reference,work/"ungraded.y",unit.length)
        ready=work/"finished"
        ready.mkdir(mode=0o700)
        movie=ready/"picture.mp4"
        decoded=join(parts,unit.start,unit.end,movie,work)
        error=check_samples(work/"graded.y",decoded,unit.length)
        check_movie(movie,plan,unit,True)
        require(binding(plan,unit,calibration,recipe,base)[0]==key,"Colour input changed")
        write(ready/"render.json",dict(program=key,assignment=unit.contract(),rehearsal=False,
                                     candidate=sha(movie),before=sha(base),intervals=spans,
                                     max_luma_error=error,max_drawing_error=before))
        ready.rename(out)
        print(unit.name,"checked",unit.length,"frames",before,error,out,flush=True)

def take(plan,unit,folder,base,calibration,recipe):
    from editorial import check_movie
    from units import within
    info=read(within(folder,"render.json"))
    picture=within(folder,"picture.mp4")
    require(info["assignment"]==unit.contract() and info["before"]==sha(base)
            and info["program"]==binding(plan,unit,calibration,recipe,base)[0]
            and info["candidate"]==sha(picture),"Stale colour pass for "+unit.name)
    require(not info["rehearsal"] and 0<=info["max_luma_error"]<=2.7 and
            0<=info["max_drawing_error"]<=2.7,"Check both sets of decoded witnesses")
    check_movie(picture,plan,unit,True)
    return Piece(unit.start,unit.end,picture)

def screening(plan,packages,calibration,recipe,prints,destination,scope,check):
    from assembly import reviewed_parts,transitions
    from workflow import check_joins
    from media import packets
    from units import within

    def gather():
        originals,inputs=reviewed_parts(plan,packages,scope)
        by_frame={u.start:u for u in plan.units.values()}
        chosen=[]
        records={}
        for p in originals:
            unit=by_frame[p.first]
            folder=within(prints,unit.name)
            chosen.append(take(plan,unit,folder,p.path,calibration,recipe))
            records[unit.name]=sha(folder/"render.json")
        return chosen,inputs,records

    parts,inputs,records=gather()
    start,stop=parts[0].first,parts[-1].end
    name="screen.json" if scope else "joins.json"
    if check:
        ledger=read(within(destination,name))
        require(ledger["colour"]==records and ledger["inputs"]==inputs and
                Path(ledger["packages"])==packages,"Changed colour or contributor evidence")
        check_joins(plan,destination,scope)
        film=packets(within(destination,"review.mp4"),"v:0")
        require(len(film)==stop-start and
                all(p["pts"]==p["dts"]==i*1000 and p["duration"]==1000 for i,p in enumerate(film)),
                "Incorrect picture clock")
        for p in parts:
            source=packets(p.path,"v:0")
            segment=film[p.first-start:p.end-start]
            require(len(source)==len(segment) and all(a["data_hash"]==b["data_hash"]
                    for a,b in zip(segment,source)),"Changed graded picture packets")
        print("Verified all signed inputs, calibrated colour and assembled pictures.")
        return

    require(not destination.exists(),"Keep previous screenings")
    with TemporaryDirectory(dir=destination.parent)as tmp:
        root=Path(tmp)
        ready=root/"finished"
        ready.mkdir(mode=0o700)
        movie=ready/"review.mp4"
        join(parts,start,stop,movie,root)
        require(gather()==(parts,inputs,records),"Changed input during assembly")
        changes=[dict(frame=n,kind=kind,preceding="",following="",playback="")
                 for n,kind in transitions(plan,scope)]
        write(ready/name,dict(movie=sha(movie),state="review required",bounds=scope,
              slots=[start,stop],inputs=inputs,packages=str(packages),colour=records,
              transitions=changes,full_playback="",unresolved=[]))
        ready.rename(destination)
        print(destination,start,stop,sha(destination/"review.mp4"))

def still(plan,frame,calibration,recipe,output):
    """Make a native study without a previous movie or an editorial verdict."""
    from media import CPU,LOCAL,compute
    require(output.suffix==".png" and not output.exists() and output.parent.is_dir(),
            "Choose a new PNG outside the checkout")
    require(0<=frame<plan.data["frames"],"Outside the film clock")
    unit=next(item for item in plan.units.values() if item.start<=frame<item.end)
    _,fields=materials(plan,unit,calibration)
    with TemporaryDirectory(dir=output.parent) as tmp,environment(fields):
        folder=Path(tmp)
        exe=compile_grade(plan,unit,folder,NATIVE,recipe)
        raw,_=draw(exe,folder,frame,frame+1,NATIVE)
        image=folder/"frame.png"
        compute(CPU+["-f","rawvideo","-pixel_format","yuv420p","-video_size","2928x2160",
                "-framerate","60",*LOCAL,raw,"-frames:v","1","-vf",
                "scale=in_color_matrix=bt709:in_range=tv:out_range=pc,format=rgb24",
                "-threads:v","1",image],60,small=True)
        os.link(image,output)
        print(unit.name,frame,sha(output),output)


def main():
    sys.path.insert(0,str(HERE.parent))
    from serial import reserve,wait_seconds
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source",type=Path,required=True)
    cli.add_argument("--calibration",type=Path,required=True)
    cli.add_argument("--recipe",type=Path,default=DEFAULT_RECIPE)
    cli.add_argument("--wait",type=wait_seconds,default=145)
    modes=cli.add_subparsers(dest="operation",required=True)
    picture=modes.add_parser("still")
    picture.add_argument("frame",type=int)
    picture.add_argument("--out",type=Path,required=True)
    show=modes.add_parser("render")
    show.add_argument("id")
    show.add_argument("--series",type=Path,required=True)
    show.add_argument("--scratch",type=Path,required=True)
    show.add_argument("--out",type=Path,required=True)
    show.add_argument("--block",type=int,default=24)
    for verb in ("assemble","check"):
        p=modes.add_parser(verb)
        p.add_argument("--packages",type=Path,required=True)
        p.add_argument("--prints",type=Path,required=True)
        p.add_argument("--screen",type=Path,required=True)
        p.add_argument("--range",nargs=2,metavar=("FIRST","LAST"))
    args=cli.parse_args()
    os.umask(0o077)
    with reserve(args.wait):
        settings(args.recipe)
        calibration=outside(args.calibration)
        plan=select_windows(Plan(DEFAULT,args.source))
        if args.operation=="still":
            require(not args.out.is_symlink(),"Use a direct path")
            still(plan,args.frame,calibration,args.recipe,outside(args.out))
        elif args.operation=="render":
            require(args.id in plan.window_rows,"Expected one window")
            render(plan,plan.get(args.id),outside(args.series),calibration,args.recipe,
                   outside(args.out),outside(args.scratch),args.block)
        else:
            screening(plan,outside(args.packages),calibration,args.recipe,outside(args.prints),
                      outside(args.screen),args.range,args.operation=="check")

if __name__=="__main__":
    try:main()
    except (ValueError,RuntimeError,OSError,TimeoutError,MemoryError) as exc:
        raise SystemExit(str(exc))
