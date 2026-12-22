#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/percussion/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "gesture.hpp"
#include "lighting.hpp"

namespace first_strikes {
using namespace playphraseme;
constexpr uint64_t bookIdentity = 0xd5eb71f3e6843933ULL;
enum class View { Print, Flat, Set, Player, Partner };

class Player {
    percussion::Stage stage;
    Score score;
    Sheet print;
    View view;
    Light light;
    cairo_t* ctx;
    std::vector<Knot> deformed;

    void path(const Line& stroke, const Gesture& action) {
        const auto& knots=stroke.knots;
        const auto* v=&knots;
        if(!action.anchored) {
            deformed.clear();
            for(const auto& k:knots) {
                auto shift=action.displacement(k.point);
                deformed.push_back({k.in+shift,k.point+shift,k.out+shift});
            }
            v=&deformed;
        }
        auto last=v->back();
        cairo_move_to(ctx,last.point.x,last.point.y);
        for(const auto& k:*v) {
            cairo_curve_to(ctx,last.out.x,last.out.y,k.in.x,k.in.y,k.point.x,k.point.y);
            last=k;
        }
        cairo_close_path(ctx);
    }

    void ivory(Point center,bool upper,Point offset,int drawing) {
        double left,top,right,bottom;
        cairo_fill_extents(ctx,&left,&top,&right,&bottom);
        cairo_push_group_with_content(ctx,CAIRO_CONTENT_ALPHA);
        cairo_set_source_rgba(ctx,1.,1.,1.,1.);
        cairo_fill(ctx);
        auto* pattern=cairo_pop_group(ctx);
        cairo_surface_t* surface=nullptr;
        if (cairo_pattern_get_surface(pattern,&surface)!=CAIRO_STATUS_SUCCESS) {
            cairo_pattern_destroy(pattern);
            throw std::runtime_error("Unable to shade enamel");
        }
        light.shade(print,center,upper,drawing,surface,
                    left+offset.x,top+offset.y,right+offset.x,bottom+offset.y);
        cairo_pattern_destroy(pattern);
    }

    void actor(const std::vector<Line>& lines,const Gesture& action,Point head,bool upper,int drawing) {
        Layer layer(ctx);
        cairo_translate(ctx,action.offset.x,action.offset.y);
        // The arm crossing above the braced hand has a heavier outline.
        // Its inner wrist mark is a separate stroke on top of the hand.
        bool interlocked=!upper && (drawing==5419 || drawing==5420);
        cairo_set_fill_rule(ctx,CAIRO_FILL_RULE_WINDING);
        cairo_set_line_join(ctx,CAIRO_LINE_JOIN_ROUND);
        for(auto material:{Cavity,Ivory,Action}) {
            cairo_new_path(ctx);
            for(const auto& line:lines)
                if(line.material==material)path(line,action);
            if(view==View::Print)cairo_set_source_rgb(ctx,10./255.,8./255.,32./255.);
            else cairo_set_source_rgb(ctx,.04,.04,.04);
            if(material==Ivory) {
                // The measured edge belongs to the inner enamel. Grow ink
                // outwards, covering its inner half with the drawing.
                cairo_set_line_width(ctx,interlocked ? 3.78 : 3.29);
                cairo_stroke_preserve(ctx);
                if(view==View::Print) {
                    ivory(head+action.offset+action.displacement(head),upper,action.offset,drawing);
                    continue;
                }
                cairo_set_source_rgb(ctx,.91,.91,.91);
            }
            cairo_fill(ctx);
        }
    }
public:
    explicit Player(int height, View how=View::Print)
      :score(bookIdentity),print(height*61/45,height),view(how),light(height),ctx(print.ctx) {
        cairo_scale(ctx,height/360.,height/360.);
    }

    Sheet& draw(const Cue& cue) {
        score.validate(cue);
        if(view==View::Set || view==View::Print)stage.paint(ctx,cue);
        else {
            cairo_set_source_rgb(ctx,.44,.44,.44);
            cairo_paint(ctx);
        }
        if(view==View::Set)return print;
        const int d=cue.drawing;
        const double t=cue.phase();
        // The two thigh bones change ownership at one cut in the drawing,
        // never halfway through the last held grip.
        const bool alternate=t>.5 && d!=5417;
        const auto& a=score.get(d+int(alternate));
        const auto& b=score.get(d+int(!alternate));
        const double phase=d==5417?0.:(alternate?1.-t:t);
        Gesture lower(a,b,phase,false,d);
        Gesture upper(a,b,phase,true,d);
        if(view==View::Print) {
            // Only the very short cast shadows at the points of support.
            // The illuminated grass belongs to the fixed percussion yard.
            Brush brush(ctx);
            const Point ground=lower.offset;
            const Point body=upper.offset;
            for(Point foot : {a.player[AnkleL],a.player[AnkleR]})
                brush.halo({foot.x+body.x,foot.y+body.y+6.},43.,4.1,0x0a0820,.44);
            for(int j : {4,5}) {
                Point p=a.partner[j];
                brush.halo({p.x+ground.x+13.,(j==4?317.:331.)+ground.y},42.,4.,0x0a0820,.38);
            }
            for(int j : {6,7}) {
                Point p=a.partner[j]+ground;
                brush.halo({p.x+31.,p.y+3.},50.,4.,0x0a0820,.4);
            }
        }
        if(view!=View::Player)actor(score.cel(std::min(a.pose,5425)).lower,lower,a.partner[0],false,a.pose);
        if(view!=View::Partner)actor(score.cel(a.pose).upper,upper,a.player[Head],true,a.pose);
        print.check();
        return print;
    }
};
} // namespace first_strikes
namespace assignment {using Player=first_strikes::Player;}
