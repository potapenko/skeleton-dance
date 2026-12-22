#pragma once
#include "details.hpp"
#include "pigment.hpp"
#include <memory>

namespace procession {
// Paint the entire sky before the wood. Keep the upper edge continuous
// when the sheet rises or drops, including at the join of its two ends.
struct RollingSet : panorama::Lawn {
    const Pigment& pigment;
    RollingSet(cairo_t* context,const panorama::Set& set,const Pigment& paper)
        :Lawn(context,set),pigment(paper){}
    void wash(int band,double u,Color tone,double strength) {
        // Separate pen strokes from transitions within the same material.
        // A set of translucent offsets only affects the two broad washes.
        for(Point offset : {Point{-.95,-.24},{.88,.24},{.28,-.87},{-.31,.93},{0.,0.}}) {
            Layer layer(c);shift(offset.x,offset.y);
            paintBand(band,tone,strength*(offset.x==0?.33:.18),u);
        }
    }
    void meadow(double u){
        using panorama::Set;
        auto& horizon=world.outlines[Set::Horizon].front();
        move(-2,horizon.front().y);
        for(auto p:horizon)l(p);
        line(period+2,horizon.back().y);line(period+2,390);line(-2,390);close();
        Gradient ground(0,107,0,379);
        ground.at(0,0x6a5588);ground.at(.20,0x50527c);ground.at(.41,0x495c80);
        ground.at(.61,0x425a74);ground.at(.81,0x344668);ground.at(1,0x1d1b37);
        fill(ground);
        halo({395,211},370,132,0x76c0c1,.31);
        halo({1015,205},245,109,0x7aa5c0,.24);
        halo({1405,269},266,100,0x83b5b3,.22);
        halo({1610,181},184,153,0x35234a,.35);
        wash(Set::Shadow,u,0x251f42,.23);
        wash(Set::Pool,u,0x8bc7b7,.105);
        paintBand(Set::Leaves,0x16233d,.16,u);
        paintBand(Set::Tips,0x94cbbe,.115,u);
        paintBand(Set::Blades,0x0e1939,.24,u);
        paintBand(Set::Glints,0x84bbbb,.135,u);
        Gradient mist(0,95,0,235);
        mist.at(0,0xc296ba,0);mist.at(.45,0xd9abc3,.135);mist.at(1,0x7ba9b0,0);
        cairo_rectangle(c,-1,94,period+2,143);fill(mist);
        Gradient apron(0,268,0,377);
        apron.at(0,0x121630,0);apron.at(.75,0x171a32,.24);apron.at(1,0x101327,.61);
        cairo_rectangle(c,-1,267,period+2,120);fill(apron);
    }
    void expose(Point camera) {
        Gradient light(0,camera.y-6.,0,camera.y+148.);
        light.at(0,0x21183e);light.at(.31,0x412e60);light.at(.61,0x604273);
        light.at(.87,0xa5789d);light.at(1,0x976b96);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(light.p,CAIRO_DITHER_BEST);
#endif
        paint(light);
        double left=camera.x-period*std::floor(camera.x/period);
        for(double u=left;u+488>0;u-=period) {
            Layer local(c);
            shift(-u,camera.y);
            cairo_set_antialias(c,CAIRO_ANTIALIAS_NONE);
            cairo_rectangle(c,0,-30,period,420);clip();
            cairo_set_antialias(c,CAIRO_ANTIALIAS_DEFAULT);
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
            Details details(c);
            meadow(u);pigment.paint(c);
            grove(u);tips(u);fence(u);stones(u);foreground(u);
            details.openSky(u);details.forks(u);details.caps(u);details.anchors(u);
        }
    }
};

class Stage {
    panorama::Set landscape;
    Camera pan;
    Pigment pigment;
    mutable std::unique_ptr<Sheet> hold;
    mutable Point savedOrigin{};
public:
    Stage(){reveal(landscape);}
    Point camera(Cue cue)const{return pan.at(cue);}
    void paint(cairo_t* ctx,Cue cue)const{
        Layer state(ctx);
        auto pos=pan.at(cue);
        cairo_matrix_t m;cairo_get_matrix(ctx,&m);
        int height=int(std::lround(360*m.yy));
        bool regular=m.xy==0&&m.yx==0&&m.x0==0&&m.y0==0&&m.xx==m.yy&&height%360==0
                    &&height>0&&height<=2160&&height==360*m.yy;
        if(!regular){
            RollingSet(ctx,landscape,pigment).expose(pos);
            return;
        }
        // A long held camera can keep the exact scene. This surface is
        // local to the player and is always painted before any actor.
        if(!hold||height!=hold->height||savedOrigin.x!=pos.x||savedOrigin.y!=pos.y){
            if(!hold||height!=hold->height)hold=std::make_unique<Sheet>(height*61/45,height);
            {
                Layer keep(hold->ctx);
                cairo_scale(hold->ctx,m.xx,m.yy);
                RollingSet(hold->ctx,landscape,pigment).expose(pos);
            }
            hold->check();
            savedOrigin=pos;
        }
        cairo_identity_matrix(ctx);
        cairo_set_source_surface(ctx,hold->surface,0,0);
        cairo_paint(ctx);
    }
};

class Background {
    Stage set;
    Sheet print;
public:
    explicit Background(int height):print(height*61/45,height){
        cairo_scale(print.ctx,height/360.,height/360.);
    }
    Sheet& draw(Cue cue){
        set.paint(print.ctx,cue);
        print.check();
        return print;
    }
};
} // namespace procession

#if !defined(PLAYPHRASEME_EMBED) && __INCLUDE_LEVEL__ == 1
namespace assignment {using Player=procession::Background;}
#endif
