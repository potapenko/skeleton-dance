#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <string>

namespace panorama {
using namespace playphraseme;
using Loop=std::vector<Point>;
using Outline=std::vector<Loop>;
inline double length(Point v){return std::hypot(v.x,v.y);}

class Paper {
    std::ifstream stream;
    template<class T>T read(){
        T t{};
        if(!stream.read(reinterpret_cast<char*>(&t),sizeof(T)))
            throw std::runtime_error("Short scenery survey");
        return t;
    }
    int count(){
        int n=read<int32_t>();
        if(n<0||n>30000)throw std::runtime_error("Invalid contour size");
        return n;
    }
public:
    Paper(){
        auto root=std::getenv("WORK");
        auto path=std::getenv("PLAYPHRASEME_LAWN");
        if(!path&&!root)throw std::runtime_error("Set WORK to the production directory");
        stream.open(path?std::string(path):std::string(root)+"/lawn-study/survey.bin",std::ios::binary);
        if(!stream)throw std::runtime_error("Missing the common lawn study");
        uint64_t id=14695981039346656037ULL;
        char c;
        while(stream.get(c))id=(id^static_cast<unsigned char>(c))*1099511628211ULL;
        if(!stream.eof()||id!=0xda80051040fa401aULL)
            throw std::runtime_error("Different scenery or camera clock");
        stream.clear();stream.seekg(8);
    }
    Point pan(){return {read<float>(),read<float>()};}
    Outline curves(){
        Outline paths(count());
        for(auto& path:paths) {
            path.resize(count());
            if(path.size()<3)throw std::runtime_error("Empty scenery contour");
            for(auto& p:path)p={read<int16_t>()/16.,read<int16_t>()/16.};
        }
        return paths;
    }
    void finish(){
        if(stream.peek()!=EOF)throw std::runtime_error("Unexpected scenery layer");
    }
};

struct Set {
    enum Band { Horizon, Brushwood, Boughs, Rails, Shadow, Pool,
                Leaves, Tips, Bark, Core, Edge, Blades, Glints, Bands };
    std::array<Outline,Bands> outlines;
    std::array<std::vector<std::pair<double,double>>,Bands> extents;
    static constexpr int first=2554, last=3012;
    std::array<Point,last-first+1> pan;
    Set(){
        Paper data;
        for(auto& p:pan)p=data.pan();
        for(int j=0;j<Bands;++j) {
            outlines[j]=data.curves();
            for(const auto& path:outlines[j]) {
                double l=1973.,r=0.;
                for(Point p:path){l=std::min(l,p.x);r=std::max(r,p.x);}
                extents[j].push_back({l,r});
            }
        }
        data.finish();
    }
    Point camera(const Cue& t)const{
        if(t.drawing<first||t.drawing>last)throw std::out_of_range("Outside the solo pan");
        auto at=[&](int i){return pan[std::clamp(i,first,last)-first];};
        int n=t.drawing;
        if(!t.step||t.held||(n>=2861&&n<=2893))return at(n);
        if(n<2758)return mix(at(n),at(n+1),t.phase());
        auto pos=[&](int i){
            auto p=at(i);
            return Mark{double(i),p.x,p.y};
        };
        return motion(t.pose(),{pos(n-1),pos(n),pos(n+1),pos(n+2)});
    }
};
} // namespace panorama
