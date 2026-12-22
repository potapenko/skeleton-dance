#pragma once
#include "survey.hpp"

namespace call_and_hide {
inline int turn(int n) {
    if(n<3069 || n>=3197 || (n>=3125&&n<3145))return 0;
    if(n<3082)return 3069;
    if(n>=3103 && n<=3105)return 3103;
    if(n>=3117 && n<=3119)return 3117;
    if(n>=3149 && n<3178)return 3149;
    return std::min(n,3182);
}

// Bind the visible contours to the joints on the two adjacent drawings.
// Interpolate each link in its own rotating frame. A point near a shared
// endpoint follows the endpoint rather than swinging around a remote hip.
struct Reach {
    struct Link {
        Point root,dir,delta,tipDelta;
        double radius;
        void influence(Point p,double time,Point& sum,double& weight) const {
            const auto axis=dir+(tipDelta-delta)*time;
            const auto v=p-root-delta*time;
            const double length2=axis.x*axis.x+axis.y*axis.y;
            const double t=unit((v.x*axis.x+v.y*axis.y)/std::max(length2,.5));
            const Point q=v-axis*t;
            const double r=(q.x*q.x+q.y*q.y)/(radius*radius);
            const double w=1./((.7+r)*(.7+r));
            auto rate=tipDelta-delta;
            const double omega=(axis.x*rate.y-axis.y*rate.x)/(length2+.3*radius*radius);
            const Point twist=Point{-q.y,q.x}*(omega/(1.+r));
            sum=sum+(mix(delta,tipDelta,t)+twist)*w;
            weight+=w;
        }
    };
    const Solo& base;
    std::vector<Link> links;
    Point skull{},shift{};
    double scale=1,offset=0;
    int n;
    Reach(const Solo& source,const Solo& target,double u,int key):base(source),n(key) {
        if(key==3124 && &source==&target){offset=2*u;return;}
        if(!u || &source==&target)return;
        auto valid=[](Point p){return p.x>=0 && p.y>=0;};
        const auto& a=source.joint;
        const auto& d=target.joint;
        if(source.crown>0 && target.crown>0) {
            skull=a[0];
            shift=(d[0]-skull)*u;
            scale=lerp(1.,target.crown/source.crown,u);
        }
        auto link=[&](int j,int k,double radius) {
            if(!valid(a[j]) || !valid(a[k]) || !valid(d[j]) || !valid(d[k]))return;
            auto s=a[k]-a[j];
            if((k==4 || k==6) && std::hypot(d[k].x-a[k].x,d[k].y-a[k].y)>65)return;
            if(std::hypot(s.x,s.y)<.1)return;
            links.push_back({a[j],s,(d[j]-a[j])*u,(d[k]-a[k])*u,radius});
        };
        link(0,1,12);link(1,2,11);
        for(int i:{3,5}){link(1,i,5);link(i,i+1,5);}
        for(int i:{7,10}){link(2,i,6);link(i,i+1,5);link(i+1,i+2,7);}
        // As the pelvis and shins pass behind the cap, continue their
        // downward travel on the visible part of the same foot.
        if(key==3122 || key==3123 || key==3124)
            for(int i:{9,12})
                links.push_back({a[i],{0,1},(d[i]-a[i])*u,(d[i]-a[i])*u,8.});
    }
    Point operator()(Point p) const {
        if(offset)return p+Point{0,offset};
        if(links.empty())return p;
        if(n>=3145) {
            // The elbow is still tucked against the side of the slab.
            return p+shift*(1-range(p.y,120,146));
        }
        // A single displacement can fold a contour over itself when a
        // knee crosses the shin. Follow the moving guides in short steps.
        Point moved=p;
        constexpr int steps=10;
        for(int j=0;j<steps;++j) {
            Point sum{0,0};
            double weight=0;
            for(const auto& link:links)link.influence(moved,double(j)/steps,sum,weight);
            Point delta=sum*(1./std::max(1.e-8,weight));
            if(skull.x>0) {
                const double a=std::hypot(p.x-skull.x,p.y-skull.y);
                delta=mix(delta,shift+(p-skull)*(scale-1.),1.-range(a,base.crown*.91,base.crown*1.48));
            }
            moved=moved+delta*(1./steps);
        }
        if(n>=3113 && n<=3124 && p.y>84 && p.x<264) {
            // Continue into the occluder. The cut at the lip cannot
            // follow a toe as it rolls away from vertical.
            moved.y=lerp(moved.y,std::max(p.y+.4,moved.y),range(p.y,84,96));
        }
        return moved;
    }
};
struct Dancer : Pen {
    bool flat;
    Color pen;
    explicit Dancer(cairo_t* ctx,bool pencil):Pen(ctx),flat(pencil),pen(pencil?0x141414:0x120e27){}
    void trace(const DrawingPaths& paths,const Reach& rig) {
        Line curve;
        for(const auto& line:paths) {
            curve.clear();
            for(Point p:line)curve.push_back(rig(p));
            contour(curve);
        }
    }
    void hand(const Cue& cue) {
        if(cue.drawing<3146)return;
        double f=cue.pose();
        const double squeeze=range(f,3177,3180);
        Point shift{.65*squeeze,.27*squeeze};
        Layer keep(c);
        this->shift(shift.x,shift.y);
        // Four unequal ends. First a narrow edge-on reading, then
        // knuckles curling toward the front of the stone.
        const double h=track(f,{{3146,93.5},{3147,85.2},{3148,91.3},{3149,91.7}});
        const double open=range(f,3147,3149);
        const double close=range(f,3147.9,3149);
        const double rim=lerp(97.8,100.4,close);
        const double width=track(f,{{3146,.5},{3147,.83},{3148,2.08},{3149,2.15}});
        auto bent=[&](double x,double y,double end,double lift) {
            double start=lerp(x,x-4,open);
            m({start,lerp(98.,y+3.6,open)});
            b({start+open,y+2},{x-.7,y+.1},{x,y});
            b({x+1,y},{end-.35,rim-lift-2},{end,rim-lift});
        };
        auto grip=[&]{
            bent(246.4,h+3.3,lerp(245.,248.6,open),2.4);
            bent(240.6,h+1.25,lerp(241.,242.5,open),.75);
            double left=lerp(231.,227.4,open);
            double y=h+lerp(2.6,.9,open);
            m({lerp(231.,224.8,open),rim-.12});
            b({left-.8,y+3.1},{left-.2,y},{left,y});
            b({left+open,y},{230.1,lerp(96.,95.1,open)},{231.1,lerp(96.8,95.5,open)});
            b({233.,lerp(96.7,94.8,open)},{234.4,h},{235.,h});
            b({235.6,h},{235.1,rim-2.6},{234.7,rim+.2});
        };
        grip();stroke(width+2.55,pen);
        grip();stroke(width,flat?0xd6d6d6:0xffedc7);
        // The three forward digits overlap the roots behind them.
        if(close>0) {
            lineTo({236.2,93.1},{236.3,99.5},1.04,pen,close);
            lineTo({242.5,93.8},{244,98.5},1.06,pen,close);
        }
    }
    void draw(const Survey& survey,const Cue& cue) {
        int a=turn(cue.drawing),b=cue.held?a:turn(cue.drawing+1);
        if(!a)return;
        double u=a==b?0:cue.phase();
        // At a change of topology switch the occlusion in the moving
        // coordinate system. There is never a crossfade of two bodies.
        bool later=b && u>0 && (u>.5 || (a>=3145&&a<3149));
        // The tucked foot crosses behind the forward shin on this half step.
        if(a==3086 && u==.5)later=true;
        if(a>=3112 && a<=3124)later=false;
        int key=later?b:a;
        const Solo& body=survey.solos.at(key);
        const Solo& next=survey.solos.at(later?a:b?b:a);
        Reach rig(body,next,later?1-u:u,key);
        {
            Layer keep(c);
            if(a>=3112 && a<=3124) {
                // The last visible feet are behind the lip. At the
                // arch they are still to its right and pass in front.
                poly({{0,0},{488,0},{488,360},{263,360},{263,97.1},{207,98.3},{207,360},{0,360}});
                clip();
            }
            if(a>=3145 && a<3179) {
                cairo_rectangle(c,0,0,209.,360);
                clip();
            }
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
            Point head=rig(body.joint[0]);
            if(body.crown==0)head={231,26};
            double depth=std::max(15.,body.crown);
            Gradient ivory(head.x-.41*depth,head.y-.86*depth,head.x+1.55*depth,head.y+5.6*depth);
            ivory.at(0,0xfffae0);
            ivory.at(.27,0xffefc9);
            ivory.at(.63,0xf2dfbc);
            ivory.at(1,0xddc99f);
            trace(body.ink,rig);
            color(pen);
            cairo_set_line_width(c,.91);
            cairo_stroke_preserve(c);
            cairo_fill(c);
            trace(body.bone,rig);
            color(pen);
            cairo_set_line_width(c,std::clamp(1.48+.032*depth,1.72,2.45));
            cairo_stroke_preserve(c);
            if(flat)color(0xd9d9d9);else cairo_set_source(c,ivory.p);
            // Subpixel edge of the observed ivory. The silhouette still
            // owns the surrounding dark line. Avoid closing narrow gaps.
            cairo_fill_preserve(c);
            cairo_set_line_width(c,a==3069?.04:a<=3084?.025:.13);
            cairo_stroke(c);
            if(a==3069) {
                // The planted feet are backlit by grass. Keep their
                // broader edge independent of the openings in the ribs.
                Layer foot(c);
                cairo_rectangle(c,60,327,162,21);clip();
                trace(body.bone,rig);
                cairo_set_line_width(c,.52);
                cairo_stroke(c);
            }
        }
        hand(cue);
    }
};
} // namespace call_and_hide

