#pragma once

#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace first_strikes {
using playphraseme::Point;
using playphraseme::Cue;

constexpr int firstDrawing = 5389;
constexpr int nextWindow = 5622;
constexpr int firstFrame = 13486;
constexpr int nextFrame = 14069;

enum Joint {
    Head, Chest, Shoulder, Elbow, Grip, Tip, FarElbow, FarGrip, FarTip,
    Hips, KneeL, KneeR, AnkleL, AnkleR, Total
};

struct Sample {
    int frame = 0;
    int pose = 0;
    Point body{}, ground{};
    std::array<Point, Total> player{};
    std::array<Point, 8> partner{};
};

// A knot has its own handle on each side. Quantisation is 1/64 of
// a camera unit. The ink and the two ivory surfaces remain editable.
struct Knot {
    Point in, point, out;
};

enum Surface { Ivory, Cavity, Action };
struct Line {
    Surface material;
    std::vector<Knot> knots;
};

struct Cel {
    std::vector<Line> upper, lower;
};

class Score {
    std::array<Sample, nextWindow-firstDrawing+1> time;
    std::array<Cel, nextWindow-firstDrawing+1> art;

    static void check(bool value) {
        if (!value) throw std::runtime_error("Invalid w22 curve book. Rebuild from the assigned packet.");
    }

    struct Reader {
        std::ifstream file;
        uint64_t digest = 14695981039346656037ULL;

        explicit Reader(const std::string& path) : file(path, std::ios::binary) {
            if (!file) throw std::runtime_error("Missing w22 curve book at " + path);
        }

        int word() {
            unsigned char bytes[2];
            check(bool(file.read(reinterpret_cast<char*>(bytes), 2)));
            for (auto v : bytes) {
                digest ^= v;
                digest *= 1099511628211ULL;
            }
            return bytes[0] + 256*bytes[1];
        }

        Point point() {
            return {int16_t(word())/64., int16_t(word())/64.};
        }

        void paths(std::vector<Line>& output) {
            int n = word();
            check(n < 1200);
            output.reserve(n);
            while (n--) {
                int kind = word(), count = word();
                check(kind <= Action && count >= 3 && count < 20000);
                Line p{static_cast<Surface>(kind), {}};
                p.knots.reserve(count);
                for (int i=0; i<count; ++i)
                    p.knots.push_back({point(), point(), point()});
                output.push_back(std::move(p));
            }
        }
    };

public:
    explicit Score(uint64_t expected) {
        const char* work = std::getenv("WORK");
        if (!work || !*work) throw std::runtime_error("Export WORK before projecting w22");
        Reader book(std::string(work) + "/w22-study/first-strikes.curves");
        check(book.word()==0x5752 && book.word()==22 && book.word()==1);
        for (int d=firstDrawing; d<=nextWindow; ++d) {
            Sample& cue=time[d-firstDrawing];
            cue.frame=book.word();
            cue.pose=book.word();
            check(cue.pose>=firstDrawing && cue.pose<=d);
            if (d>firstDrawing) {
                int delta=cue.frame-time[d-firstDrawing-1].frame;
                check(delta==2 || delta==3);
            }
            cue.body=book.point();
            cue.ground=book.point();
            for (auto& p:cue.player) p=book.point();
            for (auto& p:cue.partner) p=book.point();
            if (cue.pose==d) {
                Cel& page=art[d-firstDrawing];
                book.paths(page.upper);
                book.paths(page.lower);
                check(!page.upper.empty());
            }
        }
        check(time.front().frame==firstFrame && time.back().frame==nextFrame);
        check(book.file.peek()==EOF && book.digest==expected);
    }

    const Sample& get(int d) const {
        return time.at(d-firstDrawing);
    }
    const Cel& cel(int key) const { return art.at(key-firstDrawing); }
    void validate(Cue cue) const {
        check(cue.drawing>=firstDrawing && cue.drawing<nextWindow);
        int t=get(cue.drawing).frame;
        check(cue.step>=0 && cue.step<cue.interval && cue.globalFrame==t+cue.step &&
              cue.interval==get(cue.drawing+1).frame-t);
    }
};
} // namespace first_strikes
