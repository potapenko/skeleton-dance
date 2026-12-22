#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

namespace quartet {
using namespace playphraseme;

constexpr int first = 4334, stop = 4594;
using Skeleton = std::array<Point,13>;
using Cast = std::array<Skeleton,4>;

struct Curve {
    int actor;
    std::vector<Point> knots;
};
struct Pose {
    Cast cast;
    std::vector<Curve> ink, ivory;
};
struct Exposure {
    int pose, quarter;
    std::array<double,6> registration;
    Point camera(Point p) const {
        auto& m = registration;
        return {p.x*m[0] + p.y*m[1] + m[2], p.x*m[3] + p.y*m[4] + m[5]};
    }
};

class Book {
    std::array<Pose,64> poses;
    std::array<Exposure,stop-first+1> page;

    static void require(bool valid) {
        if (!valid) throw std::runtime_error("Invalid w18 joint and outline book");
    }
    static std::uint32_t number(std::istream& in, unsigned limit) {
        std::uint32_t v;
        in.read(reinterpret_cast<char*>(&v),sizeof v);
        require(in.good() && v<=limit);
        return v;
    }
    static float real(std::istream& in) {
        float v;
        in.read(reinterpret_cast<char*>(&v),sizeof v);
        require(in.good() && std::isfinite(v) && std::abs(v)<600);
        return v;
    }
    static Point point(std::istream& in) {
        return {real(in),real(in)};
    }
    static void read(std::istream& in, std::vector<Curve>& curves) {
        curves.resize(number(in,4096));
        for (Curve& c : curves) {
            c.actor = number(in,3);
            c.knots.resize(number(in,8192));
            require(c.knots.size()>=3);
            for (auto& p : c.knots) p = point(in);
        }
    }
public:
    Book() {
        std::string path;
        if (const char *overridePath=std::getenv("PLAYPHRASEME_W18"))
            path=overridePath;
        else if (const char *work=std::getenv("WORK"))
            path=std::string(work)+"/w18-study/quartet.curves";
        else throw std::runtime_error("Set WORK or PLAYPHRASEME_W18 for the private w18 curves");
        std::ifstream in(path,std::ios::binary);
        require(in.good());
        char tag[8];
        in.read(tag,8);
        require(in.good() && !std::memcmp(tag,"FR18CUR2",8));
        std::uint64_t sum;
        in.read(reinterpret_cast<char*>(&sum),8);
        std::uint64_t check=14695981039346656037ull;
        for (int b; (b=in.get())!=EOF;) check=(check^b)*1099511628211ull;
        require(in.eof() && sum==check);
        in.clear();
        in.seekg(16);
        for (Pose& pose : poses) {
            for (auto& actor : pose.cast)
                for (Point& p : actor) p=point(in);
            read(in,pose.ink);
            read(in,pose.ivory);
        }
        for (Exposure& e : page) {
            e.pose=number(in,poses.size()-1);
            e.quarter=number(in,3);
            for (double& v : e.registration) v=real(in);
        }
        require(in.peek()==EOF);
    }
    const Exposure& operator[](int n) const {return page.at(n-first);}
    const Pose& pose(int n) const {return poses[(*this)[n].pose];}
};
} // namespace quartet
