#pragma once
#include "../../scene.hpp"
#include <cstdlib>
#include <fstream>
#include <string>

namespace answer {
using namespace playphraseme;

enum Material { Fur, Lids, Teeth, Water, Ink };

struct Curve {
    Material paint;
    std::vector<Point> knots;

    // Use separate incoming and outgoing handles. Keep the corner of a
    // lid or a claw sharp even when the adjoining long arcs are smooth.
    template<class Transform>
    void trace(Brush& brush, const Transform& transform) const {
        const int n = int(knots.size());
        auto at = [&](int i) { return transform(knots[(i+n)%n]); };
        auto tangent = [](Point a, Point b, Point c, double len) {
            Point l=b-a, r=c-b;
            const double h=std::hypot(l.x,l.y), k=std::hypot(r.x,r.y);
            if(h<.025 || k<.025)return Point{};
            const double cosine=(l.x*r.x+l.y*r.y)/(h*k);
            const double tension=range(cosine,-.42,.63);
            return (l*(1/h)+r*(1/k))*(std::min(len,1.85*std::min(h,k))*tension/6.);
        };
        Point a=at(-1), b=at(0), c=at(1);
        brush.m(b);
        for(int i=0;i<n;++i){
            Point d=at(i+2);
            double length=std::hypot(c.x-b.x,c.y-b.y);
            brush.b(b+tangent(a,b,c,length),c-tangent(b,c,d,length),c);
            a=b; b=c; c=d;
        }
        brush.close();
    }
};

struct Pose {
    int key=0, split=0;
    Point eye{};
    std::vector<Curve> curves;
    Point join{};
    double radius=0;
    void registerGrip() {
        if(!split)return;
        double top=360,bottom=0;
        for(auto& path:curves)if(path.paint==Fur)
            for(auto p:path.knots)if(std::abs(p.x-split)<1.4){
                top=std::min(p.y,top);bottom=std::max(p.y,bottom);
            }
        if(bottom<top)throw std::runtime_error("Missing grip");
        join={double(split),(top+bottom)*.5};
        radius=(bottom-top)*.5;
    }
};
struct Exposure {
    std::array<int,2> actors{};
    std::vector<Curve> effects;
};

class Reader {
    std::ifstream input;
    uint64_t fingerprint=14695981039346656037ULL;
    static std::string location(){
        if(const char* path=std::getenv("W08_CURVES"))return path;
        if(const char* work=std::getenv("WORK"))return std::string(work)+"/w08-study/answer.curves";
        throw std::runtime_error("Set W08_CURVES to the verified w08 curve file");
    }
public:
    Reader():input(location(),std::ios::binary){
        if(!input || word()!=0x5246 || word()!=0x3830)
            throw std::runtime_error("Missing or incompatible w08 measurements");
    }
    int word(){
        unsigned char b[2];
        if(!input.read(reinterpret_cast<char*>(b),2))
            throw std::runtime_error("Incomplete w08 measurements");
        for(auto v:b)fingerprint=(fingerprint^v)*1099511628211ULL;
        return b[0]+256*b[1];
    }
    double camera(){int v=word();return (v<32768?v:v-65536)/48.;}
    Point point(){return {camera(),camera()};}
    void paths(std::vector<Curve>& result){
        int count=word();
        if(count>512)throw std::runtime_error("Invalid curve count");
        result.reserve(count);
        for(int j=0;j<count;++j){
            int material=word(),n=word();
            if(n<3 || n>5000 || material>Ink)throw std::runtime_error("Invalid contour");
            Curve path{Material(material),{}};
            path.knots.reserve(n);
            for(int k=0;k<n;++k)path.knots.push_back(point());
            result.push_back(std::move(path));
        }
    }
    void finish(){
        if(input.peek()!=std::char_traits<char>::eof() || fingerprint!=0x57ffbbfb0e45b15aULL)
            throw std::runtime_error("Changed private geometry. Rebuild w08 from its verified packet.");
    }
};

struct Drawings {
    std::vector<Pose> poses;
    std::array<Exposure,260> cells;
    Drawings(){
        Reader reader;
        int count=reader.word();
        if(count>520)throw std::runtime_error("Invalid w08 pose count");
        poses.resize(count+1);
        for(int i=1;i<=count;++i){
            auto& pose=poses[i];
            pose.key=reader.word();pose.split=reader.word();pose.eye=reader.point();
            reader.paths(pose.curves);
            pose.registerGrip();
        }
        for(auto& cell:cells){
            for(auto& i:cell.actors){
                i=reader.word();
                if(i>count)throw std::runtime_error("Unlisted w08 pose");
            }
            reader.paths(cell.effects);
        }
        reader.finish();
    }
    const Exposure& at(int drawing) const {return cells.at(std::clamp(drawing-1850,0,259));}
    const Pose& actor(int f,bool right) const {return poses[at(f).actors[right]];}
};
} // namespace answer
