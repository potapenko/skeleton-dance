#pragma once
#include "../../films/skeleton-dance/windows/w25/guide.hpp"

namespace fiddle {
// A dark point turns down below the pale claw on 6299. It belongs to
// the outline of the pad, behind the claw, and turns away with the
// pad on 6300. Split both adjoining cubics on the two moving drawings
// so the incoming oval keeps exactly its original curve.
struct TurningPaw : Guide {
    static void split(std::vector<Point>& v,size_t first,double t){
        auto a=mix(v[first],v[first+1],t);
        auto b=mix(v[first+1],v[first+2],t);
        auto c=mix(v[first+2],v[first+3],t);
        auto l=mix(a,b,t),r=mix(b,c,t);
        v[first+1]=a;
        v[first+2]=c;
        v.insert(v.begin()+first+2,{l,mix(l,r,t),r});
    }
    void correct(Cel& page,int drawing)const{
        Guide::correct(page,drawing);
        if(drawing!=6299 && drawing!=6300)return;
        auto& pad=page.parts.at(121);
        auto& v=pad.v;
        if(pad.dye!=Dye::coat || pad.z!=haunch || v.size()!=13)
            throw std::runtime_error("Unregistered hind pad on the turn");
        auto joint=v[9];
        split(v,9,.28);
        split(v,6,.81);
        if(drawing!=6299)return;
        v[8]=joint+Point{4.8,-7.1};
        v[9]=joint+Point{1.2,-3.4};
        v[10]=joint+Point{.4,-2.1};
        v[11]=joint+Point{.25,1.3};
        v[12]=joint+Point{1.65,5.8};
        v[13]=joint+Point{-.1,3.65};
        v[14]=joint+Point{-2.1,1.7};
        v[15]=joint+Point{-4.4,1.1};
    }
};
}

namespace procession {
// The dark paws cross a low strip of grass on the way to the ground.
// Extend the pool on the paper through the full landing. A light tied
// to a paw would give away the landing before the leg takes weight.
struct BowGround : Stage {
    void paint(cairo_t* c,const Cue& cue)const{
        Stage::paint(c,cue);
        const auto left=camera(cue);
        Brush(c).halo({1671.-left.x,324.+left.y},303.,119.,0x91b5ca,.16);
    }
};
}
#define Guide TurningPaw
#define Stage BowGround
#include "../../films/skeleton-dance/windows/w25/program.hpp"
#undef Guide
#ifndef PLAYPHRASEME_EMPTY
#undef Stage
#endif
