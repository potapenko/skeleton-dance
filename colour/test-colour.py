"""Fast recipe validation, cache checks and a synthetic Cairo projection."""
import json
from pathlib import Path
import runpy
import shlex
import subprocess
import unittest
from tempfile import TemporaryDirectory
from types import SimpleNamespace

HERE=Path(__file__).resolve().parent
project=runpy.run_path(str(HERE/"print.py"))
from media import ROOT,compute
from units import read

FIXTURE=r'''
#include "grade.hpp"
#include "marks.hpp"
#include <cassert>
#include <cstring>
using namespace playphraseme;
int main(){
    Sheet sheet(488,360);
    auto* cells=reinterpret_cast<uint32_t*>(sheet.data());
    for(int y=0;y<360;++y)
        for(int x=0;x<488;++x)cells[488*y+x]=y<135?0xff624078:0xff415673;
    auto set=[&](int x,int y,uint32_t v){cells[y*488+x]=v;};
    set(203,225,0xff05051b);
    set(204,225,0xfffff1cb);
    set(205,225,0xff05051b);
    for(int x=438;x<449;++x)set(x,72,0xfffcf8da);
    cairo_surface_mark_dirty(sheet.surface);
    std::vector<uint32_t> original(cells,cells+488*360);
    colour::Grade grade(360);
    auto sample=[&](int i,Point camera){
        Cue t{0,i,0,2,true};
        auto& result=grade.expose(sheet,t,camera);
        const auto* data=reinterpret_cast<uint32_t*>(result.data());
        return std::vector<uint32_t>(data,data+488*360);
    };
    for(int i:{0,416,417,448,7117,7236,7807,7935})
        assert(sample(i,{0,0})==original);
    auto a=sample(4333,{0,0});
    auto b=sample(4334,{20,0});
    auto near=sample(2250,{0,0});
    auto recall=sample(4333,{0,0});
    assert(a==recall);
    assert(std::memcmp(sheet.data(),original.data(),original.size()*4)==0);
    auto sky=colour::rgb(a[488*75+181]);
    auto moon=colour::rgb(near[488*72+443]);
    assert(sky.b>sky.g && sky.g>sky.r);
    assert(moon.r>moon.g && moon.g>moon.b+30);
    // The disc and the pale cat can have identical input colours.
    // Move two opaque limbs across the disc with a clear gap between.
    for(int shift:{0,2}){
        colour::Coverage matte(sheet);
        auto* c=matte.context();
        cairo_rectangle(c,439+shift,71,2,3);
        cairo_rectangle(c,443+shift,71,2,3);
        cairo_fill(c);
        auto& picture=grade.expose(sheet,{0,2301,0,2,true},{0,0},&matte);
        auto row=reinterpret_cast<uint32_t*>(picture.data())+488*72;
        for(int x=438;x<449;++x){
            const bool bone=(439+shift<=x && x<441+shift)||(443+shift<=x && x<445+shift);
            if(bone)assert(colour::rgb(row[x]).b>205);
            else assert(row[x]==near[488*72+x]);
        }
    }
    // A camera approach cannot recolour the exposed part of the moon.
    assert(sample(2501,{0,0})[488*72+443]==near[488*72+443]);
    // The distant marker ends well above the apron.
    const auto yard=sample(3113,{0,0});
    auto below=colour::rgb(yard[488*236+237]);
    assert(below.g>below.r+23);
    assert(colour::rgb(a[488*225+204]).g>205);
    assert(colour::rgb(a[488*225+203]).g<18 && colour::rgb(a[488*225+205]).g<18);
    auto gap=colour::rgb(near[488*200+141]);
    assert(gap.b>gap.r);
    int shifted=0;
    for(int x=10;x<440;++x){
        auto p=colour::rgb(a[488*244+x+20]),q=colour::rgb(b[488*244+x]);
        assert(std::abs(p.r-q.r)<=2 && std::abs(p.g-q.g)<=2 && std::abs(p.b-q.b)<=2);
        auto previous=colour::rgb(a[488*244+x]);
        if(std::abs(previous.g-q.g)>2)++shifted;
    }
    assert(shifted>25);
    auto first=sample(2757,{1350,0});
    auto after=sample(2758,{1370,0});
    int tracked=0;
    for(int x=60;x<430;++x){
        auto p=colour::rgb(first[488*244+x-20]),q=colour::rgb(after[488*244+x]);
        assert(std::abs(p.g-q.g)<=2);
        if(std::abs(colour::rgb(first[488*244+x]).g-q.g)>2)++tracked;
    }
    assert(tracked>25);
    // An uneven pair registered on the same slab, including the wrap
    // and the next step in the pan. A nearer occluder must cover it.
    auto landmarks=[](double x,bool mark,bool hide){
        Sheet surface(488,360);
        Brush pen(surface.ctx);
        pen.paint(0x252442);
        if(mark)colour::baseMarks(surface.ctx,{x,0});
        if(hide){
            cairo_rectangle(surface.ctx,122,140,47,38);
            pen.fill(0xfff3cb);
        }
        auto data=reinterpret_cast<uint32_t*>(surface.data());
        return std::vector<uint32_t>(data,data+488*360);
    };
    auto slab=landmarks(1350,true,false);
    auto reveal=landmarks(1332,true,false);
    assert(slab==landmarks(1350.-1973,true,false));
    assert(landmarks(1350,true,true)==landmarks(1350,false,true));
    auto pair=[](const std::vector<uint32_t>& data,int x){
        auto sample=[&](int j){return colour::rgb(data[488*160+x+j]).r;};
        return sample(0)>140 && sample(7)>95 && sample(3)<42;
    };
    assert(!pair(landmarks(1350,false,false),136));
    assert(pair(slab,136) && pair(reveal,154));
    for(int y=147;y<172;++y)for(int x=120;x<160;++x)
        assert(slab[y*488+x]==reveal[y*488+x+18]);
}
'''

class GradeTests(unittest.TestCase):
    def test_calibration_stays_in_the_approved_slot_range(self):
        unit=SimpleNamespace(start=1124,end=1604)
        spans=project['intervals'](unit,23)
        self.assertEqual([p for a,b in spans for p in range(a,b)],list(range(1124,1604)))
        for bad in (0,-1,61,True,1.7):
            with self.assertRaises(ValueError):
                project['intervals'](unit,bad)

    def test_reject_a_lost_cut_a_duplicate_stop_and_an_invalid_pigment(self):
        for issue in range(4):
            recipe=read(project['DEFAULT_RECIPE'])
            if issue==0:recipe['sections'][4][0]+=1
            if issue==1:recipe["ramp-input"][2]=recipe["ramp-input"][1]
            if issue==2:recipe["stone"][0]="azure"
            if issue==3:recipe["sections"][0][1]="moon"
            with TemporaryDirectory() as folder:
                path=Path(folder)/"trial.json"
                path.write_text(json.dumps(recipe))
                with self.assertRaises(ValueError):
                    project["settings"](path)

    def test_native_sheet_is_unchanged_and_ground_light_travels_with_its_set(self):
        with TemporaryDirectory() as folder:
            p=Path(folder)
            (p/"palette.hpp").write_text(project["settings"](project["DEFAULT_RECIPE"]))
            (p/"fixture.cpp").write_text(FIXTURE)
            flags=subprocess.check_output(["pkg-config","--libs","--cflags","cairo"],text=True,timeout=10)
            compute(["c++","-std=c++17","-O2","-Wall","-Wextra","-Werror","-I",p,"-I",HERE,
                    "-I",ROOT/"engine",p/"fixture.cpp",*shlex.split(flags),"-o",p/"check"],65,small=True)
            compute([p/"check"],18,small=True)

if __name__=="__main__":unittest.main()
