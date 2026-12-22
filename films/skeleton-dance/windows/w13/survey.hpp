#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>

namespace call_and_hide {
using namespace playphraseme;
using Line = std::vector<Point>;
using DrawingPaths = std::vector<Line>;

struct Bird {
    DrawingPaths edge; // left wing, crown between tufts, right wing, exposed tail
    std::array<Point,4> far;
    std::array<Point,5> near;
    struct Pupil { Point centre; double width, height, angle; } pupils[2];
    std::array<Point,8> bill;
};

struct Solo {
    enum Joint { Skull, Chest, Pelvis, ElbowA, HandA, ElbowB, HandB,
                 KneeA, AnkleA, ToeA, KneeB, AnkleB, ToeB, Count };
    std::array<Point,Count> joint;
    double crown;
    DrawingPaths ink, bone;
};

// Only camera coordinates are stored in the private study. The scene owns
// the exposure order, articulation between drawings, lighting and depth.
class Survey {
    struct Reader {
        std::vector<unsigned char> bytes;
        size_t cursor = 0;
        static void need(bool ok) {
            if (!ok) throw std::runtime_error("Check the w13 curve study against the packet");
        }
        Reader() {
            const char* path = std::getenv("PLAYPHRASEME_W13");
            const char* work = std::getenv("WORK");
            if (!path && !work) throw std::runtime_error("Set PLAYPHRASEME_W13 or WORK");
            std::ifstream in(path ? std::string(path) : std::string(work)+"/w13-study/call-and-hide.curves",
                             std::ios::binary|std::ios::ate);
            need(in && in.tellg()>8 && in.tellg()<4000000);
            bytes.resize(size_t(in.tellg()));
            in.seekg(0);
            need(bool(in.read(reinterpret_cast<char*>(bytes.data()),bytes.size())));
            std::uint64_t check = 14695981039346656037ULL;
            for (auto x:bytes) check=(check^x)*1099511628211ULL;
            need(check==0xfb2a75d6b214c98ULL && std::memcmp(bytes.data(),"W13C0002",8)==0);
            cursor=8;
        }
        unsigned number() {
            need(cursor+4<=bytes.size());
            unsigned v=0;
            for(int j=0;j<4;++j) v|=unsigned(bytes[cursor++])<<(8*j);
            return v;
        }
        double real() {
            std::uint32_t u=number();
            float f;
            static_assert(sizeof(f)==sizeof(u));
            std::memcpy(&f,&u,sizeof(u));
            need(std::isfinite(f) && f>=-1 && f<=488);
            return f;
        }
        Point point() {return {real(),real()};}
        template<class V> void points(V& curve) { for(auto& p:curve)p=point(); }
        DrawingPaths paths() {
            unsigned n=number();
            need(n<32000);
            DrawingPaths out(n);
            for(auto& line:out){
                unsigned length=number();
                need(length>=3 && length<16384);
                line.resize(length);
                points(line);
            }
            return out;
        }
    };
public:
    DrawingPaths bough,brush,grass[2];
    std::map<int,Bird> owls;
    std::map<int,Solo> solos;
    Survey() {
        Reader f;
        bough=f.paths();brush=f.paths();
        for(auto& field:grass)field=f.paths();
        auto birds=f.number();
        Reader::need(birds==10);
        for(unsigned k=0;k<birds;++k) {
            auto& b=owls[int(f.number())];
            b.edge=f.paths();
            Reader::need(b.edge.size()==4);
            f.points(b.far);
            f.points(b.near);
            for(auto& pupil:b.pupils) pupil={f.point(),f.real(),f.real(),f.real()};
            f.points(b.bill);
        }
        const unsigned count=f.number();
        Reader::need(count==50);
        for(unsigned k=0;k<count;++k) {
            auto& b=solos[int(f.number())];
            f.points(b.joint);
            b.crown=f.real();
            b.ink=f.paths();
            b.bone=f.paths();
        }
        Reader::need(f.cursor==f.bytes.size() && solos.size()==count && owls.size()==birds);
    }
};

struct Pen : Brush {
    using Brush::Brush;
    // Corner-preserving short cubics. A sharp change of tangent at a
    // tooth or outside a feather stops both handles at the vertex.
    void contour(const Line& v) {
        auto count=v.size();
        auto tangent=[&](size_t j) {
            auto u=v[j]-v[(j+count-1)%count],w=v[(j+1)%count]-v[j];
            double a=std::hypot(u.x,u.y),b=std::hypot(w.x,w.y);
            if (u.x*w.x+u.y*w.y<.24*a*b || a*b<1e-8) return Point{0,0};
            return (u*(1/a)+w*(1/b))*(std::min(a,b)/6);
        };
        Point t=tangent(0);
        m(v[0]);
        for(size_t k=1;k<=count;++k) {
            auto j=k%count;
            Point end=tangent(j);
            b(v[k-1]+t,v[j]-end,v[j]);
            t=end;
        }
        close();
    }
    void contours(const DrawingPaths& paths) {
        for(const auto& line:paths)contour(line);
    }
};
} // namespace call_and_hide

