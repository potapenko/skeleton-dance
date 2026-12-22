#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <string>

namespace landing {
using namespace playphraseme;
using Spline = std::vector<Point>;
struct Facet {
    int actor;
    bool ink;
    std::vector<Spline> boundary;
};
using Cel = std::vector<Facet>;
using Bones = std::array<Point,15>;
using Pair = std::array<Bones,2>;

struct Anchor {
    int drawing{},frame{},key{};
    Point shift{};
    bool exchange{};
    Pair actors{};
};

class Book {
    std::array<Anchor,255> anchors;
    std::array<Cel,255> poses;
    std::ifstream stream;
    template<class T> T get() {
        T v;
        if(!stream.read(reinterpret_cast<char*>(&v),sizeof(T)))
            throw std::runtime_error("Incomplete landing measurements");
        return v;
    }
    int number() {return get<uint16_t>();}
    Point point(){return {get<int16_t>()/64.,get<int16_t>()/64.};}
    static void check(bool value) {
        if(!value) throw std::runtime_error("Unexpected landing book");
    }
public:
    Book(){
        const char* root=std::getenv("WORK");
        const char* file=std::getenv("PLAYPHRASEME_W21");
        if(!root&&!file)throw std::runtime_error("Set WORK for the private curves");
        stream.open(file ? file : std::string(root)+"/w21-study/current/poses.bin",std::ios::binary);
        if(!stream)throw std::runtime_error("Missing w21 pose measurements");
        uint64_t digest=14695981039346656037ULL;
        char ch;
        while(stream.get(ch))digest=(digest^static_cast<unsigned char>(ch))*1099511628211ULL;
        check(digest==0xc056cd1fbf15eef7ULL);
        stream.clear();
        stream.seekg(0);
        char header[8];
        stream.read(header,8);
        check(!std::memcmp(header,"LANDING1",8));
        int count=number();
        check(count==61);
        for(int i=0;i<count;++i) {
            auto& cel=poses.at(number()-5134);
            check(cel.empty());
            int pieces=number();
            check(pieces>=2&&pieces<1024);
            for(int k=0;k<pieces;++k) {
                Facet f{get<uint8_t>(),get<uint8_t>()!=0,{}};
                int m=number();
                check(f.actor<=1 && m>0 && m<256);
                while(m-->0) {
                    Spline s(number());
                    check(s.size()>=3&&s.size()<4096);
                    for(auto& p:s)p=point();
                    f.boundary.push_back(std::move(s));
                }
                cel.push_back(std::move(f));
            }
        }
        int previous=12845;
        for(int n=5134;n<=5388;++n){
            auto& a=anchors[n-5134];
            a.drawing=n;
            a.key=number();
            a.frame=number();
            check(!poses.at(a.key-5134).empty()&&(a.frame-previous==2||a.frame-previous==3));
            previous=a.frame;
            a.shift=point();
            a.exchange=get<uint8_t>()!=0;
            for(auto& actor:a.actors)for(auto& p:actor)p=point()+a.shift;
        }
        check(previous==13484 && stream.peek()==EOF);
        stream.close();
    }
    const Anchor& at(int n) const {return anchors.at(std::clamp(n,5134,5388)-5134);}
    const Cel& picture(const Anchor& a)const{return poses.at(a.key-5134);}
};
} // namespace landing
