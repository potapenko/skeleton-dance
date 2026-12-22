#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"
#include <cstdlib>
#include <fstream>
#include <string>

namespace ribs {
using namespace playphraseme;
constexpr int first = 6697, boundary = 6925;
enum Part { support, lowerSkull, legs, skull, chest, farArm, nearArm, accent,
            lowerInk, upperInk, partCount };

// Native-six projection has eight substeps per device pixel. Keep
// signed coordinates in that precision until the instant of evaluation.
struct Coord {
    int16_t x,y;
    Point point() const { return {x/48.,y/48.}; }
};
struct Knot {
    Coord p,before,after;
};
struct Loop {
    Part surface;
    bool hole;
    std::vector<Knot> knots;
};
struct Pose {
    std::vector<Loop> outlines;
    Point crown, profile;
    float farLight;
};

// Drawing coordinates, surface assignments and motion handles only.
// The projector never opens the negative or a previous take.
class Score {
    std::array<Pose,boundary-first+1> poses;
    static void require(bool ok) {
        if (!ok) throw std::runtime_error("Invalid w27 measurements. Rebuild the private curves.");
    }
public:
    Score() {
        std::string path;
        if (auto file=std::getenv("FR_W27_CURVES")) path=file;
        else if (auto root=std::getenv("WORK")) path=std::string(root)+"/w27-study/w27-registered.curves";
        if (path.empty()) throw std::runtime_error("Set WORK or FR_W27_CURVES for the w27 measurements");
        std::ifstream input(path, std::ios::binary);
        require(input.good());
        std::uint64_t checksum=14695981039346656037ull;
        auto word = [&]() {
            unsigned char bytes[2];
            require(bool(input.read(reinterpret_cast<char*>(bytes), 2)));
            for (auto byte: bytes) checksum=(checksum ^ byte)*1099511628211ull;
            return static_cast<int>(bytes[0]+256*bytes[1]);
        };
        auto scalar=[&](){return (word()-32768)/48.;};
        auto point=[&](){return Coord{static_cast<int16_t>(word()-32768),
                                      static_cast<int16_t>(word()-32768)};};
        require(word()==27 && word()==1 && word()==first && word()==boundary);
        for (auto& pose:poses) {
            pose.crown=point().point();
            pose.profile=point().point();
            pose.farLight=scalar();
            int count=word();
            require(count>0 && count<1024);
            pose.outlines.reserve(count);
            for (int i=0;i<count;++i) {
                int tag=word(), size=word();
                require(tag<2*partCount && size>=3 && size<8192);
                Loop loop{static_cast<Part>(tag/2), bool(tag%2), {}};
                loop.knots.reserve(size);
                for (int j=0;j<size;++j) loop.knots.push_back({point(),point(),point()});
                pose.outlines.push_back(std::move(loop));
            }
        }
        require(input.peek()==std::ifstream::traits_type::eof());
        require(checksum==0x4a22efbfc243853dull); // pin the measured edition
    }
    const Pose& at(int n) const { return poses.at(n-first); }
};
} // namespace ribs
