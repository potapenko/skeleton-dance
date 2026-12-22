#pragma once
#include "book.hpp"

namespace quartet {
inline double magnitude(Point v){return std::hypot(v.x,v.y);}
inline double bearing(Point v){return std::atan2(v.y,v.x);}
inline Point turn(Point p,double angle){
    double x=std::cos(angle),y=std::sin(angle);
    return {p.x*x-p.y*y,p.x*y+p.y*x};
}
inline double smallerTurn(double a,double b){return std::remainder(b-a,2*pi);}
inline double slope(double l,double r){return l*r>0?2*l*r/(l+r):0.;}

struct Timing {
    double t;
    // Adjacent original drawings occupy either two or three delivery slots.
    // Estimate derivatives in presentation time, limiting them at a reversal.
    double left, right;
    double sample(double a,double b,double c,double d) const {
        if(!t||b==c)return b;
        double v=c-b;
        return lerp(b,c,ease(t))+t*(1-t)*((1-t)*slope((b-a)*left,v)-t*slope(v,(d-c)*right));
    }
    Point sample(Point a,Point b,Point c,Point d) const {
        return {sample(a.x,b.x,c.x,d.x),sample(a.y,b.y,c.y,d.y)};
    }
};

struct Axis {
    Point root;
    double angle;
    Point local(Point p) const {return turn(p-root,-angle);}
    Point screen(Point p) const {return root+turn(p,angle);}
};

struct Dancer {
    const Book& book;
    Timing clock;
    std::array<Exposure,4> frames;
    const Pose& pose(int k) const {return book.page(frames[k]);}
    int key() const {return pose(clock.t<.5?1:2).key;}
    Point joint(int k,int id) const{return pose(k).joint[id]+frames[k].delta;}
    Point hinge(int id) const {
        return clock.sample(joint(0,id),joint(1,id),joint(2,id),joint(3,id));
    }
    Dancer(const Book& data,const Cue& cue,int j):book(data),clock{cue.phase(),1.,1.}{
        clock.left=double(cue.interval)/book.span(cue.drawing-1);
        clock.right=double(cue.interval)/book.span(cue.drawing+1);
        for(int i=0;i<4;++i)frames[i]=book.at(cue.drawing+i-1,j);
    }

    static int parent(int id){
        if(id<20)return 0;
        if(id<50)return 1;
        if(id<100)return 9;
        const int root=id<150?1:id<200?5:id<250?10:14;
        const int shape=id%50;
        if(shape<2)return root+shape;
        return root+std::min(2,shape-2);
    }
    Axis base(int k,int id) const {
        const auto& p=pose(k);
        int a=parent(id);
        if(a==0){
            auto eye=[&](int n){
                Point sum{};
                auto& outline=p.curves.at(n);
                for(auto v:outline)sum=sum+v;
                return sum*(1./outline.size());
            };
            Point l=eye(1),r=eye(2);
            return {mix(l,r,.5)+frames[k].delta,bearing(r-l)};
        }
        if(id<50){
            auto centre=mix(joint(k,1),joint(k,5),.5);
            return {centre,bearing(joint(k,9)-centre)-pi/2};
        }
        if(a==9||(id%50>=2 && id%50<=4)||id%50>=20)
            return {joint(k,a),0.};
        return {joint(k,a),bearing(joint(k,a+1)-joint(k,a))};
    }
    Axis axis(int id) const {
        Axis a=base(0,id),b=base(1,id),c=base(2,id),d=base(3,id);
        const double angle=smallerTurn(b.angle,c.angle);
        return {clock.sample(a.root,b.root,c.root,d.root),
                b.angle+clock.sample(smallerTurn(b.angle,a.angle),0.,angle,
                                     angle+smallerTurn(c.angle,d.angle))};
    }
    // Individual vertebrae disappear under the moving jaw and pelvis.
    // Change their exposure as a group, keeping both ends on the surfaces
    // that move them. In particular, a short neck is not a stationary neck.
    std::pair<Point,Point> spineEnds(int k,bool neck)const{
        auto const& v=pose(k).curves;
        auto a=frames[k].delta;
        if(neck) return {v.at(0)[42]+a,mix(v.at(23)[0],v.at(23).back(),.5)+a};
        auto const& cage=v.at(20);
        return {cage[30]+a,v.at(50).front()+a};
    }
    Path link(int id)const{
        bool neck=id>=40;
        int closest=clock.t<.5?1:2;
        auto low=neck?40:35;
        if(!pose(closest).curves.count(low))closest=3-closest;
        const auto& v=pose(closest).curves;
        if(!v.count(id))return {};
        auto [x,y]=spineEnds(closest,neck);
        auto [a,b]=spineEnds(1,neck);
        auto [u,vv]=spineEnds(2,neck);
        Point first=mix(a,u,clock.t),last=mix(b,vv,clock.t);
        auto delta=last-first;
        if(delta.y<0.3)return {};
        auto out=v.at(id);
        auto len=std::max(1.,magnitude(y-x));
        for(auto& pt:out){
            auto local=turn(pt+frames[closest].delta-x,-bearing(y-x));
            local.x*=magnitude(delta)/len;
            pt=first+turn(local,bearing(delta));
        }
        return out;
    }
    // A moving arm or leg has to join BOTH of its measured ends. Its bow,
    // thickness and flares live along that link. A free hand or foot turns
    // about the distal joint, with no second copy during a change of pose.
    Path path(int id) const {
        if(id>=35&&id<=43&&clock.t>0.&&frames[1].index!=frames[2].index)
            return link(id);
        const auto& first=pose(1).curves;
        const auto& next=pose(2).curves;
        const auto i=first.find(id),j=next.find(id);
        bool left=i!=first.end(),right=j!=next.end();
        if(clock.t<.5?!left:!right)return {};
        if(clock.t==0.||frames[1].index==frames[2].index){
            Path v=i->second;
            auto delta=clock.sample(frames[0].delta,frames[1].delta,frames[2].delta,frames[3].delta);
            for(auto& p:v)p=p+delta;
            return v;
        }
        const int a=parent(id);
        bool link=id>=100&&id%50<2;
        bool change=!left||!right||i->second.size()!=j->second.size();
        int start=change&&clock.t>=.5?2:1;
        int stop=change?start:2;
        const auto& u=pose(start).curves.at(id);
        const auto& v=pose(stop).curves.at(id);
        Axis r=base(start,id),s=base(stop,id),dest=axis(id);
        double from=0.,to=0.,span=0.;
        if(link){
            from=magnitude(joint(start,a+1)-r.root);
            to=magnitude(joint(stop,a+1)-s.root);
            auto delta=hinge(a+1)-dest.root;
            span=magnitude(delta);
            dest.angle=bearing(delta);
        }
        Path out;
        out.reserve(u.size());
        for(std::size_t k=0;k<u.size();++k){
            Point p=r.local(u[k]+frames[start].delta);
            Point q=s.local(v[k]+frames[stop].delta);
            Point m=mix(p,q,clock.t);
            if(link){
                // A foreshortened thigh can have coincident ends. Stretch
                // each station along the shaft while keeping its measured
                // local bend and flare. Dividing by the projected length
                // would throw a sliver of the knee right across the face.
                const size_t stations=u.size()/2;
                const double station=double(std::min(k,u.size()-1-k))/(stations-1);
                m.x+=station*(span-lerp(from,to,clock.t));
            }
            out.push_back(dest.screen(m));
        }
        return out;
    }
};
} // namespace quartet
