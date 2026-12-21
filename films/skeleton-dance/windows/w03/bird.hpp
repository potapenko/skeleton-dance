#pragma once
#include "plumage.hpp"
#include "../../units/owl/feather-light.hpp"
#include "../../units/owl/perch.hpp"

namespace playphraseme::gust {

// Crown tips rotate independently. The narrow front spike sweeps almost
// horizontally before the head turns. The two inside roots do not meet.
struct Crown {
    Point left, notch, part, right;
    double leftBow, rightBow;
};

inline constexpr Crown crowns[]={
    {{227.4,155.7},{233.8,166.6},{261.6,163.5},{266,153.7},4.1,5.2},
    {{224.7,156.2},{232.7,166.1},{261.5,163.7},{266,152.7},4.3,5.2},
    {{221.8,154.1},{228,165.3},{262,164},{267.6,153.8},4.3,5.9},
    {{222.2,153.7},{227.9,164},{261.4,163.5},{270.2,153.6},4.6,5.1},
    {{225.4,151.3},{229.4,164.1},{261.3,164.4},{274.8,154.2},3.9,2.1},
    {{233.1,147.3},{232.6,162.6},{262,163.4},{279.8,155.2},4,2.7},
    {{238.4,147.1},{235.8,162.2},{261.6,164.1},{281,155.3},4.8,2.7},
    {{248.1,150.9},{236.9,162.7},{264,163.8},{286.7,160.6},7.7,1.5},
    {{251.1,154.2},{241.5,162.7},{265.2,165.1},{287.2,159.2},9,1.4},
    {{247.5,147.7},{240.7,157.3},{258.4,159.1},{280.1,156},8.25,1.6},
    {{246.5,144.2},{237,154.1},{263.3,155.5},{279,150.9},6.5,2.2},
    {{251,143.9},{243.3,153.1},{265.8,155.6},{281.1,153.7},7.8,1.4},
    {{250.1,140.1},{246,150.7},{271.2,157.4},{282.4,153},5.5,3.4},
    {{256.3,136.3},{252.1,146.9},{276.4,160.5},{288.3,156.5},5.2,2.1},
    {{256.5,136.1},{253.4,146.3},{275.9,160.6},{287.6,155.9},5.8,1.9},
    {{268.8,127.3},{264,138.1},{291,154.3},{304,148.4},4.2,3.4}
};

// Read the bottom shape separately from the foot contact. On the frontal
// hold the ends overlap. Only on the gust does light divide the free tips.
struct Grip {
    Point l, cleft, low, step, gap, r;
};
inline constexpr Grip grips[]={
    {{230,306},{234,308},{240,317},{251,315},{255,312},{257,307}},
    {{230,308},{235,309},{239,318},{251,315},{255,311},{257,310}},
    {{230,308},{235,309},{239,318},{252,315},{255,311},{256,310}},
    {{231.5,308},{236,309},{240,318.8},{253,315.5},{255,311},{256,310}},
    {{233,310},{239,311},{243,319},{253,317},{258,314},{262,312}},
    {{233,311},{240,312},{246,319.6},{255,318},{261,311},{266,316.6}},
    {{235,310},{243,309},{251,320},{259,314},{262,311},{269,316}},
    {{239.5,312.92},{245.2,308.8},{254.1,320.3},{260,312.7},{264.1,308.6},{271.4,316.7}},
    {{241,312.5},{246,308},{256,320},{261,313.4},{266,309.2},{274,316.6}},
    {{241.8,312.4},{246,310.3},{261.8,324},{264,313.4},{268,310.1},{279,315.1}},
    {{240.4,313.5},{246,311.8},{257.5,320.6},{266,315.2},{269,312.3},{275,317.5}},
    {{243.4,314.1},{249,310.9},{259.7,323.4},{265,313.6},{269,310},{278,312.3}},
    {{243,312},{249,309.8},{261.4,323.6},{265,313},{269.6,310},{279,316.1}},
    {{234.5,311},{246.6,311},{256.6,322.4},{264.2,313.5},{269,310.8},{276.9,316.4}},
    {{242.7,313.2},{249.5,311},{259.9,325.9},{266,315.7},{270.2,311.8},{277.1,318.5}},
    {{241,313},{247.6,310.4},{258,324.3},{264,316},{269,312},{275,317.6}}
};

struct Plumage : Brush {
    const Performance& p;
    const owl::Direction& style;
    owl::Bird& base;
    static constexpr Color pigment=0x0a081e;
    Plumage(cairo_t* cr,const Performance& performance,owl::Bird& bird):
        Brush(cr),p(performance),style(bird.style),base(bird){}

    void grip() {
        // At the turn the projection below the wood narrows by about one
        // camera unit on each side. Its attachment stays put. Preserve the
        // same two creases even on the first fraction of the first push.
        if(p.a<=Rest && (p.b<=Rest || p.u==0.)) {
            Layer hold(c);
            double settle=track(p.cue.pose(),{{643,0},{644,.48},{645,.48},{646,1}});
            cairo_matrix_t seat{1.-.054*settle,0,.025*settle,1.+.027*settle,0,0};
            shift(244,291);cairo_transform(c,&seat);shift(-244,-291);
            base.feet();
            return;
        }
        const Grip& a=grips[p.a];
        const Grip& z=grips[p.b];
        auto at=[&](Point Grip::*field){return p.at(a.*field,z.*field);};
        const Point lobe=at(&Grip::l),cleft=at(&Grip::cleft),low=at(&Grip::low);
        const Point step=at(&Grip::step),gap=at(&Grip::gap),outer=at(&Grip::r);
        double s=unit((outer.x-258.)/14.);
        // At the rest boundary a single rounded surface separates into
        // several free ends. The two inside bends open last.
        double open=p.at(p.a==Rest?0.:1.,p.b==Rest?0.:1.);
        auto q=[&](Point atRest,Point inWind){return mix(atRest,inWind,open);};
        move(227,278);line(227,291);
        b(q({227,300},{228+s*4.1,299}),q({227.1,306},lobe-Point{5.5,2}),
          q({229,309},lobe-Point{3,1}));
        b(q({230.1,310.3},lobe+Point{-.6,1.6}),q({232.8,310.8},cleft-Point{1.4,0}),
          q({235,310.5},cleft));
        b(q({235,314.7},cleft+Point{1,1.3}),q({236.1,317.9},low-Point{5.4,1.3}),
          q({239.6,318.3},low-Point{2.3,.2}));
        b(q({241.7,318.8},low+Point{.6,1.1}),q({244.4,317},low+Point{5.,-.8}),
          q({246.5,316},low+Point{5.6,-2}));
        b(q({248,315.8},low+Point{5.7,-3.3}),q({250.1,315.7},step+Point{.4,1.3}),
          q({251.4,315.3},step));
        b(q({253.7,314.9},step+Point{1.,-.14}),q({255,313.8},gap-Point{.8,.25}),
          q({255.7,311.5},gap));
        b(q({256.6,311.5},gap+Point{1,1}),q({257.6,311.2},outer-Point{4.1,-.1}),
          q({258.7,310.6},outer));
        b(q({260,309.5},outer+Point{4.8,.15}),q({260.4,308.8},outer+Point{5,-2}),
          q({260.5,307.2},outer+Point{4.6,-4.6}));
        double tuck=p.at(p.a==Sweep?1.:0.,p.b==Sweep?1.:0.);
        b(q({260.5,298},{outer.x+4.-2.1*tuck,305}),q({260,291},{262+9*s-tuck,296}),{260,279});
        close();fill(pigment);
        if(style.flat)return;
        Point crease=lobe-Point{2.15,4.1};
        m(q({232.1,305.4},crease));
        b(q({234,310.3},crease+Point{.9,3.3}),q({238.8,312.5},cleft-Point{1.7,.1}),
          q({241.6,309.5},cleft-Point{.2,2.4}));
        stroke(.85,0x2d2854);
        m(q({251,309.4},gap-Point{4.4,2.1}));
        b(q({254,309.5},gap-Point{1.1,2}),q({255.2,301.2},mix(gap,{256.,294.},.49)),{256,294});
        stroke(.84,0x423051);
    }
    // If a vane is only exposed in one of two poses its counterpart lives
    // on a smooth cubic. Subdivide that cubic at the new station. Applying
    // the whole shoulder curvature to each half would grow a second hook.
    struct Arc {
        Point start,a,b,end;
        Point point(double u)const{
            double s=1-u;
            return start*(s*s*s)+a*(3*s*s*u)+b*(3*s*u*u)+end*(u*u*u);
        }
        Point slope(double u)const{
            double s=1-u;
            return (a-start)*(s*s)+(b-a)*(2*s*u)+(end-b)*(u*u);
        }
        Arc span(double x,double y)const{
            Point first=point(x),last=point(y);
            return {first,first+slope(x)*(y-x),last-slope(y)*(y-x),last};
        }
    };

    struct Section {
        Arc arc;
        double depth,fall;
        Point tip;
    };
    static Section sample(const Edge& e,int begin,int i,int side) {
        auto it=std::lower_bound(e.begin(),e.end(),i,[](Vane v,int k){return v.shaft<k;});
        const Vane& prev=it[-1];
        Point last=prev.root(side);
        Point tip=it->tip();
        Point v=tip-last;
        double f=unit((it->depth-4.)/5.);
        double round=range(it->depth,3.,6.);
        Point shift{side*it->bow,f*std::clamp(1.2-.24*v.y,-1.25,2.4)};
        Point a0=last+v*.32+shift,a1=tip-v*.31+shift;
        if(last.y<179 && v.y>13) {
            a0.x+=side*(side>0?4.6:1.8);
            a0.y-=std::min(1.8,.1*v.y);
        }
        Arc leading{last,a0,a1,tip-Point{side*.67*round,.13*round}};
        auto phase=[&](int k){return double(k-prev.shaft)/(it->shaft-prev.shaft);};
        Arc arc=leading.span(phase(begin),phase(i));
        if(it->shaft==i)return {arc,it->depth,it->fall,tip};
        return {arc,0.,0.,arc.end};
    }

    void edge(int side) {
        const bool right=side>0;
        const Edge& start=right ? fringe(p.a) : breast(p.a);
        const Edge& end=p.u==0. ? start : (right ? fringe(p.b) : breast(p.b));
        Point last=p.at(start.front().tip(),end.front().tip());
        m(last);
        Point previousLag{0,0};
        int begin=0;
        auto a=start.begin()+1,z=end.begin()+1;
        while (a!=start.end() && z!=end.end()) {
            int i=std::min(a->shaft,z->shaft);
            auto from=sample(start,begin,i,side);
            auto to=sample(end,begin,i,side);
            if(a->shaft==i)++a;
            if(z->shaft==i)++z;
            begin=i;
            Point q=p.at(from.tip,to.tip);
            double depth=p.at(from.depth,to.depth),fall=p.at(from.fall,to.fall);
            Point lag{0,0};
            if (style.dynamics && depth>.05 && p.u) {
                auto shaft=owl::Shaft::follow(p.cue,right,i,from.tip,to.tip,q,depth);
                lag=(shaft.tip-q)*(unit(.16*depth)*.58);
                q=q+lag;
            }
            b(p.at(from.arc.a,to.arc.a)+previousLag,
              p.at(from.arc.b,to.arc.b)+lag,p.at(from.arc.end,to.arc.end)+lag);
            previousLag=lag;
            last=q;
            if (depth>0.) {
                Point back=q+Point{-side*depth,fall};
                double lift=p.at(range(from.depth,3.,6.),range(to.depth,3.,6.));
                if(lift>0.) {
                    b(q+Point{side*.63*lift,-.35*lift},q+Point{side*.81*lift,.33*lift},
                      q+Point{.12*side*lift,.84*lift});
                }
                b(q+Point{-side*depth*.24,.12+1.28*lift+.4*fall},
                  mix(q,back,.66)+Point{0,.64*lift+.84*unit((depth-4.)/5.)},back);
                last=back;
            }
        }
        double loose=p.at(p.a>Rest?1.:0.,p.b>Rest?1.:0.);
        b(last+Point{-side*1.8,1.4},{246+side*(15.4+loose),279.1},{246+side*14.,279.});
        l({246.,282.});l({245.-side*2.,171});close();fill(white);
    }

    void head() {
        auto pick=[&](Point Crown::*v){return p.at(crowns[p.a].*v,crowns[p.b].*v);};
        Point t=pick(&Crown::left),v=pick(&Crown::notch);
        Point w=pick(&Crown::part),s=pick(&Crown::right);
        if (p.a<Nearly) {
            // The paired tufts still turn together across the opening
            // three-quarter turn. Pivot the shared crown at its left tip.
            Layer hold(c);
            Point left{227.4,155.7},right{266,153.7};
            double x=(s.x-t.x)/(right.x-left.x);
            double shear=(s.y-t.y-right.y+left.y)/(right.x-left.x);
            cairo_matrix_t m{x,shear,0,1,t.x-x*left.x,t.y-left.y-shear*left.x};
            cairo_transform(c,&m);
            base.horns();
            return;
        }
        Point l=p.at(breast(p.a).front().tip(),breast(p.b).front().tip());
        Point r=p.at(fringe(p.a).front().tip(),fringe(p.b).front().tip());
        double a=p.at(crowns[p.a].leftBow,crowns[p.b].leftBow);
        double z=p.at(crowns[p.a].rightBow,crowns[p.b].rightBow);
        double lean=range(p.cue.pose(),854,856);
        Point h=mix(l,t,.22)+Point{lean*1.3,-2.7};
        if (t.x<232.) h.x-=.6;
        auto temple=[](Pose pose){
            if(pose==Flinch)return 5.65;
            if(pose==Wide||pose==Taller)return 3.8;
            return 0.;
        };
        // The temple bears the thumb before the eyes widen. The light
        // wedge reappears below that contact as the hand lifts away.
        h.x-=p.at(temple(p.a),temple(p.b));
        m(l);
        b(l+Point{1,-3},h+Point{.9,-1.5},h);
        Point ear=mix(t,h,.31);
        b(mix(h,ear,.6)+Point{-a*.77,-.5},ear+Point{-a,-3.3},t);
        b(t+Point{1.8,-.5},mix(t,v,.43)+Point{-2,1},v);
        double rest=p.at(p.a==Rest?1.:0.,p.b==Rest?1.:0.);
        b(mix(v,w,.32)+Point{0,-3.8-1.9*lean-.61*rest},
          mix(v,w,.75)+Point{0,1.7*lean-1.6-.4*rest},w);
        b(mix(w,s,.48)+Point{2,.5},s+Point{-1.4,.6},s);
        // The smooth ear narrows just above the shoulder. The notch
        // disappears when the tip blows sideways.
        Arc earSide{s,s+Point{z,1},mix(s,r,.52)+Point{z,1},r};
        Arc top=earSide.span(0,.78),bottom=earSide.span(.78,1);
        b(mix(top.a,{273.6,155},rest),mix(top.b,{273.4,165},rest),mix(top.end,{270.35,170.6},rest));
        b(mix(bottom.a,{270.8,171.6},rest),mix(bottom.b,{271.2,174.7},rest),r);
        line(246,225);close();fill(white);
        // The narrow far lid sits on the skull, even on the last fraction
        // of the upward turn. Keep the wedge behind its lower corner dark.
        if (lean>0.) {
            double lift=range(p.cue.pose(),864,865);
            Point cheek=mix({216.4,174.1},{229.9,163.7},lift);
            Point brow=mix({227.1,157.7},{238.6,150.8},lift);
            m(cheek);b(cheek+Point{-.6,-7.7},brow+Point{-5.2,6.7},brow);
            line(247,154);line(245,184);line(cheek.x,cheek.y);close();fill(white);
        }
    }
    void paint() {
        grip();
        Layer limit(c);
        cairo_rectangle(c,177,118,158,170);clip();
        double gust=p.at(p.a>Rest?1.:0.,p.b>Rest?1.:0.);
        Gradient wash(lerp(base.bodyX-.38*base.r,226.,gust),lerp(base.crown-3,153.,gust),
                      lerp(base.bodyX+.14*base.r,255.,gust),lerp(base.seat,284.,gust));
        wash.at(0,style.flat?pigment:0x231a38);
        wash.at(.39,style.flat?pigment:0x121027);
        wash.at(.88,pigment);
        wash.at(1,style.flat?pigment:0x17132f);
        // Keep the shared key exactly as it left the preceding camera.
        // Once the face turns, round the shallow wash in fixed print
        // coordinates, inside the original mask and before the rim.
        const bool shared=p.a==Release && p.u==0.;
        if(!shared && !style.flat) owl::featherLight::expose(c,wash,.85);
        silhouette([&]{
            // Pin the undisturbed outer contour to its shared key. The
            // moving strokes continue from the same released stations.
            if(shared) base.outline();
            else {edge(-1);edge(1);head();}
        },wash,{.63,.86},0xffdeb8,style.flat?0.:.66);
    }
};

} // namespace playphraseme::gust
