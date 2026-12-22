#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>

namespace quartet {
using namespace playphraseme;
using Path = std::vector<Point>;

// Individual control polygons in the performer's photograph. Ordinals
// belong to anatomical parts, never to the order of connected components.
struct Pose {
    int key;
    std::array<Point,18> joint;
    std::map<int,Path> curves;
};
struct Exposure { int index; Point delta; };

class Book {
    std::vector<Pose> poses;
    std::array<std::array<Exposure,4>,361> cast;
    std::array<int,361> time;
    std::ifstream input;
    template<class T> T read() {
        T value{};
        if(!input.read(reinterpret_cast<char*>(&value),sizeof(value)))
            throw std::runtime_error("Incomplete low row survey");
        return value;
    }
    int number(int limit) {
        int x=read<uint16_t>();
        if(x>limit)throw std::runtime_error("Outside the quartet survey");
        return x;
    }
    Point point(){return {read<int16_t>()/32.,read<int16_t>()/32.};}
public:
    static constexpr int first=3974,last=4334;
    Book() {
        const char* file=std::getenv("PLAYPHRASEME_W17");
        const char* root=std::getenv("WORK");
        if(!file&&!root)throw std::runtime_error("Supply the private w17 survey");
        input.open(file?std::string(file):std::string(root)+"/w17-study/score/quartet.bin",std::ios::binary);
        if(!input)throw std::runtime_error("Missing low row survey");
        uint64_t tag=14695981039346656037ULL;
        char block[16384];
        while(input.read(block,sizeof block)||input.gcount()){
            for(auto p=block;p!=block+input.gcount();++p)
                tag=(tag^static_cast<unsigned char>(*p))*1099511628211ULL;
        }
        if(!input.eof()||tag!=0x38f07a60dd1a655eULL)throw std::runtime_error("Changed low row survey");
        input.clear();input.seekg(8);
        poses.resize(number(600));
        for(auto& pose:poses){
            pose.key=read<int16_t>();
            int n=number(200);
            for(auto& p:pose.joint)p=point();
            while(n--){
                int part=number(299);
                Path& path=pose.curves[part];
                path.resize(number(500));
                if(path.size()<3) throw std::runtime_error("Broken bone contour");
                for(auto& p:path)p=point();
            }
        }
        for(int& step:time){
            step=read<uint8_t>();
            if(step!=2&&step!=3)throw std::runtime_error("Unexpected exposure width");
        }
        for(auto& scene:cast)for(auto& actor:scene){
            actor.index=number(int(poses.size())-1);
            actor.delta=point();
        }
        if(input.peek()!=EOF)throw std::runtime_error("Unexpected w17 measurements");
        input.close();
    }
    int span(int d) const {return time.at(std::clamp(d,first,last)-first);}
    Exposure at(int d,int j) const {return cast.at(std::clamp(d,first,last)-first).at(j);}
    const Pose& page(Exposure a) const {return poses.at(a.index);}
};
} // namespace quartet
