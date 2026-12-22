#pragma once
#include "../../cemetery.hpp"
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

// The private drawing book contains ordered control points, not samples
// of the film. A new reading of the negative requires a new source revision.
namespace dare {
using namespace playphraseme;
using Path = std::vector<Point>;
using Pins = std::map<std::string, Point>;

struct Filament {
    Point root, control, tip;
    double base, middle;
};
struct Cat {
    std::vector<Filament> hairs;
    Path coat;
    std::vector<Path> gaps, eyes, lids, teeth;
    Pins joints;
};

struct Section {
    Point centre;
    double halfWidth;
};
struct Pose {
    std::array<Cat,2> cast;
    std::vector<Section> nose;
};
struct Gust {
    std::array<Point,17> stem;
    std::array<Point,13> high, low;
    Point bud, mate;
    std::array<double,10> overhead;
};
struct Drop {
    Point p;
    double angle, length, first, second;
};
struct Burst {
    std::array<Path,5> stars;
    std::vector<std::pair<Point,Point>> strokes;
};

class Score {
    static std::string readBook() {
        const char* folder=std::getenv("WORK");
        if(!folder || !*folder) throw std::runtime_error("Set WORK to the private production directory");
        std::ifstream file(std::string(folder)+"/w07-study/dare.curves",std::ios::binary);
        if(!file) throw std::runtime_error("Missing w07-study/dare.curves. See the w07 rebuild guide.");
        std::string bytes{std::istreambuf_iterator<char>(file),{}};
        std::uint64_t stamp=14695981039346656037ULL;
        for(unsigned char x:bytes) stamp=(stamp^x)*1099511628211ULL;
        if(stamp!=0x39e127207548f381ULL) throw std::runtime_error("Different w07 drawing book");
        return bytes;
    }
    std::array<int,261> exposure{};
    std::vector<Pose> poses;
public:
    std::array<Gust,16> wind;
    std::array<std::vector<Drop>,12> spray;
    std::array<Burst,5> bursts;

    Score() {
        std::istringstream in(readBook());
        in.exceptions(std::ios::badbit|std::ios::failbit);
        auto count=[&](){int n;in>>n;return n;};
        auto points=[&](auto& v){for(auto& p:v)in>>p.x>>p.y;};
        auto path=[&](){Path p(count());points(p);return p;};
        std::string name;
        in>>name;
        if(name!="dare-2") throw std::runtime_error("Unknown w07 geometry");
        exposure.fill(-1);
        poses.resize(count());
        for(std::size_t i=0;i<poses.size();++i){
            int key=count();
            for(int j=count();j>0;--j){
                int drawing=count();
                auto& at=exposure.at(drawing-1590);
                if(at>=0||drawing<key) throw std::runtime_error("Overlapping cat poses");
                at=int(i);
            }
            for(Cat& cat:poses[i].cast){
                for(int j=count();j>0;--j){
                    in>>name;
                    auto& p=cat.joints[name];
                    in>>p.x>>p.y;
                }
                for(int j=count();j>0;--j){
                    in>>name;
                    if(name=="coat0")cat.coat=path();
                    else if(name.find("gap")==0) cat.gaps.push_back(path());
                    else if(name.find("lid")==0) cat.eyes.push_back(path());
                    else if(name.find("fold")==0) cat.lids.push_back(path());
                    else if(name.find("ivory")==0) cat.teeth.push_back(path());
                    else throw std::runtime_error("Unknown cat part");
                }
                cat.hairs.resize(count());
                for(auto& hair:cat.hairs){
                    in>>hair.root.x>>hair.root.y>>hair.control.x>>hair.control.y
                      >>hair.tip.x>>hair.tip.y>>hair.base>>hair.middle;
                }
                if(cat.coat.empty()||cat.eyes.empty()) throw std::runtime_error("Lost a cat or eye");
            }
            poses[i].nose.resize(count());
            for(auto& s:poses[i].nose)in>>s.centre.x>>s.centre.y>>s.halfWidth;
        }
        for(auto& g:wind){
            points(g.stem);points(g.high);points(g.low);
            in>>g.bud.x>>g.bud.y>>g.mate.x>>g.mate.y;
            for(auto& x:g.overhead) in>>x;
        }
        for(auto& v:spray){
            v.resize(count());
            for(auto& d:v)in>>d.p.x>>d.p.y>>d.angle>>d.length>>d.first>>d.second;
        }
        for(auto& b:bursts){
            for(auto& p:b.stars)p=path();
            b.strokes.resize(count());
            for(auto& s:b.strokes)in>>s.first.x>>s.first.y>>s.second.x>>s.second.y;
        }
    }
    const Pose& operator[](int drawing) const {
        return poses.at(exposure.at(drawing-1590));
    }
};
} // namespace dare
