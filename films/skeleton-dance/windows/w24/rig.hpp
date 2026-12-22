#pragma once
#include "book.hpp"
#include <string_view>

namespace laugh {
inline bool begins(std::string_view name,std::string_view head){
    return name.substr(0,head.size())==head;
}

enum Part {
    Back, Ribs, Spine, Hip, LeftArm, RightArm, LeftCollar, RightCollar,
    LeftHand, RightHand, Grip, LeftLeg, RightLeg, LeftFoot, RightFoot, Temple,
    Lining, Cheek, Jaw, Crown, Brow, Crease, Rail, Rim, Mouth, Upper, Lower, Facet, Aperture, Count
};

inline Part role(std::string_view s) {
    if(begins(s,"back-"))return Back;
    if(begins(s,"rib-"))return Ribs;
    if(begins(s,"spine-"))return Spine;
    if(begins(s,"pelvis-"))return Hip;
    if(begins(s,"jaw"))return Jaw;
    if(s=="crown")return Crown;
    if(s=="mouth")return Mouth;
    if(s=="lining")return Lining;
    if(begins(s,"cheek-"))return Cheek;
    if(begins(s,"crease-"))return Crease;
    if(begins(s,"rail-"))return Rail;
    if(begins(s,"rim-"))return Rim;
    if(s=="right-grip")return Grip;
    if(begins(s,"brow-"))return Brow;
    if(begins(s,"upper-")||begins(s,"shared-"))return Upper;
    if(begins(s,"lower-"))return Lower;
    if(begins(s,"facet-"))return Facet;
    if(s=="left-socket"||s=="right-socket"||s=="nose")return Aperture;
    bool right=begins(s,"right-");
    if(!right&&!begins(s,"left-")) throw std::runtime_error("Unknown mark in the laugh");
    s.remove_prefix(right?6:5);
    if(begins(s,"temple-"))return Temple;
    if(begins(s,"collar-"))return right?RightCollar:LeftCollar;
    if(begins(s,"arm-"))return right?RightArm:LeftArm;
    if(begins(s,"leg-")||s=="knee")return right?RightLeg:LeftLeg;
    if(begins(s,"finger-")||begins(s,"palm-"))return right?RightHand:LeftHand;
    if(begins(s,"toe-")||begins(s,"heel-"))return right?RightFoot:LeftFoot;
    throw std::runtime_error("Unknown limb in the laugh");
}

inline double ratio(double f,double lo,double hi){return unit((f-lo)/std::max(.001,hi-lo));}
inline Point arch(Point v,const Bounds& a,const Bounds& b) {
    if(!a.valid()||!b.valid())return v;
    return {b.l+(v.x-a.l)*b.width()/a.width(),b.t+(v.y-a.t)*b.height()/a.height()};
}
inline double length(Point d){return std::hypot(d.x,d.y);}
inline double dot(Point a,Point b){return a.x*b.x+a.y*b.y;}
inline double fraction(Point p,Point a,Point b) {
    return dot(p-a,b-a)/std::max(1.,dot(b-a,b-a));
}
inline double distanceTo(Point p,Point a,Point b){
    return length(p-mix(a,b,unit(fraction(p,a,b))));
}
inline Bounds span(const Bounds& a,const Bounds& b){
    if(!a.valid())return b;
    if(!b.valid())return a;
    return {std::min(a.l,b.l),std::min(a.t,b.t),std::max(a.r,b.r),std::max(a.b,b.b)};
}

// These levels locate elbows and knees on the original grid. Find the shaft
// itself from the measured contour at the bend. For released bones each end
// of a joint has its own position. The two never share an invented pivot.
inline double level(int id,bool leg,bool right){
    auto pick=[&](double elbowL,double elbowR,double kneeL,double kneeR){
        return leg?(right?kneeR:kneeL):(right?elbowR:elbowL);
    };
    switch(id){
    case 5893:return pick(216,215,309,308);
    case 5895:case 5904:return pick(212,209,302,304);
    case 5896:return pick(193,196,298,300);
    case 5906:return pick(223,217,299,278);
    case 5976:return pick(219,216,297,275);
    case 5907:return pick(222,211,291,268);
    case 5908:return pick(220,220,288,243);
    case 5909:return pick(221,224,296,298);
    case 5910:return pick(229,224,307,342);
    case 5911:return pick(244,240,321,389);
    case 5912:return pick(252,247,312,398);
    case 5913:return pick(260,254,314,416);
    case 5914:return pick(271,262,326,438);
    case 5915:return pick(267,262,354,454);
    case 5916:return pick(301,297,390,476);
    case 5917:return pick(324,321,421,505);
    case 5918:return pick(324,321,445,526);
    case 5919:return pick(327,324,480,541);
    case 5920:return pick(328,327,510,565);
    case 5921:return pick(339,330,540,590);
    case 6087:return pick(207,204,299,301);
    case 6089:return pick(189,189,294,294);
    case 6091:return pick(176,173,289,289);
    case 6129:return pick(202,202,293,294);
    case 6130:return pick(225,224,296,296);
    case 6132:return pick(197,186,258,264);
    case 6133:return pick(175,165,235,231);
    case 6135:return pick(197,191,268,264);
    case 6200:return pick(171,164,253,252);
    case 6201:return pick(174,168,277,275);
    case 6202:case 6204:return pick(179,175,289,289);
    case 6212:return pick(168,165,288,288);
    default:return 390;
    }
}

struct Chain {
    Point root,hinge,lower,tip;
    bool split=false;
};

struct Pose {
    struct Denture {
        struct Tooth {Point c; double h;};
        std::vector<Tooth> marks;
        void add(const Stroke& s) {
            const Bounds& b=s.bounds;
            marks.push_back({b.middle(),b.height()});
        }
        void order(){
            std::sort(marks.begin(),marks.end(),[](Tooth p,Tooth q){return p.c.x<q.c.x;});
        }
        struct Section {double x,y,h;};
        Section at(double x)const{
            if(x<=marks.front().c.x)return {0.,marks.front().c.y,marks.front().h};
            for(std::size_t i=1;i<marks.size();++i)if(x<marks[i].c.x){
                const Tooth& a=marks[i-1],&b=marks[i];
                double t=ratio(x,a.c.x,b.c.x);
                return {double(i-1)+t,lerp(a.c.y,b.c.y,t),lerp(a.h,b.h,t)};
            }
            return {double(marks.size()-1),marks.back().c.y,marks.back().h};
        }
        double byIndex(double where)const{
            auto i=std::min(std::size_t(where),marks.size()-1);
            if(i+1==marks.size())return marks.back().c.x;
            return lerp(marks[i].c.x,marks[i+1].c.x,where-double(i));
        }
    };
    Denture upper, lower;
    const DrawingKey& key;
    std::array<Bounds,Count> bounds{};
    std::array<Chain,4> bones{};
    Bounds eyes;
    explicit Pose(const DrawingKey& k):key(k){
        for(const auto& st:k.strokes){
            if(role(st.name)==Upper)upper.add(st);
            if(role(st.name)==Lower)lower.add(st);
            auto& box=bounds[role(st.name)];
            box=span(box,st.bounds);
        }
        upper.order();lower.order();
        eyes=span(k.box("left-socket"),k.box("right-socket"));
        auto& face=bounds[Crown];
        auto& gap=bounds[Mouth];
        auto& chin=bounds[Jaw];
        if(!gap.valid())gap=span(bounds[Upper],bounds[Lower]);
        if(!gap.valid())gap=bounds[Lining];
        if(!chin.valid()){
            chin={gap.l-3,key.box("nose").b-1,gap.r+3,face.b};
        }
        if(!bounds[Upper].valid())bounds[Upper]={gap.l,gap.t,gap.r,gap.t+4.};
        if(!bounds[Lower].valid())bounds[Lower]={gap.l,gap.b-4.,gap.r,gap.b};
        for(int j=0;j<4;++j)bones[j]=limb(j>1,j%2);
    }
    bool scattered()const{return key.id>=6129&&key.id<=6135;}
    bool close()const{return key.id==5929||key.id==5931||key.id==5932;}
    double width()const{return bounds[Crown].width();}
    const Chain& chain(Part p)const{
        return bones.at((p==LeftLeg||p==RightLeg?2:0)+(p==RightArm||p==RightLeg));
    }
    // Central wrist of each stride drawing, before the fingers peel away.
    // A crossing can cut the forearm into two visible arcs. Neither the
    // fingertip nor the cropped edge is the pivot of the forearm.
    bool striding()const{return key.id<=5914||key.id==5976;}
    Point wrist(bool right)const {
        auto pick=[&](double x,double y,double r,double v){return right?Point{r,v}:Point{x,y};};
        switch(key.id) {
        case 5893:return pick(183,261,282,265);
        case 5895:return pick(188,254,276,252);
        case 5904:return pick(186,255,274,252);
        case 5896:return pick(190,243,271,245);
        case 5906:return pick(179,269,294,276);
        case 5976:return pick(175,268,291,272);
        case 5907:return pick(170,280,292,275);
        case 5908:return pick(171,285,294,284);
        case 5909:return pick(165,287,295,286);
        case 5910:return pick(153,310,299,319);
        case 5911:return pick(145,333,311,329);
        case 5912:return pick(143,335,314,340);
        case 5913:return pick(142,361,319,354);
        case 5914:return pick(145,378,320,375);
        default:return {};
        }
    }
    Chain limb(bool leg,bool right)const{
        Part p=leg?(right?RightLeg:LeftLeg):(right?RightArm:LeftArm);
        const Bounds& box=bounds[p];
        if(!box.valid())return {};
        const double y=level(key.id,leg,right);
        const bool separate=scattered()&&key.id!=6133;
        const bool first=key.id>=5906&&key.id<=5915;
        auto pick=[&](double h,bool outer){
            double lo=500,hi=-1;
            for(const auto& s:key.strokes)if(role(s.name)==p){
                const Curve& q=s.lines.front();
                for(std::size_t j=0;j<q.size();++j){
                    Point a=q[j],b=q[(j+1)%q.size()];
                    if((a.y<h)==(b.y<h))continue;
                    double x=lerp(a.x,b.x,(h-a.y)/(b.y-a.y));
                    lo=std::min(lo,x);hi=std::max(hi,x);
                }
            }
            if(hi<lo)return Point{box.middle().x,h};
            double x=(lo+hi)*.5;
            if(hi-lo>17&&outer)x=right?hi-5:lo+5;
            return Point{x,h};
        };
        Point root=pick(box.t+std::min(box.height()*.12,6.),!leg);
        Point end=pick(box.b-std::min(box.height()*.09,4.),false);
        if(!leg&&striding())end=wrist(right);
        if(leg&&first&&bounds[Hip].valid()){
            auto pel=bounds[Hip];
            root={right?pel.r-9:pel.l+9,pel.b-8};
        }
        Point bend=pick(std::min(y,box.b-2.),true);
        if(leg&&first&&y<363){
            bend={right?box.r-5:box.l+5,y};
            if(!right&&key.id==5911)bend={159.,311.};
            if(!right&&key.id==5912)bend={145.,308.};
            if(!right&&key.id==5913)bend={112.,312.};
        }
        if(separate){
            auto low=key.find(std::string(right?"right-":"left-")+(leg?"leg-1":"arm-1"));
            auto high=key.find(std::string(right?"right-":"left-")+(leg?"leg-0":"arm-0"));
            if(low&&high){
                return {root,pick(high->bounds.b-3,true),pick(low->bounds.t+3,true),end,true};
            }
        }
        return {root,bend,bend,end,false};
    }
};
} // namespace laugh
