#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace split {
using playphraseme::Point;
using playphraseme::Cue;
using playphraseme::normal;
using playphraseme::mix;

constexpr int begin=6517, length=180;
using Path=std::vector<Point>;
struct Tracing {
    std::uint16_t role;
    Path path;
};
struct Shaft {
    std::array<Point,23> axis;
    std::array<double,23> r;
};
using Digit=std::array<Point,13>;
struct Hand {
    Point palm;
    std::array<Digit,3> fingers;
};
struct Pose {
    int key;
    std::array<Point,4> torso;
    std::array<Shaft,8> bones;
    std::array<Hand,4> hands;
    Point thumb;
    std::vector<Tracing> outlines;
};
struct Exposure {
    unsigned pose;
    double xx,xy,x0,yx,yy,y0;
    Point operator()(Point p)const{return {xx*p.x+xy*p.y+x0,yx*p.x+yy*p.y+y0};}
};

// Only drawing-plane control points enter this book. The negative,
// threshold selections and photographs are never projection inputs.
class Book {
    std::array<Pose,41> poses{};
    std::array<Exposure,length> exposures{};
    struct Reader {
        std::ifstream stream;
        std::uint64_t hash=14695981039346656037ULL;
        explicit Reader(const std::string& path):stream(path,std::ios::binary) {}
        std::uint8_t byte() {
            const int b=stream.get();
            if(b==EOF)throw std::runtime_error("Missing or short split book");
            hash=(hash^b)*1099511628211ULL;
            return b;
        }
        std::uint16_t natural(){auto a=byte();return a+256u*byte();}
        double fixed(){return std::int16_t(natural())/64.;}
        double fine(){return std::int16_t(natural())/16384.;}
        Point point(){return {fixed(),fixed()};}
    };
public:
    Book() {
        const char *work=std::getenv("WORK"), *file=std::getenv("PLAYPHRASEME_SPLIT");
        if(!work && !file)throw std::runtime_error("Set WORK for the split");
        Reader in(file?std::string(file):std::string(work)+"/w26-study/split.bin");
        for(char c:std::string("SPLIT026"))
            if(in.byte()!=c)throw std::runtime_error("Invalid split book");
        for(auto& e:exposures) {
            e={in.natural(),in.fine(),in.fine(),in.fixed(),in.fine(),in.fine(),in.fixed()};
            if(e.pose>=poses.size())throw std::runtime_error("Bad split registration");
        }
        for(auto& p:poses) {
            p.key=in.natural();
            for(auto& q:p.torso)q=in.point();
            for(auto& s:p.bones)
                for(unsigned j=0;j<s.r.size();++j){s.axis[j]=in.point();s.r[j]=in.fixed();}
            for(auto& h:p.hands) {
                h.palm=in.point();
                for(auto& finger:h.fingers)for(auto& q:finger)q=in.point();
            }
            p.thumb=in.point();
            const unsigned count=in.natural();
            if(count>200)throw std::runtime_error("Too many split paths");
            for(unsigned j=0;j<count;++j) {
                Tracing tr{in.natural(),Path(in.natural())};
                for(auto& q:tr.path)q=in.point();
                p.outlines.push_back(std::move(tr));
            }
        }
        if(in.stream.peek()!=EOF || in.hash!=0x027cc565ba875b35ULL)
            throw std::runtime_error("Unexpected split measurements");
    }
    const Exposure& at(int index) const {return exposures[std::clamp(index,0,length-1)];}
    const Pose& pose(int index)const{return poses[at(index).pose];}
};

inline double mag(Point p){return std::hypot(p.x,p.y);}
inline double cross(Point a,Point b){return a.x*b.y-a.y*b.x;}
inline double innerProduct(Point a,Point b){return a.x*b.x+a.y*b.y;}
inline Point rotate(Point a,double angle){
    const auto s=std::sin(angle),c=std::cos(angle);
    return {a.x*c-a.y*s,a.x*s+a.y*c};
}
inline Point arc(Point a,Point b,double u){
    // A curling digit keeps its length as the palm turns over.
    auto angle=std::atan2(cross(a,b),innerProduct(a,b));
    return rotate(a,angle*u)*((1-u)+u*mag(b)/std::max(1e-7,mag(a)));
}

class Motion {
    const Book& data;
    int left;
    static double component(double a,double b,double c,double d,double t) {
        auto tangent=[](double x,double y){return x*y<=0?0.:2*x*y/(x+y);};
        double v=b-a,w=c-b,z=d-c;
        return b+w*t*t*(3-2*t)+t*(1-t)*((1-t)*tangent(v,w)-t*tangent(w,z));
    }
public:
    double t;
    const Pose& a;
    const Pose& b;
    Motion(const Book& book,Cue cue):data(book),left(cue.drawing-begin),
        t(cue.held||left==length-1?0.:cue.phase()),a(book.pose(left)),b(book.pose(left+1)){
        if(left<0||left>=length)throw std::out_of_range("Split interval");
    }
    // The plate continues to move under held drawings. Never add a
    // second change of camera position to the independently read actor.
    template<class Part>
    Point at(Part select)const{
        auto get=[&](int i){return data.at(i)(select(data.pose(i)));};
        auto p=get(left);
        if(t==0)return p;
        auto l=get(left-1),q=get(left+1),r=get(left+2);
        return {component(l.x,p.x,q.x,r.x,t),component(l.y,p.y,q.y,r.y,t)};
    }
    Point body(unsigned j)const{
        return at([&](const Pose& p){return p.torso[j];});
    }
    Point joint(unsigned j,int knot)const{
        return at([&](const Pose& p){return p.bones[j].axis[knot];});
    }
    double blend(double x,double y)const{return x+(y-x)*t;}
    Point transform(int side,Point p)const{return data.at(left+side)(p);}
};
} // namespace split
