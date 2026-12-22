#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/percussion/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "performance.hpp"
#include "relief.hpp"

namespace ribs {
enum class View { film, set, unlit, solo, partner };

struct Movement {
    const Pose& from;
    const Pose& to;
    double phase;
    bool useNext;

    Movement(const Score& score, Cue cue)
        : from(score.at(cue.drawing)),to(score.at(cue.drawing+1)),phase(cue.phase()),
          useNext(phase>.5 && cue.drawing!=6713 && cue.drawing!=6761) {}

    const Pose& key() const { return useNext ? to : from; }
    Point at(const Knot& k) const {
        return useNext ? k.p.point() + k.before.point()*(1-phase)
                       : k.p.point() + k.after.point()*phase;
    }
};

struct Painter: Brush {
    const Movement& action;
    bool flat;
    Painter(cairo_t* ctx, const Movement& a, bool mono):Brush(ctx),action(a),flat(mono){}

    // Fit each side of each ink interval independently. Use the incoming
    // and outgoing tangents of this drawing, even at a cold-start sample.
    void spline(const Loop& loop) {
        const auto& knots=loop.knots;
        Point a=action.at(knots.back());
        Point p=mix(a,action.at(knots.front()),.5);
        m(p);
        for (std::size_t j=0;j<knots.size();++j) {
            Point v=action.at(knots[j]);
            Point next=action.at(knots[(j+1)%knots.size()]);
            Point q=mix(v,next,.5);
            b(mix(p,v,.77),mix(q,v,.77),q);
            p=q;
        }
        close();
    }

    void grounding(bool lower) {
        if (flat) return;
        auto pool=[&](double x,double y,double rx,double ry,double density){
            Layer l(c);
            shift(x,y);scale(rx,ry);
            Gradient shade(0,0,1.);
            shade.at(0.,0x100c23,density);
            shade.at(.5,0x100c23,.64*density);
            shade.at(.8,0x100c23,.18*density);
            shade.at(1.,0x100c23,0.);
            oval(0,0,1.,1.);
            fill(shade);
        };
        if (lower) {
            pool(270,313,58,6,.30);
            pool(282,325,51,6,.48);
            pool(407,316,48,7,.32);
            pool(415,326,50,6,.45);
            double fold=range(action.key().profile.y,236.,285.);
            if (fold>0)pool(400,326,100,9,.29*fold);
        } else {
            pool(127,307,64,5,.48);
            pool(188,310,55,5,.45);
        }
    }
    void actor(bool lower) {
        const auto& curves=action.key().outlines;
        if (!lower) for (const auto& mark:action.from.outlines) {
            if (mark.surface!=accent) continue;
            spline(mark);
            fill(flat?0x303030:0x151026);
        }
        auto belongs=[lower](Part part) {
            return (part==support || part==lowerSkull || part==lowerInk)==lower;
        };
        Color outline=flat ? 0x141414 : 0x0a0820;
        for (const auto& loop:curves) {
            if (!belongs(loop.surface) || loop.surface==accent) continue;
            spline(loop);
            if (loop.surface==lowerInk || loop.surface==upperInk)
                fill(outline);
            else
                stroke(lower ? 3.25 : 3.05,outline);
        }
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        for (std::size_t i=0; i<curves.size(); ) {
            const auto& loop=curves[i++];
            if (!belongs(loop.surface) || loop.surface>=accent) continue;
            spline(loop);
            while (i<curves.size() && curves[i].hole) spline(curves[i++]);
            fill(flat ? (lower ? 0xb4b4b4 : 0xdddddd) : 0xffffff);
        }
    }
};
} // namespace ribs

namespace assignment {
class Player {
    ribs::Score score;
    percussion::Stage stage;
    playphraseme::Sheet print,cel;
public:
    explicit Player(int height):print(height*61/45,height),cel(print.width,height) {
        cairo_scale(print.ctx,height/360.,height/360.);
        cairo_scale(cel.ctx,height/360.,height/360.);
    }

    playphraseme::Sheet& project(playphraseme::Cue cue,ribs::View mode) {
        using ribs::View;
        auto* ctx=print.ctx;
        kvakva::Layer state(ctx);
        bool flat=mode!=View::film && mode!=View::set;
        if (flat) kvakva::Drawing(ctx).paint(0x787878);
        else stage.paint(ctx,cue);
        if (mode==View::set) return print;
        ribs::Movement action(score,cue);
        ribs::Painter painter(ctx,action,flat);
        if (flat) {
            if (mode!=View::solo) painter.actor(true);
            if (mode!=View::partner) painter.actor(false);
        } else {
            painter.grounding(true);
            painter.grounding(false);
            for (bool lower : {true, false}) {
                kvakva::Layer tile(cel.ctx);
                cairo_set_operator(cel.ctx,CAIRO_OPERATOR_CLEAR);
                cairo_paint(cel.ctx);
                cairo_set_operator(cel.ctx,CAIRO_OPERATOR_OVER);
                ribs::Painter(cel.ctx,action,false).actor(lower);
                auto h = lower ? playphraseme::mix(action.from.profile,action.to.profile,action.phase)
                               : playphraseme::mix(action.from.crown,action.to.crown,action.phase);
                ribs::Enamel::light(cel,h,lower,action.from.farLight);
                kvakva::Layer identity(ctx);
                cairo_identity_matrix(ctx);
                cairo_set_source_surface(ctx,cel.surface,0,0);
                cairo_paint(ctx);
            }
        }
        print.check();
        return print;
    }

    playphraseme::Sheet& draw(const playphraseme::Cue& cue) {
        return project(cue,ribs::View::film);
    }
};
} // namespace assignment
