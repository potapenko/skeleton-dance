#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>

namespace mallets {
using playphraseme::Point;
using playphraseme::mix;
using playphraseme::Sheet;
using playphraseme::Cue;

enum Part { base, nod, stance, ribs, face, rear, front, ticks, count };

// Independent cels may have different exposure patterns. A contour is a
// closed sequence of knots and two control points per cubic, in camera units.
struct Contour { std::vector<Point> points; };
struct Cel {
    std::vector<Point> joints;
    std::vector<Contour> curves;
    std::vector<Contour> details;
    std::vector<Contour> wells; // ink behind the ribs or a row of teeth
};
using Pose=std::array<unsigned,count>;

class Score {
    static constexpr int first=5622, stop=5893;
    std::vector<Cel> library;
    std::array<Pose,stop-first> poses{};

    class Reader {
        std::vector<unsigned char> bytes;
        size_t offset=0;
    public:
        Reader() {
            auto home=std::getenv("WORK");
            if (!home || !*home) throw std::runtime_error("Set WORK to the private picture workspace");
            std::ifstream source(std::string(home)+"/w23-study/poses.bin",std::ios::binary);
            if (!source) throw std::runtime_error("Rebuild the private w23 curves before projection");
            bytes.assign(std::istreambuf_iterator<char>(source),{});
            uint64_t hash=14695981039346656037ULL;
            for (auto byte:bytes) hash=(hash^byte)*1099511628211ULL;
            if (hash!=0x6b016474f0c7447cULL)
                throw std::runtime_error("Measurements do not match this revision of w23");
        }
        unsigned word(unsigned limit=65535) {
            if (offset+2>bytes.size()) throw std::runtime_error("Short w23 score");
            auto v=unsigned(bytes[offset])+(unsigned(bytes[offset+1])<<8);
            offset+=2;
            if (v>limit) throw std::runtime_error("Invalid w23 index");
            return v;
        }
        Point point() {return {word()/128.,word()/128.};}
        void read(std::vector<Contour>& curves) {
            curves.resize(word(512));
            for (auto& loop:curves) {
                loop.points.resize(3*word(2048));
                if (loop.points.size()<9) throw std::runtime_error("Open w23 contour");
                for (auto& p:loop.points) p=point();
            }
        }
        bool finished() const {return bytes.size()==offset;}
    };
public:
    Score() {
        Reader in;
        if (in.word()!=23 || in.word()!=first || in.word()!=stop || in.word()!=count)
            throw std::runtime_error("Wrong mallet exposure chart");
        library.resize(in.word(1024));
        for (auto& cel:library) {
            cel.joints.resize(in.word(16));
            for (auto& p:cel.joints) p=in.point();
            in.read(cel.curves);
            in.read(cel.wells);
            in.read(cel.details);
        }
        for (auto& pose:poses) for (auto& index:pose) index=in.word(library.size()-1);
        if (!in.finished()) throw std::runtime_error("Trailing data in w23 score");
    }
    const Cel& at(Part part,int drawing) const {
        return library[poses[std::clamp(drawing,first,stop-1)-first][part]];
    }
};
} // namespace mallets
