#pragma once
#include "../../../../engine/scene.hpp"
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>

namespace lastbone {
using namespace playphraseme;
using Ring = std::vector<Point>;
using DrawingPaths = std::vector<Ring>;

class Drawings {
    std::map<int,DrawingPaths> poses;
public:
    Drawings() {
        auto directory=std::getenv("WORK");
        auto supplied=std::getenv("PLAYPHRASEME_W30");
        std::string file=supplied ? supplied : std::string(directory?directory:"")+"/w30-study/finale.curves";
        std::ifstream stream(file,std::ios::binary);
        if (!stream) throw std::runtime_error("Missing w30 study. Run trace.py on the verified packet.");
        std::string data((std::istreambuf_iterator<char>(stream)),std::istreambuf_iterator<char>());
        std::uint32_t check=~0u;
        for (unsigned char c:data) {
            check^=c;
            for (int i=0;i<8;i++) check=(check>>1)^(check&1 ? 0xedb88320u : 0);
        }
        if (data.substr(0,8)!="FRC30-01" || ~check!=0x5f74e725u)
            throw std::runtime_error("Unrecognized w30 drawing data");
        std::size_t pos=8;
        auto read=[&](int n) {
            unsigned int r=0;
            for (int i=0;i<n;i++) r|=static_cast<unsigned>(static_cast<unsigned char>(data.at(pos++)))<<(8*i);
            return r;
        };
        while (pos<data.size()) {
            int id=int(read(4));
            auto& paths=poses[id]; paths.resize(read(4));
            for (auto& ring:paths) {
                ring.resize(read(4));
                for (auto& p:ring) p={read(2)/32.,read(2)/32.};
            }
        }
    }

    const DrawingPaths& operator[](int id) const { return poses.at(id); }

    // Only smooth the tangent of a turn. Keep tight ink corners and the
    // narrow spaces between parallel shafts at their measured knots.
    static Point handle(Point a, Point m, Point z) {
        auto u=m-a, v=z-m;
        double lu=std::hypot(u.x,u.y), lv=std::hypot(v.x,v.y);
        double k=unit((u.x*v.x+u.y*v.y)/(lu*lv+1e-6)+.19);
        return (z-a)*(.46*k*std::min(lu,lv)/(lu+lv+.00001));
    }

    template<typename Pose>
    void trace(Brush& pen,int id,Pose position) const {
        Ring k;
        for (const auto& ring:poses.at(id)) {
            auto count=ring.size();
            k.resize(count);
            for (std::size_t i=0;i<count;i++) k[i]=position(ring[i]);
            pen.m(k[0]);
            auto l=handle(k.back(),k[0],k[1]);
            for (std::size_t i=0;i<count;i++) {
                Point z=k[(i+1)%count];
                auto next=handle(k[i],z,k[(i+2)%count]);
                pen.b(k[i]+l,z-next,z);
                l=next;
            }
            pen.close();
        }
    }
    void trace(Brush& pen,int id) const {
        trace(pen,id,[](Point p){return p;});
    }
};
} // namespace lastbone
