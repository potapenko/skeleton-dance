#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdlib>
#include <fstream>
#include <string>

namespace balance {
using playphraseme::Point;
constexpr int first = 4874;
constexpr int stop = 5134;

// In order: cranium, jaw, ribs, pelvis, two elbow/wrist/tip chains,
// then two knee/ankle/tip chains. A guide never creates a visible limb.
using Pins = std::array<Point, 16>;
using Loop = std::vector<Point>;
struct Island {
    unsigned actor;
    std::vector<Loop> paths;
};
struct Pose {
    std::array<Pins, 2> pins;
    std::vector<Island> islands;
};
struct Exposure {
    unsigned page;
    unsigned exchange;
    Point offset;
};

class Score {
    std::vector<Pose> poses;
    std::array<Exposure, stop-first+1> schedule;

    template<class T> static T read(std::istream& stream) {
        T v{};
        if (!stream.read(reinterpret_cast<char*>(&v), sizeof v))
            throw std::runtime_error("Short w20 field notes");
        return v;
    }

    static Point point(std::istream& s) {
        return {read<float>(s), read<float>(s)};
    }

public:
    Score() {
        auto root = std::getenv("WORK");
        auto file = std::getenv("PLAYPHRASEME_BALANCE");
        if (!root && !file) throw std::runtime_error("Set WORK to the production directory");
        std::ifstream in(file ? std::string(file) : std::string(root)+"/w20-study/balance.bin",
                         std::ios::binary);
        if (!in) throw std::runtime_error("Missing private w20 survey");
        uint64_t id = 14695981039346656037ULL;
        char c;
        while (in.get(c)) id = (id ^ static_cast<unsigned char>(c))*1099511628211ULL;
        if (!in.eof() || id != 0xde1c75c8369a7ecULL) throw std::runtime_error("Wrong w20 survey");
        in.clear();
        in.seekg(8);
        poses.resize(read<uint32_t>(in));
        for (auto& pose : poses) {
            for (auto& pins : pose.pins)
                for (auto& p : pins) p = point(in);
            pose.islands.resize(read<uint32_t>(in));
            for (auto& island : pose.islands) {
                island.actor = read<uint32_t>(in);
                island.paths.resize(read<uint32_t>(in));
                for (auto& path : island.paths) {
                    path.resize(read<uint32_t>(in));
                    for (auto& p : path)
                        p = {read<int16_t>(in)/32., read<int16_t>(in)/32.};
                }
            }
        }
        for (auto& e : schedule) e = {read<uint32_t>(in), read<uint32_t>(in), point(in)};
        if (in.peek() != EOF) throw std::runtime_error("Unexpected w20 drawing data");
    }

    const Exposure& at(int d) const { return schedule.at(d-first); }
    const Pose& pose(int d) const { return poses.at(at(d).page); }
    Pins pins(int d, unsigned actor) const {
        d = std::clamp(d, first, stop);
        auto p = pose(d).pins[actor ^ at(d).exchange];
        for (auto& a : p) a = a + at(d).offset;
        return p;
    }
};
} // namespace balance
