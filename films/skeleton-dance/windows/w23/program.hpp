#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/percussion/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "light.hpp"

namespace mallets {
struct Layers {
    bool yard=true;
    bool player=true;
    bool partner=true;
    bool sticks=true;
    bool unlit=false;
    bool nearArm=true;
    bool farArm=true;
};

class Player {
    percussion::Stage stage;
    Score score;
    Sheet paper,cast;
    Light light;
    Layers layers;

    void trace(const Contour& contour,const Action& action) {
        auto& points=contour.points;
        auto ctx=cast.ctx;
        double end=action.grip(contour);
        Point root=action(points.front(),end);
        cairo_move_to(ctx,root.x,root.y);
        for (size_t i=0;i<points.size();i+=3) {
            auto a=action(points[i+1],end),b=action(points[i+2],end);
            auto c=i+3<points.size()?action(points[i+3],end):root;
            cairo_curve_to(ctx,a.x,a.y,b.x,b.y,c.x,c.y);
        }
        cairo_close_path(ctx);
    }
    void paint(Part k,Cue cue) {
        auto ctx=cast.ctx;
        playphraseme::Brush brush(ctx);
        Action action(score,k,cue);
        auto& shape=action.drawing();
        auto ink=layers.unlit?0x111111U:0U;
        // On these three turns the far wrist disappears exactly
        // behind the short stick. The forearm comes back into view
        // as the hand uncurls. Keep it below the turning shaft.
        int key=cue.drawing+(cue.phase()>.5);
        if (k==rear && (key==5627 || key==5639 || key==5651)) {
            auto a=action(shape.joints[1]),b=action(shape.joints[2]);
            auto u=mix(a,b,.36),v=mix(a,b,.64);
            auto start=mix(a,action(shape.joints[0]),.14);
            brush.band(start,u,v,b,2.05,1.95,1.8,1.9);
            brush.color(ink);
            cairo_set_line_width(ctx,2.74);
            cairo_stroke_preserve(ctx);
            brush.fill(layers.unlit?0xdadada:0xffff00);
        }
        for (auto& well:shape.wells) {
            trace(well,action);
            brush.fill(ink,k==ticks?.91:1.);
        }
        if (shape.curves.empty()) return;
        for (auto& line:shape.curves)trace(line,action);
        brush.color(ink);
        cairo_set_line_width(ctx,k==base?3.25:3.04);
        cairo_stroke_preserve(ctx);
        bool low=k==base||k==nod;
        brush.fill(layers.unlit?(low?0xadadad:0xdadada):(low?0xff0000:0xffff00));
        for (auto& mark:shape.details) {
            trace(mark,action);
            brush.fill(ink);
        }
    }
public:
    explicit Player(int height, Layers options={})
        :paper(height*61/45,height),cast(height*61/45,height),light(height),layers(options) {
        cairo_scale(paper.ctx,height/360.,height/360.);
        cairo_scale(cast.ctx,height/360.,height/360.);
    }
    Sheet& draw(const Cue& cue) {
        if (cue.drawing<5622 || cue.drawing>=5893) throw std::out_of_range("Outside w23");
        auto ctx=paper.ctx;
        if (layers.yard) stage.paint(ctx,cue);
        else playphraseme::Brush(ctx).paint(0x808080);
        if (!layers.player && !layers.partner && !layers.sticks) return paper;
        {
            playphraseme::Layer scope(cast.ctx);
            cairo_set_operator(cast.ctx,CAIRO_OPERATOR_CLEAR);
            cairo_paint(cast.ctx);
        }
        if (layers.partner) {
            paint(base,cue);
            paint(nod,cue);
        }
        if (layers.player) paint(stance,cue);
        if (layers.sticks && layers.farArm) {
            if (cue.drawing==5816) paint(rear,{cue.globalFrame,5815,0,1,true});
            paint(rear,cue);
        }
        if (layers.player) {
            paint(ribs,cue);
            paint(face,cue);
        }
        if (layers.sticks && layers.nearArm) {
            paint(front,cue);
            if (layers.farArm) paint(ticks,cue);
        }
        cast.check();
        if (!layers.unlit) {
            Action a(score,face,cue),b(score,nod,cue),arm(score,front,cue);
            auto wrist=layers.sticks&&layers.nearArm?arm.joint(2):Point{0,0};
            light.finish(cast,a.joint(0),b.joint(0),wrist,arm.joint(3));
            if (layers.yard) {
                playphraseme::Brush ground(ctx);
                if (layers.player) {
                    ground.halo({126,305},52,4.1,0x0a0820,.52);
                    ground.halo({190,306},47,3.6,0x0a0820,.53);
                }
                if (layers.partner) {
                    ground.halo({265,311.1},52,4.2,0x0a0820,.47);
                    ground.halo({282,324.8},51,3.7,0x0a0820,.51);
                    ground.halo({422,312.6},66,3.5,0x0a0820,.5);
                    ground.halo({445,325.5},65,3.7,0x0a0820,.56);
                }
            }
        }
        playphraseme::Layer scope(ctx);
        cairo_identity_matrix(ctx);
        cairo_set_source_surface(ctx,cast.surface,0,0);
        cairo_paint(ctx);
        paper.check();
        return paper;
    }
};
} // namespace mallets

namespace assignment {using Player=mallets::Player;}
