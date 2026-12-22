#pragma once
#include "pencil.hpp"

namespace laugh {
enum class Pass { Print, Unlit, Scenery, Isolated };
constexpr Color pen=0x0a0820;

inline void paper(Gradient& light){
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
    cairo_pattern_set_dither(light.p,CAIRO_DITHER_BEST);
#else
    (void)light;
#endif
}
inline void radial(Gradient& light,Point pin,double rx,double ry) {
    cairo_matrix_t matrix;
    cairo_matrix_init_scale(&matrix,1./rx,1./ry);
    cairo_matrix_translate(&matrix,-pin.x,-pin.y);
    cairo_pattern_set_matrix(light.p,&matrix);
    paper(light);
}

struct BoneLight : Brush {
    const ExposureDrawing& frame;
    bool flat;
    Gradient face{0.,0.,1.}, chest{0.,0.,1.};
    double nib;
    BoneLight(cairo_t* ctx,const ExposureDrawing& drawing,bool unlit)
        :Brush(ctx),frame(drawing),flat(unlit) {
        const auto& head=frame.region[Crown];
        Bounds gap=span(frame.region[Jaw],frame.region[Mouth]);
        double wide=head.width();
        double chin=std::max(head.b,gap.b);
        nib=lerp(1.33,1.65,ratio(wide,60.,275.));
        // One light from the upper left covers the skull down to the chin.
        // The jaw travels through that light, including the dark corner teeth.
        Point lamp={head.l+.35*wide,head.t+.13*wide};
        radial(face,lamp,.83*wide,std::max(wide,chin-head.t)*1.14);
        face.at(0.,0xfffce9);face.at(.28,0xfff3d5);face.at(.53,0xfff0ce);
        face.at(.77,0xf1dfbe);face.at(.93,0xddc99f);face.at(1.,0xbeb9bd);
        auto ribs=span(frame.region[Ribs],span(frame.region[Hip],frame.region[Spine]));
        radial(chest,{ribs.l+.32*ribs.width(),ribs.t+.16*ribs.height()},
               std::max(42.,ribs.width()*.91),std::max(40.,ribs.height()*1.18));
        chest.at(0.,0xfff8dc);chest.at(.53,0xffefc9);
        chest.at(.86,0xe9d5af);chest.at(1.,0xd4bda8);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
    }
    void edge(Part type,double thickness=1.) {
        for(const auto& p:frame.parts[type]){
            p.path(c);
            stroke(2.*nib*thickness,flat?0x111111:pen);
        }
    }
    void wash(Part type,Color col,Color grey) {
        for(const auto& p:frame.parts[type]){
            p.path(c);fill(flat?grey:col);
        }
    }
    void ivory(Part type,const Gradient& g) {
        for(const auto& p:frame.parts[type]){
            p.path(c);
            if(flat)fill(0xd9d9d9);else fill(g);
        }
    }
    void plane(Part part,Color grey,Color upper,Color lower){
        if(frame.parts[part].empty())return;
        if(flat){wash(part,grey,grey);return;}
        Bounds b=frame.region[part];
        Gradient shade(0,b.t,0,b.b);
        paper(shade);
        shade.at(0.,upper);shade.at(1.,lower);
        for(const auto& p:frame.parts[part]){
            p.path(c);fill(shade);
        }
    }
    // Keep the crosswise glint tied to the orientation of each free bone.
    // A compact piece of a knuckle needs the same light as its shaft.
    void longBones(Part band) {
        for(const auto& p:frame.parts[band]){
            p.path(c);
            if(flat){fill(0xd9d9d9);continue;}
            auto box=p.bounds;
            Point mid=box.middle();
            const auto& loop=p.lines.front();
            double xx=0.,xy=0.,yy=0.;
            for(auto v:loop){
                Point q=v-mid;
                xx+=q.x*q.x;xy+=q.x*q.y;yy+=q.y*q.y;
            }
            double direction=.5*std::atan2(2.*xy,xx-yy);
            Point normal={-std::sin(direction),std::cos(direction)};
            if(laugh::dot(normal,Point{-.74,-1.})<0)normal=normal*(-1.);
            double width=0.;
            for(Point v:loop)width=std::max(width,std::abs(laugh::dot(v-mid,normal)));
            Point d=normal*std::max(width,1.8);
            Gradient roll(mid.x-d.x,mid.y-d.y,mid.x+d.x,mid.y+d.y);
            paper(roll);
            roll.at(0.,0xb9b4b1);roll.at(.14,0xddc99f);roll.at(.42,0xf7e3bd);
            roll.at(.8,0xfff0ce);roll.at(1.,0xfff9df);
            fill(roll);
        }
    }
    void segments(Part group,bool ink) {
        for(auto& j:frame.cover)if(j.type==group){
            m(j.a);l(j.b);
            if(ink)stroke(j.diameter+2.*nib,flat?0x111111:pen);
            else stroke(j.diameter,flat?0xd9d9d9:0xf2dfb9);
        }
    }
    void limb(Part group) {
        bool small=group==LeftHand||group==RightHand||group==LeftFoot||group==RightFoot;
        segments(group,true);
        edge(group,small?.92:1.);
        segments(group,false);
        longBones(group);
    }
    void body() {
        if(!frame.chestReturn.empty()){
            outline(c,frame.chestReturn);
            fill(flat?0x101010:0x0d0b23);
        }
        for(const auto& back:frame.parts[Back])if(back.overlap>0.){
            back.path(c);
            stroke(2.*back.overlap,flat?0x101010:0x0d0b23);
        }
        wash(Back,0x0d0b23,0x101010);
        for(Part p:{Ribs,Spine,Hip}){edge(p);ivory(p,chest);}
        limb(RightArm);
        wash(Grip,pen,0x111111);
        limb(RightHand);limb(RightCollar);
        if(frame.kneeBehind){limb(LeftLeg);limb(LeftFoot);}
        for(Part p:{LeftArm,LeftHand,LeftCollar})limb(p);
        if(!frame.kneeBehind){limb(LeftLeg);limb(LeftFoot);}
        limb(RightLeg);limb(RightFoot);
    }
    void skull(){
        edge(Temple);plane(Temple,0x414141,0x302941,0x4e445a);
        edge(Lining);wash(Lining,pen,0x111111);
        edge(Jaw);
        if(!frame.parts[Cheek].empty()){
            auto b=frame.region[Cheek];
            double near=range(frame.region[Crown].width(),342.,393.);
            for(const auto& p:frame.parts[Cheek]){
                bool left=p.bounds.middle().x<frame.region[Crown].middle().x;
                p.path(c);
                if(flat){fill(blend(0x545454,left?0x606060:0x474747,near));continue;}
                Gradient shade(0,b.t,0,b.b);
                paper(shade);
                shade.at(0.,blend(0x5f5262,0x584a60,near));
                shade.at(1.,blend(0x332b42,left?0x706073:0x493c55,near));
                fill(shade);
            }
        }
        edge(Crown);edge(Rim,.82);edge(Rail,.78);
        plane(Rim,0x999999,0xe2cfb1,0x92839a);
        ivory(Crown,face);ivory(Jaw,face);
        plane(Brow,0x999999,0xcfc2ad,0xaa9e95);
        wash(Crease,pen,0x111111);
        plane(Rail,0x999999,0xe9d8b9,0x907d8a);
        plane(Aperture,0x111111,0x09071c,0x151027);
        wash(Mouth,pen,0x111111);
        if(!frame.betweenRows.empty()){
            outline(c,frame.betweenRows);
            fill(flat?0x111111:pen);
        }
        // Draw the ink at the actual roots after the jaw. It is a dividing
        // line on an ivory surface, including during the fastest opening.
        edge(Upper,.78);edge(Lower,.78);edge(Facet,.62);
        ivory(Upper,face);ivory(Lower,face);ivory(Facet,face);
    }
};
} // namespace laugh
