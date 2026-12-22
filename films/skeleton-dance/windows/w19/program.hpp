#pragma once

#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "score.hpp"
#include "ivory.hpp"

namespace over_the_head {

class Player {
    procession::Stage stage;
    Score score;
    Sheet paper;
    std::vector<Point> points, tangents;

    static Point handle(Point a, Point b, Point c) {
        auto l=b-a, r=c-b;
        double ll=std::hypot(l.x,l.y), rr=std::hypot(r.x,r.y);
        if (ll<.01 || rr<.01) return {};
        double cosine=(l.x*r.x+l.y*r.y)/(ll*rr);
        // The two sides of a notch must not share a smooth tangent.
        if(cosine<.33) return {};
        return (l*(1/ll)+r*(1/rr))*(std::min(ll,rr)/6.);
    }

    void describe(cairo_t* c, const Contour& curve, double travel) {
        const auto count=curve.knots.size();
        points.resize(count);
        tangents.resize(count);
        for(size_t i=0;i<count;++i)
            points[i]=curve.knots[i].pose(travel);
        for(size_t i=0;i<count;++i)
            tangents[i]=handle(points[(i+count-1)%count],points[i],points[(i+1)%count]);
        cairo_move_to(c,points[0].x,points[0].y);
        for(size_t i=0;i<count;++i) {
            size_t j=(i+1)%count;
            Point a=points[i]+tangents[i], b=points[j]-tangents[j];
            cairo_curve_to(c,a.x,a.y,b.x,b.y,points[j].x,points[j].y);
        }
        cairo_close_path(c);
    }

    void ink(cairo_t* c, Cue cue, int subject, bool lit) {
        // Follow the visible side of each turn with one set of contours.
        // Do not anticipate the strike or the first ankle contact.
        double u=cue.phase();
        bool back=u>.5 && cue.drawing!=4853 && cue.drawing!=4867;
        const auto& page=score.page(cue.drawing+int(back));
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
        cairo_set_tolerance(c,.16);
        for(int layer=0;layer!=2;++layer) {
            cairo_new_path(c);
            for(const auto& loop:page) {
                if(loop.material!=layer || (subject>=0 && loop.subject!=subject)) continue;
                describe(c,loop,u-double(back));
            }
            cairo_set_source_rgb(c,10/255.,8/255.,32/255.);
            if(!layer) {
                cairo_fill(c);
            } else {
                cairo_set_line_width(c,2.58);
                cairo_stroke_preserve(c);
                if(lit) {
                    ivory(c,cue.globalFrame);
                } else {
                    cairo_set_source_rgb(c,.88,.88,.88);
                    cairo_fill(c);
                }
            }
        }
    }

public:
    explicit Player(int height):paper(height*61/45,height) {
        cairo_scale(paper.ctx,height/360.,height/360.);
    }
    Sheet& inspect(Cue cue,const std::string& mode) {
        auto* c=paper.ctx;
        playphraseme::Layer state(c);
        if(mode=="print" || mode=="set") stage.paint(c,cue);
        else {
            cairo_set_source_rgb(c,.39,.39,.39);
            cairo_paint(c);
        }
        int subject=-1;
        constexpr std::array<const char*,5> names{"first","second","third","fourth","grip"};
        for(int i=0;i<5;++i) if(mode==names[i]) subject=i;
        if(mode!="set") ink(c,cue,subject,mode=="print");
        paper.check();
        return paper;
    }
    Sheet& draw(const Cue& cue) {return inspect(cue,"print");}
};

} // namespace over_the_head

namespace assignment {using Player=over_the_head::Player;}
