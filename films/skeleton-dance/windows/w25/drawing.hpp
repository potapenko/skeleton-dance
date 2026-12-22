#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"
#include <map>

namespace fiddle {
using namespace playphraseme;

enum class Dye { bone, face, socket, coat, pad, point, tongue, bow, ink };
enum class Cast { player, cat, bow };
enum Depth {
    farArm=10, haunch=20, leg=30, foot=35, spine=40, ribs=50,
    head=60, string=70, hold=80, onTop=85, cheek=90, swing=100,
    strand=110, fingers=120
};

inline double length(Point a) { return std::hypot(a.x,a.y); }
inline Point along(double angle) {return {std::cos(angle*rad),std::sin(angle*rad)};}
inline Point right(Point a) {return {-a.y,a.x};}
struct Plane {
    Point origin{0,0},x{1,0},y{0,1};
    Point operator()(Point p) const {return origin+x*p.x+y*p.y;}
    static Plane at(Point centre,Point local,double angle=0,double sx=1,double sy=1){
        Point a=along(angle)*sx,b=right(along(angle))*sy;
        return {centre-a*local.x-b*local.y,a,b};
    }
};

// One part keeps its identity through a crossing. A ribbon stores a cubic
// axis with four half-widths. Its two edges are evaluated *after* the arm
// turns, so a turning wrist cannot collapse to a thin blended outline.
struct Part {
    Cast cast;
    Dye dye;
    int z;
    double pen;
    bool closed;
    std::vector<Point> v;
    std::array<double,4> width{};
    double start=0,finish=0;
    bool ribbon()const{return width[0]>0;}
    bool same(const Part& b)const {
        return cast==b.cast && dye==b.dye && closed==b.closed &&
            ribbon()==b.ribbon() && v.size()==b.v.size();
    }
};

struct Cel {
    Plane local;
    std::map<int,Part> parts;
    Cast cast=Cast::player;
    int z=0,index=0;
    void group(Cast who,int depth,int id,Plane map={}) {
        cast=who;z=depth;index=id;local=map;
    }
    Part& path(Dye d,double pen,std::initializer_list<Point> v,bool closed=true){
        if(v.size()<4 || (v.size()-1)%3)throw std::logic_error("Unfinished cubic");
        Part part{cast,d,z,pen,closed,{}};
        for(Point p:v)part.v.push_back(local(p));
        auto it=parts.emplace(index++,std::move(part));
        if(!it.second)throw std::logic_error("Duplicate part");
        return it.first->second;
    }
    Part& stroke(double pen,std::initializer_list<Point> v,Dye d=Dye::ink){
        return path(d,pen,v,false);
    }
    Part& oval(Dye d,double pen,Point p,double rx,double ry,double angle=0){
        Point x=along(angle)*rx,y=right(along(angle))*ry;
        Point h=x*.55228475,k=y*.55228475;
        return path(d,pen,{p-x,p-x-k,p-y-h,p-y,p-y+h,p+x-k,p+x,
                            p+x+k,p+y+h,p+y,p+y-h,p-x+k,p-x});
    }
    Part& band(Dye d,double pen,Point a,Point b,Point c,Point e,
               std::array<double,4> widths,double begin=1,double end=1){
        auto& p=path(d,pen,{a,b,c,e});
        p.width=widths;p.start=begin;p.finish=end;
        return p;
    }
    Part& span(Dye d,double pen,Point a,Point b,double radius,double bow=0){
        Point shift=normal(b-a)*bow;
        return band(d,pen,a,mix(a,b,.33)+shift,mix(a,b,.67)+shift,b,
                    {radius,radius,radius,radius});
    }
};

inline Point cubic(Point a,Point b,Point c,Point d,double t){
    double s=1-t;
    return a*(s*s*s)+b*(3*s*s*t)+c*(3*s*t*t)+d*(t*t*t);
}

// The end of a bone spreads along its local normal. A positive cap is
// a rounded tip, a negative one the flared, two-knuckle end of a shaft.
inline void endCap(Brush& b,Point tip,Point tangent,double w,double cap){
    Point n=right(tangent);
    auto p=[&](double f,double u){return tip+tangent*f+n*u;};
    if(cap>=0){
        b.b(p(1.333*cap*w,w),p(1.333*cap*w,-w),p(0,-w));
        return;
    }
    double k=-cap,h=std::max(w+.2,k);
    b.b(p(-w*.87,w+.6),p(-1.16*w,h),p(.19*w,h));
    b.b(p(1.38*w,h),p(1.52*w,.42*h),p(1.18*w,0));
    b.b(p(1.21*w,-.4*h),p(1.78*w,-h),p(.34*w,-h));
    b.b(p(-.63*w,-h),p(-.91*w,-w-1.7),p(0,-w));
}
inline void contour(Brush& b,const Part& p){
    auto& v=p.v;
    if(!p.ribbon()){
        b.m(v[0]);
        for(size_t i=1;i<v.size();i+=3)b.b(v[i],v[i+1],v[i+2]);
        if(p.closed)b.close();
        return;
    }
    Point a=v[0],c=v[1],d=v[2],e=v[3];
    auto& w=p.width;
    int count=std::clamp(int((length(c-a)+length(d-c)+length(e-d))*.6),10,126);
    std::array<Point,127> left{},back{},out{};
    for(int j=0;j<=count;++j){
        double t=double(j)/count,s=1-t;
        Point centre=cubic(a,c,d,e,t);
        Point n=normal((c-a)*(s*s)+(d-c)*(2*s*t)+(e-d)*(t*t));
        double half=w[0]*s*s*s+3*w[1]*t*s*s+3*w[2]*s*t*t+w[3]*t*t*t;
        left[j]=centre+n*half;back[j]=centre-n*half;out[j]={n.y,-n.x};
    }
    b.m(left[0]);
    for(int j=1;j<=count;++j)b.l(left[j]);
    endCap(b,e,out[count],w[3],p.finish);
    for(int j=count-1;j>=0;--j)b.l(back[j]);
    endCap(b,a,out[0]*-1,w[0],p.start);
    b.close();
}

inline int key(int n){
    if(n<6294)return 6277+(n-6277)%4;
    if(n==6370||n==6442||n==6466)return 6370;
    if(n>=6421)n-=96;
    if(n>=6349&&n<=6391)n=6325+(n-6325)%24;
    if(n>=6400&&n<=6402)n-=6;
    if(n>=6319&&n<=6324)return 6319;
    if(n==6306||n==6307)return 6305;
    if(n==6308)return 6304;
    if(n==6310||n==6311)return 6303;
    if(n==6312||n==6313)return 6302;
    return n;
}

inline double inbetween(double u,double a,double b,double c,double d){
    // Non-uniform exposure duration is carried by u. Limit the tangents
    // at a reversal or hold, with no ease at a through position.
    auto slope=[](double l,double r){return l*r>0?2*l*r/(l+r):0.;};
    return lerp(b,c,ease(u))+u*(1-u)*((1-u)*slope(b-a,c-b)-u*slope(c-b,d-c));
}
inline Part animate(int id,const Cel& prev,const Cel& now,const Cel& next,const Cel& after,double t){
    Part p=now.parts.at(id);
    auto compatible=[&](const Cel& cel,const Part& alt)->const Part&{
        auto i=cel.parts.find(id);
        return i!=cel.parts.end()&&i->second.same(p)?i->second:alt;
    };
    auto& to=compatible(next,p);
    if(t==0||&to==&p)return p;
    auto& a=compatible(prev,p);
    auto& d=compatible(after,to);
    for(size_t j=0;j<p.v.size();++j){
        auto& b=p.v[j];
        b={inbetween(t,a.v[j].x,b.x,to.v[j].x,d.v[j].x),
           inbetween(t,a.v[j].y,b.y,to.v[j].y,d.v[j].y)};
    }
    for(int j=0;j<4;++j)p.width[j]=lerp(p.width[j],to.width[j],t);
    p.pen=lerp(p.pen,to.pen,t);
    if(p.start*to.start>0)p.start=lerp(p.start,to.start,t);
    if(p.finish*to.finish>0)p.finish=lerp(p.finish,to.finish,t);
    return p;
}
} // namespace fiddle
