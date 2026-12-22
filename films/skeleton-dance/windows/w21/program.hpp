#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "filaments.hpp"
#include "foreground.hpp"

namespace landing {
using namespace playphraseme;
struct View {
    bool set=true,partner=true,carrier=true,flat=false;
};

struct Painter: Brush {
    const Passage& action;
    const View view;
    static constexpr Color shadow=0x0a0820;
    Painter(cairo_t* ctx,const Passage& motion,View mode):Brush(ctx),action(motion),view(mode){}

    void outline(const Spline& loop){
        // Cubic corner cutting. Bound curvature by the shorter adjacent
        // chord at a cusp. Linear segments keep a narrow finger pointed.
        size_t n=loop.size();
        Point a=action.map(loop.back()),b0=action.map(loop.front());
        m(mix(a,b0,.5));
        for(size_t i=0;i<n;++i){
            Point d=action.map(loop[(i+1)%n]);
            b(b0,b0,mix(b0,d,.5));
            b0=d;
        }
        close();
    }
    void paths(const Facet& facet){
        for(auto& loop:facet.boundary)outline(loop);
    }
    bool visible(const Facet& f)const{
        return action.actor(f)==0?view.partner:view.carrier;
    }
    void draw(){
        Layer state(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        const Color pen=view.flat?0x0c0c0c:shadow;
        if(view.carrier)FinePen(c,action,1,view.flat).detail();
        if(view.partner)FinePen(c,action,0,view.flat).detail();
        for(auto& facet:action.drawing){
            if(!visible(facet))continue;
            paths(facet);
            if(facet.ink)fill(pen);
            else stroke(2.72,pen);
        }
        for(auto& facet:action.drawing){
            if(!visible(facet)||facet.ink)continue;
            paths(facet);
            if(view.flat){fill(0xe6e6e6);continue;}
            auto& actor=action.pose[action.actor(facet)];
            Point centre{};
            auto& contour=facet.boundary.front();
            for(auto p:contour)centre=centre+action.map(p);
            centre=centre*(1./contour.size());
            if(length(centre-actor[0])<28.) {
                // Crown, visible teeth and lower jaw share the very same
                // falloff and origin even when the arm hides the nose.
                auto h=actor[0];
                Gradient lamp(h.x+7,h.y-8,42);
                lamp.at(0,0xfffbe3); lamp.at(.48,0xfff0ce);
                // The near shoulder and jaw sometimes share a single
                // continuous perimeter with the skull. At the far
                // wrist the head lamp must return to warm half-light.
                lamp.at(.79,0xe4cfab); lamp.at(1,0xddc99f);
                fill(lamp);
            } else {
                // Project the length and width of this piece on the
                // oblique light, without altering the shape of the nib.
                Point axis{.42,-.907524};
                double lo=1e5,hi=-1e5;
                for(auto p:contour){
                    double s=landing::dot(action.map(p)-centre,axis);
                    lo=std::min(lo,s);
                    hi=std::max(hi,s);
                }
                Point a=centre+axis*std::min(lo,-2.),d=centre+axis*std::max(hi,2.);
                Gradient bone(a.x,a.y,d.x,d.y);
                bone.at(0,0xb3afb0);bone.at(.22,0xddc99f);
                bone.at(.68,0xfff0ce);bone.at(1,0xfffbe3);
                fill(bone);
            }
        }
    }
};
class Player {
    procession::Stage stage;
    Book book;
    Sheet sheet;
public:
    explicit Player(int height):sheet(height*61/45,height){
        cairo_scale(sheet.ctx,height/360.,height/360.);
    }
    Sheet& draw(const Cue& cue,View view={}){
        auto ctx=sheet.ctx;
        if(view.set){
            stage.paint(ctx,cue);
            Apron(ctx).expose(stage.camera(cue));
        }
        else Brush(ctx).paint(0x808080);
        Passage motion(book,cue);
        Painter(ctx,motion,view).draw();
        sheet.check();
        return sheet;
    }
};
} // namespace landing
namespace assignment {using Player=landing::Player;}
