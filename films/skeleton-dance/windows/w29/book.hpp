#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace runhome {
using namespace playphraseme;

struct Curve {
    int owner;
    bool hole;
    std::vector<Point> knots;
};
using Lines = std::vector<Curve>;

struct Pose {
    int key = 0;
    std::vector<Point> head, hip, wrist;
    Lines ink, bone, impact;
};

struct Exposure {
    int key;
    Point offset;
    Point top;
    int call;
};

class Book {
    static constexpr int first=7237, after=7588;
    static constexpr uint64_t signature=0x97a0fbeab8d4357ULL;
    std::array<Pose,after-first+1> poses;
    std::array<Exposure,after-first+1> exposures;
    std::array<Lines,2> rays;
    Lines finalProfiles;

    struct Reader {
        std::vector<unsigned char> data;
        size_t cursor = 8;
        explicit Reader(const std::string& filename) {
            std::ifstream input(filename,std::ios::binary | std::ios::ate);
            auto bytes=input.tellg();
            if(bytes<16 || bytes>16000000) throw std::runtime_error("Missing or incomplete race drawing book");
            data.resize(size_t(bytes));
            input.seekg(0);
            if(!input.read(reinterpret_cast<char*>(data.data()),bytes))
                throw std::runtime_error("Short race drawing book");
            uint64_t digest=14695981039346656037ULL;
            for(auto b:data) digest=(digest^b)*1099511628211ULL;
            if(std::string(data.begin(),data.begin()+8)!="RUNHOME4" || digest!=signature)
                throw std::runtime_error("Wrong race drawing book");
        }
        int byte() { return data.at(cursor++); }
        int word() { int a=byte(); return a+256*byte(); }
        double number() { int w=word(); return (w>32767?w-65536:w)/64.; }
        Point point() { return {number(),number()}; }
        std::vector<Point> points() {
            std::vector<Point> list(word());
            for(auto& p:list) p=point();
            return list;
        }
        Lines lines() {
            Lines paths(word());
            for(auto& path:paths) path={byte(),byte()!=0,points()};
            return paths;
        }
    };

    static std::string path() {
        if(const char* file=std::getenv("PLAYPHRASEME_RUN_HOME")) return file;
        if(const char* root=std::getenv("WORK")) return std::string(root)+"/w29-study/score/run.curves";
        throw std::runtime_error("Set WORK for the race home");
    }
public:
    Book() {
        Reader input(path());
        if(input.word()!=first || input.word()!=after)
            throw std::runtime_error("Different race interval");
        int count=input.word();
        for(int i=0;i<count;i++) {
            int k=input.word();
            poses.at(k-first)={k,input.points(),input.points(),input.points(),
                               input.lines(),input.lines(),input.lines()};
        }
        for(auto& group:rays) group=input.lines();
        finalProfiles=input.lines();
        for(auto& frame:exposures) {
            frame={input.word(),input.point(),input.point(),input.byte()};
            if(poses.at(frame.key-first).key!=frame.key)
                throw std::runtime_error("Missing race pose");
        }
        if(input.cursor!=input.data.size()) throw std::runtime_error("Unused race records");
    }
    const Pose& pose(int drawing) const { return poses.at(exposure(drawing).key-first); }
    const Exposure& exposure(int drawing) const {
        return exposures.at(std::clamp(drawing,first,after)-first);
    }
    const Lines& ticks(int index) const { return rays.at(index-1); }
    const Lines& profiles() const { return finalProfiles; }
};
} // namespace runhome
