#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"
#include <cstdlib>
#include <fstream>
#include <map>
#include <utility>

namespace assignment {
using namespace playphraseme;
using Ring = std::vector<Point>;
using Paths = std::vector<Ring>;

// The only private input is a set of closed drawing curves. Never accept
// a similarly named file from a different assignment or drawing revision.
class Survey {
    std::map<std::pair<int,int>, Paths> paths;
public:
    Survey() {
        const char* file=std::getenv("PLAYPHRASEME_W14");
        if(!file) throw std::runtime_error("Set PLAYPHRASEME_W14 to the throw survey");
        std::ifstream data(file,std::ios::binary|std::ios::ate);
        if(!data || data.tellg()<=8 || data.tellg()>8000000)
            throw std::runtime_error("Missing w14 survey");
        std::vector<unsigned char> bytes(static_cast<size_t>(data.tellg()));
        data.seekg(0);
        data.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
        uint64_t check=14695981039346656037ULL;
        for(unsigned char v:bytes) check=(check^v)*1099511628211ULL;
        if(!data || check!=0xf520a77556a7a073ULL)
            throw std::runtime_error("Different w14 survey, rebuild from the original packet");
        size_t pos=8;
        auto read16=[&](){
            int a=bytes.at(pos++);
            return a+(bytes.at(pos++)<<8);
        };
        auto read32=[&](){
            unsigned a=read16();
            return a+(unsigned(read16())<<16);
        };
        while(pos<bytes.size()){
            int frame=read16(),layer=read16();
            auto &group=paths[{frame,layer}];
            for(unsigned n=read32();n;--n){
                Ring curve(read32());
                for(auto &p:curve) p={int16_t(read16())*.125,int16_t(read16())*.125};
                group.push_back(std::move(curve));
            }
        }
    }
    const Paths& get(int key,int layer) const {
        return paths.at({key,layer});
    }
};

inline double dot2(Point a,Point b){return a.x*b.x+a.y*b.y;}
inline double norm(Point p){return std::sqrt(dot2(p,p));}
inline Point turn(Point p,double a){
    double c=std::cos(a),s=std::sin(a);
    return {c*p.x-s*p.y,s*p.x+c*p.y};
}

struct Painter:Brush {
    const Survey& survey;
    bool flat;
    Painter(cairo_t* ctx,const Survey& s,bool mono):Brush(ctx),survey(s),flat(mono) {}
    Color tone(Color col,Color grey) const {return flat?grey:col;}
    // Shared endpoints, independent incoming and outgoing tangents. Limit
    // each handle by the shorter adjacent span to protect small ink gaps.
    static Point handle(Point u,Point v){
        double a=norm(u),d=norm(v);
        double alignment=dot2(u,v)/std::max(a*d,1e-6);
        return (u+v)*(std::min(a,d)/std::max(.01,a+d)*(.18+.16*alignment));
    }
    void path(const Ring& p){
        size_t n=p.size();
        m(p.front());
        for(size_t j=0;j<n;++j) {
            Point a=p[(j+n-1)%n],q=p[j],r=p[(j+1)%n],s=p[(j+2)%n];
            b(q+handle(q-a,r-q),r-handle(r-q,s-r),r);
        }
        close();
    }
    void trace(int key,int piece){
        for(const Ring& p:survey.get(key,piece))path(p);
    }
    template<class Motion>
    void pose(int key,int piece,const Motion& motion){
        Ring shape;
        for(const Ring& p:survey.get(key,piece)){
            shape.clear();
            for(Point at:p)shape.push_back(motion(at));
            path(shape);
        }
    }
};
}
