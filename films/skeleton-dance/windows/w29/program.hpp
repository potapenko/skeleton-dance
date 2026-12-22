#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "finish.hpp"
#include "handoff.hpp"
#include "isolate.hpp"
#include "open-grave.hpp"

namespace runhome {
using namespace playphraseme;

class Cast : public Brush {
    const Book& book;
    Cue cue;
    Gesture gesture;
    bool flat;
    int visible;
    Color ink() const { return flat?0x151515:0x0a0820; }

    // A knot on a sharp return has a short tangent. On the crown
    // and long shafts use a continuous chord-weighted cubic instead.
    template<typename Map>
    void contour(const Curve& line,Map position) {
        auto n=line.knots.size();
        if(n<3)return;
        auto vertex=[&](size_t index) {return position(line.knots[index%n]);};
        auto tangent=[](Point u,Point v) {
            double a=std::sqrt(length2(u)),d=std::sqrt(length2(v));
            if(a*d<1.e-5)return Point{};
            double cosine=(u.x*v.x+u.y*v.y)/(a*d);
            return (u*(1./a)+v*(1./d))*(range(cosine,-.26,.69)/6.);
        };
        Point u=vertex(n-1),v=vertex(0),w=vertex(1);
        Point out=tangent(v-u,w-v);
        m(v);
        for(size_t i=0;i<n;++i) {
            Point z=vertex(i+2);
            Point enter=tangent(w-v,z-w);
            double side=std::sqrt(length2(w-v));
            b(v+out*side,w-enter*side,w);
            v=w; w=z; out=enter;
        }
        close();
    }
    void shapes(const Lines& group) {
        for(const auto& curve:group) {
            if(visible && curve.owner!=visible)continue;
            contour(curve,[&](Point p){return gesture.point(p);});
        }
    }
    void marks() {
        Dividers(c,gesture,visible,ink()).apply();
        if(gesture.key().key==7237 && (!visible||visible==4)) {
            // This mark survives the full hold. It is weaker than the
            // two sockets and does not break the outside contour.
            round(gesture.point({386.7,144.3}),1.04,ink(),.53);
        }
    }
    // Broken pen trails on the impact. Each set is exposed separately
    // while the five expanding stars travel past the frame edges.
    void trails() {
        auto trail=[&](std::initializer_list<Point> pairs) {
            for(auto i=pairs.begin();i!=pairs.end();i+=2) {
                m(*i); l(i[1]);
            }
        };
        switch(cue.drawing) {
        case 7406:
            trail({{197,86},{199,89},{201,92},{204,98},{232,82},{232,87},
                   {273,94},{276,91},{145,167},{149,167},{153,168},{157,169},
                   {143,218},{148,218},{154,217},{158,216},
                   {310,206},{315,206},{321,207},{326,207},
                   {165,269},{167,266},{156,276},{159,274},{149,282},{151,281}});
            break;
        case 7407:
            trail({{185,54},{187,58},{190,62},{192,66},{195,70},{197,74},
                   {238,61},{238,71},{289,83},{293,78},{296,75},{301,70},
                   {161,107},{165,108},{336,109},{342,107},{119,228},{123,225},
                   {335,207},{341,207},{344,207},{350,207},
                   {327,265},{341,270},{145,283},{149,280},
                   {136,292},{140,289},{129,302},{133,298}});
            break;
        case 7408:
            trail({{366,206},{369,206},{380,207},{403,207},
                   {107,325},{110,322},{114,319},{119,315},{123,311},{126,308}});
            break;
        case 7409:
            trail({{97,341},{100,338},{391,288},{394,289},{399,291},{404,292}});
            break;
        case 7410:
            trail({{43,267},{50,261},{427,307},{438,314}});
            break;
        case 7411:trail({{457,330},{462,333}});break;
        case 7412:trail({{23,16},{31,20}});break;
        default:return;
        }
        stroke(1.15,ink(),.85);
    }
    void punctuation() {
        trails();
        int call=book.exposure(cue.drawing).call;
        if(call) {
            for(auto& path:book.ticks(call))contour(path,[](Point p){return p;});
            fill(ink());
        }
        const auto& stars=book.pose(cue.drawing).impact;
        if(stars.empty())return;
        auto& next=book.pose(cue.drawing+1).impact;
        auto bounds=[](const Curve& star) {
            double x=488,y=360,r=0,s=0;
            for(auto p:star.knots) {
                x=std::min(x,p.x); y=std::min(y,p.y);
                r=std::max(r,p.x); s=std::max(s,p.y);
            }
            return Point{(x+r)/2,(y+s)/2};
        };
        for(auto& star:stars) {
            auto it=std::find_if(next.begin(),next.end(),[&](const Curve& c){
                return !c.hole&&c.owner==star.owner;
            });
            Point delta{};
            if(it!=next.end()) delta=(bounds(*it)-bounds(star))*cue.phase();
            contour(star,[delta](Point p){return p+delta;});
        }
        fill(ink());
    }
public:
    Cast(cairo_t* ctx,const Book& drawings,Cue frame,bool mono,int solo)
        :Brush(ctx),book(drawings),cue(frame),gesture(book,cue),flat(mono),visible(solo){}
    void paintActors() {
        Layer local(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        if(!visible)punctuation();
        auto delta=gesture.shift();
        shift(delta.x,delta.y);
        const auto& pose=gesture.key();
        shapes(pose.ink);
        fill(ink());
        if(pose.key==7401&&cue.step>0) {
            // During first contact the nearer head crosses the brow of
            // the far one. Combining both paths with even-odd fill would
            // punch a triangular opening through their overlap.
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
            const Curve* nearer=nullptr;
            for(auto& curve:pose.bone) {
                if(visible && curve.owner!=visible)continue;
                if(curve.owner==4 && !curve.hole &&
                   std::all_of(curve.knots.begin(),curve.knots.end(),[](Point p){
                       return p.x>280 && p.y<161;
                   }) && std::any_of(curve.knots.begin(),curve.knots.end(),
                                     [](Point p){return p.y<140;})) {
                    nearer=&curve;
                } else if(curve.owner==3 && !curve.hole &&
                          std::any_of(curve.knots.begin(),curve.knots.end(),
                                      [](Point p){return p.y<134;})) {
                    Point travel=gesture.lights().at(2)-pose.head.at(2);
                    contour(curve,[travel](Point p){return p+travel;});
                } else contour(curve,[&](Point p){return gesture.point(p);});
            }
            enamel(pose.key);
            if(nearer) {
                // Keep each vault on its own neck. Nearest-point
                // assignment flips on the leading edge of this fold.
                Point travel=gesture.lights().at(3)-pose.head.at(3);
                contour(*nearer,[travel](Point p){return p+travel;});
                enamel(0);
            }
        } else {
            shapes(pose.bone);
            enamel(pose.key);
        }
        marks();
    }
private:
    void enamel(int key) {
        color(ink());
        cairo_set_line_width(c,2.36);
        cairo_stroke_preserve(c);
        if(flat) {
            fill(0xe4e4e4);
            return;
        }
        // The wrist and its fingers, the upper teeth and the moving
        // jaw share illumination. Build the field only from scene paths.
        double settle=range(cue.pose(),7579,7587);
        Gradient g(197,23,233,358);
        g.at(0,0xfff3d5); g.at(.42,0xffedc6);
        g.at(.72,blend(0xf4deb7,0xffedcc,settle));
        g.at(1,blend(0xddc99f,0xfceac9,settle));
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(g.p,CAIRO_DITHER_GOOD);
#endif
        {
            Layer face(c);
            // A single paint operation per broad wash keeps the jaw,
            // cheek and small teeth on exactly the same light field.
            cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
            fill(0xffffff);
            auto paper=cairo_pop_group(c);
            cairo_set_source(c,g.p); cairo_mask(c,paper);
            for(auto h:gesture.lights()) {
                Gradient shadow(h.x-4,h.y-8,30.);
                shadow.at(0,0xfffbe9,.53*(1.-settle));
                shadow.at(.48,0xfff3d5,.24*(1.-settle));
                shadow.at(.76,0xd39e7f,.11*(1.-settle));
                shadow.at(1.,0xd39e7f,0.);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
                cairo_pattern_set_dither(shadow.p,CAIRO_DITHER_GOOD);
#endif
                Layer patch(c);
                cairo_rectangle(c,h.x-35,h.y-39,62,62); clip();
                cairo_set_source(c,shadow.p); cairo_mask(c,paper);
            }
            if(key==7401) {
                // The passing shadow is transverse to the far skull.
                // Light the visible arch through its own vector fill.
                Point h=gesture.point({269.5,138.8});
                Gradient shade(h.x,h.y,14.5);
                shade.at(0.,0x544258,.65);
                shade.at(.38,0x70586b,.48);
                shade.at(.74,0x977372,.17);
                shade.at(1.,0x977372,0.);
                cairo_matrix_t ellipse;
                cairo_matrix_init(&ellipse,1.,0.,0.,2.15,0.,-1.15*h.y);
                cairo_pattern_set_matrix(shade.p,&ellipse);
                cairo_set_source(c,shade.p); cairo_mask(c,paper);
            }
            // The rim consumes the working alpha sheet. Apply the
            // broad colours before reducing that sheet to its edge.
            const double incidence=.85-.57*settle;
            innerLight(paper,{.63,1.35},0xfffbe3,incidence);
            cairo_pattern_destroy(paper);
        }
    }
};
} // namespace runhome

namespace assignment {
using namespace playphraseme;

class Player {
    procession::Stage stage;
    runhome::Book book;
    Sheet frame;
    Point stop;
public:
    explicit Player(int height):frame(height*61/45,height),
            stop(stage.camera({18989,7588,0,3,false})) {
        cairo_scale(frame.ctx,height/360.,height/360.);
    }

    Sheet& study(Cue cue,const std::string& view) {
        if(cue.drawing<7237||cue.drawing>=7588)
            throw std::out_of_range("Outside the run home");
        bool flat=view=="flat"||view.rfind("solo",0)==0;
        int solo=flat&&view.size()==5?view.back()-'0':0;
        auto c=frame.ctx;
        Layer clean(c);
        if(flat) Brush(c).paint(0x707070);
        else stage.paint(c,cue);
        auto at=stage.camera(cue);
        Point shift{stop.x-at.x,at.y-stop.y};
        bool grave=!solo&&view!="roll"&&cue.drawing>=7575&&shift.x>-292;
        if(grave) {
            Layer ground(c);
            cairo_translate(c,shift.x,shift.y);
            runhome::OpenGrave slab(c,flat);
            slab.base();
            slab.lid();
        }
        if(view!="roll"&&view!="set") {
            Layer actor(c);
            if(cue.drawing>=7584) {
                cairo_rectangle(c,0,0,488,cue.drawing==7587?330.:332+shift.y);
                cairo_clip(c);
            }
            bool joined=cue.drawing>=7432;
            bool draw=!solo||!joined||runhome::isolate(c,runhome::Gesture(book,cue),solo);
            if(draw && cue.drawing==7587) {
                runhome::Handoff held(c,flat);
                held.heads(book.profiles());
                held.stack(book.pose(cue.drawing).bone);
            } else if(draw) runhome::Cast(c,book,cue,flat,joined?0:solo).paintActors();
        }
        if(grave) {
            Layer ground(c);
            cairo_translate(c,shift.x,shift.y);
            runhome::OpenGrave(c,flat).lip();
        }
        frame.check();
        return frame;
    }
    Sheet& draw(const Cue& cue) { return study(cue,"print"); }
};
} // namespace assignment
