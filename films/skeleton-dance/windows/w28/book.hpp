#pragma once

#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
extern "C" {
#include <libavutil/mem.h>
#include <libavutil/sha.h>
}

namespace playphraseme::w28 {

enum Material { player, sockets, partner, hollows, body, comb, face, feet, shaft,
                accent, hedge, materialCount };
using Contour = std::vector<Point>;
using Paths = std::vector<Contour>;
struct Control {
    Point p;
    double radius;
};
using Rig = std::vector<Control>;
struct Pose {
    int key;
    Rig lead, second, gaze;
    std::array<Paths,materialCount> paths;
};

class Book {
    static constexpr int first=6925, stop=7237;
    std::array<const Pose*,stop-first> poses{};
    std::vector<std::unique_ptr<Pose>> paper;

    static std::string location() {
        if(auto file=std::getenv("PLAYPHRASEME_W28_CURVES"))return file;
        if(auto root=std::getenv("WORK"))return std::string(root)+"/w28-study/w28.curves";
        throw std::runtime_error("Set PLAYPHRASEME_W28_CURVES to the private w28 curve book");
    }

    struct Reader {
        std::ifstream file;
        Reader():file(location(),std::ios::binary){
            if(!file)throw std::runtime_error("Missing w28 curve book. Run prepare.py with the verified packet");
            // Bind the externally stored curves to this exact pencil version.
            constexpr const char *expected="d3d02a4f02b7f4bd96a256c8ccf0a64027230b48d5797d9194833e68b16dc6b2";
            std::unique_ptr<AVSHA,decltype(&av_free)> sha(av_sha_alloc(),av_free);
            if(!sha || av_sha_init(sha.get(),256)<0)throw std::runtime_error("No file digest");
            std::array<uint8_t,65536> block;
            do {
                file.read(reinterpret_cast<char*>(block.data()),block.size());
                av_sha_update(sha.get(),block.data(),file.gcount());
            } while(file);
            if(!file.eof())throw std::runtime_error("Cannot read w28 curve book");
            av_sha_final(sha.get(),block.data());
            std::string hex;
            for(int i=0;i<32;++i)
                for(int shift:{4,0})hex+="0123456789abcdef"[(block[i]>>shift)&15];
            if(hex!=expected)throw std::runtime_error("Wrong w28 curves, measured "+hex);
            file.clear();
            file.seekg(0);
            file.exceptions(std::ios::badbit|std::ios::failbit);
            char version[6];
            file.read(version,6);
            if(std::memcmp(version,"W28C03",6))throw std::runtime_error("Wrong w28 format");
        }
        int count(){
            int lo=file.get();
            return lo+256*file.get();
        }
        double coordinate(){return static_cast<int16_t>(count())/32.;}
        Point point(){return {coordinate(),coordinate()};}
        Rig controls(){
            Rig v(count());
            for(auto &entry:v)entry={point(),coordinate()};
            return v;
        }
    };
public:
    Book(){
        Reader input;
        std::array<Pose*,stop-first> keys{};
        for(auto &item:poses){
            int key=input.count();
            if(key<first||key>=stop)throw std::runtime_error("Invalid w28 pose");
            if(!keys[key-first]){
                auto pose=std::make_unique<Pose>();
                pose->key=key;
                pose->lead=input.controls();
                pose->second=input.controls();
                pose->gaze=input.controls();
                for(auto &material:pose->paths){
                    material.resize(input.count());
                    for(auto &ring:material){
                        ring.resize(input.count());
                        for(auto &p:ring)p=input.point();
                    }
                }
                keys[key-first]=pose.get();
                paper.push_back(std::move(pose));
            }
            item=keys[key-first];
        }
    }
    const Pose& operator[](int drawing)const{return *poses.at(drawing-first);}
};

} // namespace playphraseme::w28
